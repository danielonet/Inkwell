/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "Spell.h"

#include <ctype.h>
#include <stdlib.h>

#include <algorithm>
#include <set>
#include <sstream>


namespace spell {

namespace {

// #pragma mark - UTF-8 and case helpers


typedef std::vector<unsigned> CodePoints;


CodePoints
Decode(const std::string& text)
{
	CodePoints out;
	size_t i = 0;
	while (i < text.size()) {
		unsigned char c = static_cast<unsigned char>(text[i]);
		unsigned codePoint = c;
		size_t length = 1;
		if (c >= 0xF0 && c < 0xF8) {
			codePoint = c & 0x07;
			length = 4;
		} else if (c >= 0xE0) {
			codePoint = c & 0x0F;
			length = 3;
		} else if (c >= 0xC0) {
			codePoint = c & 0x1F;
			length = 2;
		}
		if (i + length > text.size())
			length = 1, codePoint = c;
		for (size_t k = 1; k < length; k++)
			codePoint = (codePoint << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3F);
		out.push_back(codePoint);
		i += length;
	}
	return out;
}


void
AppendUtf8(std::string& out, unsigned codePoint)
{
	if (codePoint < 0x80) {
		out += static_cast<char>(codePoint);
	} else if (codePoint < 0x800) {
		out += static_cast<char>(0xC0 | (codePoint >> 6));
		out += static_cast<char>(0x80 | (codePoint & 0x3F));
	} else if (codePoint < 0x10000) {
		out += static_cast<char>(0xE0 | (codePoint >> 12));
		out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (codePoint & 0x3F));
	} else {
		out += static_cast<char>(0xF0 | (codePoint >> 18));
		out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
		out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (codePoint & 0x3F));
	}
}


std::string
Encode(const CodePoints& points)
{
	std::string out;
	for (size_t i = 0; i < points.size(); i++)
		AppendUtf8(out, points[i]);
	return out;
}


// Case mapping for ASCII, Latin-1 and (approximately) Latin Extended-A.
unsigned
ToLowerPoint(unsigned codePoint)
{
	if (codePoint >= 'A' && codePoint <= 'Z')
		return codePoint + 32;
	if (codePoint >= 0xC0 && codePoint <= 0xDE && codePoint != 0xD7)
		return codePoint + 32;
	if (((codePoint >= 0x100 && codePoint <= 0x137) || (codePoint >= 0x14A && codePoint <= 0x177))
		&& codePoint % 2 == 0) {
		return codePoint + 1;
	}
	if (codePoint >= 0x139 && codePoint <= 0x148 && codePoint % 2 == 1)
		return codePoint + 1;
	return codePoint;
}


unsigned
ToUpperPoint(unsigned codePoint)
{
	if (codePoint >= 'a' && codePoint <= 'z')
		return codePoint - 32;
	if (codePoint >= 0xE0 && codePoint <= 0xFE && codePoint != 0xF7)
		return codePoint - 32;
	if (((codePoint >= 0x100 && codePoint <= 0x137) || (codePoint >= 0x14A && codePoint <= 0x177))
		&& codePoint % 2 == 1) {
		return codePoint - 1;
	}
	if (codePoint >= 0x139 && codePoint <= 0x148 && codePoint % 2 == 0)
		return codePoint - 1;
	return codePoint;
}


bool
IsUpperPoint(unsigned codePoint)
{
	return ToLowerPoint(codePoint) != codePoint;
}


bool
IsLowerPoint(unsigned codePoint)
{
	return ToUpperPoint(codePoint) != codePoint || codePoint == 0xDF;
}


enum CaseClass {
	kLower,			// hello, or no letters with case
	kCapitalized,	// Hello
	kAllCaps,		// HELLO
	kMixed			// iPhone, McDonald
};


