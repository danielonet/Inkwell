/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <stdio.h>
#include <string.h>

#include <algorithm>

#include "../src/FileType.h"


static int sFailures = 0;


static void
Check(bool ok, const char* what, const char* detail)
{
	if (!ok) {
		printf("FAILED: %s: %s\n", what, detail);
		sFailures++;
	}
}


static void
Name(const char* name, FileType expected)
{
	Check(FileTypeForName(name) == expected, "name", name);
}


static void
Line(const char* line, FileType expected)
{
	Check(FileTypeForFirstLine(line) == expected, "first line", line);
}


static void
Mime(const char* mime, FileType expected)
{
	Check(FileTypeForMime(mime) == expected, "MIME type", mime);
}


static void
Detect(const char* name, const char* mime, const char* start, FileType expected)
{
	Check(DetectFileType(name, mime, start) == expected, "detection", name);
}


int
main()
{
	std::vector<std::string> names = NamesOfType(FILE_MAKEFILE);
	Check(std::find(names.begin(), names.end(), "makefile") != names.end()
			&& std::find(names.begin(), names.end(), "*.mk") != names.end(),
		"names of a type", "Makefile");
	Check(NamesOfType(FILE_UNKNOWN).empty(), "names of a type", "unknown");

	Name("data.json", FILE_JSON);
	Name("Feed.XML", FILE_XML);
	Name("ci.yml", FILE_YAML);
	Name("setup.cfg", FILE_INI);
	Name(".env", FILE_INI);
	Name("Cargo.toml", FILE_TOML);
	Name("build.sh", FILE_SHELL);
	Name(".profile", FILE_SHELL);
	Name("Makefile", FILE_MAKEFILE);
	Name("rules.mk", FILE_MAKEFILE);
	Name("CMakeLists.txt", FILE_CMAKE);
	Name("Dockerfile", FILE_DOCKERFILE);
	Name("Dockerfile.dev", FILE_DOCKERFILE);
	Name("main.cpp", FILE_CPP);
	Name("main.c", FILE_C);
	Name("main.h", FILE_HEADER);
	Name("app.test.ts", FILE_TYPESCRIPT);
	Name("analysis.R", FILE_R);
	Name("app.dart", FILE_DART);
	Name("model.jl", FILE_JULIA);
	Name("solver.F90", FILE_FORTRAN);
	Name("ledger.cbl", FILE_COBOL);
	Name("unit1.pas", FILE_PASCAL);
	Name("main.adb", FILE_ADA);
	Name("Main.hs", FILE_HASKELL);
	Name("init.el", FILE_LISP);
	Name("family.pro", FILE_PROLOG);
	Name("notes.md", FILE_MARKDOWN);
	Name("notes.mdown", FILE_MARKDOWN);
	Name("notes.MKD", FILE_MARKDOWN);
	Name("letter.rtf", FILE_RTF);
	Name("source.tar.gz", FILE_ARCHIVE);
	Name("Inkwell.rdef", FILE_RDEF);
	Name("inkwell-0.4.0.recipe", FILE_RECIPE);
	Name("LICENSE", FILE_TEXT);
	Name("notes.txt", FILE_TEXT);
	Name("mystery", FILE_UNKNOWN);
	Name("mystery.qqq", FILE_UNKNOWN);
	Name(".sh", FILE_UNKNOWN);		// a hidden file, not an extension
	Name("trailing.", FILE_UNKNOWN);
	Name("", FILE_UNKNOWN);

	Line("#!/bin/sh", FILE_SHELL);
	Line("#!/bin/bash -e\n", FILE_SHELL);
	Line("#! /usr/bin/env python3", FILE_PYTHON);
	Line("#!/usr/bin/python3.10\r\n", FILE_PYTHON);
	Line("#!/usr/bin/env -S LANG=C node --trace", FILE_JAVASCRIPT);
	Line("#!/usr/bin/perl -w", FILE_PERL);
	Line("#!/usr/bin/env Rscript", FILE_R);
	Line("#!/usr/bin/env julia", FILE_JULIA);
	Line("#!/usr/bin/swipl -q", FILE_PROLOG);
	Line("#!/usr/bin/env sbcl --script", FILE_LISP);
	Line("#!/usr/bin/unknown", FILE_UNKNOWN);
	Line("#!", FILE_UNKNOWN);
	Line("#!   ", FILE_UNKNOWN);
	Line("#!/usr/bin/env", FILE_UNKNOWN);
	Line("# a comment", FILE_UNKNOWN);

	Name("Jamfile", FILE_JAM);
	Name("rules.jam", FILE_JAM);
	Name(".PackageInfo", FILE_PACKAGE_INFO);
	Name("example.PackageInfo", FILE_PACKAGE_INFO);
	Name("de.catkeys", FILE_CATKEYS);
	Name("hello.yab", FILE_YAB);
	Name("boot.S", FILE_ASSEMBLY);
	Name("scan.l", FILE_LEX_YACC);
	Name("parse.y", FILE_LEX_YACC);
	Name("configure.ac", FILE_M4);
	Name("Makefile.am", FILE_MAKEFILE);
	Name("Makefile.in", FILE_MAKEFILE);
	Name("words.awk", FILE_AWK);
	Name("window.tcl", FILE_TCL);
	Name("de.po", FILE_PO);
	Name("letter.tex", FILE_TEX);
	Name("party.ics", FILE_CALENDAR);
	Name("ada.vcf", FILE_VCARD);
	Name("hello.eml", FILE_EMAIL);

	Mime("text/plain", FILE_TEXT);
	Mime("TEXT/X-vnd.Be.ResourceDef", FILE_RDEF);
	Mime("text/x-email", FILE_EMAIL);
	Mime("text/x-jamfile", FILE_JAM);
	Mime("text/x-source-code", FILE_CPP);
	Mime("text/x-something-new", FILE_TEXT);
	Mime("image/png", FILE_PICTURE);
	Mime("application/octet-stream", FILE_UNKNOWN);
	Mime("", FILE_UNKNOWN);

	// The name wins over the attribute, which counts when the name says nothing.
	Detect("main.py", "text/plain", "", FILE_PYTHON);
	Detect("notes", "text/markdown", "# Title", FILE_MARKDOWN);
	Detect("notes.qqq", "text/x-patch", "", FILE_DIFF);
	Detect("Message from Ada", "text/x-email", "", FILE_EMAIL);
	Detect("letter", "text/rtf", "{\\rtf1 x}", FILE_RTF);
	Detect("letter", "text/rtf", "not rich", FILE_UNKNOWN);
	Detect("tool", "text/plain", "#!/bin/sh\necho", FILE_SHELL);
	Detect("tool", "text/x-source-code", "#!/usr/bin/env yab\n", FILE_YAB);
	Detect("tool", "text/x-source-code", "// c\n", FILE_CPP);
	Detect("tool", "", "#!/usr/bin/awk -f\n", FILE_AWK);
	Detect("tool.qqq", "", "#!/bin/sh\n", FILE_UNKNOWN);
	Detect("tool", "text/plain", "words", FILE_TEXT);
	Detect("tool", "", "words", FILE_UNKNOWN);
	Detect("stats.r", "text/plain", "x <- 1\ntype <- 'a'\n", FILE_R);
	Detect("types.r", "", "/* c */\nresource 'STR ' (128) {};\n", FILE_REZ);
	Detect("app.r", "text/x-rez", "", FILE_REZ);

	Check(FileTypeNeedsContents("configure"), "needs contents", "configure");
	Check(FileTypeNeedsContents("a.qqq"), "needs contents", "a.qqq");
	Check(FileTypeNeedsContents("a.r"), "needs contents", "a.r");
	Check(!FileTypeNeedsContents("Makefile"), "needs contents", "Makefile");

	Check(!LooksBinary("", 0), "binary", "empty");
	Check(!LooksBinary("hello\n\tworld\r\n", 14), "binary", "plain text");
	Check(!LooksBinary("caf\xC3\xA9 \xE2\x82\xAC", 9), "binary", "UTF-8");
	Check(!LooksBinary("caf\xE9", 4), "binary", "Latin-1");
	Check(!LooksBinary("\x1B[1mbold\x1B[0m\f", 13), "binary", "escapes");
	Check(LooksBinary("\x89PNG\r\n\x1A\n\0\0\0\rIHDR", 16), "binary", "PNG");
	Check(LooksBinary("\x7F" "ELF\x02\x01\x01\0", 8), "binary", "program");
	Check(LooksBinary("%PDF-1.7\n", 9), "binary", "PDF");
	Check(LooksBinary("\x01\x02\x03 abc", 7), "binary", "control characters");

	Check(HasReadingMode(FILE_MARKDOWN), "reading mode", "Markdown");
	Check(HasReadingMode(FILE_RTF), "reading mode", "rich text");
	Check(!HasReadingMode(FILE_TEXT), "reading mode", "plain text");
	Check(!HasReadingMode(FILE_JSON), "reading mode", "JSON");
	Check(!HasReadingMode(FILE_PDF), "reading mode", "PDF");
	Check(!HasReadingMode(FILE_UNKNOWN), "reading mode", "unknown");

	Check(CheckFileName("notes.md") == NAME_OK, "file name", "plain");
	Check(CheckFileName(".hidden") == NAME_OK, "file name", "hidden");
	Check(CheckFileName("my notes (2)") == NAME_OK, "file name", "spaces");
	Check(CheckFileName(std::string(255, 'a')) == NAME_OK, "file name", "longest");
	Check(CheckFileName("") == NAME_EMPTY, "file name", "empty");
	Check(CheckFileName("a/b") == NAME_HAS_SLASH, "file name", "slash");
	Check(CheckFileName(".") == NAME_IS_DOTS, "file name", "dot");
	Check(CheckFileName("..") == NAME_IS_DOTS, "file name", "dots");
	Check(CheckFileName(std::string(256, 'a')) == NAME_TOO_LONG, "file name", "too long");

	// Every type has its own row, and its label can be read on its color.
	for (int i = 0; i < FILE_TYPE_COUNT; i++) {
		const FileTypeInfo& info = InfoFor(static_cast<FileType>(i));
		Check(info.type == i, "table order", info.label);
		Check((info.shape == ICON_LABEL) == (info.label[0] != '\0'),
			"label matches shape", info.label);
		Check(strlen(info.label) <= 3, "short label", info.label);
		Check(ContrastRatio(info.color, TextColorOn(info.color)) >= 4.5,
			"contrast", info.label);
	}

	if (sFailures > 0) {
		printf("%d file type test(s) failed.\n", sFailures);
		return 1;
	}
	printf("All file type tests passed.\n");
	return 0;
}
