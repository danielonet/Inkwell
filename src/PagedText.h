/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef PAGED_TEXT_H
#define PAGED_TEXT_H


#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include <map>
#include <string>
#include <vector>


// Reading a big text file in pieces, never whole. No Haiku headers, so that it is tested on any
// computer.
namespace paged {

/*! How a file of a given size is opened. */
enum SizeClass {
	SIZE_EDITOR,	// loaded whole into the editor
	SIZE_PAGED,		// read-only viewer that reads what it shows
	SIZE_HUGE		// like SIZE_PAGED, but not supported: the user is warned first
};

const int64_t kPagedFrom = 1024 * 1024;
const int64_t kHugeFrom = 20 * 1024 * 1024;

SizeClass		ClassifySize(int64_t bytes);

const size_t kBlockSize = 64 * 1024;
const size_t kMaxBlocks = 64;		// 4 MiB in all
const int64_t kStride = 1000;
/*! Longer lines are cut when read. */
const size_t kMaxLine = 4000;


/*! Where the bytes come from: a file, or memory in the tests. */
class Source {
public:
	virtual						~Source() {}

	virtual	int64_t				Size() const = 0;
	/*! Like pread(): the bytes read, fewer at the end, or negative for an error. */
	virtual	ssize_t				ReadAt(int64_t offset, void* buffer, size_t length) const = 0;
};


/*! The most recently used blocks of a source, up to a fixed number. */
class BlockCache {
public:
								BlockCache(const Source& source, size_t blockSize,
									size_t maxBlocks);

	/*! Appends up to `length` bytes from `offset`; false if nothing could be read. */
			bool				Read(int64_t offset, size_t length, std::string& out);
			size_t				CountLoaded() const { return fBlocks.size(); }
			void				Clear() { fBlocks.clear(); }

private:
			struct Block {
				std::string		data;
				uint64_t		used;
			};

			const std::string*	_Fetch(int64_t index);

private:
			const Source&		fSource;
			size_t				fBlockSize;
			size_t				fMaxBlocks;
			uint64_t			fClock;
			std::map<int64_t, Block> fBlocks;
};


/*!
	A text file read through a block cache. Lines end at "\n". The line index holds the offset of
	every `stride`th line, built a step at a time.
*/
class PagedText {
public:
								PagedText(const Source& source);

	/*! Indexes about `bytes` more of the file; true once it is all indexed. */
			bool				Step(size_t bytes);
			bool				IsIndexed() const { return fScanned >= fSize; }
			int64_t				Size() const { return fSize; }
	/*! Lines found so far; all of them once indexed. */
			int64_t				LineCount() const;
	/*! Appends lines `first` ... (counted from 0), at most `count`, without line breaks. */
			void				Lines(int64_t first, int count, std::vector<std::string>& out);
	/*! The offset of the line, or -1 if it is not in the index yet. */
			int64_t				OffsetOfLine(int64_t line);
	/*! Counts from the index and then the text; fine once indexed. */
			int64_t				LineAtOffset(int64_t offset);
	/*! The offset of the next match from `from`, or -1. */
			int64_t				Find(const std::string& needle, int64_t from, bool ignoreCase);
	/*! The size has changed: the index starts again. */
			bool				HasChanged() const;
			void				Reset();

private:
			int64_t				_NearestStart(int64_t line, int64_t& startLine) const;

private:
			const Source&		fSource;
			BlockCache			fCache;
			int64_t				fSize;
			int64_t				fScanned;
			int64_t				fBreaks;		// line breaks seen
			bool				fLastBreak;		// the last byte scanned was one
			std::vector<int64_t> fStarts;		// the offset of line 0, stride, 2 * stride...
};

}	// namespace paged


#endif	// PAGED_TEXT_H
