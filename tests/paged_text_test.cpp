/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <stdio.h>
#include <string.h>

#include <algorithm>

#include "../src/PagedText.h"

using paged::PagedText;


static int sFailures = 0;


static void
Check(bool ok, const char* what)
{
	if (!ok) {
		printf("FAILED: %s\n", what);
		sFailures++;
	}
}


class MemorySource : public paged::Source {
public:
	MemorySource(const std::string& data)
		:
		fData(data),
		fReads(0),
		fFail(false)
	{
	}

	virtual int64_t Size() const { return static_cast<int64_t>(fData.size()); }

	virtual ssize_t ReadAt(int64_t offset, void* buffer, size_t length) const
	{
		fReads++;
		if (fFail)
			return -1;
		if (offset >= Size())
			return 0;
		size_t count = std::min(length, fData.size() - static_cast<size_t>(offset));
		memcpy(buffer, fData.data() + offset, count);
		return static_cast<ssize_t>(count);
	}

	std::string		fData;
	mutable int		fReads;
	bool			fFail;
};


// "line 0\nline 1\n..." with `count` lines.
static std::string
Numbered(int count, bool finalBreak)
{
	std::string text;
	char buffer[32];
	for (int i = 0; i < count; i++) {
		snprintf(buffer, sizeof(buffer), "line %d", i);
		text += buffer;
		if (i + 1 < count || finalBreak)
			text += '\n';
	}
	return text;
}


static std::string
OneLine(PagedText& text, int64_t line)
{
	std::vector<std::string> lines;
	text.Lines(line, 1, lines);
	return lines.empty() ? "<none>" : lines[0];
}


static void
Sizes()
{
	Check(paged::ClassifySize(0) == paged::SIZE_EDITOR, "empty file");
	Check(paged::ClassifySize(paged::kPagedFrom) == paged::SIZE_EDITOR, "1 MiB is still edited");
	Check(paged::ClassifySize(paged::kPagedFrom + 1) == paged::SIZE_PAGED, "a bit more is paged");
	Check(paged::ClassifySize(paged::kHugeFrom - 1) == paged::SIZE_PAGED, "just below huge");
	Check(paged::ClassifySize(paged::kHugeFrom) == paged::SIZE_HUGE, "20 MiB is huge");
}


static void
Cache()
{
	MemorySource source(std::string(1000, 'a'));
	paged::BlockCache cache(source, 100, 3);
	std::string out;
	Check(cache.Read(250, 100, out) && out.size() == 100, "read across blocks");
	Check(cache.CountLoaded() == 2, "two blocks loaded");

	int reads = source.fReads;
	out.clear();
	cache.Read(250, 10, out);
	Check(source.fReads == reads, "a loaded block is not read again");

	out.clear();
	cache.Read(0, 100, out);
	cache.Read(900, 100, out);		// the fourth block: the oldest goes
	Check(cache.CountLoaded() == 3, "the cache holds at most three blocks");

	out.clear();
	Check(cache.Read(950, 500, out) && out.size() == 50, "reading stops at the end");
	Check(!cache.Read(2000, 10, out), "nothing beyond the end");
	Check(!cache.Read(-5, 10, out), "no negative offset");

	cache.Clear();
	Check(cache.CountLoaded() == 0, "cleared");
	source.fFail = true;
	Check(!cache.Read(0, 10, out), "a read error is nothing read");
}


static void
Indexing()
{
	MemorySource source(Numbered(3500, true));
	PagedText text(source);
	Check(text.LineCount() == 0 && !text.IsIndexed(), "nothing indexed yet");
	Check(!text.Step(1000), "a small step does not finish");
	int64_t partial = text.LineCount();
	Check(partial > 0 && partial < 3500, "lines found so far");
	while (!text.Step(100000)) {
	}
	Check(text.IsIndexed(), "indexed");
	Check(text.LineCount() == 3500, "all lines counted");
	Check(text.Size() == source.Size(), "size");

	Check(OneLine(text, 0) == "line 0", "first line");
	Check(OneLine(text, 999) == "line 999", "before a checkpoint");
	Check(OneLine(text, 1000) == "line 1000", "at a checkpoint");
	Check(OneLine(text, 3499) == "line 3499", "last line");
	Check(OneLine(text, 3500) == "<none>", "beyond the last line");
	Check(OneLine(text, -1) == "<none>", "before the first line");

	std::vector<std::string> lines;
	text.Lines(997, 6, lines);
	Check(lines.size() == 6 && lines[0] == "line 997" && lines[5] == "line 1002",
		"lines across a checkpoint");
	lines.clear();
	text.Lines(3498, 10, lines);
	Check(lines.size() == 2, "fewer lines at the end");
	lines.clear();
	text.Lines(0, 0, lines);
	Check(lines.empty(), "no lines asked for");
}