CaseClass
Classify(const CodePoints& points)
{
	size_t upper = 0;
	size_t lower = 0;
	for (size_t i = 0; i < points.size(); i++) {
		if (IsUpperPoint(points[i]))
			upper++;
		else if (IsLowerPoint(points[i]))
			lower++;
	}
	if (upper == 0)
		return kLower;
	if (lower == 0)
		return points.size() > 1 ? kAllCaps : kCapitalized;
	if (upper == 1 && IsUpperPoint(points[0]))
		return kCapitalized;
	return kMixed;
}


std::string
Lower(const std::string& text)
{
	CodePoints points = Decode(text);
	for (size_t i = 0; i < points.size(); i++)
		points[i] = ToLowerPoint(points[i]);
	return Encode(points);
}


std::string
Upper(const std::string& text)
{
	CodePoints points = Decode(text);
	for (size_t i = 0; i < points.size(); i++)
		points[i] = ToUpperPoint(points[i]);
	return Encode(points);
}


std::string
Capitalize(const std::string& text)
{
	CodePoints points = Decode(text);
	if (!points.empty())
		points[0] = ToUpperPoint(points[0]);
	return Encode(points);
}


bool
HasFlag(const std::string& flags, char flag)
{
	return flag != 0 && flags.find(flag) != std::string::npos;
}


// Splits on whitespace.
std::vector<std::string>
Words(const std::string& line)
{
	std::vector<std::string> out;
	std::istringstream stream(line);
	std::string word;
	while (stream >> word)
		out.push_back(word);
	return out;
}


std::vector<std::string>
Lines(const std::string& text)
{
	std::vector<std::string> out;
	size_t start = 0;
	while (start <= text.size()) {
		size_t end = text.find('\n', start);
		if (end == std::string::npos)
			end = text.size();
		std::string line = text.substr(start, end - start);
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);
		out.push_back(line);
		start = end + 1;
	}
	return out;
}


}	// namespace


// #pragma mark - Dictionary


Dictionary::Dictionary()
	:
	fOnlyInCompound(0),
	fNoSuggest(0)
{
}


bool
Dictionary::Load(const std::string& affixText, const std::string& wordListText)
{
	fWords.clear();
	fPrefixes.clear();
	fSuffixes.clear();
	fIconv.clear();
	fTry.clear();
	fOnlyInCompound = 0;
	fNoSuggest = 0;

	std::vector<std::string> affLines = Lines(affixText);
	for (size_t i = 0; i < affLines.size(); i++) {
		std::vector<std::string> tokens = Words(affLines[i]);
		if (tokens.empty() || tokens[0][0] == '#')
			continue;

		if (tokens[0] == "TRY" && tokens.size() >= 2) {
			fTry = tokens[1];
		} else if (tokens[0] == "ONLYINCOMPOUND" && tokens.size() >= 2) {
			fOnlyInCompound = tokens[1][0];
		} else if (tokens[0] == "NOSUGGEST" && tokens.size() >= 2) {
			fNoSuggest = tokens[1][0];
		} else if (tokens[0] == "ICONV" && tokens.size() >= 3) {
			fIconv.push_back(std::make_pair(tokens[1], tokens[2]));
		} else if ((tokens[0] == "PFX" || tokens[0] == "SFX") && tokens.size() >= 5) {
			// "PFX A Y 1" is a header (4 tokens); rules have 5 or more:
			// "SFX G e ing e" = flag, strip, add, condition.
			Affix rule;
			rule.flag = tokens[1][0];
			rule.cross = false;
			rule.strip = tokens[2] == "0" ? "" : tokens[2];
			std::string add = tokens[3];
			size_t slash = add.find('/');
			if (slash != std::string::npos)
				add = add.substr(0, slash);
			rule.add = add == "0" ? "" : add;

			const std::string& pattern = tokens[4];
			for (size_t k = 0; k < pattern.size(); k++) {
				Condition part;
				part.any = false;
				part.negate = false;
				if (pattern[k] == '.') {
					part.any = true;
				} else if (pattern[k] == '[') {
					size_t close = pattern.find(']', k);
					if (close == std::string::npos)
						close = pattern.size();
					size_t from = k + 1;
					if (from < close && pattern[from] == '^') {
						part.negate = true;
						from++;
					}
					part.chars = pattern.substr(from, close - from);
					k = close;
				} else
					part.chars = std::string(1, pattern[k]);
				rule.condition.push_back(part);
			}

			// The cross-product setting comes from the header line, which
			// precedes the rules; look it up by scanning back.
			for (size_t b = i; b > 0; b--) {
				std::vector<std::string> header = Words(affLines[b - 1]);
				if (header.size() == 4 && header[0] == tokens[0] && header[1] == tokens[1]) {
					rule.cross = header[2] == "Y";
					break;
				}
			}

			(tokens[0] == "PFX" ? fPrefixes : fSuffixes).push_back(rule);
		}
	}

	std::vector<std::string> dicLines = Lines(wordListText);
	for (size_t i = 0; i < dicLines.size(); i++) {
		const std::string& line = dicLines[i];
		if (line.empty() || (i == 0 && isdigit(static_cast<unsigned char>(line[0]))
				&& line.find_first_not_of("0123456789") == std::string::npos)) {
			continue;	// empty line or the leading word count
		}

		// "word/FLAGS morphology": keep word and flags.
		size_t space = line.find_first_of(" \t");
		std::string entry = space == std::string::npos ? line
			: line.substr(0, space);
		size_t slash = entry.find('/');
		std::string word = slash == std::string::npos ? entry
			: entry.substr(0, slash);
		std::string flags = slash == std::string::npos ? std::string()
			: entry.substr(slash + 1);
		if (word.empty())
			continue;
		fWords[word] += flags;
	}

	return !fWords.empty();
}


