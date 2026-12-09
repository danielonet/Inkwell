/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef FILE_TYPE_H
#define FILE_TYPE_H


#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>


// What kind of file a name stands for, and how its icon looks. No Haiku
// headers, so that it is tested on any computer.

enum FileType {
	FILE_UNKNOWN = 0,
	// documents
	FILE_TEXT, FILE_MARKDOWN, FILE_RTF, FILE_PDF, FILE_PICTURE, FILE_ARCHIVE,
	// data and configuration
	FILE_JSON, FILE_XML, FILE_YAML, FILE_INI, FILE_TOML, FILE_CSV, FILE_DIFF,
	FILE_RDEF,
	// shell and build scripts
	FILE_SHELL, FILE_MAKEFILE, FILE_CMAKE, FILE_DOCKERFILE, FILE_POWERSHELL,
	FILE_BATCH, FILE_RECIPE,
	// programming and web languages
	FILE_C, FILE_CPP, FILE_HEADER, FILE_PYTHON, FILE_JAVASCRIPT,
	FILE_TYPESCRIPT, FILE_JAVA, FILE_HTML, FILE_CSS, FILE_CSHARP, FILE_GO,
	FILE_RUST, FILE_PHP, FILE_RUBY, FILE_SQL, FILE_KOTLIN, FILE_SWIFT,
	FILE_LUA, FILE_PERL, FILE_R, FILE_DART, FILE_JULIA, FILE_FORTRAN,
	FILE_COBOL, FILE_PASCAL, FILE_ADA, FILE_HASKELL, FILE_LISP, FILE_PROLOG,
	// Haiku's own and further text formats
	FILE_JAM, FILE_PACKAGE_INFO, FILE_CATKEYS, FILE_YAB, FILE_REZ,
	FILE_ASSEMBLY, FILE_LEX_YACC, FILE_M4, FILE_AWK, FILE_TCL, FILE_PO,
	FILE_TEX, FILE_CALENDAR, FILE_VCARD, FILE_EMAIL,

	FILE_TYPE_COUNT
};


enum IconShape {
	ICON_LABEL,		// a colored badge with a short label
	ICON_PAGE,		// a blank page
	ICON_LINES,		// a page of text
	ICON_GEAR,		// settings
	ICON_GRID,		// a table
	ICON_DATABASE,
	ICON_PICTURE,
	ICON_ARCHIVE
};


/*! How a file type's icon looks. */
struct FileTypeInfo {
	FileType	type;
	const char*	label;		// empty unless shape is ICON_LABEL
	IconShape	shape;
	uint32_t	color;		// 0xRRGGBB, the icon's background
};


/*! By the file name alone; FILE_UNKNOWN if it says nothing. */
FileType			FileTypeForName(const char* name);

/*! From a "#!" line; FILE_UNKNOWN if it is not one. */
FileType			FileTypeForFirstLine(const std::string& line);

/*! From a MIME type as kept in BEOS:TYPE; FILE_UNKNOWN if it says nothing. */
FileType			FileTypeForMime(const std::string& mime);

/*! Whether the name leaves the type open, so that DetectFileType() needs more. */
bool				FileTypeNeedsContents(const char* name);

/*! By name, then by `mime` and the start of the file; either may be empty. */
FileType			DetectFileType(const char* name, const std::string& mime,
						const std::string& start);

const FileTypeInfo&	InfoFor(FileType type);

/*! The whole names and "*.extension" patterns that mean `type`, in lower case. */
std::vector<std::string> NamesOfType(FileType type);

/*! Whether the start of a file shows it is not text. Not for rich text. */
bool				LooksBinary(const char* data, size_t length);

/*! Whether files of the type can be shown for reading only, without the editor and the bars. */
bool				HasReadingMode(FileType type);

/*! What is wrong with a name typed for a new or renamed file or folder. */
enum NameProblem {
	NAME_OK = 0,
	NAME_EMPTY,
	NAME_HAS_SLASH,
	NAME_IS_DOTS,
	NAME_TOO_LONG
};

/*! Whether `name` can be the name of one file or folder: not empty, no slash, not . or .. */
NameProblem			CheckFileName(const std::string& name);

/*! Black or white (0xRRGGBB), whichever reads better on `background`. */
uint32_t			TextColorOn(uint32_t background);

/*! WCAG contrast of two 0xRRGGBB colors, 1 to 21. */
double				ContrastRatio(uint32_t a, uint32_t b);


#endif	// FILE_TYPE_H
