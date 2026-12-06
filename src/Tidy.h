/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef TIDY_H
#define TIDY_H


#include <stddef.h>

#include <string>
#include <vector>

#include "FileType.h"


// Rearranging a file's layout, and finding indentation that breaks formats
// where tabs and spaces matter. No Haiku headers, so that it is tested on any
// computer.
namespace tidy {

/*! JSON and XML. */
bool	CanPrettify(FileType type);
/*! Not YAML, tables or diffs. */
bool	CanIndentWithTabs(FileType type);
/*! Not Makefiles, tables or diffs. */
bool	CanIndentWithSpaces(FileType type);

// The common ways of writing JSON.
enum Layout {
	LAYOUT_TABS,
	LAYOUT_TWO_SPACES,		// JavaScript's JSON.stringify(), npm
	LAYOUT_FOUR_SPACES,		// Python's json.tool
	LAYOUT_COMPACT			// minified: no white space between items
};

/*!
	Lays out JSON or XML anew, changing only white space between items. False, with the line, if
	the text is not well formed.
*/
bool	Prettify(FileType type, const std::string& text, std::string& result,
			size_t& errorLine, Layout layout = LAYOUT_TABS);

/*! Multi-line strings are left alone. In a Makefile only recipe lines change. */
std::string	IndentWithTabs(FileType type, const std::string& text);
std::string	IndentWithSpaces(FileType type, const std::string& text);


/*! CSV and TSV. */
bool	CanAlignColumns(FileType type);

/*!
	Pads the values of a table to the width of their column; columns of numbers end flush right.
	Only spaces around values change.
*/
std::string	AlignColumns(FileType type, const std::string& text);

/*! Takes the spaces around the values away again. */
std::string	CompactColumns(FileType type, const std::string& text);


enum ProblemKind {
	TAB_IN_YAML,			// YAML does not allow tabs for indentation
	SPACES_IN_RECIPE,		// a Makefile recipe line needs a tab
	MIXED_INDENTATION		// Python: tabs and spaces mixed
};

/*! Indentation that breaks the file, as a range of bytes. */
struct Problem {
	size_t		begin;		// the offending indentation, in bytes
	size_t		end;
	ProblemKind	kind;
};

/*! YAML, Makefile and Python. */
bool	ChecksIndentation(FileType type);
std::vector<Problem> FindProblems(FileType type, const std::string& text);

std::string	FixProblems(FileType type, const std::string& text);

}	// namespace tidy


#endif	// TIDY_H
