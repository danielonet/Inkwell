/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */

#include "MarkdownRender.h"

#include <ctype.h>

#include <algorithm>


namespace markdown {

namespace {

const size_t kNone = (size_t)-1;


class Builder {
public:
	void Add(const std::string& text, const Style& style)
	{
		if (text.empty())
			return;
		if (fDoc.runs.empty() || !(fDoc.runs.back().style == style)) {
			Run run;
			run.offset = fDoc.text.size();
			run.style = style;
			fDoc.runs.push_back(run);
		}
		fDoc.text += text;
	}

	int AddUrl(const std::string& url)
	{
		fDoc.urls.push_back(url);
		return (int)fDoc.urls.size() - 1;
	}

	bool Empty() const { return fDoc.text.empty(); }
	Document& Doc() { return fDoc; }

private:
	Document fDoc;
};


bool
IsWordChar(char c)
{
	// Bytes >= 0x80 are parts of multi-byte UTF-8 letters: treat as word chars.
	return isalnum((unsigned char)c) || (unsigned char)c >= 0x80;
}


bool
IsSpace(char c)
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}


std::string
Trim(const std::string& s)
{
	size_t b = 0;
	size_t e = s.size();
	while (b < e && IsSpace(s[b]))
		b++;
	while (e > b && IsSpace(s[e - 1]))
		e--;
	return s.substr(b, e - b);
}


// Finds the closing delimiter run (exactly `n` copies of `c`) for emphasis.
size_t
FindClosing(const std::string& s, size_t from, size_t end, char c, size_t n)
{
	size_t j = from;
	while (j < end) {
		if (s[j] == '\\') {
			j += 2;
			continue;
		}
		if (s[j] != c) {
			j++;
			continue;
		}
		size_t m = 1;
		while (j + m < end && s[j + m] == c)
			m++;
		if (m == n && j > from && !IsSpace(s[j - 1])
			&& (c == '*' || j + m >= end || !IsWordChar(s[j + m]))) {
			return j;
		}
		j += m;
	}
	return kNone;
}


// Finds the ']' that matches the '[' at `open`, or kNone.
size_t
FindBracketEnd(const std::string& s, size_t open, size_t end)
{
	int depth = 0;
	for (size_t j = open; j < end; j++) {
		if (s[j] == '\\') {
			j++;
		} else if (s[j] == '[') {
			depth++;
		} else if (s[j] == ']') {
			if (--depth == 0)
				return j;
		}
	}
	return kNone;
}


// Finds the ')' that matches the '(' at `open`, or kNone.
size_t
FindParenEnd(const std::string& s, size_t open, size_t end)
{
	int depth = 0;
	for (size_t j = open; j < end; j++) {
		if (s[j] == '\\') {
			j++;
		} else if (s[j] == '(') {
			depth++;
		} else if (s[j] == ')') {
			if (--depth == 0)
				return j;
		}
	}
	return kNone;
}


// "(url)" contents: drop an optional title ("url \"title\"") and <> wrapping.
std::string
LinkTarget(const std::string& raw)
{
	std::string url = Trim(raw);
	if (!url.empty() && url[0] == '<') {
		size_t close = url.find('>');
		if (close != std::string::npos)
			return url.substr(1, close - 1);
	}
	size_t space = url.find(' ');
	if (space != std::string::npos)
		url = url.substr(0, space);
	return url;
}


// <scheme:rest> or <user@host>.
bool
IsAutolink(const std::string& t)
{
	if (t.empty() || t.find(' ') != std::string::npos)
		return false;
	size_t colon = t.find(':');
	if (colon != std::string::npos && colon >= 2 && colon + 1 < t.size()) {
		for (size_t i = 0; i < colon; i++) {
			if (!isalnum((unsigned char)t[i]) && t[i] != '+' && t[i] != '.'
				&& t[i] != '-') {
				return false;
			}
		}
		return isalpha((unsigned char)t[0]) != 0;
	}
	size_t at = t.find('@');
	return at != std::string::npos && at > 0 && at + 1 < t.size();
}


void
ParseInline(const std::string& s, size_t begin, size_t end, const Style& style,
	Builder& out)
{
	std::string literal;
	size_t i = begin;

	while (i < end) {
		char c = s[i];

		if (c == '\\' && i + 1 < end && ispunct((unsigned char)s[i + 1])) {
			literal += s[i + 1];
			i += 2;
			continue;
		}

		if (c == '`') {
			size_t n = 1;
			while (i + n < end && s[i + n] == '`')
				n++;

			size_t j = i + n;
			bool found = false;
			while (j < end) {
				if (s[j] != '`') {
					j++;
					continue;
				}
				size_t m = 1;
				while (j + m < end && s[j + m] == '`')
					m++;
				if (m == n) {
					found = true;
					break;
				}
				j += m;
			}

			if (found) {
				out.Add(literal, style);
				literal.clear();
				std::string code = s.substr(i + n, j - (i + n));
				if (code.size() >= 2 && code[0] == ' '
					&& code[code.size() - 1] == ' ') {
					code = code.substr(1, code.size() - 2);
				}
				Style codeStyle = style;
				codeStyle.code = true;
				out.Add(code, codeStyle);
				i = j + n;
			} else {
				literal.append(n, '`');
				i += n;
			}
			continue;
		}

		if (c == '*' || c == '_') {
			size_t run = 1;
			while (i + run < end && s[i + run] == c)
				run++;

			bool canOpen = run <= 3 && i + run < end && !IsSpace(s[i + run])
				&& (c == '*' || i == begin || !IsWordChar(s[i - 1]));
			size_t close = canOpen ? FindClosing(s, i + run, end, c, run)
				: kNone;

			if (close != kNone) {
				out.Add(literal, style);
				literal.clear();
				Style inner = style;
				if (run == 1) {
					inner.italic = true;
				} else if (run == 2) {
					inner.bold = true;
				} else {
					inner.italic = true;
					inner.bold = true;
				}
				ParseInline(s, i + run, close, inner, out);
				i = close + run;
			} else {
				literal.append(run, c);
				i += run;
			}
			continue;
		}

		if (c == '<') {
			size_t close = s.find('>', i + 1);
			if (close != std::string::npos && close < end
				&& IsAutolink(s.substr(i + 1, close - i - 1))) {
				out.Add(literal, style);
				literal.clear();
				std::string url = s.substr(i + 1, close - i - 1);
				Style inner = style;
				inner.link = true;
				inner.url = out.AddUrl(url);
				out.Add(url, inner);
				i = close + 1;
				continue;
			}
		}

		if (c == '[' || (c == '!' && i + 1 < end && s[i + 1] == '[')) {
			bool image = c == '!';
			size_t open = image ? i + 1 : i;
			size_t closeBracket = FindBracketEnd(s, open, end);
			if (closeBracket != kNone && closeBracket + 1 < end
				&& s[closeBracket + 1] == '(') {
				size_t closeParen = FindParenEnd(s, closeBracket + 1, end);
				if (closeParen != kNone) {
					out.Add(literal, style);
					literal.clear();
					Style inner = style;
					if (image) {
						inner.italic = true;
					} else {
						std::string url = LinkTarget(s.substr(closeBracket + 2,
							closeParen - (closeBracket + 2)));
						inner.link = true;
						if (!url.empty())
							inner.url = out.AddUrl(url);
					}
					ParseInline(s, open + 1, closeBracket, inner, out);
					i = closeParen + 1;
					continue;
				}
			}
		}

		literal += c;
		i++;
	}

	out.Add(literal, style);
}


enum BlockKind {
	kNoBlock,
	kParagraph,
	kHeading,
	kList,
	kQuote,
	kCode,
	kRule,
	kTable
};


class BlockParser {
public:
	BlockParser(Builder& out)
		:
		fOut(out),
		fPrevious(kNoBlock),
		fInFence(false),
		fFenceChar(0),
		fFenceLength(0)
	{
	}

