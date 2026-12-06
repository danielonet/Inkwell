/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <stdio.h>

#include "../src/TextSearch.h"

using namespace textsearch;


static int sFailures = 0;


static void
Check(bool ok, const char* what)
{
	if (!ok) {
		printf("FAILED: %s\n", what);
		sFailures++;
	}
}


static size_t
Next(const char* text, const char* needle, size_t from, bool matchCase = true,
	bool wrap = false, bool* wrapped = NULL)
{
	return Find(text, needle, from, true, matchCase, wrap, wrapped);
}


static size_t
Before(const char* text, const char* needle, size_t from, bool matchCase = true,
	bool wrap = false, bool* wrapped = NULL)
{
	return Find(text, needle, from, false, matchCase, wrap, wrapped);
}


int
main()
{
	Check(Next("one two one", "one", 0) == 0, "first match");
	Check(Next("one two one", "one", 1) == 8, "next match");
	Check(Next("one two one", "one", 9) == kNotFound, "no match after the last");
	Check(Next("one two one", "two", 4) == 4, "match at from");
	Check(Next("one two one", "", 0) == kNotFound, "empty needle");
	Check(Next("ab", "abc", 0) == kNotFound, "needle longer than text");
	Check(Next("", "a", 0) == kNotFound, "empty text");
	Check(Next("one two", "two", 100) == kNotFound, "from beyond the end");
	Check(Next("a.b", ".", 0) == 1, "no pattern characters");

	Check(Next("Hello", "hello", 0, true) == kNotFound, "case matters");
	Check(Next("Hello", "hELLO", 0, false) == 0, "case ignored");
	Check(Next("caf\xC3\xA9 CAF\xC3\xA9", "caf\xC3\xA9", 1, false) == 6,
		"A to Z fold beside UTF-8");
	Check(Next("\xC3\x89", "\xC3\xA9", 0, false) == kNotFound, "accented letters do not fold");
	Check(Next("\xC3\xA9", "\xC3\xA9", 0, false) == 0, "other bytes compare as they are");

	bool wrapped = false;
	Check(Next("one two one", "one", 9, true, true, &wrapped) == 0 && wrapped,
		"wraps to the start");
	Check(Next("one two one", "one", 1, true, true, &wrapped) == 8 && !wrapped,
		"no wrap when found");
	Check(Next("one two", "xyz", 3, true, true, &wrapped) == kNotFound && wrapped,
		"wraps and finds nothing");
	Check(Next("one", "one", 0, true, true, NULL) == 0, "wrap without a flag to set");

	Check(Before("one two one", "one", 11) == 8, "last match before the end");
	Check(Before("one two one", "one", 8) == 0, "match that ends at from counts");
	Check(Before("one two one", "one", 7) == 0, "previous match");
	Check(Before("one two one", "one", 2) == kNotFound, "match that crosses from does not");
	Check(Before("one two one", "one", 3) == 0, "ends exactly at from");
	Check(Before("one two one", "one", 0, true, true, &wrapped) == 8 && wrapped,
		"backward wraps to the end");
	Check(Before("one", "xyz", 3, true, true, &wrapped) == kNotFound && wrapped,
		"backward wraps and finds nothing");
	Check(Before("ab", "abc", 2) == kNotFound, "backward needle longer than text");
	Check(Before("aaa", "aa", 3) == 1, "overlapping match, backward");

	std::vector<size_t> all = FindAll("aaaa", "aa", true);
	Check(all.size() == 2 && all[0] == 0 && all[1] == 2, "matches do not overlap");
	all = FindAll("Ab ab AB", "ab", false);
	Check(all.size() == 3 && all[0] == 0 && all[1] == 3 && all[2] == 6, "all, any case");
	all = FindAll("Ab ab AB", "ab", true);
	Check(all.size() == 1 && all[0] == 3, "all, same case");
	Check(FindAll("abc", "", true).empty(), "all of an empty needle");
	Check(FindAll("a", "abc", true).empty(), "all of a long needle");
	Check(FindAll("abc", "abc", true).size() == 1, "the whole text");

	if (sFailures > 0) {
		printf("%d text search test(s) failed.\n", sFailures);
		return 1;
	}
	printf("All text search tests passed.\n");
	return 0;
}
