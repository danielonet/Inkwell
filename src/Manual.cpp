/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "Manual.h"

#include <ctype.h>
#include <stdio.h>

#include "FileType.h"
#include "HelpTopics.h"
#include "Highlight.h"
#include "MarkdownHtml.h"
#include "Tidy.h"


namespace manual {

namespace {

// The general pages, in reading order; each is <name>.md in the sources.
const char* const kPages[] = {
	"getting-started", "files-and-folders", "markdown", "rich-text",
	"plain-text", "code-and-data", "spelling", "themes", "shortcuts",
	"limitations", "reporting"
};

const char* const kTypeSource = "file-types.md";
const char* const kCopied[] = {"style.css", "search.js"};


struct Page {
	std::string	file;
	std::string	title;
	std::string	body;		// an HTML fragment
};


std::string
Escape(const std::string& text)
{
	std::string result;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '&')
			result += "&amp;";
		else if (text[i] == '<')
			result += "&lt;";
		else if (text[i] == '>')
			result += "&gt;";
		else if (text[i] == '"')
			result += "&quot;";
		else
			result += text[i];
	}
	return result;
}


std::string
ToHtml(const std::string& source)
{
	return markdown::ToHtml(source.data(), source.size());
}


std::string
Capitalized(std::string text)
{
	if (!text.empty())
		text[0] = static_cast<char>(toupper(static_cast<unsigned char>(text[0])));
	return text;
}


std::string
Color(uint32_t color)
{
	char text[8];
	snprintf(text, sizeof(text), "#%06X", static_cast<unsigned>(color & 0xFFFFFF));
	return text;
}


// The program's icons, drawn again as vectors.
std::string
Icon(FileType type)
{
	const FileTypeInfo& info = InfoFor(type);
	std::string ink = Color(TextColorOn(info.color));
	std::string svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 40 32\""
		" width=\"40\" height=\"32\">";
	if (info.shape == ICON_PAGE || info.shape == ICON_LINES) {
		svg += "<path d=\"M9 2h16l7 7v21H9z\" fill=\"" + Color(info.color)
			+ "\" stroke=\"#6B6F76\"/><path d=\"M25 2v7h7\" fill=\"none\""
			" stroke=\"#6B6F76\"/>";
		if (info.shape == ICON_LINES) {
			svg += "<path d=\"M13 14h15M13 19h15M13 24h10\" stroke=\"#6B6F76\""
				" stroke-width=\"2\"/>";
		}
		return svg + "</svg>\n";
	}

	svg += "<rect x=\"1\" y=\"3\" width=\"38\" height=\"26\" rx=\"5\" fill=\""
		+ Color(info.color) + "\" stroke=\"#808080\" stroke-opacity=\"0.6\"/>";
	std::string line = " stroke=\"" + ink + "\" stroke-width=\"2\" fill=\"none\"/>";
	switch (info.shape) {
		case ICON_GEAR:
			svg += "<circle cx=\"20\" cy=\"16\" r=\"5\"" + line
				+ "<path d=\"M20 7v4M20 21v4M11 16h4M25 16h4M14 10l3 3M23 19l3 3"
				"M26 10l-3 3M17 19l-3 3\"" + line;
			break;
		case ICON_GRID:
			svg += "<path d=\"M10 9h20v14H10zM10 16h20M17 9v14M24 9v14\"" + line;
			break;
		case ICON_DATABASE:
			svg += "<ellipse cx=\"20\" cy=\"10\" rx=\"8\" ry=\"3\"" + line
				+ "<path d=\"M12 10v12c0 4 16 4 16 0V10M12 16c0 4 16 4 16 0\"" + line;
			break;
		case ICON_PICTURE:
			svg += "<path d=\"M10 23l7-9 5 6 3-3 5 6z\" fill=\"" + ink
				+ "\"/><circle cx=\"26\" cy=\"11\" r=\"2.5\" fill=\"" + ink + "\"/>";
			break;
		case ICON_ARCHIVE:
			svg += "<path d=\"M11 9h18v5H11zM13 14v10h14V14M17 18h6\"" + line;
			break;
		default:
			svg += "<text x=\"20\" y=\"21\" text-anchor=\"middle\""
				" font-family=\"sans-serif\" font-weight=\"bold\" font-size=\"13\""
				" fill=\"" + ink + "\">" + Escape(info.label) + "</text>";
			break;
	}
	return svg + "</svg>\n";
}


std::string
IconTag(FileType type)
{
	return std::string("<img class=\"icon\" src=\"icons/") + help::TypeSlug(type)
		+ ".svg\" alt=\"" + Escape(help::TypeTitle(type)) + " icon\">";
}


