/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef TEXT_FACTS_H
#define TEXT_FACTS_H


#include <stddef.h>
#include <stdint.h>

#include <string>


// What can be told about a text by reading it: the numbers in the status bar.
// No Haiku headers, so that it is tested on any computer.
namespace facts {

enum LineEnding {
	ENDING_NONE,		// no line break at all
	ENDING_LF,			// Haiku, Linux, macOS
	ENDING_CRLF,		// Windows
	ENDING_CR,			// old Mac OS
	ENDING_MIXED
};

enum Encoding {
	ENCODING_ASCII,
	ENCODING_UTF8,
	ENCODING_UTF8_BOM,
	ENCODING_INVALID	// not UTF-8
};

enum Indentation {
	INDENT_NONE,
	INDENT_TABS,
	INDENT_SPACES,
	INDENT_MIXED
};


/*! All of it is counted in one pass. */
struct TextFacts {
	size_t		bytes;
	size_t		characters;		// UTF-8 characters, not counting line breaks
	size_t		words;
	size_t		lines;			// a last line without a line break counts too
	LineEnding	lineEnding;
	Encoding	encoding;
	Indentation	indentation;
	size_t		indentWidth;	// spaces for one level; 0 if not clear
};

TextFacts		Measure(const char* text, size_t length);

/*! "512 bytes", "1.5 KB", "2.0 MB". */
std::string		FormatSize(uint64_t bytes);

/*! The next zoom in percent, one step up or down from `percent`, within 50 to 400. */
int				NextZoom(int percent, bool larger);

/*! Undoes JavaScript's encodeURIComponent: "%XX" becomes a byte. A "%" not followed by
	two hex digits stays as it is. */
std::string		DecodePercent(const std::string& text);

}	// namespace facts


#endif	// TEXT_FACTS_H
