/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/Tidy.h"


static int sFailures = 0;


static void
Same(const std::string& got, const std::string& expected, const char* what)
{
	if (got != expected) {
		printf("FAILED: %s\n--- got\n%s\n--- expected\n%s\n---\n", what,
			got.c_str(), expected.c_str());
		sFailures++;
	}
}


static void
Pretty(FileType type, const char* text, const char* expected)
{
	std::string out;
	size_t line;
	if (!tidy::Prettify(type, text, out, line)) {
		printf("FAILED: not prettified (line %zu): %s\n", line, text);
		sFailures++;
		return;
	}
	Same(out, expected, text);
	std::string again;
	if (!tidy::Prettify(type, out, again, line) || again != out) {
		printf("FAILED: prettifying twice changes: %s\n", text);
		sFailures++;
	}
}


static void
Broken(FileType type, const char* text, size_t expectedLine)
{
	std::string out;
	size_t line = 0;
	if (tidy::Prettify(type, text, out, line) || line != expectedLine) {
		printf("FAILED: expected an error on line %zu, got %zu: %s\n",
			expectedLine, line, text);
		sFailures++;
	}
}


// The lines reported, as "2,4".
static std::string
Problems(FileType type, const char* text)
{
	std::vector<tidy::Problem> problems = tidy::FindProblems(type, text);
	std::string lines;
	for (size_t i = 0; i < problems.size(); i++) {
		int line = 1;
		for (size_t k = 0; k < problems[i].begin; k++)
			line += text[k] == '\n';
		char number[16];
		snprintf(number, sizeof(number), "%s%d", i > 0 ? "," : "", line);
		lines += number;
	}
	return lines;
}


static void
TestJsonLayouts()
{
	const std::string text = "{\"a\":[1,{\"b\":\"x y\"}],\"c\":{}}";
	const tidy::Layout layouts[] = {tidy::LAYOUT_TWO_SPACES,
		tidy::LAYOUT_FOUR_SPACES, tidy::LAYOUT_TABS, tidy::LAYOUT_COMPACT};
	const char* expected[] = {
		"{\n  \"a\": [\n    1,\n    {\n      \"b\": \"x y\"\n    }\n  ],\n"
			"  \"c\": {}\n}\n",
		"{\n    \"a\": [\n        1,\n        {\n            \"b\": \"x y\"\n"
			"        }\n    ],\n    \"c\": {}\n}\n",
		"{\n\t\"a\": [\n\t\t1,\n\t\t{\n\t\t\t\"b\": \"x y\"\n\t\t}\n\t],\n"
			"\t\"c\": {}\n}\n",
		"{\"a\":[1,{\"b\":\"x y\"}],\"c\":{}}\n"
	};
	for (int i = 0; i < 4; i++) {
		std::string result;
		size_t line = 0;
		assert(tidy::Prettify(FILE_JSON, text, result, line, layouts[i]));
		assert(result == expected[i]);
		// From any layout to any other and back loses nothing.
		for (int j = 0; j < 4; j++) {
			std::string other;
			std::string back;
			assert(tidy::Prettify(FILE_JSON, result, other, line, layouts[j]));
			assert(tidy::Prettify(FILE_JSON, other, back, line, layouts[i]));
			assert(back == result);
		}
	}

	// Comments survive minifying, and "//" ones still end their line.
	std::string result;
	std::string again;
	size_t line = 0;
	assert(tidy::Prettify(FILE_JSON, "// top\n{\n \"a\": /* b */ 1, // c\n"
		" \"d\": 2 // e\n}\n", result, line, tidy::LAYOUT_COMPACT));
	assert(result == "// top\n{/* b */\"a\":1,// c\n\"d\":2// e\n}\n"
		|| result == "// top\n{\"a\":/* b */1,// c\n\"d\":2// e\n}\n");
	assert(tidy::Prettify(FILE_JSON, result, again, line, tidy::LAYOUT_COMPACT));
	assert(again == result);
}


