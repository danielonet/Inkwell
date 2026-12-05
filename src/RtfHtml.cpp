/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "RtfHtml.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>


namespace rtf {

namespace {

// Superscript and subscript are drawn smaller than their stored size.
const double kScriptScale = 0.65;

// A tab is an empty picture whose width the page sets: unlike a span around a
// tab character, it survives WebKit's editing commands.
const char* const kTab = "<img class=\"t\" alt=\"&#9;\" src=\"data:image/gif;"
	"base64,R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7\">";


std::string
Number(double value)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%.4f", value);
	// Trim trailing zeros; never depends on the locale's decimal comma.
	for (char* c = buffer; *c != '\0'; c++) {
		if (*c == ',')
			*c = '.';
	}
	std::string text(buffer);
	if (text.find('.') != std::string::npos) {
		while (text[text.size() - 1] == '0')
			text.erase(text.size() - 1);
		if (text[text.size() - 1] == '.')
			text.erase(text.size() - 1);
	}
	return text;
}


std::string
Points(int twips)
{
	return Number(twips / 20.0) + "pt";
}


std::string
Color(int color)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "#%06x", color & 0xFFFFFF);
	return buffer;
}


std::string
Escape(const std::string& text)
{
	std::string out;
	for (size_t i = 0; i < text.size(); i++) {
		switch (text[i]) {
			case '&':
				out += "&amp;";
				break;
			case '<':
				out += "&lt;";
				break;
			case '>':
				out += "&gt;";
				break;
			case '"':
				out += "&quot;";
				break;
			default:
				out += text[i];
		}
	}
	return out;
}


const char* const kBase64
	= "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";


std::string
Base64(const std::string& data)
{
	std::string out;
	for (size_t i = 0; i < data.size(); i += 3) {
		size_t left = data.size() - i;
		unsigned value = static_cast<unsigned char>(data[i]) << 16;
		if (left > 1)
			value |= static_cast<unsigned char>(data[i + 1]) << 8;
		if (left > 2)
			value |= static_cast<unsigned char>(data[i + 2]);
		out += kBase64[(value >> 18) & 63];
		out += kBase64[(value >> 12) & 63];
		out += left > 1 ? kBase64[(value >> 6) & 63] : '=';
		out += left > 2 ? kBase64[value & 63] : '=';
	}
	return out;
}


std::string
FromBase64(const std::string& text)
{
	std::string out;
	unsigned value = 0;
	int bits = 0;
	for (size_t i = 0; i < text.size(); i++) {
		const char* found = text[i] != '\0' ? strchr(kBase64, text[i]) : NULL;
		if (found == NULL)
			continue;
		value = (value << 6) | static_cast<unsigned>(found - kBase64);
		bits += 6;
		if (bits >= 8) {
			bits -= 8;
			out += static_cast<char>((value >> bits) & 255);
		}
	}
	return out;
}


// #pragma mark - to HTML


std::string
Lower(const std::string& text)
{
	std::string out = text;
	for (size_t i = 0; i < out.size(); i++)
		out[i] = static_cast<char>(tolower(static_cast<unsigned char>(out[i])));
	return out;
}


// CSS font list for a font of the document. Normally the document's font comes
// first. A missing one goes after the generic family instead, where it only
// records the name for FromHtml().
std::string
FontList(const Document& document, int index,
	const std::set<std::string>* installed)
{
	if (index < 0 || static_cast<size_t>(index) >= document.fonts.size())
		return std::string();
	const Font& font = document.fonts[index];
	std::string name;
	for (size_t i = 0; i < font.name.size(); i++) {
		if (strchr("'\"\\;,<>&", font.name[i]) == NULL)
			name += font.name[i];
	}

	static const char* const kSerif[] = {"Liberation Serif", "Noto Serif"};
	static const char* const kSans[] = {"Liberation Sans", "Noto Sans"};
	static const char* const kMono[] = {"Liberation Mono", "Noto Sans Mono"};
	const char* const* similar = font.family == kRoman ? kSerif
		: font.family == kModern ? kMono : kSans;
	const char* generic = font.family == kRoman ? "serif"
		: font.family == kModern ? "monospace" : "sans-serif";

	bool missing = installed != NULL && !name.empty()
		&& installed->count(Lower(name)) == 0;
	std::string list;
	if (!name.empty() && !missing)
		list = "'" + name + "', ";
	for (int i = 0; i < 2; i++) {
		if (installed == NULL || installed->count(Lower(similar[i])) != 0)
			list += std::string("'") + similar[i] + "', ";
	}
	list += generic;
	if (missing)
		list += ", '" + name + "'";
	return list;
}


