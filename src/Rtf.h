/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef RTF_H
#define RTF_H


// Platform independent RTF document model, reader and writer (no Haiku
// headers, see tests/).
//
// Kept: paragraphs (alignment, indents, spacing, tab stops, page breaks),
// fonts, size, bold, italic, underline, strikethrough, superscript/subscript,
// capitals, text and highlight color, links, tables (cell widths, borders and
// shading), PNG and JPEG pictures, page size and margins. Headers, footers and
// the document information are written back unchanged.
// Not kept: style sheets, footnotes, comments, revision marks, list
// definitions (the visible bullets and numbers are kept as text), nested and
// merged table cells, columns and drawing objects.

#include <string>
#include <vector>


namespace rtf {

enum Script {
	kBaseline = 0,
	kSuperscript = 1,
	kSubscript = -1
};

enum Alignment {
	kLeft,
	kCenter,
	kRight,
	kJustify
};

enum FontFamily {
	kFamilyUnknown,
	kRoman,		// serif
	kSwiss,		// sans serif
	kModern		// fixed width
};

// Cell border sides.
enum {
	kTop = 1,
	kLeftSide = 2,
	kBottom = 4,
	kRightSide = 8
};

static const int kDefaultSize = 24;	// half points


/*! Formatting of a run of text. */
struct CharFormat {
	CharFormat();
	bool operator==(const CharFormat& other) const;

	bool		bold;
	bool		italic;
	bool		underline;
	bool		strike;
	bool		caps;
	bool		smallCaps;
	Script		script;
	int			size;		// half points
	int			font;		// index into Document::fonts, -1 = default
	int			color;		// 0xRRGGBB, -1 = default
	int			highlight;	// 0xRRGGBB, -1 = none
	std::string	link;		// URL, empty = not a link
};


/*! A run of text with one format, or a picture. '\t' is a tab, '\n' a line break. */
struct Span {
	Span()
		:
		picture(-1)
	{
	}

	CharFormat	format;
	std::string	text;		// UTF-8
	int			picture;	// index into Document::pictures, -1 = text
};


/*! Formatting of a paragraph. */
struct ParaFormat {
	ParaFormat();

	Alignment			align;
	int					left;			// indents and spacing in twips
	int					right;
	int					first;
	int					before;
	int					after;
	int					lineSpacing;	// 240 = single, 0 = default
	bool				pageBreakBefore;
	std::vector<int>	tabs;			// positions from the left margin
};


/*! A paragraph and its text. */
struct Paragraph {
	ParaFormat			format;
	CharFormat			mark;	// font and size of the paragraph end
	std::vector<Span>	spans;
};


/*! A table cell. */
struct Cell {
	Cell()
		:
		right(0),
		borders(0),
		shading(-1)
	{
	}

	std::vector<Paragraph>	paragraphs;
	int						right;		// right edge in twips
	int						borders;	// kTop | ...
	int						shading;	// 0xRRGGBB, -1 = none
};


/*! A table row. */
struct Row {
	Row()
		:
		left(0)
	{
	}

	std::vector<Cell>	cells;
	int					left;
};


/*! A paragraph, or a table if it has rows. */
struct Block {
	Paragraph			paragraph;
	std::vector<Row>	rows;

	bool IsTable() const { return !rows.empty(); }
};


/*! An entry of the font table. */
struct Font {
	Font()
		:
		family(kFamilyUnknown)
	{
	}

	std::string	name;
	FontFamily	family;
};


/*! An embedded picture. */
struct Picture {
	Picture()
		:
		width(0),
		height(0)
	{
	}

	std::string	mime;		// "image/png" or "image/jpeg"; empty = other kind
	std::string	data;		// image bytes; the RTF group for other kinds
	int			width;		// twips
	int			height;
};


/*! Page size and margins. */
struct Page {
	Page()
		:
		width(12240),
		height(15840),
		left(1440),
		right(1440),
		top(1440),
		bottom(1440)
	{
	}

	int width, height, left, right, top, bottom;	// twips
};


/*! A whole rich text document. */
struct Document {
	Document()
		:
		defaultFont(-1)
	{
	}

	std::vector<Font>			fonts;
	int							defaultFont;	// index into fonts, or -1
	std::vector<Picture>		pictures;
	std::vector<Block>			blocks;
	Page						page;
	std::vector<std::string>	extras;	// info, header and footer groups
	std::vector<int>			colors;	// the source's color table, which
										// the extras refer to (-1 = auto)
};


Document Parse(const std::string& source);
std::string Write(const Document& document);

/*! One line per paragraph, tabs between table cells. */
std::string PlainText(const Document& document);

void AppendUtf8(std::string& out, unsigned codePoint);

}	// namespace rtf


#endif	// RTF_H
