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

bool	CanPrettify(FileType type);			// JSON and XML
bool	CanIndentWithTabs(FileType type);	// not YAML, tables or diffs
bool	CanIndentWithSpaces(FileType type);	// not Makefiles, tables or diffs

// The common ways of writing JSON.
enum Layout {
	LAYOUT_TABS,
	LAYOUT_TWO_SPACES,		// JavaScript's JSON.stringify(), npm
	LAYOUT_FOUR_SPACES,		// Python's json.tool
	LAYOUT_COMPACT			// minified: no white space between items
};

// Lays out JSON in the chosen layout, or XML one item per line indented with
// tabs. Only white space between items changes. Returns false, with the line
// of the problem, if the text is not well formed.
bool	Prettify(FileType type, const std::string& text, std::string& result,
			size_t& errorLine, Layout layout = LAYOUT_TABS);

// Converts the indentation of lines; the rest of each line stays. Lines that
// continue a multi-line string are left alone. In a Makefile only recipe
// lines indented with spaces change.
std::string	IndentWithTabs(FileType type, const std::string& text);
std::string	IndentWithSpaces(FileType type, const std::string& text);


enum ProblemKind {
	TAB_IN_YAML,			// YAML does not allow tabs for indentation
	SPACES_IN_RECIPE,		// a Makefile recipe line needs a tab
	MIXED_INDENTATION		// Python: tabs and spaces mixed
};

struct Problem {
	size_t		begin;		// the offending indentation, in bytes
	size_t		end;
	ProblemKind	kind;
};

bool	ChecksIndentation(FileType type);	// YAML, Makefile, Python
std::vector<Problem> FindProblems(FileType type, const std::string& text);

// Repairs what FindProblems() reports.
std::string	FixProblems(FileType type, const std::string& text);

}	// namespace tidy

#endif	// TIDY_H