std::string
SpanStyle(const Document& document, const CharFormat& format,
	const CharFormat& mark, const std::set<std::string>* installed)
{
	std::string style;
	if (format.font != mark.font) {
		std::string fonts = FontList(document, format.font, installed);
		if (!fonts.empty())
			style += "font-family: " + fonts + "; ";
	}
	if (format.script != kBaseline) {
		style += "font-size: " + Number(format.size / 2.0 * kScriptScale)
			+ "pt; vertical-align: "
			+ (format.script == kSuperscript ? "super" : "sub") + "; ";
	} else if (format.size != mark.size)
		style += "font-size: " + Number(format.size / 2.0) + "pt; ";
	if (format.bold)
		style += "font-weight: bold; ";
	if (format.italic)
		style += "font-style: italic; ";
	if (format.underline && format.strike)
		style += "text-decoration: underline line-through; ";
	else if (format.underline)
		style += "text-decoration: underline; ";
	else if (format.strike)
		style += "text-decoration: line-through; ";
	if (format.caps)
		style += "text-transform: uppercase; ";
	if (format.smallCaps)
		style += "font-variant: small-caps; ";
	if (format.color >= 0)
		style += "color: " + Color(format.color) + "; ";
	if (format.highlight >= 0)
		style += "background-color: " + Color(format.highlight) + "; ";
	if (!style.empty())
		style.erase(style.size() - 1);
	return style;
}


void
AppendPicture(std::string& out, const Picture& picture)
{
	std::string size = "width: " + Points(picture.width) + "; height: "
		+ Points(picture.height) + ";";
	if (picture.mime.empty()) {
		out += "<img class=\"object\" alt=\"[picture]\" data-rtf=\""
			+ Base64(picture.data) + "\" style=\"" + size + "\">";
	} else {
		out += "<img src=\"data:" + picture.mime + ";base64,"
			+ Base64(picture.data) + "\" style=\"" + size + "\">";
	}
}


void
AppendSpanContent(std::string& out, const std::string& text)
{
	std::string plain;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '\t') {
			out += Escape(plain) + kTab;
			plain.clear();
		} else if (text[i] == '\n') {
			out += Escape(plain) + "<br>";
			plain.clear();
		} else
			plain += text[i];
	}
	out += Escape(plain);
}


void
AppendParagraph(std::string& out, const Document& document,
	const Paragraph& paragraph, const std::set<std::string>* installed)
{
	const ParaFormat& format = paragraph.format;
	const CharFormat& mark = paragraph.mark;

	out += format.pageBreakBefore ? "<div class=\"p pb\"" : "<div class=\"p\"";
	if (!format.tabs.empty()) {
		out += " data-tabs=\"";
		for (size_t i = 0; i < format.tabs.size(); i++) {
			char buffer[24];
			snprintf(buffer, sizeof(buffer), i > 0 ? " %d" : "%d", format.tabs[i]);
			out += buffer;
		}
		out += "\"";
	}
	if (format.lineSpacing != 0)
		out += " data-sl=\"" + Number(format.lineSpacing) + "\"";

	std::string style;
	std::string fonts = FontList(document, mark.font, installed);
	if (!fonts.empty())
		style += "font-family: " + fonts + "; ";
	style += "font-size: " + Number(mark.size / 2.0) + "pt; ";
	if (format.align == kCenter)
		style += "text-align: center; ";
	else if (format.align == kRight)
		style += "text-align: right; ";
	else if (format.align == kJustify)
		style += "text-align: justify; ";
	if (format.left != 0)
		style += "margin-left: " + Points(format.left) + "; ";
	if (format.right != 0)
		style += "margin-right: " + Points(format.right) + "; ";
	if (format.first != 0)
		style += "text-indent: " + Points(format.first) + "; ";
	if (format.before != 0)
		style += "margin-top: " + Points(format.before) + "; ";
	if (format.after != 0)
		style += "margin-bottom: " + Points(format.after) + "; ";
	if (format.lineSpacing != 0)
		style += "line-height: " + Number(format.lineSpacing / 240.0 * 1.2) + "; ";
	style.erase(style.size() - 1);
	out += " style=\"" + Escape(style) + "\">";

	std::string content;
	std::string link;
	bool endsWithBreak = false;
	for (size_t i = 0; i < paragraph.spans.size(); i++) {
		const Span& span = paragraph.spans[i];
		if (span.format.link != link) {
			if (!link.empty())
				content += "</a>";
			link = span.format.link;
			if (!link.empty())
				content += "<a href=\"" + Escape(link) + "\">";
		}
		std::string spanStyle = SpanStyle(document, span.format, mark,
			installed);
		if (!spanStyle.empty()) {
			content += "<span style=\"" + Escape(spanStyle) + "\"";
			if (span.format.script != kBaseline) {
				content += " data-size=\"" + Number(span.format.size / 2.0)
					+ "\"";
			}
			content += ">";
		}
		if (span.picture >= 0) {
			if (static_cast<size_t>(span.picture) < document.pictures.size())
				AppendPicture(content, document.pictures[span.picture]);
			endsWithBreak = false;
		} else if (!span.text.empty()) {
			AppendSpanContent(content, span.text);
			endsWithBreak = span.text[span.text.size() - 1] == '\n';
		}
		if (!spanStyle.empty())
			content += "</span>";
	}
	if (!link.empty())
		content += "</a>";

	// An empty block has no height, and a trailing <br> is not shown.
	if (content.empty() || endsWithBreak)
		content += "<br>";
	out += content + "</div>";
}


