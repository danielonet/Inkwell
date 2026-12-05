/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "MarkdownHtml.h"

#include <ctype.h>
#include <string.h>

#include "md4c-html.h"


namespace markdown {

namespace {

// The tags that may appear in the preview, each with its allowed attributes
// (between spaces). Everything md4c writes itself must be here too.
struct Tag {
	const char*	name;
	const char*	attributes;
};

const Tag kTags[] = {
	{"a", " href title "}, {"abbr", " title "}, {"b", ""},
	{"blockquote", ""}, {"br", ""}, {"center", ""}, {"code", " class "},
	{"del", ""}, {"details", " open "}, {"div", " align "}, {"em", ""},
	{"h1", " align "}, {"h2", " align "}, {"h3", " align "},
	{"h4", " align "}, {"h5", " align "}, {"h6", " align "}, {"hr", ""},
	{"i", ""}, {"img", " src alt title width height align "},
	{"input", " type class checked disabled "}, {"ins", ""}, {"kbd", ""},
	{"li", " class "}, {"mark", ""}, {"ol", " start "}, {"p", " align "},
	{"pre", ""}, {"s", ""}, {"small", ""}, {"span", ""}, {"strike", ""},
	{"strong", ""}, {"sub", ""}, {"summary", ""}, {"sup", ""},
	{"table", " align "}, {"tbody", ""}, {"td", " align colspan rowspan "},
	{"tfoot", ""}, {"th", " align colspan rowspan "}, {"thead", ""},
	{"tr", " align "}, {"u", ""}, {"ul", ""}
};


bool
IsSpace(char c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}


// A tag or attribute name at `at`, in lower case.
std::string
Name(const std::string& html, size_t& at)
{
	std::string name;
	if (at >= html.size() || !isalpha(static_cast<unsigned char>(html[at])))
		return name;
	while (at < html.size() && (isalnum(static_cast<unsigned char>(html[at]))
			|| strchr("-_:.", html[at]) != NULL) && html[at] != '\0') {
		name += static_cast<char>(tolower(static_cast<unsigned char>(html[at++])));
	}
	return name;
}


void
SkipSpace(const std::string& html, size_t& at)
{
	while (at < html.size() && IsSpace(html[at]))
		at++;
}


// Entities in the value are left for the browser to decode.
std::string
Quoted(const std::string& value)
{
	std::string result = "\"";
	for (size_t i = 0; i < value.size(); i++) {
		if (value[i] == '"')
			result += "&quot;";
		else if (value[i] == '<')
			result += "&lt;";
		else if (value[i] == '>')
			result += "&gt;";
		else
			result += value[i];
	}
	return result + '"';
}


// Reads the tag starting at html[at] == '<'. If it is allowed, appends a clean
// copy of it to `out`, moves `at` past it and returns true.
bool
CopyTag(const std::string& html, size_t& at, std::string& out)
{
	size_t i = at + 1;
	bool closing = i < html.size() && html[i] == '/';
	if (closing)
		i++;
	std::string name = Name(html, i);

	// Only the <img> inside is wanted.
	bool dropped = name == "picture" || name == "source";
	const Tag* tag = NULL;
	for (size_t k = 0; k < sizeof(kTags) / sizeof(kTags[0]); k++) {
		if (name == kTags[k].name)
			tag = &kTags[k];
	}
	if (tag == NULL && !dropped)
		return false;

	std::string clean = (closing ? "</" : "<") + name;
	bool checkbox = false;
	bool disabled = false;
	for (;;) {
		size_t before = i;
		SkipSpace(html, i);
		if (i >= html.size())
			return false;
		if (html[i] == '>')
			break;
		if (html[i] == '/' && i + 1 < html.size() && html[i + 1] == '>') {
			i++;
			break;
		}
		if (closing || i == before)
			return false;
		std::string attribute = Name(html, i);
		if (attribute.empty())
			return false;

		std::string value;
		bool hasValue = false;
		size_t equals = i;
		SkipSpace(html, equals);
		if (equals < html.size() && html[equals] == '=') {
			hasValue = true;
			i = equals + 1;
			SkipSpace(html, i);
			if (i >= html.size())
				return false;
			if (html[i] == '"' || html[i] == '\'') {
				size_t end = html.find(html[i], i + 1);
				if (end == std::string::npos)
					return false;
				value = html.substr(i + 1, end - i - 1);
				i = end + 1;
			} else {
				size_t start = i;
				while (i < html.size() && !IsSpace(html[i])
					&& strchr("\"'=<>`", html[i]) == NULL) {
					i++;
				}
				if (i == start)
					return false;
				value = html.substr(start, i - start);
			}
		}

		if (tag == NULL || std::string(tag->attributes).find(
				' ' + attribute + ' ') == std::string::npos) {
			continue;
		}
		checkbox = checkbox || (attribute == "type" && value == "checkbox");
		disabled = disabled || attribute == "disabled";
		clean += ' ' + attribute;
		if (hasValue)
			clean += '=' + Quoted(value);
	}

	// The only form control is the box of a task list, which can't be clicked.
	if (name == "input") {
		if (closing || !checkbox)
			return false;
		if (!disabled)
			clean += " disabled";
	}
	if (!dropped)
		out += clean + '>';
	at = i + 1;
	return true;
}


// Rebuilds md4c's output so that no markup from the document gets through
// except the tags above. md4c escapes '<' everywhere else.
std::string
Filter(const std::string& html)
{
	std::string out;
	out.reserve(html.size());
	size_t at = 0;
	while (at < html.size()) {
		if (html[at] != '<') {
			out += html[at++];
			continue;
		}
		if (html.compare(at, 4, "<!--") == 0) {
			size_t end = html.find("-->", at + 2);
			if (end != std::string::npos) {
				at = end + 3;
				continue;
			}
		}
		if (!CopyTag(html, at, out)) {
			out += "&lt;";
			at++;
		}
	}
	return out;
}


}	// namespace

static void
Append(const MD_CHAR* text, MD_SIZE size, void* output)
{
	static_cast<std::string*>(output)->append(text, size);
}


std::string
ToHtml(const char* source, size_t length)
{
	std::string html;
	if (md_html(source, static_cast<MD_SIZE>(length), &Append, &html,
			MD_DIALECT_GITHUB,
			MD_HTML_FLAG_SKIP_UTF8_BOM) != 0) {
		return "<p>The preview could not be created.</p>";
	}
	return Filter(html);
}


}	// namespace markdown