static void
Endings()
{
	MemorySource open(Numbered(3, false));
	PagedText text(open);
	while (!text.Step(1000)) {
	}
	Check(text.LineCount() == 3, "a last line without a break counts");
	Check(OneLine(text, 2) == "line 2", "and is read");

	MemorySource windows("one\r\ntwo\r\n\r\nfour");
	PagedText crlf(windows);
	while (!crlf.Step(1000)) {
	}
	Check(crlf.LineCount() == 4, "four lines");
	Check(OneLine(crlf, 0) == "one" && OneLine(crlf, 2).empty() && OneLine(crlf, 3) == "four",
		"carriage returns are dropped");

	MemorySource empty("");
	PagedText nothing(empty);
	Check(nothing.Step(10) && nothing.LineCount() == 0, "an empty file has no lines");
	std::vector<std::string> lines;
	nothing.Lines(0, 5, lines);
	Check(lines.empty(), "and nothing to read");

	// One very long line is cut when read.
	MemorySource wide(std::string(100000, 'x') + "\nnext\n");
	PagedText longLine(wide);
	while (!longLine.Step(1000000)) {
	}
	Check(OneLine(longLine, 0).size() == paged::kMaxLine, "a long line is cut");
	Check(OneLine(longLine, 1) == "next", "the line after it is whole");
}


static void
Offsets()
{
	MemorySource source(Numbered(3500, true));
	PagedText text(source);
	Check(text.OffsetOfLine(0) == -1, "not indexed: no offset");
	while (!text.Step(100000)) {
	}
	Check(text.OffsetOfLine(0) == 0, "line 0 starts at 0");
	Check(text.OffsetOfLine(1) == 7, "line 1 starts after 'line 0\\n'");
	int64_t at = text.OffsetOfLine(2345);
	Check(at > 0 && source.fData.compare(static_cast<size_t>(at), 9, "line 2345") == 0,
		"an offset far into the file");
	Check(text.OffsetOfLine(3500) == -1 && text.OffsetOfLine(-3) == -1, "no such line");

	Check(text.LineAtOffset(0) == 0 && text.LineAtOffset(-4) == 0, "offset 0 is line 0");
	Check(text.LineAtOffset(at) == 2345, "line of an offset");
	Check(text.LineAtOffset(at + 3) == 2345, "inside a line");
	Check(text.LineAtOffset(text.OffsetOfLine(1000)) == 1000, "at a checkpoint");

	source.fFail = true;
	PagedText fresh(source);
	Check(fresh.Step(100) && fresh.LineCount() == 0, "nothing can be read");
}


static void
Searching()
{
	std::string data = Numbered(20000, true);
	data += "The Needle here\n";
	MemorySource source(data);
	PagedText text(source);

	int64_t found = text.Find("Needle", 0, false);
	Check(found == static_cast<int64_t>(data.find("Needle")), "found far into the file");
	Check(text.Find("needle", 0, false) == -1, "case matters");
	Check(text.Find("needle", 0, true) == found, "or does not");
	Check(text.Find("NEEDLE", found + 1, true) == -1, "no second match");
	Check(text.Find("", 0, false) == -1 && text.Find("x", -1, false) == -1, "bad arguments");
	Check(text.Find("line 7", 5, false) == static_cast<int64_t>(data.find("line 7", 5)),
		"from an offset");

	// A match across the edge of two blocks.
	std::string edge(paged::kBlockSize - 3, '.');
	edge += "ABCDEF";
	edge += std::string(100, '.');
	MemorySource across(edge);
	PagedText crossing(across);
	Check(crossing.Find("ABCDEF", 0, false) == static_cast<int64_t>(paged::kBlockSize) - 3,
		"a match across two blocks");
	Check(crossing.Find("nothing", 0, false) == -1, "no match");
}


static void
Changes()
{
	MemorySource source(Numbered(10, true));
	PagedText text(source);
	while (!text.Step(1000)) {
	}
	Check(!text.HasChanged(), "unchanged");
	source.fData += "more\n";
	Check(text.HasChanged(), "grown");
	text.Reset();
	while (!text.Step(1000)) {
	}
	Check(!text.HasChanged() && text.LineCount() == 11, "indexed again");

	// A file that shrinks while being read.
	MemorySource shrinking(Numbered(5000, true));
	PagedText partial(shrinking);
	partial.Step(10);
	shrinking.fFail = true;
	partial.Reset();
	Check(partial.Step(1000), "an unreadable file is treated as ended");
}


int
main()
{
	Sizes();
	Cache();
	Indexing();
	Endings();
	Offsets();
	Searching();
	Changes();

	if (sFailures > 0) {
		printf("%d paged text test(s) failed.\n", sFailures);
		return 1;
	}
	printf("All paged text tests passed.\n");
	return 0;
}