void
AppendTable(std::string& out, const Document& document, const Block& block,
	const std::set<std::string>* installed)
{
	out += "<table data-left=\"" + Number(block.rows[0].left) + "\"";
	if (block.rows[0].left != 0)
		out += " style=\"margin-left: " + Points(block.rows[0].left) + ";\"";
	out += "><tbody>";
	for (size_t k = 0; k < block.rows.size(); k++) {
		const Row& row = block.rows[k];
		out += "<tr data-left=\"" + Number(row.left) + "\">";
		int edge = row.left;
		for (size_t column = 0; column < row.cells.size(); column++) {
			const Cell& cell = row.cells[column];
			out += "<td data-right=\"" + Number(cell.right)
				+ "\" data-borders=\"" + Number(cell.borders) + "\"";
			std::string style = "width: " + Points(cell.right - edge) + ";";
			edge = cell.right;
			if ((cell.borders & kTop) != 0)
				style += " border-top: 1px solid;";
			if ((cell.borders & kLeftSide) != 0)
				style += " border-left: 1px solid;";
			if ((cell.borders & kBottom) != 0)
				style += " border-bottom: 1px solid;";
			if ((cell.borders & kRightSide) != 0)
				style += " border-right: 1px solid;";
			if (cell.shading >= 0) {
				style += " background-color: " + Color(cell.shading) + ";";
				out += " data-shading=\"" + Color(cell.shading) + "\"";
			}
			out += " style=\"" + style + "\">";
			if (cell.paragraphs.empty())
				AppendParagraph(out, document, Paragraph(), installed);
			for (size_t j = 0; j < cell.paragraphs.size(); j++)
				AppendParagraph(out, document, cell.paragraphs[j], installed);
			out += "</td>";
		}
		out += "</tr>";
	}
	out += "</tbody></table>";
}


// #pragma mark - from HTML


typedef std::map<std::string, std::string> Attributes;


std::string
Trim(const std::string& text)
{
	size_t begin = text.find_first_not_of(" \t\r\n");
	if (begin == std::string::npos)
		return std::string();
	size_t end = text.find_last_not_of(" \t\r\n");
	return text.substr(begin, end - begin + 1);
}


std::string
Decode(const std::string& text)
{
	std::string out;
	size_t i = 0;
	while (i < text.size()) {
		if (text[i] != '&') {
			out += text[i++];
			continue;
		}
		size_t end = text.find(';', i + 1);
		if (end == std::string::npos || end - i > 10) {
			out += text[i++];
			continue;
		}
		std::string name = text.substr(i + 1, end - i - 1);
		if (name == "amp")
			out += '&';
		else if (name == "lt")
			out += '<';
		else if (name == "gt")
			out += '>';
		else if (name == "quot")
			out += '"';
		else if (name == "apos")
			out += '\'';
		else if (name == "nbsp")
			AppendUtf8(out, 0xA0);
		else if (name.size() > 1 && name[0] == '#') {
			bool hex = name[1] == 'x' || name[1] == 'X';
			AppendUtf8(out, static_cast<unsigned>(strtoul(name.c_str() + (hex ? 2 : 1),
				NULL, hex ? 16 : 10)));
		} else {
			out += text[i++];
			continue;
		}
		i = end + 1;
	}
	return out;
}