// The "## slug" sections of the file types' source.
Files
Sections(const std::string& source)
{
	Files sections;
	std::string name;
	size_t at = 0;
	while (at < source.size()) {
		size_t end = source.find('\n', at);
		end = end == std::string::npos ? source.size() : end + 1;
		std::string line = source.substr(at, end - at);
		at = end;
		if (line.compare(0, 3, "## ") == 0) {
			name = line.substr(3, line.find_last_not_of(" \r\n") - 2);
			sections[name] = "";
		} else if (!name.empty())
			sections[name] += line;
	}
	return sections;
}


std::string
Row(const char* what, const char* answer)
{
	return std::string("<tr><th>") + what + "</th><td>" + answer + "</td></tr>\n";
}


std::string
YesNo(const char* what, bool yes)
{
	return Row(what, yes ? "yes" : "no");
}


// What the code itself says about a type.
std::string
Facts(FileType type)
{
	bool binary = type == FILE_PDF || type == FILE_PICTURE || type == FILE_ARCHIVE;
	const char* opens = "as text in the editor";
	if (binary)
		opens = "after a warning, read-only";
	else if (type == FILE_MARKDOWN)
		opens = "in the editor, with a live preview";
	else if (type == FILE_RTF)
		opens = "as a formatted page";

	// Rich text has its toolbar instead of the layout commands on the tab.
	bool plain = !binary && type != FILE_RTF;
	std::string html = "<table class=\"facts\">\n" + Row("Opens", opens);
	html += YesNo("Reading mode", HasReadingMode(type));
	html += YesNo("Syntax colors", plain && CanHighlight(type));
	html += YesNo("Prettify", plain && tidy::CanPrettify(type));
	html += YesNo("Indent with tabs", plain && tidy::CanIndentWithTabs(type));
	html += YesNo("Indent with spaces", plain && tidy::CanIndentWithSpaces(type));
	html += YesNo("Indentation warnings", plain && tidy::ChecksIndentation(type));
	return html + "</table>\n";
}


Page
TypePageFor(FileType type, const Files& sections, std::vector<std::string>& problems)
{
	Page page;
	page.file = help::TypePage(type);
	page.title = Capitalized(help::TypeTitle(type)) + " files";

	std::string names;
	std::vector<std::string> patterns = NamesOfType(type);
	for (size_t i = 0; i < patterns.size(); i++)
		names += (i > 0 ? ", " : "") + ("<code>" + Escape(patterns[i]) + "</code>");
	if (names.empty())
		names = "found by contents or by the <code>BEOS:TYPE</code> attribute";

	page.body = "<h1>" + IconTag(type) + " " + Escape(page.title) + "</h1>\n"
		+ "<p>Names: " + names + "</p>\n" + Facts(type);

	Files::const_iterator section = sections.find(help::TypeSlug(type));
	if (section == sections.end()
		|| section->second.find("Not supported") == std::string::npos) {
		problems.push_back(std::string(kTypeSource) + ": no section with \"Not supported\" for "
			+ help::TypeSlug(type));
	} else
		page.body += ToHtml(section->second);
	return page;
}


// The first "# " line of a page's source.
std::string
Title(const std::string& source)
{
	if (source.compare(0, 2, "# ") != 0)
		return "";
	return source.substr(2, source.find_first_of("\r\n") - 2);
}


std::string
Document(const Page& page, const std::vector<Page>& general)
{
	std::string html = "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n"
		"<meta charset=\"utf-8\">\n<title>" + Escape(page.title)
		+ " - Inkwell manual</title>\n<link rel=\"stylesheet\" href=\"style.css\">\n"
		"</head>\n<body>\n<header><a href=\"index.html\">"
		"<img src=\"images/inkwell.png\" alt=\"Inkwell\" width=\"32\" height=\"32\">"
		" Inkwell manual</a></header>\n<nav>\n";
	for (size_t i = 0; i < general.size(); i++) {
		html += "<a href=\"" + general[i].file + "\">" + Escape(general[i].title)
			+ "</a>\n";
	}
	html += "<a href=\"index.html#types\">File types</a>\n</nav>\n<main>\n" + page.body
		+ "</main>\n";
	if (page.file == "index.html") {
		html += "<script src=\"search-index.js\"></script>\n"
			"<script src=\"search.js\"></script>\n";
	}
	return html + "</body>\n</html>\n";
}


// The words of a page, without its markup.
std::string
PlainText(const std::string& html)
{
	std::string text;
	bool tag = false;
	for (size_t i = 0; i < html.size(); i++) {
		char c = html[i];
		if (c == '<') {
			tag = true;
			c = ' ';
		} else if (c == '>') {
			tag = false;
			continue;
		} else if (tag)
			continue;
		if (c == '\n' || c == '\t' || c == '\r')
			c = ' ';
		if (c == ' ' && (text.empty() || text[text.size() - 1] == ' '))
			continue;
		text += c;
	}

	const char* const kEntities[][2] = {{"&lt;", "<"}, {"&gt;", ">"},
		{"&quot;", "\""}, {"&amp;", "&"}};
	for (int i = 0; i < 4; i++) {
		const std::string entity = kEntities[i][0];
		for (size_t at = text.find(entity); at != std::string::npos;
				at = text.find(entity, at + 1)) {
			text.replace(at, entity.size(), kEntities[i][1]);
		}
	}
	return text;
}


