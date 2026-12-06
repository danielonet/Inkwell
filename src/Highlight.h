/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef HIGHLIGHT_H
#define HIGHLIGHT_H


#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "FileType.h"


// Syntax coloring for source code, scripts and data files. No Haiku headers,
// so that it is tested on any computer. It is a reading aid: it tells words,
// strings and comments apart, without parsing the language.

enum SyntaxKind {
	SYNTAX_TEXT = 0,
	SYNTAX_COMMENT,
	SYNTAX_KEYWORD,
	SYNTAX_TYPE,
	SYNTAX_STRING,
	SYNTAX_NUMBER,		// also true, false, null
	SYNTAX_FUNCTION,	// functions and commands
	SYNTAX_VARIABLE,	// shell variables, XML entities, YAML anchors
	SYNTAX_DIRECTIVE,	// #include, decorators, declarations
	SYNTAX_TAG,			// XML tags, section names, CSS selectors
	SYNTAX_KEY,			// keys, attributes, properties
	SYNTAX_ADDED,		// diff lines
	SYNTAX_REMOVED,

	SYNTAX_COUNT
};


bool		CanHighlight(FileType type);

/*! The comma, semicolon or tab the first line of a table uses most; a comma if none. */
char		TableSeparator(const char* text, size_t length);

/*! Gives every byte its kind; the bytes of one UTF-8 character share it. */
void		Highlight(FileType type, const char* text, size_t length,
				std::vector<uint8_t>& kinds);

/*!
	0xRRGGBB in the palette "light", "dark", "sepia", "sepia-dark" or "dracula"; unknown names
	get "light".
*/
uint32_t	SyntaxColor(const char* palette, SyntaxKind kind);


#endif	// HIGHLIGHT_H