// The declarations of a style attribute.
Attributes
Declarations(const std::string& style)
{
	Attributes result;
	size_t begin = 0;
	char quote = 0;
	for (size_t i = 0; i <= style.size(); i++) {
		if (i < style.size()) {
			char c = style[i];
			if (quote != 0) {
				if (c == quote)
					quote = 0;
				continue;
			}
			if (c == '\'' || c == '"') {
				quote = c;
				continue;
			}
			if (c != ';')
				continue;
		}
		std::string declaration = style.substr(begin, i - begin);
		begin = i + 1;
		size_t colon = declaration.find(':');
		if (colon == std::string::npos)
			continue;
		result[Lower(Trim(declaration.substr(0, colon)))]
			= Trim(declaration.substr(colon + 1));
	}
	return result;
}


// "#rrggbb", "#rgb", "rgb(r, g, b)" or "rgba(...)"; -1 for anything else.
int
ParseColor(const std::string& value)
{
	std::string color = Lower(Trim(value));
	if (!color.empty() && color[0] == '#') {
		long number = strtol(color.c_str() + 1, NULL, 16);
		if (color.size() == 7)
			return static_cast<int>(number);
		if (color.size() == 4) {
			return static_cast<int>(((number >> 8) & 15) * 0x110000
				+ ((number >> 4) & 15) * 0x1100 + (number & 15) * 0x11);
		}
		return -1;
	}
	if (color.compare(0, 3, "rgb") != 0)
		return -1;
	size_t at = color.find('(');
	if (at == std::string::npos)
		return -1;
	double part[4] = {0, 0, 0, 1};
	const char* c = color.c_str() + at + 1;
	for (int i = 0; i < 4; i++) {
		char* end;
		double number = strtod(c, &end);
		if (end == c)
			break;
		part[i] = number;
		c = end;
		while (*c == ',' || *c == ' ' || *c == '/')
			c++;
	}
	if (part[3] <= 0)
		return -1;
	return (static_cast<int>(part[0]) << 16) | (static_cast<int>(part[1]) << 8)
		| static_cast<int>(part[2]);
}


// A CSS length in points. False for keywords and relative units.
bool
ParseLength(const std::string& value, double& points)
{
	const char* c = value.c_str();
	char* end;
	double number = strtod(c, &end);
	if (end == c)
		return false;
	std::string unit = Lower(Trim(end));
	if (unit == "pt" || (unit.empty() && number == 0))
		points = number;
	else if (unit == "px")
		points = number * 0.75;
	else if (unit == "in")
		points = number * 72;
	else
		return false;
	return true;
}


int
Twips(const std::string& value, int fallback)
{
	double points;
	if (!ParseLength(value, points))
		return fallback;
	return static_cast<int>(floor(points * 20 + 0.5));
}


struct Element {
	Element()
		:
		block(false),
		pageBreak(false)
	{
	}

	std::string	name;
	CharFormat	format;
	ParaFormat	paragraph;
	CharFormat	mark;		// of paragraphs started inside this element
	bool		block;
	bool		pageBreak;	// not used up yet
};


class HtmlReader {
public:
	HtmlReader(const Document& base, int textColor, int paperColor)
		:
		fTextColor(textColor),
		fPaperColor(paperColor),
		fOpen(false),
		fTableDepth(0),
		fDocument(base)
	{
		fDocument.blocks.clear();
		fDocument.pictures.clear();

		Element root;
		root.format.font = base.defaultFont;
		root.mark = root.format;
		root.block = true;
		fStack.push_back(root);
	}