void
Dictionary::AddWord(const std::string& word)
{
	if (!word.empty() && fWords.find(word) == fWords.end())
		fWords[word] = std::string();
}


std::string
Dictionary::_Convert(const std::string& word) const
{
	std::string out = word;
	for (size_t i = 0; i < fIconv.size(); i++) {
		const std::string& from = fIconv[i].first;
		if (from.empty())
			continue;
		for (size_t at = out.find(from); at != std::string::npos;
				at = out.find(from, at)) {
			out.replace(at, from.size(), fIconv[i].second);
			at += fIconv[i].second.size();
		}
	}
	return out;
}


bool
Dictionary::_MatchesEnd(const Affix& rule, const std::string& stem) const
{
	size_t length = rule.condition.size();
	if (stem.size() < length)
		return false;
	for (size_t i = 0; i < length; i++) {
		const Condition& part = rule.condition[i];
		if (part.any)
			continue;
		bool in = part.chars.find(stem[stem.size() - length + i]) != std::string::npos;
		if (in == part.negate)
			return false;
	}
	return true;
}


bool
Dictionary::_MatchesStart(const Affix& rule, const std::string& stem) const
{
	size_t length = rule.condition.size();
	if (stem.size() < length)
		return false;
	for (size_t i = 0; i < length; i++) {
		const Condition& part = rule.condition[i];
		if (part.any)
			continue;
		bool in = part.chars.find(stem[i]) != std::string::npos;
		if (in == part.negate)
			return false;
	}
	return true;
}


// Is `stem` a dictionary word carrying the given affix flags (0 = none needed)?
bool
Dictionary::_HasEntry(const std::string& stem, char flag1, char flag2,
	bool forSuggestion) const
{
	std::unordered_map<std::string, std::string>::const_iterator found
		= fWords.find(stem);
	if (found == fWords.end())
		return false;

	const std::string& flags = found->second;
	if (HasFlag(flags, fOnlyInCompound))
		return false;
	if (forSuggestion && HasFlag(flags, fNoSuggest))
		return false;
	return (flag1 == 0 || HasFlag(flags, flag1))
		&& (flag2 == 0 || HasFlag(flags, flag2));
}


