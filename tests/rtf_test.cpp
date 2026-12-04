// Unit tests for the RTF reader/writer and its HTML conversion.
// Build and run: make -C tests test
#include "../src/Rtf.h"
#include "../src/RtfHtml.h"

#include <stdio.h>

#include <fstream>
#include <sstream>

using namespace rtf;

static int sFailures = 0;

#define CHECK(cond) \
	do { \
		if (!(cond)) { \
			printf("FAIL line %d: %s\n", __LINE__, #cond); \
			sFailures++; \
		} \
	} while (0)

// The first span that contains `needle`, in paragraphs and table cells.
static const Span*
Find(const Paragraph& p, const char* needle)
{
	for (size_t i = 0; i < p.spans.size(); i++) {
		if (p.spans[i].text.find(needle) != std::string::npos)
			return &p.spans[i];
	}
	return NULL;
}

static const Paragraph*
ParagraphWith(const Document& d, const char* needle)
{
	for (size_t i = 0; i < d.blocks.size(); i++) {
		const Block& b = d.blocks[i];
		if (!b.IsTable()) {
			if (Find(b.paragraph, needle) != NULL)
				return &b.paragraph;
			continue;
		}
		for (size_t r = 0; r < b.rows.size(); r++) {
			for (size_t c = 0; c < b.rows[r].cells.size(); c++) {
				const Cell& cell = b.rows[r].cells[c];
				for (size_t k = 0; k < cell.paragraphs.size(); k++) {
					if (Find(cell.paragraphs[k], needle) != NULL)
						return &cell.paragraphs[k];
				}
			}
		}
	}
	return NULL;
}

static CharFormat
FormatOf(const Document& d, const char* needle)
{
	const Paragraph* p = ParagraphWith(d, needle);
	if (p == NULL) {
		printf("FAIL: text not found: %s\n", needle);
		sFailures++;
		return CharFormat();
	}
	return Find(*p, needle)->format;
}

static ParaFormat
LineOf(const Document& d, const char* needle)
{
	const Paragraph* p = ParagraphWith(d, needle);
	if (p == NULL) {
		printf("FAIL: text not found: %s\n", needle);
		sFailures++;
		return ParaFormat();
	}
	return p->format;
}

// Writing and reading again, and a trip through the page, change nothing.
static void
CheckStable(const Document& d, int line)
{
	std::string once = Write(d);
	std::string twice = Write(Parse(once));
	if (once != twice) {
		printf("FAIL line %d: RTF round trip\n--- %s\n+++ %s\n", line,
			once.c_str(), twice.c_str());
		sFailures++;
	}
	std::string page = Write(FromHtml(ToHtml(d), d, -1, -1));
	if (once != page) {
		printf("FAIL line %d: HTML round trip\n--- %s\n+++ %s\n", line,
			once.c_str(), page.c_str());
		sFailures++;
	}
}

static Document
FromPage(const char* html)
{
	return FromHtml(html, Document(), 0x000000, 0xFFFFFF);
}

int
main(int argc, char** argv)
{
	{
		Document d = Parse(
			"{\\rtf1\\ansi\\ansicpg1252\\deff0\\nouicompat"
			"{\\fonttbl{\\f0\\fnil\\fcharset0 Calibri;}{\\f1\\froman Times;}}\n"
			"{\\colortbl ;\\red255\\green0\\blue0;}\n"
			"{\\*\\generator Riched20 10.0.19041}\\viewkind4\\uc1 \n"
			"\\pard\\sa200\\sl276\\slmult1\\f0\\fs22\\lang9 Hello \\b bold\\b0  "
			"and \\cf1 red\\cf0\\par\n"
			"\\f1 next \\u1513?\\'e9\\par\n}");
		CHECK(PlainText(d)
			== "Hello bold and red\nnext \xD7\xA9\xC3\xA9\n");
		CHECK(d.fonts.size() == 2 && d.fonts[0].name == "Calibri");
		CHECK(d.fonts[1].family == kRoman);
		CHECK(!FormatOf(d, "Hello").bold && FormatOf(d, "Hello").size == 22);
		CHECK(FormatOf(d, "bold").bold);
		CHECK(!FormatOf(d, "and").bold);
		CHECK(FormatOf(d, "red").color == 0xFF0000);
		CHECK(FormatOf(d, "next").color == -1 && FormatOf(d, "next").font == 1);
		CHECK(LineOf(d, "Hello").after == 200);
		CHECK(LineOf(d, "Hello").lineSpacing == 276);
		CheckStable(d, __LINE__);
	}
	{
		Document d = Parse("{\\rtf1 a\\tab b \\i it\\i0\\ul u\\ulnone  \\{x\\\\y\\}}");
		CHECK(PlainText(d) == "a\tb itu {x\\y}\n");
		CHECK(FormatOf(d, "it").italic);
		CHECK(FormatOf(d, "u").underline);
		CHECK(!FormatOf(d, "{x").underline);
		CheckStable(d, __LINE__);
	}
	{
		// Surrogate pair (U+1F600) and typographic symbols.
		Document d = Parse("{\\rtf1 \\u-10179?\\u-8704?\\ldblquote x\\rdblquote\\emdash}");
		CHECK(PlainText(d)
			== "\xF0\x9F\x98\x80\xE2\x80\x9Cx\xE2\x80\x9D\xE2\x80\x94\n");
	}
	{
		// Unknown destinations are skipped; info and headers are kept aside.
		Document d = Parse("{\\rtf1{\\*\\foo hidden}{\\info{\\title t}}"
			"{\\header\\pard head \\{\\par}shown}");
		CHECK(PlainText(d) == "shown\n");
		CHECK(d.extras.size() == 2);
		CHECK(d.extras.size() == 2 && d.extras[1] == "{\\header\\pard head \\{\\par}");
		CheckStable(d, __LINE__);
	}
	{
		// Paragraph formatting.
		Document d = Parse("{\\rtf1\\pard\\qc middle\\par\\pard\\qr right\\par"
			"\\pard\\qj\\li720\\ri360\\fi-360\\sb240\\tx2880\\tx4320 both\\par"
			"\\pard plain\\line second\\par\\page after\\par}");
		CHECK(LineOf(d, "middle").align == kCenter);
		CHECK(LineOf(d, "right").align == kRight);
		ParaFormat p = LineOf(d, "both");
		CHECK(p.align == kJustify && p.left == 720 && p.right == 360);
		CHECK(p.first == -360 && p.before == 240 && p.tabs.size() == 2);
		CHECK(LineOf(d, "plain").align == kLeft);
		CHECK(PlainText(d) == "middle\nright\nboth\nplain\nsecond\nafter\n");
		CHECK(LineOf(d, "after").pageBreakBefore);
		CheckStable(d, __LINE__);
	}
	{
		// Character formatting and links.
		Document d = Parse("{\\rtf1{\\colortbl;\\red255\\green255\\blue0;}"
			"{\\strike gone} {\\highlight1 marked} x{\\super 2} y{\\sub 3}"
			" {\\caps up} {\\scaps small} {\\v secret}"
			"{\\field{\\*\\fldinst HYPERLINK \"https://example.org/?a=1&b=2\"}"
			"{\\fldrslt{\\ul site}}} end}");
		CHECK(FormatOf(d, "gone").strike);
		CHECK(FormatOf(d, "marked").highlight == 0xFFFF00);
		CHECK(FormatOf(d, "2").script == kSuperscript);
		CHECK(FormatOf(d, "3").script == kSubscript);
		CHECK(FormatOf(d, "up").caps && FormatOf(d, "small").smallCaps);
		CHECK(PlainText(d).find("secret") == std::string::npos);
		CHECK(FormatOf(d, "site").link == "https://example.org/?a=1&b=2");
		CHECK(FormatOf(d, "end").link.empty());
		CheckStable(d, __LINE__);
	}
	{
		// Tables, with cell widths, borders and shading.
		Document d = Parse(
			"{\\rtf1{\\colortbl;\\red200\\green200\\blue200;}Before\\par\n"
			"\\trowd\\clbrdrt\\brdrs\\clcbpat1\\cellx1000\\cellx2000 "
			"\\intbl a\\cell \\b b\\b0\\cell \\row\n"
			"\\trowd\\cellx1000\\cellx2000 \\intbl c\\par d\\cell \\cell \\row\n"
			"\\pard After\\par}");
		CHECK(PlainText(d) == "Before\na\tb\nc d\t\nAfter\n");
		CHECK(d.blocks.size() == 3 && d.blocks[1].IsTable());
		if (d.blocks.size() == 3 && d.blocks[1].rows.size() == 2) {
			const Cell& first = d.blocks[1].rows[0].cells[0];
			CHECK(first.right == 1000 && first.borders == kTop);
			CHECK(first.shading == 0xC8C8C8);
			CHECK(d.blocks[1].rows[1].cells[0].paragraphs.size() == 2);
		} else
			CHECK(false);
		CHECK(FormatOf(d, "b").bold && !FormatOf(d, "After").bold);
		CheckStable(d, __LINE__);
	}
	{
		// Pictures: PNG bytes survive, other kinds are carried along.
		Document d = Parse("{\\rtf1 a{\\pict\\pngblip\\picwgoal240\\pichgoal120 "
			"89504e47\n0d0a}b{\\pict\\wmetafile8\\picwgoal100\\pichgoal100 0102}c}");
		CHECK(d.pictures.size() == 2);
		if (d.pictures.size() == 2) {
			CHECK(d.pictures[0].mime == "image/png");
			CHECK(d.pictures[0].data == "\x89PNG\r\n");
			CHECK(d.pictures[0].width == 240 && d.pictures[0].height == 120);
			CHECK(d.pictures[1].mime.empty());
			CHECK(d.pictures[1].data.find("wmetafile8") != std::string::npos);
		}
		CheckStable(d, __LINE__);
	}
	{
		// What WebKit's editing produces.
		Document d = FromPage("<div>start <b>bold</b></div>"
			"<div><span style=\"font-weight: bold; color: rgb(200, 30, 30);\">"
			"red</span> <i><u>both</u></i> &amp;&nbsp;&lt;x&gt;</div>"
			"<div><br></div><div style=\"text-align: center;\">mid<br></div>"
			"<div><font face=\"Noto Serif\" color=\"#000000\">serif</font>"
			"<span style=\"font-size: 24px; background-color: rgb(255, 255, 255);\">"
			"big</span></div>");
		CHECK(PlainText(d)
			== "start bold\nred both &\xC2\xA0<x>\n\nmid\nserifbig\n");
		CHECK(FormatOf(d, "bold").bold && !FormatOf(d, "start").bold);
		CHECK(FormatOf(d, "red").color == 0xC81E1E);
		CHECK(FormatOf(d, "both").italic && FormatOf(d, "both").underline);
		CHECK(LineOf(d, "mid").align == kCenter);
		CHECK(FormatOf(d, "serif").color == -1);
		CHECK(FormatOf(d, "big").size == 36);
		CHECK(FormatOf(d, "big").highlight == -1);
		CHECK(d.fonts.size() == 1 && d.fonts[0].name == "Noto Serif");
	}
	{
		// Typing before the first block, and nested blocks.
		Document d = FromPage("loose<div class=\"p\" style=\"margin-left: 36pt;\">"
			"outer<div>inner</div></div>");
		CHECK(PlainText(d) == "loose\nouter\ninner\n");
		CHECK(LineOf(d, "inner").left == 720);
		CHECK(LineOf(d, "loose").left == 0);
	}
	{
		// A missing font is shown in a similar one, but keeps its name.
		Document d = Parse("{\\rtf1\\deff0{\\fonttbl{\\f0\\froman Times;}"
			"{\\f1\\fmodern Courier;}}one {\\f1 two}}");
		std::set<std::string> installed;
		installed.insert("noto serif");
		installed.insert("courier");
		std::string html = ToHtml(d, &installed);
		CHECK(html.find("font-family: 'Noto Serif', serif, 'Times'")
			!= std::string::npos);
		CHECK(html.find("font-family: 'Courier', monospace")
			!= std::string::npos);
		CHECK(Write(FromHtml(html, d, -1, -1)) == Write(d));
	}
	{
		// Classes the page adds for readability are not saved.
		Document d = FromPage("<div><span class=\"on-light\" "
			"style=\"background-color: rgb(255, 255, 0);\">marked</span></div>");
		CHECK(FormatOf(d, "marked").color == -1);
		CHECK(FormatOf(d, "marked").highlight == 0xFFFF00);
	}
	{
		Document d = Parse("");
		CHECK(PlainText(d).empty());
		CHECK(PlainText(FromHtml(ToHtml(d), d, -1, -1)) == "\n");
	}

	// The sample files, and any files named on the command line.
	std::vector<std::string> files;
	files.push_back("../samples/formatting.rtf");
	files.push_back("../samples/rich-document.rtf");
	for (int i = 1; i < argc; i++)
		files.push_back(argv[i]);
	for (size_t i = 0; i < files.size(); i++) {
		std::ifstream in(files[i].c_str(), std::ios::binary);
		std::stringstream data;
		data << in.rdbuf();
		CHECK(!data.str().empty());
		Document d = Parse(data.str());
		CHECK(!d.blocks.empty());
		CheckStable(d, __LINE__);
	}

	if (sFailures == 0)
		printf("All rtf tests passed.\n");
	return sFailures == 0 ? 0 : 1;
}
