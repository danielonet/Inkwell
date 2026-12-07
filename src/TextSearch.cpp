/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "TextSearch.h"


namespace textsearch {


namespace {


char
Fold(char c)
{
	return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}


bool
MatchesAt(const std::string& text, const std::string& needle, size_t at, bool matchCase)
{
	for (size_t i = 0; i < needle.size(); i++) {
		char a = text[at + i];
		char b = needle[i];
		if (matchCase ? a != b : Fold(a) != Fold(b))
			return false;
	}
	return true;
}


// From `first` to `last`, both inclusive, in the order asked for.
size_t
Scan(const std::string& text, const std::string& needle, size_t first, size_t last, bool forward,
	bool matchCase)
{
	if (first > last)
		return kNotFound;
	if (forward) {
		for (size_t at = first; at <= last; at++) {
			if (MatchesAt(text, needle, at, matchCase))
				return at;
		}
	} else {
		for (size_t at = last + 1; at > first; at--) {
			if (MatchesAt(text, needle, at - 1, matchCase))
				return at - 1;
		}
	}
	return kNotFound;
}


}	// namespace


size_t
Find(const std::string& text, const std::string& needle, size_t from, bool forward,
	bool matchCase, bool wrap, bool* wrapped)
{
	if (wrapped != NULL)
		*wrapped = false;
	if (needle.empty() || needle.size() > text.size())
		return kNotFound;

	size_t lastStart = text.size() - needle.size();
	if (from > text.size())
		from = text.size();

	size_t found;
	if (forward)
		found = Scan(text, needle, from, lastStart, true, matchCase);
	else if (from >= needle.size())
		found = Scan(text, needle, 0, from - needle.size(), false, matchCase);
	else
		found = kNotFound;
	if (found != kNotFound || !wrap)
		return found;

	if (wrapped != NULL)
		*wrapped = true;
	return forward ? Scan(text, needle, 0, lastStart, true, matchCase)
		: Scan(text, needle, 0, lastStart, false, matchCase);
}


std::vector<size_t>
FindAll(const std::string& text, const std::string& needle, bool matchCase)
{
	std::vector<size_t> starts;
	if (needle.empty() || needle.size() > text.size())
		return starts;

	size_t lastStart = text.size() - needle.size();
	for (size_t at = 0; at <= lastStart;) {
		if (MatchesAt(text, needle, at, matchCase)) {
			starts.push_back(at);
			at += needle.size();
		} else
			at++;
	}
	return starts;
}


}	// namespace textsearch