// Suffix check on `word`; if `prefix` is set, the prefix has already been
// removed and the stem must accept both affixes.
bool
Dictionary::_CheckSuffix(const std::string& word, char prefixFlag,
	const Affix* prefix, bool forSuggestion) const
{
	for (size_t i = 0; i < fSuffixes.size(); i++) {
		const Affix& rule = fSuffixes[i];
		if (prefix != NULL && !rule.cross)
			continue;
		if (word.size() < rule.add.size()
			|| word.compare(word.size() - rule.add.size(), rule.add.size(),
				rule.add) != 0) {
			continue;
		}

		std::string stem = word.substr(0, word.size() - rule.add.size())
			+ rule.strip;
		if (stem.empty() || !_MatchesEnd(rule, stem))
			continue;
		if (prefix != NULL && !_MatchesStart(*prefix, stem))
			continue;
		if (_HasEntry(stem, rule.flag, prefixFlag, forSuggestion))
			return true;
	}
	return false;
}


bool
Dictionary::_Lookup(const std::string& word, bool forSuggestion) const
{
	if (word.empty())
		return false;
	if (_HasEntry(word, 0, 0, forSuggestion))
		return true;
	if (_CheckSuffix(word, 0, NULL, forSuggestion))
		return true;

	for (size_t i = 0; i < fPrefixes.size(); i++) {
		const Affix& rule = fPrefixes[i];
		if (word.size() <= rule.add.size()
			|| word.compare(0, rule.add.size(), rule.add) != 0) {
			continue;
		}

		std::string stem = rule.strip + word.substr(rule.add.size());
		if (!_MatchesStart(rule, stem))
			continue;
		if (_HasEntry(stem, rule.flag, 0, forSuggestion))
			return true;
		if (rule.cross && _CheckSuffix(stem, rule.flag, &rule, forSuggestion))
			return true;
	}
	return false;
}


bool
Dictionary::IsCorrect(const std::string& rawWord) const
{
	std::string word = _Convert(rawWord);
	if (word.empty())
		return true;
	if (_Lookup(word, false))
		return true;

	switch (Classify(Decode(word))) {
		case kCapitalized:
			return _Lookup(Lower(word), false);
		case kAllCaps:
			return _Lookup(Lower(word), false)
				|| _Lookup(Capitalize(Lower(word)), false);
		default:
			return false;
	}
}


std::vector<std::string>
Dictionary::Suggest(const std::string& rawWord, size_t maxCount) const
{
	std::vector<std::string> result;
	std::set<std::string> seen;
	std::string word = _Convert(rawWord);
	CodePoints points = Decode(word);
	CaseClass caseClass = Classify(points);
	seen.insert(word);

	// Letters to insert/replace with: the dictionary's TRY string, else a-z.
	CodePoints alphabet = Decode(fTry.empty()
		? std::string("abcdefghijklmnopqrstuvwxyz'") : fTry);

	// Candidates that are checked like typed text, so capitalization rules
	// (proper nouns) apply, but that are never "suggest-hidden" words.
	struct Collector {
		const Dictionary* self;
		CaseClass caseClass;
		std::vector<std::string>* result;
		std::set<std::string>* seen;
		size_t max;

		void Try(const CodePoints& candidate)
		{
			if (result->size() >= max || candidate.empty())
				return;
			std::string text = Encode(candidate);
			if (!seen->insert(text).second)
				return;
			if (!self->IsCorrect(text))
				return;
			// Hidden words (NOSUGGEST) are valid but never offered.
			std::string lower = Lower(text);
			if (!self->_Lookup(text, true) && !self->_Lookup(lower, true)
				&& !self->_Lookup(Capitalize(lower), true)) {
				return;
			}
			if (caseClass == kAllCaps)
				text = Upper(text);
			result->push_back(text);
		}
	} collect = {this, caseClass, &result, &seen, maxCount};

	// Most likely typos first: swapped letters, a missing letter, an extra
	// letter, then a wrong letter.
	for (size_t i = 0; i + 1 < points.size(); i++) {
		CodePoints c = points;
		std::swap(c[i], c[i + 1]);
		collect.Try(c);
	}
	for (size_t i = 0; i <= points.size(); i++) {
		for (size_t a = 0; a < alphabet.size(); a++) {
			CodePoints c = points;
			c.insert(c.begin() + i, alphabet[a]);
			collect.Try(c);
		}
	}
	for (size_t i = 0; i < points.size(); i++) {
		CodePoints c = points;
		c.erase(c.begin() + i);
		collect.Try(c);
	}
	for (size_t i = 0; i < points.size(); i++) {
		for (size_t a = 0; a < alphabet.size(); a++) {
			if (alphabet[a] == points[i])
				continue;
			CodePoints c = points;
			c[i] = alphabet[a];
			collect.Try(c);
		}
	}

	// Two words run together: "alot" -> "a lot". Offered in addition to the
	// edits above, as the last entries.
	for (size_t i = 1; i + 1 < points.size(); i++) {
		std::string left = Encode(CodePoints(points.begin(), points.begin() + i));
		std::string right = Encode(CodePoints(points.begin() + i, points.end()));
		if ((left.size() > 1 || left == "a" || left == "I")
			&& right.size() > 1 && IsCorrect(left) && IsCorrect(right)) {
			result.push_back(left + " " + right);
			break;
		}
	}

	return result;
}