	void Line(const std::string& rawLine);
	bool InFence() const { return fInFence; }
	void Table(const std::vector<std::vector<std::string> >& rows,
		size_t maxWidth);
	void Finish() { _FlushParagraph(); }

private:
	void _BlockStart(BlockKind kind);
	void _FlushParagraph();
	bool _IsRule(const std::string& line) const;

	Builder&	fOut;
	BlockKind	fPrevious;
	std::string	fParagraph;
	bool		fInFence;
	char		fFenceChar;
	size_t		fFenceLength;
};


// Blocks are separated by a blank line, except consecutive list items and
// consecutive quote lines.
void
BlockParser::_BlockStart(BlockKind kind)
{
	bool joined = kind == fPrevious && (kind == kList || kind == kQuote
		|| kind == kCode);
	if (!fOut.Empty() && !joined)
		fOut.Add("\n", Style());
	fPrevious = kind;
}


void
BlockParser::_FlushParagraph()
{
	if (fParagraph.empty())
		return;
	_BlockStart(kParagraph);
	ParseInline(fParagraph, 0, fParagraph.size(), Style(), fOut);
	fOut.Add("\n", Style());
	fParagraph.clear();
}


bool
BlockParser::_IsRule(const std::string& line) const
{
	char marker = 0;
	size_t count = 0;
	for (size_t i = 0; i < line.size(); i++) {
		if (line[i] == ' ')
			continue;
		if (line[i] != '-' && line[i] != '*' && line[i] != '_')
			return false;
		if (marker != 0 && line[i] != marker)
			return false;
		marker = line[i];
		count++;
	}
	return count >= 3;
}


void
BlockParser::Line(const std::string& rawLine)
{
	// Expand leading tabs, drop a trailing CR.
	std::string line;
	size_t pos = 0;
	while (pos < rawLine.size() && (rawLine[pos] == '\t' || rawLine[pos] == ' ')) {
		line += rawLine[pos] == '\t' ? "    " : " ";
		pos++;
	}
	line += rawLine.substr(pos);
	if (!line.empty() && line[line.size() - 1] == '\r')
		line.erase(line.size() - 1);

	if (fInFence) {
		std::string t = Trim(line);
		size_t n = 0;
		while (n < t.size() && t[n] == fFenceChar)
			n++;
		if (n >= fFenceLength && n == t.size()) {
			fInFence = false;
			return;
		}
		Style code;
		code.code = true;
		fOut.Add(line + "\n", code);
		return;
	}

	size_t indent = 0;
	while (indent < line.size() && line[indent] == ' ')
		indent++;
	std::string body = line.substr(indent);

	if (Trim(body).empty()) {
		_FlushParagraph();
		return;
	}

	// Fenced code block start.
	if (indent < 4 && body.size() >= 3
		&& (body[0] == '`' || body[0] == '~')) {
		size_t n = 0;
		while (n < body.size() && body[n] == body[0])
			n++;
		if (n >= 3) {
			_FlushParagraph();
			_BlockStart(kCode);
			fInFence = true;
			fFenceChar = body[0];
			fFenceLength = n;
			return;
		}
	}

	// Heading.
	if (indent < 4 && body[0] == '#') {
		size_t level = 0;
		while (level < body.size() && body[level] == '#')
			level++;
		if (level <= 6 && (level == body.size() || body[level] == ' ')) {
			_FlushParagraph();
			std::string text = Trim(body.substr(level));
			// Closing hashes: "## Title ##".
			size_t e = text.size();
			while (e > 0 && text[e - 1] == '#')
				e--;
			if (e == 0 || text[e - 1] == ' ')
				text = Trim(text.substr(0, e));
			_BlockStart(kHeading);
			Style style;
			style.heading = (int)level;
			ParseInline(text, 0, text.size(), style, fOut);
			fOut.Add("\n", style);
			return;
		}
	}

	// Horizontal rule (before lists: "* * *" and "- - -").
	if (indent < 4 && _IsRule(body)) {
		_FlushParagraph();
		_BlockStart(kRule);
		Style style;
		style.quote = true;
		fOut.Add("\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80"
			"\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80\xE2\x94\x80"
			"\xE2\x94\x80\xE2\x94\x80\n", style);
		return;
	}

	// Block quote; each further ">" indents one more step.
	if (indent < 4 && body[0] == '>') {
		_FlushParagraph();
		size_t level = 0;
		size_t at = 0;
		while (at < body.size() && body[at] == '>') {
			level++;
			at++;
			if (at < body.size() && body[at] == ' ')
				at++;
		}
		if (level > 6)
			level = 6;
		std::string text = body.substr(at);
		_BlockStart(kQuote);
		Style style;
		style.quote = true;
		fOut.Add(std::string((level - 1) * 4, ' '), style);
		ParseInline(text, 0, text.size(), style, fOut);
		fOut.Add("\n", style);
		return;
	}

	// List item.
	{
		std::string marker;
		size_t contentStart = 0;
		if (body.size() >= 2 && (body[0] == '-' || body[0] == '*'
				|| body[0] == '+') && body[1] == ' ') {
			marker = "\xE2\x80\xA2 ";	// bullet
			contentStart = 2;
		} else {
			size_t d = 0;
			while (d < body.size() && isdigit((unsigned char)body[d]))
				d++;
			if (d > 0 && d <= 9 && d + 1 < body.size()
				&& (body[d] == '.' || body[d] == ')') && body[d + 1] == ' ') {
				marker = body.substr(0, d) + ". ";
				contentStart = d + 2;
			}
		}

		if (contentStart > 0) {
			_FlushParagraph();
			_BlockStart(kList);
			size_t level = indent / 2;
			if (level > 6)
				level = 6;
			fOut.Add(std::string(level * 4, ' ') + marker, Style());
			std::string text = Trim(body.substr(contentStart));
			ParseInline(text, 0, text.size(), Style(), fOut);
			fOut.Add("\n", Style());
			return;
		}
	}

	// Paragraph text (soft line breaks become spaces).
	if (!fParagraph.empty())
		fParagraph += ' ';
	fParagraph += Trim(body);
}

// Length in characters, not bytes, of UTF-8 text.
size_t
CharCount(const std::string& s, size_t begin, size_t end)
{
	size_t count = 0;
	for (size_t i = begin; i < end; i++) {
		if (((unsigned char)s[i] & 0xC0) != 0x80)
			count++;
	}
	return count;
}


// Splits "| a | b |" into trimmed cells. "\|" is a literal pipe. Returns false
// if the line has no unescaped pipe.
bool
SplitRow(const std::string& rawLine, std::vector<std::string>& cells)
{
	std::string line = Trim(rawLine);
	cells.clear();
	std::string cell;
	bool found = false;
	bool endsWithPipe = false;
	for (size_t i = 0; i < line.size(); i++) {
		endsWithPipe = false;
		if (line[i] == '\\' && i + 1 < line.size()) {
			if (line[i + 1] != '|')
				cell += line[i];
			cell += line[++i];
		} else if (line[i] == '|') {
			found = true;
			endsWithPipe = true;
			if (i > 0)
				cells.push_back(Trim(cell));
			cell.clear();
		} else
			cell += line[i];
	}
	if (!endsWithPipe)
		cells.push_back(Trim(cell));
	return found;
}


// The "|---|:--:|" line under a table header.
bool
IsDelimiterRow(const std::string& line, size_t columns)
{
	std::vector<std::string> cells;
	if (!SplitRow(line, cells) || cells.size() != columns)
		return false;
	for (size_t i = 0; i < cells.size(); i++) {
		const std::string& c = cells[i];
		size_t b = !c.empty() && c[0] == ':' ? 1 : 0;
		size_t e = c.size();
		if (e > b && c[e - 1] == ':')
			e--;
		if (e <= b || c.find_first_not_of('-', b) < e)
			return false;
	}
	return true;
}


// Byte ranges of the lines a cell occupies when wrapped to `width`.
std::vector<std::pair<size_t, size_t> >
WrapText(const std::string& s, size_t width)
{
	std::vector<std::pair<size_t, size_t> > lines;
	size_t start = 0;
	while (start < s.size()) {
		size_t i = start;
		size_t count = 0;
		size_t space = kNone;
		while (i < s.size()) {
			if (((unsigned char)s[i] & 0xC0) != 0x80) {
				if (count == width)
					break;
				count++;
			}
			if (s[i] == ' ')
				space = i;
			i++;
		}
		size_t end = i;
		size_t next = i;
		if (i < s.size()) {
			if (s[i] == ' ')
				next = i + 1;
			else if (space != kNone && space > start) {
				end = space;
				next = space + 1;
			}
		}
		lines.push_back(std::make_pair(start, end));
		start = next;
	}
	return lines;
}


// Copies the byte range [begin, end) of a rendered cell, keeping its styles.
void
AddRange(Document& cell, size_t begin, size_t end, Builder& out)
{
	for (size_t r = 0; r < cell.runs.size(); r++) {
		size_t from = std::max(begin, cell.runs[r].offset);
		size_t to = std::min(end, r + 1 < cell.runs.size()
			? cell.runs[r + 1].offset : cell.text.size());
		if (from >= to)
			continue;
		Style style = cell.runs[r].style;
		if (style.url >= 0)
			style.url = out.AddUrl(cell.urls[style.url]);
		out.Add(cell.text.substr(from, to - from), style);
	}
}


// rows[0] is the header; every row has the same number of cells.
void
BlockParser::Table(const std::vector<std::vector<std::string> >& rows,
	size_t maxWidth)
{
	const size_t kMinColumn = 6;
	size_t columns = rows[0].size();

	std::vector<std::vector<Document> > cells(rows.size());
	std::vector<size_t> widths(columns, 1);
	for (size_t r = 0; r < rows.size(); r++) {
		for (size_t c = 0; c < columns; c++) {
			Style style;
			style.table = true;
			style.bold = r == 0;
			Builder cell;
			ParseInline(rows[r][c], 0, rows[r][c].size(), style, cell);
			cells[r].push_back(cell.Doc());
			const std::string& text = cells[r][c].text;
			widths[c] = std::max(widths[c], CharCount(text, 0, text.size()));
		}
	}

	// Narrow the widest column until the table fits.
	while (true) {
		size_t total = 3 * (columns - 1);
		size_t widest = 0;
		for (size_t c = 0; c < columns; c++) {
			total += widths[c];
			if (widths[c] > widths[widest])
				widest = c;
		}
		if (total <= maxWidth || widths[widest] <= kMinColumn)
			break;
		widths[widest]--;
	}

	Style border;
	border.table = true;
	border.quote = true;
	std::string divider;
	for (size_t c = 0; c < columns; c++) {
		if (c > 0)
			divider += "\xE2\x94\x80\xE2\x94\xBC\xE2\x94\x80";
		for (size_t i = 0; i < widths[c]; i++)
			divider += "\xE2\x94\x80";
	}
	divider += "\n";

	std::vector<std::vector<std::vector<std::pair<size_t, size_t> > > > lines(
		rows.size());
	bool wrapped = false;
	for (size_t r = 0; r < rows.size(); r++) {
		for (size_t c = 0; c < columns; c++) {
			lines[r].push_back(WrapText(cells[r][c].text, widths[c]));
			wrapped |= lines[r][c].size() > 1;
		}
	}

	// A header of empty cells is only there to satisfy the syntax.
	bool hasHeader = false;
	for (size_t c = 0; c < columns; c++)
		hasHeader |= !rows[0][c].empty();

	_FlushParagraph();
	_BlockStart(kTable);
	for (size_t r = hasHeader ? 0 : 1; r < rows.size(); r++) {
		// Rule under the header; between all rows if any of them wrapped.
		if ((r == 1 && hasHeader) || (wrapped && r > 1))
			fOut.Add(divider, border);

		size_t height = 1;
		for (size_t c = 0; c < columns; c++)
			height = std::max(height, lines[r][c].size());

		for (size_t line = 0; line < height; line++) {
			for (size_t c = 0; c < columns; c++) {
				if (c > 0)
					fOut.Add(" \xE2\x94\x82 ", border);
				size_t used = 0;
				if (line < lines[r][c].size()) {
					size_t begin = lines[r][c][line].first;
					size_t end = lines[r][c][line].second;
					AddRange(cells[r][c], begin, end, fOut);
					used = CharCount(cells[r][c].text, begin, end);
				}
				if (c + 1 < columns) {
					Style padding;
					padding.table = true;
					fOut.Add(std::string(widths[c] - used, ' '), padding);
				}
			}
			fOut.Add("\n", border);
		}
	}
}

}	// namespace


Document
Render(const std::string& source, size_t tableWidth)
{
	Builder out;
	BlockParser parser(out);

	std::vector<std::string> lines;
	size_t start = 0;
	while (start <= source.size()) {
		size_t end = source.find('\n', start);
		if (end == std::string::npos)
			end = source.size();
		lines.push_back(source.substr(start, end - start));
		start = end + 1;
	}

	for (size_t i = 0; i < lines.size(); i++) {
		// A table is only recognized by the line after its header.
		std::vector<std::string> header;
		if (!parser.InFence() && i + 1 < lines.size()
			&& lines[i].compare(0, 4, "    ") != 0
			&& SplitRow(lines[i], header) && !header.empty()
			&& IsDelimiterRow(lines[i + 1], header.size())) {
			std::vector<std::vector<std::string> > rows(1, header);
			std::vector<std::string> row;
			for (i += 2; i < lines.size() && SplitRow(lines[i], row); i++) {
				row.resize(header.size());
				rows.push_back(row);
			}
			i--;
			parser.Table(rows, tableWidth);
			continue;
		}
		parser.Line(lines[i]);
	}
	parser.Finish();

	return out.Doc();
}

}	// namespace markdown