	Document Read(const std::string& html);

private:
	void _Tag(const std::string& tag);
	void _Open(const std::string& name, const Attributes& attributes);
	void _Close(const std::string& name);
	void _Style(Element& element, const Attributes& attributes);
	void _Text(const std::string& text);
	void _Append(const std::string& text);
	void _Image(const Attributes& attributes);
	void _Start();
	void _Flush();
	int _Font(const std::string& list);

private:
	int						fTextColor;
	int						fPaperColor;
	std::vector<Element>	fStack;
	Paragraph				fParagraph;
	bool					fOpen;		// a paragraph is being filled
	int						fTableDepth;
	Block					fTable;
	Document				fDocument;
};


Document
HtmlReader::Read(const std::string& html)
{
	size_t i = 0;
	while (i < html.size()) {
		if (html[i] == '<' && i + 1 < html.size()
			&& (isalpha(static_cast<unsigned char>(html[i + 1])) || html[i + 1] == '/'
				|| html[i + 1] == '!')) {
			if (html.compare(i, 4, "<!--") == 0) {
				size_t end = html.find("-->", i + 4);
				i = end == std::string::npos ? html.size() : end + 3;
				continue;
			}
			// The tag ends at the first '>' outside quotes.
			size_t end = i + 1;
			char quote = 0;
			for (; end < html.size(); end++) {
				if (quote != 0) {
					if (html[end] == quote)
						quote = 0;
				} else if (html[end] == '"' || html[end] == '\'') {
					quote = html[end];
				} else if (html[end] == '>')
					break;
			}
			_Tag(html.substr(i + 1, end - i - 1));
			i = end + 1;
			continue;
		}
		size_t end = html.find('<', i + 1);
		if (end == std::string::npos)
			end = html.size();
		_Text(Decode(html.substr(i, end - i)));
		i = end;
	}
	_Flush();
	return fDocument;
}


void
HtmlReader::_Tag(const std::string& tag)
{
	size_t i = 0;
	bool closing = !tag.empty() && tag[0] == '/';
	if (closing)
		i++;
	size_t begin = i;
	while (i < tag.size() && isalnum(static_cast<unsigned char>(tag[i])))
		i++;
	std::string name = Lower(tag.substr(begin, i - begin));
	if (name.empty())
		return;
	if (closing) {
		_Close(name);
		return;
	}

	Attributes attributes;
	while (i < tag.size()) {
		while (i < tag.size() && (isspace(static_cast<unsigned char>(tag[i]))
				|| tag[i] == '/'))
			i++;
		begin = i;
		while (i < tag.size() && !isspace(static_cast<unsigned char>(tag[i]))
			&& tag[i] != '=' && tag[i] != '/')
			i++;
		std::string key = Lower(tag.substr(begin, i - begin));
		std::string value;
		if (i < tag.size() && tag[i] == '=') {
			i++;
			if (i < tag.size() && (tag[i] == '"' || tag[i] == '\'')) {
				char quote = tag[i++];
				size_t end = tag.find(quote, i);
				if (end == std::string::npos)
					end = tag.size();
				value = tag.substr(i, end - i);
				i = end + 1;
			} else {
				begin = i;
				while (i < tag.size() && !isspace(static_cast<unsigned char>(tag[i])))
					i++;
				value = tag.substr(begin, i - begin);
			}
		}
		if (!key.empty())
			attributes[key] = Decode(value);
	}
	_Open(name, attributes);
}


bool
IsBlockName(const std::string& name)
{
	static const char* const kNames[] = {
		"div", "p", "h1", "h2", "h3", "h4", "h5", "h6", "li", "ul", "ol",
		"blockquote", "pre", "center", "table", "tbody", "thead", "tfoot",
		"tr", "td", "th", NULL
	};
	for (int i = 0; kNames[i] != NULL; i++) {
		if (name == kNames[i])
			return true;
	}
	return false;
}