// #pragma mark - Tokenizing


namespace {

enum CharKind {
	kLetter,		// Latin letter
	kForeign,		// letter of another script: the word is not checked
	kDigit,
	kApostrophe,
	kOther
};


CharKind
KindOf(unsigned codePoint)
{
	if ((codePoint >= 'a' && codePoint <= 'z') || (codePoint >= 'A' && codePoint <= 'Z'))
		return kLetter;
	if (codePoint >= '0' && codePoint <= '9')
		return kDigit;
	if (codePoint == '\'' || codePoint == 0x2019)
		return kApostrophe;
	if (codePoint < 0xC0)
		return kOther;
	if (codePoint == 0xD7 || codePoint == 0xF7)
		return kOther;
	if (codePoint <= 0x24F)
		return kLetter;
	// Punctuation, symbols, arrows, CJK punctuation, emoji, ...
	if ((codePoint >= 0x2000 && codePoint <= 0x2BFF)
		|| (codePoint >= 0x3000 && codePoint <= 0x303F)
		|| (codePoint >= 0xFE00 && codePoint <= 0xFE0F)
		|| (codePoint >= 0xFF00 && codePoint <= 0xFF0F) || codePoint >= 0x1F000) {
		return kOther;
	}
	return kForeign;
}


bool
IsSpaceByte(char c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f'
		|| c == '\v';
}


// Chunks that are code, paths or addresses rather than prose.
bool
SkipChunk(const std::string& chunk)
{
	if (chunk.find("://") != std::string::npos)
		return true;
	if (chunk.compare(0, 4, "www.") == 0)
		return true;
	return chunk.find_first_of("@/\\_=#<>|{}~^") != std::string::npos;
}


void
CheckChunk(const Dictionary& dictionary, const std::string& text, size_t begin,
	size_t end, std::vector<Range>& out)
{
	if (SkipChunk(text.substr(begin, end - begin)))
		return;

	// Decode with byte offsets.
	struct Item {
		unsigned	codePoint;
		size_t		offset;
		size_t		length;
		CharKind	kind;
	};
	std::vector<Item> items;
	size_t i = begin;
	while (i < end) {
		unsigned char c = static_cast<unsigned char>(text[i]);
		size_t length = c >= 0xF0 ? 4 : (c >= 0xE0 ? 3 : (c >= 0xC0 ? 2 : 1));
		if (i + length > end)
			length = 1;
		Item item;
		item.offset = i;
		item.length = length;
		item.codePoint = Decode(text.substr(i, length))[0];
		item.kind = KindOf(item.codePoint);
		items.push_back(item);
		i += length;
	}

	size_t k = 0;
	while (k < items.size()) {
		if (items[k].kind != kLetter) {
			k++;
			continue;
		}

		size_t first = k;
		size_t last = k;	// last letter of the word
		while (last + 1 < items.size()) {
			CharKind next = items[last + 1].kind;
			if (next == kLetter) {
				last++;
			} else if (next == kApostrophe && last + 2 < items.size()
				&& items[last + 2].kind == kLetter) {
				last += 2;
			} else
				break;
		}
		k = last + 1;

		// Letters mixed with digits or other scripts: not prose.
		bool attached = (first > 0 && (items[first - 1].kind == kDigit
				|| items[first - 1].kind == kForeign))
			|| (last + 1 < items.size() && (items[last + 1].kind == kDigit
				|| items[last + 1].kind == kForeign));
		if (attached || last == first)
			continue;

		size_t wordBegin = items[first].offset;
		size_t wordEnd = items[last].offset + items[last].length;
		std::string word = text.substr(wordBegin, wordEnd - wordBegin);

		CaseClass caseClass = Classify(Decode(word));
		if (caseClass == kAllCaps || caseClass == kMixed)
			continue;

		if (!dictionary.IsCorrect(word)) {
			Range range;
			range.begin = wordBegin;
			range.end = wordEnd;
			out.push_back(range);
		}
	}
}


}	// namespace