int
main()
{
	TestJsonLayouts();
	Pretty(FILE_JSON, "{\"a\":1,\"b\":[true,null,{}],\"c\":\"x { , } y\"}",
		"{\n\t\"a\": 1,\n\t\"b\": [\n\t\ttrue,\n\t\tnull,\n\t\t{}\n\t],\n"
		"\t\"c\": \"x { , } y\"\n}\n");
	Pretty(FILE_JSON, "// top\n{ \"a\": -1.5e+3 // end\n}",
		"// top\n{\n\t\"a\": -1.5e+3\n\t// end\n}\n");
	Pretty(FILE_JSON, "[]\r\n", "[]\r\n");
	Broken(FILE_JSON, "{\n\"a\": 1\n\"b\": 2}", 3);
	Broken(FILE_JSON, "{\"a\": tru}", 1);
	Broken(FILE_JSON, "[1, 2", 1);
	Broken(FILE_JSON, "{} {}", 1);
	Pretty(FILE_JSON, "[0,-0.5,1e+10,2E-3]", "[\n\t0,\n\t-0.5,\n\t1e+10,\n\t2E-3\n]\n");
	const char* const badNumbers[] = {"[01]", "[1.2.3]", "[1.]", "[1e]", "[-]", "[--1]", "[+1]",
		"[.5]", "[1x]"};
	for (size_t i = 0; i < sizeof(badNumbers) / sizeof(badNumbers[0]); i++)
		Broken(FILE_JSON, badNumbers[i], 1);

	Pretty(FILE_XML, "<?xml version=\"1.0\"?><a x=\">\"><!-- c --><b>t <i>x</i></b>"
		"<c/><d></d></a>",
		"<?xml version=\"1.0\"?>\n<a x=\">\">\n\t<!-- c -->\n"
		"\t<b>t <i>x</i></b>\n\t<c/>\n\t<d></d>\n</a>\n");
	Pretty(FILE_XML, "<a>\n      <b>\n <c><![CDATA[<x>]]></c></b></a>",
		"<a>\n\t<b>\n\t\t<c><![CDATA[<x>]]></c>\n\t</b>\n</a>\n");
	Broken(FILE_XML, "<a>\n<b></a>", 2);
	Broken(FILE_XML, "<a>", 1);
	Broken(FILE_XML, "just words", 1);

	Same(tidy::IndentWithTabs(FILE_CPP, "a {\n    b {\n        c;\n    }\n}\n"),
		"a {\n\tb {\n\t\tc;\n\t}\n}\n", "spaces to tabs");
	Same(tidy::IndentWithSpaces(FILE_CPP, "a {\n\tb;\n}"), "a {\n    b;\n}",
		"tabs to spaces");
	Same(tidy::IndentWithTabs(FILE_PYTHON,
		"def f():\n    s = \"\"\"\n    keep\n    \"\"\"\n"),
		"def f():\n\ts = \"\"\"\n    keep\n    \"\"\"\n", "strings are kept");
	Same(tidy::IndentWithTabs(FILE_SHELL, "if x; then\n  cat <<E\n  in\nE\nfi\n"),
		"if x; then\n\tcat <<E\n  in\nE\nfi\n", "here-documents are kept");
	Same(tidy::IndentWithTabs(FILE_YAML, "a:\n  b: 1\n"), "a:\n  b: 1\n",
		"YAML takes no tabs");
	Same(tidy::IndentWithSpaces(FILE_MAKEFILE, "a:\n\tx\n"), "a:\n\tx\n",
		"Makefiles keep tabs");

	const char* yaml = "a:\n\tb: 1\n  c: 2\n  \td: 3\n# \n\t# note\n"
		"e: |\n  text\n  \tmore\n\nf: 1\n";
	Same(Problems(FILE_YAML, yaml), "2,4", "tabs in YAML");
	Same(tidy::FixProblems(FILE_YAML, "a:\n\tb: 1\n"), "a:\n  b: 1\n",
		"YAML repaired");
	Same(Problems(FILE_YAML, "a:\n  b: 1\n"), "", "good YAML");

	const char* make = "X := 1\nifdef X\n  Y = 2\nendif\nall: x\n    echo a\n"
		"\techo b \\\n    c\n\n# c\n  echo d\nZ = a:b\n  W = 1\n";
	Same(Problems(FILE_MAKEFILE, make), "6,11", "spaces in recipes");
	Same(tidy::FixProblems(FILE_MAKEFILE, "a:\n    x\n"), "a:\n\tx\n",
		"recipe repaired");
	Same(tidy::IndentWithTabs(FILE_MAKEFILE, "a:\n  x\n"), "a:\n\tx\n",
		"Makefile tabs");

	const char* python = "def f():\n    a = 1\n\tb = 2\n    c = [\n\t1,\n    ]\n"
		"    \td = '''\n\t'''\n";
	Same(Problems(FILE_PYTHON, python), "3,7", "mixed Python");
	Same(tidy::FixProblems(FILE_PYTHON, "if a:\n    b\n    c\nif d:\n\te\n"),
		"if a:\n    b\n    c\nif d:\n    e\n", "Python repaired");
	Same(Problems(FILE_JSON, "{\n\t1}"), "", "tabs are fine elsewhere");

	assert(tidy::CanAlignColumns(FILE_CSV) && !tidy::CanAlignColumns(FILE_JSON));
	const char* table = "name,age,note\nAnn,7,\"a,b\"\nBartholomew,12.5,x\n";
	const char* aligned = "name       , age,note\n"
		"Ann        ,   7,\"a,b\"\n"
		"Bartholomew,12.5,x\n";
	Same(tidy::AlignColumns(FILE_CSV, table), aligned, "align columns");
	Same(tidy::CompactColumns(FILE_CSV, aligned), table, "compact columns");
	Same(tidy::AlignColumns(FILE_CSV, aligned), aligned, "aligning twice");
	Same(tidy::AlignColumns(FILE_CSV, "a;b\r\nccc;1\r\n\r\nd;22"),
		"a  ; b\r\nccc; 1\r\n\r\nd  ;22", "semicolons, CRLF, blank line, no final line end");
	Same(tidy::AlignColumns(FILE_CSV, "h\n\xC3\xA9\"x\ny\n"), "h\n\xC3\xA9\"x\ny\n",
		"an open quote runs to the end");
	Same(tidy::AlignColumns(FILE_CSV, "n\n-1e5\n+.5\n"), "   n\n-1e5\n +.5\n", "numbers");
	Same(tidy::AlignColumns(FILE_JSON, "a, b"), "a, b", "not a table");
	Same(tidy::CompactColumns(FILE_JSON, "a ,b"), "a ,b", "not a table");
	Same(tidy::AlignColumns(FILE_CSV, ""), "", "empty table");

	assert(tidy::CanIndentWithTabs(FILE_JAM) && tidy::CanIndentWithSpaces(FILE_JAM));
	const FileType exact[] = {FILE_CATKEYS, FILE_CALENDAR, FILE_VCARD, FILE_EMAIL};
	for (size_t i = 0; i < sizeof(exact) / sizeof(exact[0]); i++)
		assert(!tidy::CanIndentWithTabs(exact[i]) && !tidy::CanIndentWithSpaces(exact[i]));

	// Random input must neither crash nor lose anything but white space.
	const char* pieces = "{}[]<>/!?-\"':,= \t\n\r|#\\abtrue12";
	srand(2);
	for (int round = 0; round < 20000; round++) {
		std::string text;
		int size = rand() % 60;
		for (int i = 0; i < size; i++)
			text += pieces[rand() % strlen(pieces)];
		for (int k = 0; k < 5; k++) {
			const FileType types[] = {FILE_JSON, FILE_XML, FILE_YAML,
				FILE_MAKEFILE, FILE_PYTHON};
			std::string results[4];
			size_t line;
			if (!tidy::Prettify(types[k], text, results[0], line))
				results[0] = text;
			results[1] = tidy::IndentWithTabs(types[k], text);
			results[2] = tidy::IndentWithSpaces(types[k], text);
			results[3] = tidy::FixProblems(types[k], text);
			for (int j = 0; j < 4; j++) {
				std::string a;
				std::string b;
				for (size_t i = 0; i < text.size(); i++)
					if (strchr(" \t\r\n", text[i]) == NULL)
						a += text[i];
				for (size_t i = 0; i < results[j].size(); i++)
					if (strchr(" \t\r\n", results[j][i]) == NULL)
						b += results[j][i];
				if (a != b) {
					printf("FAILED: content changed, type %d result %d: %s\n",
						static_cast<int>(types[k]), j, text.c_str());
					return 1;
				}
			}
		}
	}

	if (sFailures > 0) {
		printf("%d tidy test(s) failed.\n", sFailures);
		return 1;
	}
	printf("All tidy tests passed.\n");
	return 0;
}