// A JavaScript string. A page opened from disk may not fetch a data file, but
// it may load a script.
std::string
Quoted(const std::string& text)
{
	std::string result = "\"";
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '"' || text[i] == '\\')
			result += '\\';
		if (text[i] == '<')
			result += "\\u003c";
		else if (static_cast<unsigned char>(text[i]) < 32)
			result += ' ';
		else
			result += text[i];
	}
	return result + '"';
}


// The value of `attribute` in the tag from `begin` to `end`.
std::string
Attribute(const std::string& html, size_t begin, size_t end, const char* attribute)
{
	std::string start = std::string(" ") + attribute + "=\"";
	size_t at = html.find(start, begin);
	if (at == std::string::npos || at > end)
		return "";
	at += start.size();
	return html.substr(at, html.find('"', at) - at);
}


void
CheckReferences(const Page& page, const Files& files,
	const std::set<std::string>& pictures, std::vector<std::string>& problems)
{
	const std::string& html = page.body;
	for (size_t at = html.find('<'); at != std::string::npos; at = html.find('<', at + 1)) {
		size_t end = html.find('>', at);
		bool image = html.compare(at, 5, "<img ") == 0;
		if (!image && html.compare(at, 3, "<a ") != 0)
			continue;

		std::string target = Attribute(html, at, end, image ? "src" : "href");
		if (image && Attribute(html, at, end, "alt").empty())
			problems.push_back(page.file + ": picture without a description: " + target);
		if (target.find(':') != std::string::npos)
			continue;
		target = target.substr(0, target.find('#'));
		bool found = target.empty() || files.count(target) > 0
			|| (target.compare(0, 7, "images/") == 0
				&& pictures.count(target.substr(7)) > 0);
		if (!found)
			problems.push_back(page.file + ": nothing at " + target);
	}
}


}	// namespace


Files
Build(const Files& sources, const std::set<std::string>& pictures,
	std::vector<std::string>& problems)
{
	Files files;
	for (size_t i = 0; i < sizeof(kCopied) / sizeof(kCopied[0]); i++) {
		Files::const_iterator source = sources.find(kCopied[i]);
		if (source == sources.end())
			problems.push_back(std::string("missing ") + kCopied[i]);
		else
			files[kCopied[i]] = source->second;
	}

	std::vector<Page> general;
	std::vector<std::string> names(1, "index");
	names.insert(names.end(), kPages, kPages + sizeof(kPages) / sizeof(kPages[0]));
	for (size_t i = 0; i < names.size(); i++) {
		Files::const_iterator source = sources.find(names[i] + ".md");
		if (source == sources.end() || Title(source->second).empty()) {
			problems.push_back("missing page or \"# title\": " + names[i] + ".md");
			continue;
		}
		Page page = {names[i] + ".html", Title(source->second), ToHtml(source->second)};
		general.push_back(page);
	}

	Files::const_iterator typeSource = sources.find(kTypeSource);
	Files sections;
	if (typeSource != sources.end())
		sections = Sections(typeSource->second);

	// The index ends in a grid of all types.
	std::vector<Page> pages;
	std::string grid = "<h2 id=\"types\">File types</h2>\n<ul class=\"types\">\n";
	for (int i = 0; i < FILE_TYPE_COUNT; i++) {
		FileType type = static_cast<FileType>(i);
		pages.push_back(TypePageFor(type, sections, problems));
		files[std::string("icons/") + help::TypeSlug(type) + ".svg"] = Icon(type);
		grid += "<li><a href=\"" + help::TypePage(type) + "\">" + IconTag(type) + " "
			+ Escape(Capitalized(help::TypeTitle(type))) + "</a></li>\n";
	}
	grid += "</ul>\n";
	for (size_t i = 0; i < general.size(); i++) {
		if (general[i].file != "index.html")
			continue;
		general[i].body = "<p><input id=\"search\" type=\"search\" "
			"placeholder=\"Search the manual\" aria-label=\"Search the manual\"></p>\n"
			"<ul id=\"results\"></ul>\n" + general[i].body + grid;
	}
	pages.insert(pages.begin(), general.begin(), general.end());

	std::string index = "var kSearchIndex = [\n";
	for (size_t i = 0; i < pages.size(); i++) {
		files[pages[i].file] = Document(pages[i], general);
		// The index page would match nearly every search.
		if (pages[i].file != "index.html") {
			index += "{\"page\":" + Quoted(pages[i].file) + ",\"title\":"
				+ Quoted(pages[i].title) + ",\"text\":"
				+ Quoted(PlainText(pages[i].body)) + "},\n";
		}
	}
	files["search-index.js"] = index + "];\n";

	for (size_t i = 0; i < pages.size(); i++)
		CheckReferences(pages[i], files, pictures, problems);
	return files;
}


}	// namespace manual