void
HtmlReader::_Open(const std::string& name, const Attributes& attributes)
{
	if (name == "br") {
		_Append("\n");
		return;
	}
	if (name == "img") {
		_Image(attributes);
		return;
	}
	if (name == "meta" || name == "col" || name == "input" || name == "hr"
		|| name == "wbr") {
		return;
	}

	Element element = fStack.back();
	element.name = name;
	element.block = IsBlockName(name);
	element.pageBreak = false;
	if (element.block)
		_Flush();

	Attributes::const_iterator found;
	if (name == "b" || name == "strong" || name == "th") {
		element.format.bold = true;
	} else if (name == "i" || name == "em") {
		element.format.italic = true;
	} else if (name == "u") {
		element.format.underline = true;
	} else if (name == "s" || name == "strike" || name == "del") {
		element.format.strike = true;
	} else if (name == "sup") {
		element.format.script = kSuperscript;
	} else if (name == "sub") {
		element.format.script = kSubscript;
	} else if (name == "a") {
		found = attributes.find("href");
		if (found != attributes.end())
			element.format.link = found->second;
	} else if (name == "font") {
		found = attributes.find("color");
		if (found != attributes.end()) {
			int color = ParseColor(found->second);
			element.format.color = color == fTextColor ? -1 : color;
		}
		found = attributes.find("face");
		if (found != attributes.end())
			element.format.font = _Font(found->second);
	}

	_Style(element, attributes);
	if (element.block)
		element.mark = element.format;

	if (name == "table") {
		if (fTableDepth++ == 0)
			fTable = Block();
	} else if (name == "tr" && fTableDepth == 1) {
		Row row;
		found = attributes.find("data-left");
		if (found != attributes.end())
			row.left = atoi(found->second.c_str());
		fTable.rows.push_back(row);
	} else if ((name == "td" || name == "th") && fTableDepth == 1) {
		if (fTable.rows.empty())
			fTable.rows.push_back(Row());
		Row& row = fTable.rows.back();
		Cell cell;
		int edge = row.cells.empty() ? row.left : row.cells.back().right;
		cell.right = edge + 1440;
		found = attributes.find("data-right");
		if (found != attributes.end() && atoi(found->second.c_str()) > edge)
			cell.right = atoi(found->second.c_str());
		found = attributes.find("data-borders");
		if (found != attributes.end())
			cell.borders = atoi(found->second.c_str());
		found = attributes.find("data-shading");
		if (found != attributes.end())
			cell.shading = ParseColor(found->second);
		row.cells.push_back(cell);
	}

	fStack.push_back(element);
}


void
HtmlReader::_Close(const std::string& name)
{
	size_t at = fStack.size();
	while (at > 1 && fStack[at - 1].name != name)
		at--;
	if (at <= 1)
		return;		// nothing to close

	while (fStack.size() >= at) {
		const Element& element = fStack.back();
		if (element.block)
			_Flush();
		std::string closed = element.name;
		fStack.pop_back();

		if (closed == "table" && fTableDepth > 0 && --fTableDepth == 0) {
			// Rows left without cells by editing are dropped.
			Block table;
			for (size_t i = 0; i < fTable.rows.size(); i++) {
				if (!fTable.rows[i].cells.empty())
					table.rows.push_back(fTable.rows[i]);
			}
			if (table.IsTable())
				fDocument.blocks.push_back(table);
			fTable = Block();
		}
	}
}


