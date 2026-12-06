/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "HelpTopics.h"


namespace help {

const char* const kRepositoryUrl = "https://github.com/danielonet/Inkwell";
const char* const kBugUrl
	= "https://github.com/danielonet/Inkwell/issues/new?labels=bug";
const char* const kRequestUrl
	= "https://github.com/danielonet/Inkwell/issues/new?labels=enhancement";
const char* const kReleasesUrl = "https://github.com/danielonet/Inkwell/releases";


namespace {

struct Topic {
	FileType	type;
	const char*	title;
	const char*	slug;
};


// In the order of the FileType values.
const Topic kTopics[] = {
	{FILE_UNKNOWN, "other", "other"},
	{FILE_TEXT, "plain text", "text"},
	{FILE_MARKDOWN, "Markdown", "markdown"},
	{FILE_RTF, "rich text", "rtf"},
	{FILE_PDF, "PDF", "pdf"},
	{FILE_PICTURE, "picture", "picture"},
	{FILE_ARCHIVE, "archive", "archive"},
	{FILE_JSON, "JSON", "json"},
	{FILE_XML, "XML", "xml"},
	{FILE_YAML, "YAML", "yaml"},
	{FILE_INI, "INI and settings", "ini"},
	{FILE_TOML, "TOML", "toml"},
	{FILE_CSV, "CSV and TSV", "csv"},
	{FILE_DIFF, "diff and patch", "diff"},
	{FILE_RDEF, "resource definition", "rdef"},
	{FILE_SHELL, "shell script", "shell"},
	{FILE_MAKEFILE, "Makefile", "makefile"},
	{FILE_CMAKE, "CMake", "cmake"},
	{FILE_DOCKERFILE, "Dockerfile", "dockerfile"},
	{FILE_POWERSHELL, "PowerShell", "powershell"},
	{FILE_BATCH, "batch", "batch"},
	{FILE_RECIPE, "HaikuPorts recipe", "recipe"},
	{FILE_C, "C", "c"},
	{FILE_CPP, "C++", "cpp"},
	{FILE_HEADER, "C and C++ header", "header"},
	{FILE_PYTHON, "Python", "python"},
	{FILE_JAVASCRIPT, "JavaScript", "javascript"},
	{FILE_TYPESCRIPT, "TypeScript", "typescript"},
	{FILE_JAVA, "Java", "java"},
	{FILE_HTML, "HTML", "html"},
	{FILE_CSS, "CSS", "css"},
	{FILE_CSHARP, "C#", "csharp"},
	{FILE_GO, "Go", "go"},
	{FILE_RUST, "Rust", "rust"},
	{FILE_PHP, "PHP", "php"},
	{FILE_RUBY, "Ruby", "ruby"},
	{FILE_SQL, "SQL", "sql"},
	{FILE_KOTLIN, "Kotlin", "kotlin"},
	{FILE_SWIFT, "Swift", "swift"},
	{FILE_LUA, "Lua", "lua"},
	{FILE_PERL, "Perl", "perl"},
	{FILE_R, "R", "r"},
	{FILE_DART, "Dart", "dart"},
	{FILE_JULIA, "Julia", "julia"},
	{FILE_FORTRAN, "Fortran", "fortran"},
	{FILE_COBOL, "COBOL", "cobol"},
	{FILE_PASCAL, "Pascal", "pascal"},
	{FILE_ADA, "Ada", "ada"},
	{FILE_HASKELL, "Haskell", "haskell"},
	{FILE_LISP, "Lisp", "lisp"},
	{FILE_PROLOG, "Prolog", "prolog"},
	{FILE_JAM, "Jam", "jam"},
	{FILE_PACKAGE_INFO, "package information", "packageinfo"},
	{FILE_CATKEYS, "translation catalog", "catkeys"},
	{FILE_YAB, "yab", "yab"},
	{FILE_REZ, "Rez", "rez"},
	{FILE_ASSEMBLY, "assembly", "assembly"},
	{FILE_LEX_YACC, "lex and yacc", "lex-yacc"},
	{FILE_M4, "Autotools and m4", "m4"},
	{FILE_AWK, "awk", "awk"},
	{FILE_TCL, "Tcl", "tcl"},
	{FILE_PO, "gettext translation", "po"},
	{FILE_TEX, "TeX", "tex"},
	{FILE_CALENDAR, "calendar", "calendar"},
	{FILE_VCARD, "contact (vCard)", "vcard"},
	{FILE_EMAIL, "e-mail", "email"}
};

static_assert(sizeof(kTopics) / sizeof(kTopics[0]) == FILE_TYPE_COUNT,
	"one topic for each file type");


const Topic&
TopicFor(FileType type)
{
	if (type < 0 || type >= FILE_TYPE_COUNT)
		type = FILE_UNKNOWN;
	return kTopics[type];
}


}	// namespace


const char*
TypeTitle(FileType type)
{
	return TopicFor(type).title;
}


const char*
TypeSlug(FileType type)
{
	return TopicFor(type).slug;
}


std::string
TypePage(FileType type)
{
	return std::string("type-") + TypeSlug(type) + ".html";
}


}	// namespace help
