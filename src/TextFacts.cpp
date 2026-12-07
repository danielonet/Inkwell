/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "TextFacts.h"

#include <stdio.h>
#include <string.h>

#include <map>


namespace facts {

namespace {

// Whether the bytes at `i` are one complete UTF-8 character; sets its size.
bool
ReadCharacter(const char* text, size_t length, size_t i, size_t& size)
{
	unsigned char first = static_cast<unsigned char>(text[i]);
	if (first < 0x80) {
		size = 1;
		return true;
	}
	size_t extra;
	unsigned smallest;
	if (first >= 0xC2 && first <= 0xDF) {
		extra = 1;
		smallest = 0x80;
	} else if (first >= 0xE0 && first <= 0xEF) {
		extra = 2;
		smallest = 0x800;
	} else if (first >= 0xF0 && first <= 0xF4) {
		extra = 3;
		smallest = 0x10000;
	} else
		return false;
	if (i + extra >= length)
		return false;

	unsigned code = first & (0x3F >> extra);
	for (size_t k = 1; k <= extra; k++) {
		unsigned char next = static_cast<unsigned char>(text[i + k]);
		if ((next & 0xC0) != 0x80)
			return false;
		code = (code << 6) | (next & 0x3F);
	}
	if (code < smallest || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
		return false;
	size = extra + 1;
	return true;
}


// What the indentation of the lines says, so far.
struct IndentCount {
	size_t						tabbed;
	size_t						spaced;
	std::map<size_t, size_t>	steps;		// how far a line goes in: how often
	size_t						previous;	// spaces of the last indented line
};


// Spaces and tabs at the start of the line from `begin`; blank lines say nothing.
void
CountIndentation(const char* text, size_t length, size_t begin, IndentCount& count)
{
	size_t i = begin;
	while (i < length && text[i] == ' ')
		i++;
	size_t spaces = i - begin;
	bool tab = i < length && text[i] == '\t' && spaces == 0;
	size_t end = i;
	while (end < length && (text[end] == ' ' || text[end] == '\t'))
		end++;
	if (end >= length || text[end] == '\n' || text[end] == '\r')
		return;

	if (tab)
		count.tabbed++;
	// A single space, as in " * comment" and in prose, is not indentation.
	else if (spaces >= 2) {
		count.spaced++;
		if (spaces > count.previous)
			count.steps[spaces - count.previous]++;
		count.previous = spaces;
	} else
		count.previous = 0;
}


}	// namespace


TextFacts
Measure(const char* text, size_t length)
{
	TextFacts result = {length, 0, 0, 0, ENDING_NONE, ENCODING_ASCII, INDENT_NONE, 0};
	size_t crlf = 0;
	size_t lf = 0;
	size_t cr = 0;
	bool valid = true;
	bool ascii = true;
	bool inWord = false;
	bool lineOpen = false;
	IndentCount indent = {0, 0, std::map<size_t, size_t>(), 0};

	size_t i = 0;
	if (length >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0) {
		result.encoding = ENCODING_UTF8_BOM;
		i = 3;
	}
	size_t lineBegin = i;
	bool atLineStart = true;
	for (; i < length;) {
		if (atLineStart) {
			CountIndentation(text, length, lineBegin, indent);
			atLineStart = false;
		}
		char c = text[i];
		size_t size = 1;
		if (!ReadCharacter(text, length, i, size)) {
			valid = false;
			size = 1;
		}
		if (c == '\r' || c == '\n') {
			if (c == '\r' && i + 1 < length && text[i + 1] == '\n') {
				crlf++;
				i++;
			} else if (c == '\r')
				cr++;
			else
				lf++;
			result.lines++;
			lineOpen = false;
			inWord = false;
			lineBegin = i + 1;
			atLineStart = true;
			i++;
			continue;
		}

		if (static_cast<unsigned char>(c) >= 0x80)
			ascii = false;
		lineOpen = true;
		result.characters++;
		bool space = c == ' ' || c == '\t' || c == '\f' || c == '\v';
		if (!space && !inWord)
			result.words++;
		inWord = !space;
		i += size;
	}
	if (lineOpen)
		result.lines++;

	size_t kinds = (crlf > 0 ? 1 : 0) + (lf > 0 ? 1 : 0) + (cr > 0 ? 1 : 0);
	if (kinds > 1)
		result.lineEnding = ENDING_MIXED;
	else if (crlf > 0)
		result.lineEnding = ENDING_CRLF;
	else if (lf > 0)
		result.lineEnding = ENDING_LF;
	else if (cr > 0)
		result.lineEnding = ENDING_CR;

	if (!valid)
		result.encoding = ENCODING_INVALID;
	else if (result.encoding != ENCODING_UTF8_BOM && !ascii)
		result.encoding = ENCODING_UTF8;

	// One kind of indentation, unless the other is more than a slip.
	size_t indented = indent.tabbed + indent.spaced;
	if (indented > 0) {
		size_t fewer = indent.tabbed < indent.spaced ? indent.tabbed : indent.spaced;
		if (fewer * 10 >= indented)
			result.indentation = INDENT_MIXED;
		else
			result.indentation = indent.tabbed > indent.spaced ? INDENT_TABS : INDENT_SPACES;
	}

	// The step that comes up most; the smaller if two come up equally often.
	size_t best = 0;
	for (std::map<size_t, size_t>::const_iterator step = indent.steps.begin();
			step != indent.steps.end(); ++step) {
		if (step->first <= 8 && step->second > best) {
			best = step->second;
			result.indentWidth = step->first;
		}
	}
	return result;
}


std::string
FormatSize(uint64_t bytes)
{
	char buffer[32];
	if (bytes < 1024)
		snprintf(buffer, sizeof(buffer), "%llu bytes", static_cast<unsigned long long>(bytes));
	else if (bytes < 1024 * 1024)
		snprintf(buffer, sizeof(buffer), "%.1f KB", static_cast<double>(bytes) / 1024);
	else if (bytes < 1024ULL * 1024 * 1024)
		snprintf(buffer, sizeof(buffer), "%.1f MB", static_cast<double>(bytes) / (1024 * 1024));
	else {
		snprintf(buffer, sizeof(buffer), "%.1f GB",
			static_cast<double>(bytes) / (1024.0 * 1024 * 1024));
	}
	return buffer;
}


int
NextZoom(int percent, bool larger)
{
	static const int kSteps[] = {50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300, 400};
	const int count = static_cast<int>(sizeof(kSteps) / sizeof(kSteps[0]));
	if (larger) {
		for (int i = 0; i < count; i++) {
			if (kSteps[i] > percent)
				return kSteps[i];
		}
		return kSteps[count - 1];
	}
	for (int i = count - 1; i >= 0; i--) {
		if (kSteps[i] < percent)
			return kSteps[i];
	}
	return kSteps[0];
}


static int
HexValue(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}


std::string
DecodePercent(const std::string& text)
{
	std::string result;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '%' && i + 2 < text.size() && HexValue(text[i + 1]) >= 0
			&& HexValue(text[i + 2]) >= 0) {
			result += static_cast<char>(HexValue(text[i + 1]) * 16 + HexValue(text[i + 2]));
			i += 2;
		} else
			result += text[i];
	}
	return result;
}


}	// namespace facts
