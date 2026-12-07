/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <stdio.h>
#include <string.h>

#include "../src/TextFacts.h"

using namespace facts;


static int sFailures = 0;


static void
Check(bool ok, const char* what)
{
	if (!ok) {
		printf("FAILED: %s\n", what);
		sFailures++;
	}
}


static TextFacts
Of(const std::string& text)
{
	return Measure(text.data(), text.size());
}


int
main()
{
	TextFacts none = Of("");
	Check(none.bytes == 0 && none.characters == 0 && none.words == 0 && none.lines == 0,
		"empty text has nothing");
	Check(none.lineEnding == ENDING_NONE && none.encoding == ENCODING_ASCII
		&& none.indentation == INDENT_NONE && none.indentWidth == 0, "empty text kinds");

	TextFacts plain = Of("Hello brave  new\tworld\nsecond line\n");
	Check(plain.bytes == 35, "bytes");
	Check(plain.words == 6, "words");
	Check(plain.lines == 2, "lines with a last line break");
	Check(plain.characters == 33, "characters leave out line breaks");
	Check(plain.lineEnding == ENDING_LF, "LF");
	Check(Of("a\nb").lines == 2, "a last line without a line break counts");
	Check(Of("a\n\n\nb\n").lines == 4, "empty lines count");

	Check(Of("a\r\nb\r\n").lineEnding == ENDING_CRLF, "CRLF");
	Check(Of("a\r\nb\r\n").lines == 2, "CRLF is one line break");
	Check(Of("a\rb\r").lineEnding == ENDING_CR, "CR");
	Check(Of("a\rb\r").lines == 2, "CR lines");
	Check(Of("a\r\nb\nc").lineEnding == ENDING_MIXED, "mixed endings");
	Check(Of("a\r\nb\rc").lineEnding == ENDING_MIXED, "mixed CR and CRLF");
	Check(Of("one line").lineEnding == ENDING_NONE, "no line break");

	Check(Of("plain").encoding == ENCODING_ASCII, "ASCII");
	TextFacts accents = Of("caf\xC3\xA9 \xE2\x82\xAC \xF0\x9F\x98\x80");
	Check(accents.encoding == ENCODING_UTF8, "UTF-8");
	Check(accents.characters == 8 && accents.words == 3, "UTF-8 characters count once");
	Check(Of("\xEF\xBB\xBF" "abc").encoding == ENCODING_UTF8_BOM, "byte order mark");
	Check(Of("\xEF\xBB\xBF" "abc").characters == 3, "byte order mark is not a character");
	const char* const broken[] = {"a\xE9" "b", "\xC3", "\xE2\x82", "\xC0\x80", "\xED\xA0\x80",
		"\xF5\x80\x80\x80", "\xF4\x90\x80\x80", "\xE2\x28\xA1", "\x80", "\xFF"};
	for (size_t i = 0; i < sizeof(broken) / sizeof(broken[0]); i++)
		Check(Of(broken[i]).encoding == ENCODING_INVALID, broken[i]);

	// Indentation.
	Check(Of("a\n\tb\n\t\tc\n").indentation == INDENT_TABS, "tabs");
	TextFacts spaces = Of("a\n    b\n        c\n    d\ne\n    f\n");
	Check(spaces.indentation == INDENT_SPACES && spaces.indentWidth == 4, "four spaces");
	TextFacts two = Of("a:\n  b:\n    c: 1\n  d: 2\n");
	Check(two.indentation == INDENT_SPACES && two.indentWidth == 2, "two spaces");
	Check(Of("a\n\tb\n    c\n").indentation == INDENT_MIXED, "mixed indentation");
	Check(Of("a\n    b\n    c\n    d\n    e\n    f\n    g\n    h\n    i\n    j\n\tl\n")
		.indentation == INDENT_MIXED, "one tab in ten lines is still mixed");
	Check(Of("a\n    b\n    c\n    d\n    e\n    f\n    g\n    h\n    i\n    j\n    k\n"
		"    l\n\tm\n").indentation == INDENT_SPACES, "a slip is not mixed");
	Check(Of("a\n b\n * c\n").indentation == INDENT_NONE, "one space is not indentation");
	Check(Of("a\n\n   \n\t\nb\n").indentation == INDENT_NONE, "blank lines say nothing");
	Check(Of("a\n    b\n").indentWidth == 4, "first step");
	Check(Of("a\n          b\n").indentWidth == 0, "a step of ten is no unit");
	Check(Of("a\n  b\n    c\n").indentWidth == 2, "equal steps");
	Check(Of("a\n\tb\n").indentWidth == 0, "tabs have no spaces");

	Check(FormatSize(0) == "0 bytes", "size 0");
	Check(FormatSize(1023) == "1023 bytes", "size below a kilobyte");
	Check(FormatSize(1536) == "1.5 KB", "size in kilobytes");
	Check(FormatSize(3 * 1024 * 1024) == "3.0 MB", "size in megabytes");
	Check(FormatSize(5ULL * 1024 * 1024 * 1024) == "5.0 GB", "size in gigabytes");

	Check(NextZoom(100, true) == 110, "zoom in from 100");
	Check(NextZoom(100, false) == 90, "zoom out from 100");
	Check(NextZoom(105, true) == 110, "zoom in from between steps");
	Check(NextZoom(105, false) == 100, "zoom out from between steps");
	Check(NextZoom(400, true) == 400, "zoom in stops at 400");
	Check(NextZoom(50, false) == 50, "zoom out stops at 50");
	Check(NextZoom(10, true) == 50, "zoom in from far below");
	Check(NextZoom(1000, false) == 400, "zoom out from far above");

	Check(DecodePercent("") == "", "decode empty");
	Check(DecodePercent("plain") == "plain", "decode plain");
	Check(DecodePercent("a%20b%0Ac") == "a b\nc", "decode space and newline");
	Check(DecodePercent("%C3%A9") == "\xC3\xA9", "decode UTF-8 bytes");
	Check(DecodePercent("%e2%82%ac") == "\xE2\x82\xAC", "decode lower case");
	Check(DecodePercent("100%") == "100%", "a lone percent");
	Check(DecodePercent("%4") == "%4", "a short escape");
	Check(DecodePercent("%zz") == "%zz", "not hex");
	Check(DecodePercent("%41") == "A", "an escape at the end");

	if (sFailures > 0) {
		printf("%d text facts test(s) failed.\n", sFailures);
		return 1;
	}
	printf("All text facts tests passed.\n");
	return 0;
}