void
HtmlReader::_Style(Element& element, const Attributes& attributes)
{
	CharFormat& format = element.format;
	ParaFormat& paragraph = element.paragraph;
	Attributes::const_iterator found;

	if (element.block) {
		found = attributes.find("class");
		if (found != attributes.end()
			&& (" " + found->second + " ").find(" pb ") != std::string::npos) {
			element.pageBreak = true;
		}
		found = attributes.find("data-tabs");
		if (found != attributes.end()) {
			paragraph.tabs.clear();
			const char* c = found->second.c_str();
			char* end;
			for (long position = strtol(c, &end, 10); end != c;
					position = strtol(c, &end, 10)) {
				paragraph.tabs.push_back(static_cast<int>(position));
				c = end;
			}
		}
		found = attributes.find("data-sl");
		if (found != attributes.end())
			paragraph.lineSpacing = atoi(found->second.c_str());
		found = attributes.find("align");
		if (found != attributes.end()) {
			std::string value = Lower(found->second);
			paragraph.align = value == "center" ? kCenter
				: value == "right" ? kRight
				: value == "justify" ? kJustify : kLeft;
		}
	}

	found = attributes.find("style");
	if (found == attributes.end())
		return;
	Attributes style = Declarations(found->second);

	for (Attributes::const_iterator declaration = style.begin(); declaration != style.end();
			++declaration) {
		const std::string& key = declaration->first;
		std::string value = Lower(declaration->second);

		if (key == "font-weight") {
			format.bold = value == "bold" || value == "bolder"
				|| atoi(value.c_str()) >= 600;
		} else if (key == "font-style") {
			format.italic = value == "italic" || value == "oblique";
		} else if (key == "text-decoration"
			|| key == "text-decoration-line") {
			format.underline = value.find("underline") != std::string::npos;
			format.strike = value.find("line-through") != std::string::npos;
		} else if (key == "text-transform") {
			format.caps = value == "uppercase";
		} else if (key == "font-variant" || key == "font-variant-caps") {
			format.smallCaps = value.find("small-caps") != std::string::npos;
		} else if (key == "vertical-align" && !element.block) {
			if (value == "super")
				format.script = kSuperscript;
			else if (value == "sub")
				format.script = kSubscript;
			else if (value == "baseline")
				format.script = kBaseline;
		} else if (key == "color") {
			int color = ParseColor(declaration->second);
			format.color = color == fTextColor ? -1 : color;
		} else if (key == "background-color" && element.name != "td") {
			int color = ParseColor(declaration->second);
			format.highlight = color == fPaperColor ? -1 : color;
		} else if (key == "font-family") {
			format.font = _Font(declaration->second);
		} else if (element.block && key == "text-align") {
			paragraph.align = value.find("center") != std::string::npos
				? kCenter : value.find("right") != std::string::npos
				? kRight : value == "justify" ? kJustify : kLeft;
		} else if (element.block && element.name != "table"
			&& element.name != "td") {
			if (key == "margin-left")
				paragraph.left = Twips(declaration->second, paragraph.left);
			else if (key == "margin-right")
				paragraph.right = Twips(declaration->second, paragraph.right);
			else if (key == "text-indent")
				paragraph.first = Twips(declaration->second, paragraph.first);
			else if (key == "margin-top")
				paragraph.before = Twips(declaration->second, paragraph.before);
			else if (key == "margin-bottom")
				paragraph.after = Twips(declaration->second, paragraph.after);
		}
	}

	// The size last: it depends on whether this is super- or subscript.
	Attributes::const_iterator size = style.find("font-size");
	Attributes::const_iterator stored = attributes.find("data-size");
	double points;
	if (stored != attributes.end() && format.script != kBaseline) {
		format.size = static_cast<int>(floor(atof(stored->second.c_str()) * 2 + 0.5));
	} else if (size != style.end() && ParseLength(size->second, points)
		&& points > 0) {
		if (style.find("vertical-align") != style.end()
			&& format.script != kBaseline) {
			points /= kScriptScale;
		}
		format.size = static_cast<int>(floor(points * 2 + 0.5));
	}
}


int
HtmlReader::_Font(const std::string& list)
{
	std::vector<std::string> names;
	size_t begin = 0;
	while (begin <= list.size()) {
		size_t end = list.find(',', begin);
		if (end == std::string::npos)
			end = list.size();
		names.push_back(Trim(list.substr(begin, end - begin)));
		begin = end + 1;
	}
	// See FontList(): a name after the generic family is the document's.
	std::string name = names[0];
	for (size_t i = 0; i + 1 < names.size(); i++) {
		std::string generic = Lower(names[i]);
		if (generic == "serif" || generic == "sans-serif"
			|| generic == "monospace") {
			name = names.back();
		}
	}
	if (name.size() >= 2 && (name[0] == '\'' || name[0] == '"'))
		name = name.substr(1, name.size() - 2);
	std::string lower = Lower(name);
	// A generic family alone is the page's own default.
	if (name.empty() || lower == "serif" || lower == "sans-serif"
		|| lower == "monospace") {
		return fDocument.defaultFont;
	}

	for (size_t i = 0; i < fDocument.fonts.size(); i++) {
		if (Lower(fDocument.fonts[i].name) == lower)
			return static_cast<int>(i);
	}

	// The fallbacks of FontList() stand for a font without a name.
	std::string all = Lower(list);
	Font font;
	font.name = name;
	if (all.find("monospace") != std::string::npos)
		font.family = kModern;
	else if (all.find("sans-serif") != std::string::npos)
		font.family = kSwiss;
	else if (all.find("serif") != std::string::npos)
		font.family = kRoman;
	fDocument.fonts.push_back(font);
	return static_cast<int>(fDocument.fonts.size()) - 1;
}