std::vector<Range>
FindMisspellings(const Dictionary& dictionary, const std::string& rawText,
	bool markdown)
{
	std::string masked;
	if (markdown)
		masked = MaskMarkdownCode(rawText);
	const std::string& text = markdown ? masked : rawText;

	std::vector<Range> out;
	size_t i = 0;
	while (i < text.size()) {
		if (IsSpaceByte(text[i])) {
			i++;
			continue;
		}
		size_t start = i;
		while (i < text.size() && !IsSpaceByte(text[i]))
			i++;
		CheckChunk(dictionary, text, start, i, out);
	}
	return out;
}


std::string
MaskMarkdownCode(const std::string& text)
{
	std::string out = text;
	size_t size = text.size();
	size_t lineStart = 0;
	bool inFence = false;
	char fenceChar = 0;

	while (lineStart <= size) {
		size_t lineEnd = text.find('\n', lineStart);
		if (lineEnd == std::string::npos)
			lineEnd = size;

		size_t first = lineStart;
		size_t indent = 0;
		while (first < lineEnd && text[first] == ' ' && indent < 4) {
			first++;
			indent++;
		}
		bool isFence = first + 2 < lineEnd && (text[first] == '`' || text[first] == '~')
			&& text[first + 1] == text[first] && text[first + 2] == text[first]
			&& indent < 4;

		if (inFence) {
			for (size_t k = lineStart; k < lineEnd; k++)
				out[k] = ' ';
			if (isFence && text[first] == fenceChar)
				inFence = false;
		} else if (isFence) {
			inFence = true;
			fenceChar = text[first];
			for (size_t k = lineStart; k < lineEnd; k++)
				out[k] = ' ';
		} else {
			// Inline code and link targets within the line.
			size_t k = lineStart;
			while (k < lineEnd) {
				if (text[k] == '`') {
					size_t run = 1;
					while (k + run < lineEnd && text[k + run] == '`')
						run++;
					size_t j = k + run;
					size_t close = std::string::npos;
					while (j < lineEnd) {
						if (text[j] != '`') {
							j++;
							continue;
						}
						size_t closing = 1;
						while (j + closing < lineEnd && text[j + closing] == '`')
							closing++;
						if (closing == run) {
							close = j;
							break;
						}
						j += closing;
					}
					if (close != std::string::npos) {
						for (size_t i = k; i < close + run; i++)
							out[i] = ' ';
						k = close + run;
					} else
						k += run;
				} else if (text[k] == ']' && k + 1 < lineEnd
					&& text[k + 1] == '(') {
					size_t close = text.find(')', k + 2);
					if (close != std::string::npos && close < lineEnd) {
						for (size_t i = k + 1; i <= close; i++)
							out[i] = ' ';
						k = close + 1;
					} else
						k++;
				} else
					k++;
			}
		}

		lineStart = lineEnd + 1;
	}
	return out;
}


}	// namespace spell
