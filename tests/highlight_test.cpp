/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include <time.h>

#include "../src/Highlight.h"


static int sFailures = 0;


static void
Check(bool ok, const char* what, const char* detail)
{
	if (!ok) {
		printf("FAILED: %s %s\n", what, detail);
		sFailures++;
	}
}


// The kind of the first character of `piece` (its nth appearance).
static void
Expect(FileType type, const char* text, const char* piece, SyntaxKind kind,
	int nth = 0)
{
	std::vector<uint8_t> kinds;
	Highlight(type, text, strlen(text), kinds);
	const char* found = strstr(text, piece);
	while (found != NULL && nth-- > 0)
		found = strstr(found + 1, piece);
	if (found == NULL) {
		printf("FAILED: \"%s\" is not in \"%s\"\n", piece, text);
		sFailures++;
		return;
	}
	for (size_t i = 0; i < strlen(piece); i++) {
		int got = kinds[found - text + i];
		if (got != kind) {
			printf("FAILED: type %d, \"%s\" in \"%s\": kind %d at %zu, not %d\n",
				static_cast<int>(type), piece, text, got, i, static_cast<int>(kind));
			sFailures++;
			return;
		}
	}
}


int
main()
{
	const char* c = "#include <stdio.h>\n// note\nint main() { return 0x1F; }\n"
		"char* s = \"a \\\" b\"; /* x\ny */ done";
	Expect(FILE_C, c, "#include", SYNTAX_DIRECTIVE);
	Expect(FILE_C, c, "<stdio.h>", SYNTAX_STRING);
	Expect(FILE_C, c, "// note", SYNTAX_COMMENT);
	Expect(FILE_C, c, "int", SYNTAX_TYPE, 0);
	Expect(FILE_C, c, "main", SYNTAX_FUNCTION);
	Expect(FILE_C, c, "return", SYNTAX_KEYWORD);
	Expect(FILE_C, c, "0x1F", SYNTAX_NUMBER);
	Expect(FILE_C, c, "\"a \\\" b\"", SYNTAX_STRING);
	Expect(FILE_C, c, "/* x\ny */", SYNTAX_COMMENT);
	Expect(FILE_C, c, "done", SYNTAX_TEXT);

	const char* python = "@wraps\ndef f(x):\n    \"\"\"doc\n# not\"\"\"\n"
		"    return None  # yes\n";
	Expect(FILE_PYTHON, python, "@wraps", SYNTAX_DIRECTIVE);
	Expect(FILE_PYTHON, python, "def", SYNTAX_KEYWORD);
	Expect(FILE_PYTHON, python, "# not", SYNTAX_STRING);
	Expect(FILE_PYTHON, python, "None", SYNTAX_NUMBER);
	Expect(FILE_PYTHON, python, "# yes", SYNTAX_COMMENT);

	Expect(FILE_RUST, "fn f<'a>(x: &'a str) {} // c", "str", SYNTAX_TYPE);
	Expect(FILE_RUST, "let c = 'x'; let", "'x'", SYNTAX_STRING);
	Expect(FILE_JAVASCRIPT, "const a = `x\ny`; new Map()", "`x\ny`",
		SYNTAX_STRING);
	Expect(FILE_JAVA, "public String name;", "String", SYNTAX_TYPE);
	Expect(FILE_SQL, "SELECT id FROM t -- c", "SELECT", SYNTAX_KEYWORD);
	Expect(FILE_SQL, "SELECT id FROM t -- c", "-- c", SYNTAX_COMMENT);
	Expect(FILE_LUA, "--[[ a\nb ]] local x", "b ]]", SYNTAX_COMMENT);
	Expect(FILE_LUA, "--[[ a\nb ]] local x", "local", SYNTAX_KEYWORD);

	const char* shell = "#!/bin/sh\necho \"hi $USER\" 'a\\' ${x#y} a#b\n"
		"cat <<END\nif $1\nEND\nfi\n";
	Expect(FILE_SHELL, shell, "#!/bin/sh", SYNTAX_COMMENT);
	Expect(FILE_SHELL, shell, "echo", SYNTAX_KEYWORD);
	Expect(FILE_SHELL, shell, "$USER", SYNTAX_VARIABLE);
	Expect(FILE_SHELL, shell, "'a\\'", SYNTAX_STRING);
	Expect(FILE_SHELL, shell, "${x#y}", SYNTAX_VARIABLE);
	Expect(FILE_SHELL, shell, "a#b", SYNTAX_TEXT);
	Expect(FILE_SHELL, shell, "if $1", SYNTAX_STRING);
	Expect(FILE_SHELL, shell, "fi", SYNTAX_KEYWORD);
	Expect(FILE_SHELL, "apt-get install", "apt-get", SYNTAX_TEXT);

	const char* make = "CC = gcc\nall: main.o\n\t$(CC) -o x # c\n";
	Expect(FILE_MAKEFILE, make, "CC ", SYNTAX_KEY);
	Expect(FILE_MAKEFILE, make, "all", SYNTAX_TAG);
	Expect(FILE_MAKEFILE, make, "$(CC)", SYNTAX_VARIABLE);
	Expect(FILE_MAKEFILE, make, "# c", SYNTAX_COMMENT);
	Expect(FILE_DOCKERFILE, "FROM alpine\nRUN echo from", "FROM",
		SYNTAX_KEYWORD);
	Expect(FILE_DOCKERFILE, "FROM alpine\nRUN echo from", "from", SYNTAX_TEXT);
	Expect(FILE_BATCH, "REM x\n:top\necho %PATH%", "REM x", SYNTAX_COMMENT);
	Expect(FILE_BATCH, "REM x\n:top\necho %PATH%", ":top", SYNTAX_TAG);
	Expect(FILE_BATCH, "REM x\n:top\necho %PATH%", "%PATH%", SYNTAX_VARIABLE);
	Expect(FILE_POWERSHELL, "<# a #>\nif ($x) {}", "$x", SYNTAX_VARIABLE);
	Expect(FILE_CMAKE, "set(A ${B}) # c", "set", SYNTAX_FUNCTION);

	const char* json = "{\"name\" : \"ink\", \"n\": -1.5e+3, \"ok\": true}";
	Expect(FILE_JSON, json, "\"name\"", SYNTAX_KEY);
	Expect(FILE_JSON, json, "\"ink\"", SYNTAX_STRING);
	Expect(FILE_JSON, json, "-1.5e+3", SYNTAX_NUMBER);
	Expect(FILE_JSON, json, "true", SYNTAX_NUMBER);

	const char* yaml = "---\nname: ink # c\nlist:\n  - &a 12\n  - \"s: t\"\n"
		"text: |\n  free: text\nurl: http://x/#y\n";
	Expect(FILE_YAML, yaml, "---", SYNTAX_DIRECTIVE);
	Expect(FILE_YAML, yaml, "name", SYNTAX_KEY);
	Expect(FILE_YAML, yaml, "ink", SYNTAX_TEXT);
	Expect(FILE_YAML, yaml, "# c", SYNTAX_COMMENT);
	Expect(FILE_YAML, yaml, "&a", SYNTAX_VARIABLE);
	Expect(FILE_YAML, yaml, "12", SYNTAX_NUMBER);
	Expect(FILE_YAML, yaml, "\"s: t\"", SYNTAX_STRING);
	Expect(FILE_YAML, yaml, "free: text", SYNTAX_STRING);
	Expect(FILE_YAML, yaml, "url", SYNTAX_KEY);
	Expect(FILE_YAML, yaml, "#y", SYNTAX_TEXT);

	const char* toml = "# c\n[a.b]\nname = \"x\" # d\nn = 3\n"
		"s = \"\"\"\nk = 1\n\"\"\"\n";
	Expect(FILE_TOML, toml, "[a.b]", SYNTAX_TAG);
	Expect(FILE_TOML, toml, "name", SYNTAX_KEY);
	Expect(FILE_TOML, toml, "\"x\"", SYNTAX_STRING);
	Expect(FILE_TOML, toml, "# d", SYNTAX_COMMENT);
	Expect(FILE_TOML, toml, "3", SYNTAX_NUMBER);
	Expect(FILE_TOML, toml, "k = 1", SYNTAX_STRING);
	Expect(FILE_INI, "; c\n[s]\nkey: yes", "yes", SYNTAX_NUMBER);

	const char* xml = "<?xml version=\"1.0\"?>\n<!-- c -->\n"
		"<a b=\"c\">d &amp; e</a>";
	Expect(FILE_XML, xml, "<?xml", SYNTAX_DIRECTIVE);
	Expect(FILE_XML, xml, "<!-- c -->", SYNTAX_COMMENT);
	Expect(FILE_XML, xml, "<a", SYNTAX_TAG);
	Expect(FILE_XML, "<a bee=\"c\">", "bee", SYNTAX_KEY);
	Expect(FILE_XML, xml, "\"c\"", SYNTAX_STRING);
	Expect(FILE_XML, xml, "&amp;", SYNTAX_VARIABLE);
	Expect(FILE_XML, xml, "</a>", SYNTAX_TAG);

	const char* html = "<style>p { color: #fff; }</style>"
		"<script>var x = 1;</script><p>var</p>";
	Expect(FILE_HTML, html, "color", SYNTAX_KEY);
	Expect(FILE_HTML, html, "#fff", SYNTAX_NUMBER);
	Expect(FILE_HTML, html, "var", SYNTAX_KEYWORD);
	Expect(FILE_HTML, html, "var", SYNTAX_TEXT, 1);

	const char* css = "@media screen { a:hover { margin: 2px } }";
	Expect(FILE_CSS, css, "@media", SYNTAX_DIRECTIVE);
	Expect(FILE_CSS, css, "hover", SYNTAX_TAG);
	Expect(FILE_CSS, css, "margin", SYNTAX_KEY);
	Expect(FILE_CSS, css, "2px", SYNTAX_NUMBER);

	Expect(FILE_DART, "final x = 'a'; // c", "final", SYNTAX_KEYWORD);
	Expect(FILE_DART, "final x = 'a'; // c", "'a'", SYNTAX_STRING);
	Expect(FILE_DART, "List<int> v;", "List", SYNTAX_TYPE);
	Expect(FILE_JULIA, "#= a\nb =#\nx = 1", "#= a\nb =#", SYNTAX_COMMENT);
	Expect(FILE_JULIA, "function f()\nend\n@time f()", "@time", SYNTAX_DIRECTIVE);
	Expect(FILE_JULIA, "x = nothing", "nothing", SYNTAX_NUMBER);
	Expect(FILE_FORTRAN, "PROGRAM a\n! c\nINTEGER :: i", "PROGRAM", SYNTAX_KEYWORD);
	Expect(FILE_FORTRAN, "PROGRAM a\n! c\nINTEGER :: i", "! c", SYNTAX_COMMENT);
	Expect(FILE_FORTRAN, "PROGRAM a\n! c\nINTEGER :: i", "INTEGER", SYNTAX_TYPE);
	Expect(FILE_COBOL, "MOVE 1 TO X-Y *> c\nEND-IF", "END-IF", SYNTAX_KEYWORD);
	Expect(FILE_COBOL, "MOVE 1 TO X-Y *> c\nEND-IF", "*> c", SYNTAX_COMMENT);
	Expect(FILE_COBOL, "X PIC 9 COMP-3 VALUE ZERO", "COMP-3", SYNTAX_TYPE);
	Expect(FILE_COBOL, "X PIC 9 COMP-3 VALUE ZERO", "ZERO", SYNTAX_NUMBER);
	Expect(FILE_PASCAL, "{ a } (* b *) // c\nBegin", "{ a }", SYNTAX_COMMENT);
	Expect(FILE_PASCAL, "{ a } (* b *) // c\nBegin", "(* b *)", SYNTAX_COMMENT);
	Expect(FILE_PASCAL, "{ a } (* b *) // c\nBegin", "// c", SYNTAX_COMMENT);
	Expect(FILE_PASCAL, "{ a } (* b *) // c\nBegin", "Begin", SYNTAX_KEYWORD);
	Expect(FILE_PASCAL, "s := 'it''s'", "'it''s'", SYNTAX_STRING);
	Expect(FILE_ADA, "-- c\nProcedure P is X : Integer;", "-- c", SYNTAX_COMMENT);
	Expect(FILE_ADA, "-- c\nProcedure P is X : Integer;", "Procedure", SYNTAX_KEYWORD);
	Expect(FILE_ADA, "-- c\nProcedure P is X : Integer;", "Integer", SYNTAX_TYPE);
	Expect(FILE_ADA, "X := Y'Length;", "'Length;", SYNTAX_TEXT);
	Expect(FILE_HASKELL, "{- a -}\nf x = foldl' g x -- c", "{- a -}", SYNTAX_COMMENT);
	Expect(FILE_HASKELL, "{- a -}\nf x = foldl' g x -- c", "-- c", SYNTAX_COMMENT);
	Expect(FILE_HASKELL, "{- a -}\nf x = foldl' g x -- c", "g x", SYNTAX_TEXT);
	Expect(FILE_HASKELL, "data T = Just Int", "data", SYNTAX_KEYWORD);
	Expect(FILE_HASKELL, "data T = Just Int", "Int", SYNTAX_TYPE);
	Expect(FILE_LISP, "#| a |#\n(defun f-g () ; c\n  'x)", "#| a |#", SYNTAX_COMMENT);
	Expect(FILE_LISP, "#| a |#\n(defun f-g () ; c\n  'x)", "defun", SYNTAX_KEYWORD);
	Expect(FILE_LISP, "#| a |#\n(defun f-g () ; c\n  'x)", "f-g", SYNTAX_TEXT);
	Expect(FILE_LISP, "#| a |#\n(defun f-g () ; c\n  'x)", "; c", SYNTAX_COMMENT);
	Expect(FILE_LISP, "(if x t nil)", "nil", SYNTAX_NUMBER);
	Expect(FILE_PROLOG, "% c\n:- dynamic a/1.\nf(X) :- X is 1 + 2.", "% c", SYNTAX_COMMENT);
	Expect(FILE_PROLOG, "% c\n:- dynamic a/1.\nf(X) :- X is 1 + 2.", "dynamic", SYNTAX_KEYWORD);
	Expect(FILE_PROLOG, "% c\n:- dynamic a/1.\nf(X) :- X is 1 + 2.", "f", SYNTAX_FUNCTION);
	Expect(FILE_PROLOG, "% c\n:- dynamic a/1.\nf(X) :- X is 1 + 2.", "is", SYNTAX_KEYWORD);

	// Every column has its own color, in all rows.
	Expect(FILE_CSV, "a,b\n1,\"x,y\"", "a", SYNTAX_KEYWORD);
	Expect(FILE_CSV, "a,b\n1,\"x,y\"", "b", SYNTAX_STRING);
	Expect(FILE_CSV, "a,b\n1,\"x,y\"", "1", SYNTAX_KEYWORD);
	Expect(FILE_CSV, "a,b\n1,\"x,y\"", "\"x,y\"", SYNTAX_STRING);
	Expect(FILE_CSV, "a,b\n1,2", ",", SYNTAX_COMMENT);
	Expect(FILE_CSV, "a;b;c\n1;2;3", "3", SYNTAX_FUNCTION);
	Expect(FILE_CSV, "a;b,c;d\n1;2,3;4", "b,c", SYNTAX_STRING);
	Expect(FILE_CSV, "a\tb\n1\t\"2\"", "\"2\"", SYNTAX_STRING);
	Expect(FILE_CSV, "a,b,c,d,e,f,g,h,i\n", "i", SYNTAX_KEYWORD);
	Check(TableSeparator("a\tb\tc,d", 8) == '\t', "table separator", "tab");
	Check(TableSeparator("a;b;c,d", 7) == ';', "table separator", "semicolon");
	Check(TableSeparator("\"a,b,c\";d\n1,2", 14) == ';', "table separator", "quoted");
	Check(TableSeparator("abc", 3) == ',', "table separator", "none");
	Check(TableSeparator("", 0) == ',', "table separator", "empty");
	Expect(FILE_DIFF, "@@ -1 +1 @@\n-a\n+b", "-a", SYNTAX_REMOVED);
	Expect(FILE_DIFF, "@@ -1 +1 @@\n-a\n+b", "+b", SYNTAX_ADDED);

	// A character keeps one color.
	Expect(FILE_PYTHON, "x = '\xC3\xA9' # \xE2\x82\xAC", "# \xE2\x82\xAC",
		SYNTAX_COMMENT);

	// Every type that has an icon label for code or data can be colored.
	for (int i = FILE_JSON; i < FILE_TYPE_COUNT; i++) {
		if (!CanHighlight(static_cast<FileType>(i))) {
			printf("FAILED: type %d has no coloring\n", i);
			sFailures++;
		}
	}
	if (CanHighlight(FILE_MARKDOWN) || CanHighlight(FILE_TEXT)
		|| CanHighlight(FILE_UNKNOWN)) {
		printf("FAILED: prose is colored\n");
		sFailures++;
	}

	// Cut-off and random input must not read or write out of bounds.
	const char* pieces = "\"'`#/*<>!-[]{}()=:;,.$@%\\|&+~? \n\tabcrem0123EN";
	srand(1);
	for (int round = 0; round < 4000; round++) {
		std::string text;
		int size = rand() % 120;
		for (int i = 0; i < size; i++)
			text += pieces[rand() % strlen(pieces)];
		for (int type = 0; type < FILE_TYPE_COUNT; type++) {
			std::vector<char> exact(text.begin(), text.end());	// no NUL
			std::vector<uint8_t> kinds;
			Highlight(static_cast<FileType>(type), exact.data(), exact.size(), kinds);
			if (kinds.size() != exact.size())
				sFailures++;
		}
	}

	Expect(FILE_JAM, "# c\nif $(X) { }", "$(X)", SYNTAX_VARIABLE);
	Expect(FILE_PACKAGE_INFO, "# c\nsource-urls \"u\"", "source-urls", SYNTAX_KEY);
	Expect(FILE_PACKAGE_INFO, "name \"two\nlines\"", "lines\"", SYNTAX_STRING);
	Expect(FILE_CATKEYS, "1\tenglish\nOpen, now\tMenu", "Menu", SYNTAX_TEXT);
	Expect(FILE_YAB, "REM note\nPRINT \"a\" // b", "REM note", SYNTAX_COMMENT);
	Expect(FILE_YAB, "REM note\nPRINT \"a\" // b", "PRINT", SYNTAX_KEYWORD);
	Expect(FILE_REZ, "resource 'STR ' (1)", "resource", SYNTAX_KEYWORD);
	Expect(FILE_ASSEMBLY, "MOV eax, 1 ; note", "; note", SYNTAX_COMMENT);
	Expect(FILE_LEX_YACC, "%token A\nreturn A;", "return", SYNTAX_KEYWORD);
	Expect(FILE_M4, "dnl note\nAC_INIT", "dnl note", SYNTAX_COMMENT);
	Expect(FILE_AWK, "BEGIN { print $1 }", "$1", SYNTAX_VARIABLE);
	Expect(FILE_TCL, "set a $b", "set", SYNTAX_KEYWORD);
	Expect(FILE_PO, "# c\nmsgid \"Open\"", "msgid", SYNTAX_KEYWORD);
	const char* tex = "\\section{A} 5\\% more % note\n@book{k,";
	Expect(FILE_TEX, tex, "\\section", SYNTAX_KEYWORD);
	Expect(FILE_TEX, tex, "more", SYNTAX_TEXT);
	Expect(FILE_TEX, tex, "% note", SYNTAX_COMMENT);
	Expect(FILE_TEX, tex, "@book", SYNTAX_DIRECTIVE);
	Expect(FILE_CALENDAR, "BEGIN:VEVENT\nSUMMARY:x\n y:z", "SUMMARY", SYNTAX_KEY);
	Expect(FILE_VCARD, "TEL;TYPE=home:1", "TEL", SYNTAX_KEY);
	const char* mail = "Subject: Hi\n\nNote: body\n> quoted";
	Expect(FILE_EMAIL, mail, "Subject", SYNTAX_KEY);
	Expect(FILE_EMAIL, mail, "Note", SYNTAX_TEXT);
	Expect(FILE_EMAIL, mail, "> quoted", SYNTAX_COMMENT);

	// Long files stay quick, even awkward ones.
	const char* lines[] = {"int x = foo(\"bar\"); // baz\n", "\"a\"      \n",
		"a: b\n", "x << y\n", "<a b='c'>\n", "p: v "};
	const FileType types[] = {FILE_CPP, FILE_JSON, FILE_YAML, FILE_SHELL,
		FILE_HTML, FILE_CSS};
	for (int i = 0; i < 6; i++) {
		std::string text;
		while (text.size() < 400000)
			text += lines[i];
		std::vector<uint8_t> kinds;
		clock_t start = clock();
		Highlight(types[i], text.data(), text.size(), kinds);
		double seconds = static_cast<double>(clock() - start) / CLOCKS_PER_SEC;
		if (seconds > 1.0) {
			printf("FAILED: type %d took %.1f s\n", static_cast<int>(types[i]), seconds);
			sFailures++;
		}
	}

	// Every color can be read on its theme's background (see Theme.cpp).
	const char* names[] = {"light", "dark", "sepia", "sepia-dark", "dracula"};
	const uint32_t backgrounds[] = {0xFFFFFF, 0x1E1E1E, 0xF4ECD8, 0x2A2219,
		0x282A36};
	for (int i = 0; i < 5; i++) {
		for (int k = SYNTAX_TEXT + 1; k < SYNTAX_COUNT; k++) {
			double ratio = ContrastRatio(SyntaxColor(names[i], static_cast<SyntaxKind>(k)),
				backgrounds[i]);
			if (ratio < 4.5) {
				printf("FAILED: %s color %d has contrast %.2f\n", names[i], k,
					ratio);
				sFailures++;
			}
		}
	}

	if (sFailures > 0) {
		printf("%d highlight test(s) failed.\n", sFailures);
		return 1;
	}
	printf("All highlight tests passed.\n");
	return 0;
}
