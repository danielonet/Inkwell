/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "PagedText.h"

#include <ctype.h>
#include <string.h>

#include <algorithm>


namespace paged {

SizeClass
ClassifySize(int64_t bytes)
{
	if (bytes >= kHugeFrom)
		return SIZE_HUGE;
	if (bytes > kPagedFrom)
		return SIZE_PAGED;
	return SIZE_EDITOR;
}


BlockCache::BlockCache(const Source& source, size_t blockSize, size_t maxBlocks)
	:
	fSource(source),
	fBlockSize(blockSize),
	fMaxBlocks(maxBlocks),
	fClock(0)
{
}


const std::string*
BlockCache::_Fetch(int64_t index)
{
	std::map<int64_t, Block>::iterator found = fBlocks.find(index);
	if (found != fBlocks.end()) {
		found->second.used = ++fClock;
		return &found->second.data;
	}

	std::string data(fBlockSize, '\0');
	ssize_t read = fSource.ReadAt(index * static_cast<int64_t>(fBlockSize), &data[0], fBlockSize);
	if (read <= 0)
		return NULL;
	data.resize(static_cast<size_t>(read));

	// Make room by dropping the block used longest ago.
	while (fBlocks.size() >= fMaxBlocks && !fBlocks.empty()) {
		std::map<int64_t, Block>::iterator oldest = fBlocks.begin();
		for (std::map<int64_t, Block>::iterator it = fBlocks.begin(); it != fBlocks.end(); ++it) {
			if (it->second.used < oldest->second.used)
				oldest = it;
		}
		fBlocks.erase(oldest);
	}
	Block& block = fBlocks[index];
	block.data.swap(data);
	block.used = ++fClock;
	return &block.data;
}


bool
BlockCache::Read(int64_t offset, size_t length, std::string& out)
{
	bool any = false;
	while (length > 0 && offset >= 0) {
		int64_t index = offset / static_cast<int64_t>(fBlockSize);
		size_t inside = static_cast<size_t>(offset - index * static_cast<int64_t>(fBlockSize));
		const std::string* block = _Fetch(index);
		if (block == NULL || inside >= block->size())
			break;
		size_t count = std::min(length, block->size() - inside);
		out.append(*block, inside, count);
		any = true;
		offset += static_cast<int64_t>(count);
		length -= count;
	}
	return any;
}


PagedText::PagedText(const Source& source)
	:
	fSource(source),
	fCache(source, kBlockSize, kMaxBlocks),
	fSize(source.Size()),
	fScanned(0),
	fBreaks(0),
	fLastBreak(false)
{
	fStarts.push_back(0);
}


bool
PagedText::Step(size_t bytes)
{
	std::string chunk;
	while (fScanned < fSize && bytes > 0) {
		chunk.clear();
		size_t want = std::min(bytes, kBlockSize);
		if (!fCache.Read(fScanned, want, chunk)) {
			// The file got shorter: what is left cannot be read.
			fSize = fScanned;
			break;
		}
		for (size_t i = 0; i < chunk.size(); i++) {
			if (chunk[i] != '\n')
				continue;
			fBreaks++;
			if (fBreaks % kStride == 0 && fScanned + static_cast<int64_t>(i) + 1 < fSize)
				fStarts.push_back(fScanned + static_cast<int64_t>(i) + 1);
		}
		fLastBreak = chunk[chunk.size() - 1] == '\n';
		fScanned += static_cast<int64_t>(chunk.size());
		bytes -= std::min(bytes, chunk.size());
	}
	return IsIndexed();
}


int64_t
PagedText::LineCount() const
{
	if (fScanned == 0)
		return 0;
	return fBreaks + (fLastBreak ? 0 : 1);
}


int64_t
PagedText::_NearestStart(int64_t line, int64_t& startLine) const
{
	size_t slot = static_cast<size_t>(line / kStride);
	if (slot >= fStarts.size())
		slot = fStarts.size() - 1;
	startLine = static_cast<int64_t>(slot) * kStride;
	return fStarts[slot];
}


void
PagedText::Lines(int64_t first, int count, std::vector<std::string>& out)
{
	if (first < 0 || count <= 0 || first >= LineCount())
		return;

	int64_t line;
	int64_t offset = _NearestStart(first, line);
	std::string chunk;
	std::string current;
	size_t wanted = static_cast<size_t>(count);
	size_t found = 0;

	while (found < wanted && offset < fScanned) {
		chunk.clear();
		if (!fCache.Read(offset, kBlockSize, chunk))
			break;
		offset += static_cast<int64_t>(chunk.size());
		size_t from = 0;
		while (from < chunk.size()) {
			const void* end = memchr(chunk.data() + from, '\n', chunk.size() - from);
			size_t stop = end != NULL
				? static_cast<size_t>(static_cast<const char*>(end) - chunk.data())
				: chunk.size();
			if (line >= first && current.size() < kMaxLine)
				current.append(chunk, from, std::min(stop - from, kMaxLine - current.size()));
			if (end == NULL)
				break;
			if (line >= first) {
				if (!current.empty() && current[current.size() - 1] == '\r')
					current.resize(current.size() - 1);
				out.push_back(current);
				found++;
			}
			current.clear();
			line++;
			from = stop + 1;
			if (found >= wanted)
				break;
		}
	}
	// A last line without a line break.
	if (found < wanted && line >= first && offset >= fScanned && !current.empty()) {
		if (current[current.size() - 1] == '\r')
			current.resize(current.size() - 1);
		out.push_back(current);
	}
}


int64_t
PagedText::OffsetOfLine(int64_t line)
{
	if (line < 0 || line >= LineCount())
		return -1;
	int64_t current;
	int64_t offset = _NearestStart(line, current);
	std::string chunk;
	while (current < line) {
		chunk.clear();
		if (!fCache.Read(offset, kBlockSize, chunk))
			return -1;
		size_t from = 0;
		while (from < chunk.size() && current < line) {
			const void* end = memchr(chunk.data() + from, '\n', chunk.size() - from);
			if (end == NULL) {
				from = chunk.size();
				break;
			}
			from = static_cast<size_t>(static_cast<const char*>(end) - chunk.data()) + 1;
			current++;
		}
		offset += static_cast<int64_t>(from);
	}
	return offset;
}


int64_t
PagedText::LineAtOffset(int64_t offset)
{
	if (offset <= 0)
		return 0;
	// The last checkpoint at or before the offset.
	size_t slot = std::upper_bound(fStarts.begin(), fStarts.end(), offset) - fStarts.begin();
	slot = slot == 0 ? 0 : slot - 1;
	int64_t line = static_cast<int64_t>(slot) * kStride;
	int64_t position = fStarts[slot];
	std::string chunk;
	while (position < offset) {
		chunk.clear();
		size_t want = static_cast<size_t>(std::min<int64_t>(offset - position, kBlockSize));
		if (!fCache.Read(position, want, chunk))
			break;
		line += std::count(chunk.begin(), chunk.end(), '\n');
		position += static_cast<int64_t>(chunk.size());
	}
	return line;
}


static char
Fold(char c, bool ignoreCase)
{
	return ignoreCase ? static_cast<char>(tolower(static_cast<unsigned char>(c))) : c;
}


int64_t
PagedText::Find(const std::string& needle, int64_t from, bool ignoreCase)
{
	if (needle.empty() || from < 0)
		return -1;

	std::string folded(needle);
	for (size_t i = 0; i < folded.size(); i++)
		folded[i] = Fold(folded[i], ignoreCase);

	// Each read starts a little before the last one ended, so that a match across the
	// boundary is not missed.
	std::string chunk;
	int64_t position = from;
	while (position < fSize) {
		chunk.clear();
		if (!fCache.Read(position, kBlockSize + needle.size(), chunk))
			break;
		for (size_t i = 0; i < chunk.size(); i++)
			chunk[i] = Fold(chunk[i], ignoreCase);
		size_t at = chunk.find(folded);
		if (at != std::string::npos)
			return position + static_cast<int64_t>(at);
		if (chunk.size() < kBlockSize)
			break;
		position += static_cast<int64_t>(kBlockSize);
	}
	return -1;
}


bool
PagedText::HasChanged() const
{
	return fSource.Size() != fSize;
}


void
PagedText::Reset()
{
	fCache.Clear();
	fSize = fSource.Size();
	fScanned = 0;
	fBreaks = 0;
	fLastBreak = false;
	fStarts.clear();
	fStarts.push_back(0);
}

}	// namespace paged
