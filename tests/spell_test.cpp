#include <stdio.h>

#include <fstream>
#include <sstream>

// Unit tests for the spell checker, using the bundled en_US dictionary.
// Run from the tests directory: make -C tests test
#include "../src/Spell.h"

using namespace spell;

static int sFailures = 0;

#define CHECK(cond) \
	do { \
		if (!(cond)) { \
			printf("FAIL line %d: %s\n", __LINE__, #cond); \
			sFailures++; \
		} \
	} while (0)

static std::string
ReadFile(const char* path)
{
	std::ifstream in(path, std::ios::binary);
	std::stringstream buffer;
	buffer << in.rdbuf();
	return buffer.str();
}


static bool
Contains(const std::vector<std::string>& words, const char* word)
{
	for (size_t i = 0; i < words.size(); i++) {
		if (words[i] == word)
			return true;
	}
	return false;
}


// The misspelled words found in `text`, space separated.
static std::string
Misspelled(const Dictionary& dictionary, const std::string& text, bool markdown = false)
{
	std::vector<Range> ranges = FindMisspellings(dictionary, text, markdown);
	std::string out;
	for (size_t i = 0; i < ranges.size(); i++) {
		if (i > 0)
			out += ' ';
		out += text.substr(ranges[i].begin, ranges[i].end - ranges[i].begin);
	}
	return out;
}


int
main()
{
	Dictionary dictionary;
	CHECK(dictionary.Load(ReadFile("../dictionaries/en_US.aff"),
		ReadFile("../dictionaries/en_US.dic")));

	// Plain words, capitalization.
	CHECK(dictionary.IsCorrect("hello"));
	CHECK(dictionary.IsCorrect("Hello"));
	CHECK(dictionary.IsCorrect("HELLO"));
	CHECK(dictionary.IsCorrect("Paris"));
	CHECK(!dictionary.IsCorrect("paris"));
	CHECK(!dictionary.IsCorrect("wrold"));
	CHECK(!dictionary.IsCorrect("teh"));
	CHECK(!dictionary.IsCorrect("colour"));
	CHECK(dictionary.IsCorrect("color"));

	// Suffix and prefix rules, cross product.
	CHECK(dictionary.IsCorrect("walked"));
	CHECK(dictionary.IsCorrect("running"));
	CHECK(dictionary.IsCorrect("happier"));
	CHECK(dictionary.IsCorrect("unhappy"));
	CHECK(dictionary.IsCorrect("reworked"));
	CHECK(dictionary.IsCorrect("dog's"));
	CHECK(dictionary.IsCorrect("dogs"));
	CHECK(dictionary.IsCorrect("flies"));
	CHECK(!dictionary.IsCorrect("walkded"));
	CHECK(dictionary.IsCorrect("don\xE2\x80\x99t"));	// curly apostrophe (ICONV)
	CHECK(dictionary.IsCorrect("don't"));

	// Only valid in compounds (1th etc. are skipped anyway as numbers).
	CHECK(!dictionary.IsCorrect("th"));

	// Suggestions.
	CHECK(Contains(dictionary.Suggest("teh"), "the"));
	CHECK(Contains(dictionary.Suggest("helo"), "hello"));
	CHECK(Contains(dictionary.Suggest("recieve"), "receive"));
	CHECK(Contains(dictionary.Suggest("Wrold"), "World"));
	CHECK(Contains(dictionary.Suggest("TEH"), "THE"));
	CHECK(Contains(dictionary.Suggest("alot"), "a lot"));
	CHECK(dictionary.Suggest("hello").empty() || !Contains(dictionary.Suggest("hello"), "hello"));

	// Personal words.
	CHECK(!dictionary.IsCorrect("Zorblax"));
	dictionary.AddWord("Zorblax");
	CHECK(dictionary.IsCorrect("Zorblax"));
	CHECK(!dictionary.IsCorrect("zorblax"));		// capitalized entry: exact case only
	dictionary.AddWord("flibbertigibbet");
	CHECK(dictionary.IsCorrect("Flibbertigibbet") && dictionary.IsCorrect("flibbertigibbet"));
	CHECK(!dictionary.IsCorrect("zorblaxx"));

	// Tokenizing: what is and is not checked.
	CHECK(Misspelled(dictionary, "Hello wrold, this is fine.") == "wrold");
	CHECK(Misspelled(dictionary, "It's the dog's bone; \"quoted\" (teh) end.") == "teh");
	CHECK(Misspelled(dictionary, "abc123 x2 3rd 21st 100% HTML iPhone NASA") == "");
	CHECK(Misspelled(dictionary, "see https://exmple.org/foo and me@exmple.com or "
		"/usr/lcal/bin or snake_cse") == "");
	CHECK(Misspelled(dictionary, "well-known wrld-class") == "wrld");
	// Other scripts are not judged; accented Latin words are (this dictionary
	// spells "cafe" without the accent).
	CHECK(Misspelled(dictionary, "and \xCE\xB1\xCE\xB2\xCE\xB3 fine") == "");
	CHECK(Misspelled(dictionary, "caf\xC3\xA9 fine") == "caf\xC3\xA9");
	CHECK(Misspelled(dictionary, "a b I x") == "");
	{
		std::string text = "one tww three";
		std::vector<Range> r = FindMisspellings(dictionary, text, false);
		CHECK(r.size() == 1 && r[0].begin == 4 && r[0].end == 7);
	}
	{
		// Byte offsets with multi-byte characters before the word.
		std::string text = "\xE2\x80\x9C" "teh";
		std::vector<Range> r = FindMisspellings(dictionary, text, false);
		CHECK(r.size() == 1 && r[0].begin == 3 && r[0].end == 6);
	}

	// Markdown: code and link targets are not prose.
	CHECK(Misspelled(dictionary, "Use `teh` here and teh there", true) == "teh");
	CHECK(Misspelled(dictionary, "```\nteh code\n```\nafter teh", true) == "teh");
	CHECK(Misspelled(dictionary, "[good link](othr.md) text", true) == "");
	CHECK(Misspelled(dictionary, "[wrng link](x.md)", true) == "wrng");
	CHECK(Misspelled(dictionary, "`teh`", false) == "teh");
	CHECK(MaskMarkdownCode("a `b` c").size() == 7);

	if (sFailures == 0)
		printf("All spell tests passed.\n");
	return sFailures == 0 ? 0 : 1;
}
