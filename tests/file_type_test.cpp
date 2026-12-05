/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <stdio.h>
#include <string.h>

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


int
main()
{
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
	Line("#!/usr/bin/unknown", FILE_UNKNOWN);
	Line("#!", FILE_UNKNOWN);
	Line("#!   ", FILE_UNKNOWN);
	Line("#!/usr/bin/env", FILE_UNKNOWN);
	Line("# a comment", FILE_UNKNOWN);

	Check(FileTypeNeedsFirstLine("configure"), "needs first line", "configure");
	Check(!FileTypeNeedsFirstLine("Makefile"), "needs first line", "Makefile");
	Check(!FileTypeNeedsFirstLine("a.qqq"), "needs first line", "a.qqq");

	Check(!LooksBinary("", 0), "binary", "empty");
	Check(!LooksBinary("hello\n\tworld\r\n", 14), "binary", "plain text");
	Check(!LooksBinary("caf\xC3\xA9 \xE2\x82\xAC", 9), "binary", "UTF-8");
	Check(!LooksBinary("caf\xE9", 4), "binary", "Latin-1");
	Check(!LooksBinary("\x1B[1mbold\x1B[0m\f", 13), "binary", "escapes");
	Check(LooksBinary("\x89PNG\r\n\x1A\n\0\0\0\rIHDR", 16), "binary", "PNG");
	Check(LooksBinary("\x7F" "ELF\x02\x01\x01\0", 8), "binary", "program");
	Check(LooksBinary("%PDF-1.7\n", 9), "binary", "PDF");
	Check(LooksBinary("\x01\x02\x03 abc", 7), "binary", "control characters");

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