void
HtmlReader::_Text(const std::string& text)
{
	std::string clean;
	for (size_t i = 0; i < text.size(); i++) {
		// Zero width space: an editing aid, not content.
		if (text.compare(i, 3, "\xE2\x80\x8B") == 0) {
			i += 2;
			continue;
		}
		if (text[i] != '\r')
			clean += text[i];
	}
	if (clean.empty())
		return;
	// Layout between blocks is not text.
	if (!fOpen && clean.find_first_not_of(" \n\t") == std::string::npos
		&& clean.find('\n') != std::string::npos) {
		return;
	}
	_Append(clean);
}


void
HtmlReader::_Start()
{
	if (fOpen)
		return;
	fOpen = true;
	fParagraph = Paragraph();
	for (size_t i = fStack.size(); i-- > 0;) {
		if (!fStack[i].block)
			continue;
		fParagraph.format = fStack[i].paragraph;
		fParagraph.mark.font = fStack[i].mark.font;
		fParagraph.mark.size = fStack[i].mark.size;
		if (fStack[i].pageBreak) {
			fParagraph.format.pageBreakBefore = true;
			fStack[i].pageBreak = false;
		}
		break;
	}
}


void
HtmlReader::_Append(const std::string& text)
{
	_Start();
	Span span;
	span.format = fStack.back().format;
	span.text = text;
	if (!fParagraph.spans.empty() && fParagraph.spans.back().picture < 0
		&& fParagraph.spans.back().format == span.format) {
		fParagraph.spans.back().text += text;
	} else
		fParagraph.spans.push_back(span);
}


void
HtmlReader::_Image(const Attributes& attributes)
{
	Attributes::const_iterator found = attributes.find("class");
	if (found != attributes.end() && found->second == "t") {
		_Append("\t");
		return;
	}

	Picture picture;
	found = attributes.find("data-rtf");
	if (found != attributes.end()) {
		picture.data = FromBase64(found->second);
	} else {
		found = attributes.find("src");
		if (found == attributes.end()
			|| found->second.compare(0, 5, "data:") != 0) {
			return;
		}
		size_t semicolon = found->second.find(";base64,");
		if (semicolon == std::string::npos)
			return;
		picture.mime = found->second.substr(5, semicolon - 5);
		if (picture.mime != "image/png" && picture.mime != "image/jpeg")
			return;
		picture.data = FromBase64(found->second.substr(semicolon + 8));
	}
	if (picture.data.empty())
		return;

	found = attributes.find("style");
	if (found != attributes.end()) {
		Attributes style = Declarations(found->second);
		picture.width = Twips(style["width"], 0);
		picture.height = Twips(style["height"], 0);
	}

	_Start();
	Span span;
	span.format = fStack.back().format;
	span.picture = static_cast<int>(fDocument.pictures.size());
	fDocument.pictures.push_back(picture);
	fParagraph.spans.push_back(span);
}


void
HtmlReader::_Flush()
{
	if (!fOpen)
		return;
	fOpen = false;

	// The last <br> of a block only holds the line open.
	if (!fParagraph.spans.empty() && fParagraph.spans.back().picture < 0) {
		std::string& text = fParagraph.spans.back().text;
		if (!text.empty() && text[text.size() - 1] == '\n')
			text.erase(text.size() - 1);
		if (text.empty())
			fParagraph.spans.pop_back();
	}

	if (fTableDepth > 0) {
		if (!fTable.rows.empty() && !fTable.rows.back().cells.empty()) {
			fTable.rows.back().cells.back().paragraphs.push_back(fParagraph);
			return;
		}
	}
	Block block;
	block.paragraph = fParagraph;
	fDocument.blocks.push_back(block);
}


}	// namespace


std::string
ToHtml(const Document& document, const std::set<std::string>* installed)
{
	std::string out;
	for (size_t i = 0; i < document.blocks.size(); i++) {
		const Block& block = document.blocks[i];
		if (block.IsTable())
			AppendTable(out, document, block, installed);
		else
			AppendParagraph(out, document, block.paragraph, installed);
	}
	if (document.blocks.empty()) {
		Paragraph empty;
		empty.mark.font = document.defaultFont;
		AppendParagraph(out, document, empty, installed);
	}
	return out;
}


Document
FromHtml(const std::string& html, const Document& base, int textColor,
	int paperColor)
{
	HtmlReader reader(base, textColor, paperColor);
	return reader.Read(html);
}


}	// namespace rtf
