#include <stdio.h>

#include <fstream>
#include <sstream>

// Unit tests for the RTF reader/writer and its HTML conversion.
// Build and run: make -C tests test
#include "../src/Rtf.h"
#include "../src/RtfHtml.h"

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
Find(const Paragraph& paragraph, const char* needle)
{
	for (size_t i = 0; i < paragraph.spans.size(); i++) {
		if (paragraph.spans[i].text.find(needle) != std::string::npos)
			return &paragraph.spans[i];
	}
	return NULL;
}


static const Paragraph*
ParagraphWith(const Document& document, const char* needle)
{
	for (size_t i = 0; i < document.blocks.size(); i++) {
		const Block& block = document.blocks[i];
		if (!block.IsTable()) {
			if (Find(block.paragraph, needle) != NULL)
				return &block.paragraph;
			continue;
		}
		for (size_t k = 0; k < block.rows.size(); k++) {
			for (size_t column = 0; column < block.rows[k].cells.size(); column++) {
				const Cell& cell = block.rows[k].cells[column];
				for (size_t j = 0; j < cell.paragraphs.size(); j++) {
					if (Find(cell.paragraphs[j], needle) != NULL)
						return &cell.paragraphs[j];
				}
			}
		}
	}
	return NULL;
}


static CharFormat
FormatOf(const Document& document, const char* needle)
{
	const Paragraph* paragraph = ParagraphWith(document, needle);
	if (paragraph == NULL) {
		printf("FAIL: text not found: %s\n", needle);
		sFailures++;
		return CharFormat();
	}
	return Find(*paragraph, needle)->format;
}


static ParaFormat
LineOf(const Document& document, const char* needle)
{
	const Paragraph* paragraph = ParagraphWith(document, needle);
	if (paragraph == NULL) {
		printf("FAIL: text not found: %s\n", needle);
		sFailures++;
		return ParaFormat();
	}
	return paragraph->format;
}


// Writing and reading again, and a trip through the page, change nothing.
static void
CheckStable(const Document& document, int line)
{
	std::string once = Write(document);
	std::string twice = Write(Parse(once));
	if (once != twice) {
		printf("FAIL line %d: RTF round trip\n--- %s\n+++ %s\n", line,
			once.c_str(), twice.c_str());
		sFailures++;
	}
	std::string page = Write(FromHtml(ToHtml(document), document, -1, -1));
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
		Document document = Parse(
			"{\\rtf1\\ansi\\ansicpg1252\\deff0\\nouicompat"
			"{\\fonttbl{\\f0\\fnil\\fcharset0 Calibri;}{\\f1\\froman Times;}}\n"
			"{\\colortbl ;\\red255\\green0\\blue0;}\n"
			"{\\*\\generator Riched20 10.0.19041}\\viewkind4\\uc1 \n"
			"\\pard\\sa200\\sl276\\slmult1\\f0\\fs22\\lang9 Hello \\b bold\\b0  "
			"and \\cf1 red\\cf0\\par\n"
			"\\f1 next \\u1513?\\'e9\\par\n}");
		CHECK(PlainText(document)
			== "Hello bold and red\nnext \xD7\xA9\xC3\xA9\n");
		CHECK(document.fonts.size() == 2 && document.fonts[0].name == "Calibri");
		CHECK(document.fonts[1].family == kRoman);
		CHECK(!FormatOf(document, "Hello").bold && FormatOf(document, "Hello").size == 22);
		CHECK(FormatOf(document, "bold").bold);
		CHECK(!FormatOf(document, "and").bold);
		CHECK(FormatOf(document, "red").color == 0xFF0000);
		CHECK(FormatOf(document, "next").color == -1 && FormatOf(document, "next").font == 1);
		CHECK(LineOf(document, "Hello").after == 200);
		CHECK(LineOf(document, "Hello").lineSpacing == 276);
		CheckStable(document, __LINE__);
	}
	{
		Document document = Parse("{\\rtf1 a\\tab b \\i it\\i0\\ul u\\ulnone  \\{x\\\\y\\}}");
		CHECK(PlainText(document) == "a\tb itu {x\\y}\n");
		CHECK(FormatOf(document, "it").italic);
		CHECK(FormatOf(document, "u").underline);
		CHECK(!FormatOf(document, "{x").underline);
		CheckStable(document, __LINE__);
	}
	{
		// Surrogate pair (U+1F600) and typographic symbols.
		Document document = Parse("{\\rtf1 \\u-10179?\\u-8704?\\ldblquote x\\rdblquote\\emdash}");
		CHECK(PlainText(document)
			== "\xF0\x9F\x98\x80\xE2\x80\x9Cx\xE2\x80\x9D\xE2\x80\x94\n");
	}
	{
		// Unknown destinations are skipped; info and headers are kept aside.
		Document document = Parse("{\\rtf1{\\*\\foo hidden}{\\info{\\title t}}"
			"{\\header\\pard head \\{\\par}shown}");
		CHECK(PlainText(document) == "shown\n");
		CHECK(document.extras.size() == 2);
		CHECK(document.extras.size() == 2
			&& document.extras[1] == "{\\header\\pard head \\{\\par}");
		CheckStable(document, __LINE__);
	}
	{
		// Paragraph formatting.
		Document document = Parse("{\\rtf1\\pard\\qc middle\\par\\pard\\qr right\\par"
			"\\pard\\qj\\li720\\ri360\\fi-360\\sb240\\tx2880\\tx4320 both\\par"
			"\\pard plain\\line second\\par\\page after\\par}");
		CHECK(LineOf(document, "middle").align == kCenter);
		CHECK(LineOf(document, "right").align == kRight);
		ParaFormat format = LineOf(document, "both");
		CHECK(format.align == kJustify && format.left == 720 && format.right == 360);
		CHECK(format.first == -360 && format.before == 240 && format.tabs.size() == 2);
		CHECK(LineOf(document, "plain").align == kLeft);
		CHECK(PlainText(document) == "middle\nright\nboth\nplain\nsecond\nafter\n");
		CHECK(LineOf(document, "after").pageBreakBefore);
		CheckStable(document, __LINE__);
	}
	{
		// Character formatting and links.
		Document document = Parse("{\\rtf1{\\colortbl;\\red255\\green255\\blue0;}"
			"{\\strike gone} {\\highlight1 marked} x{\\super 2} y{\\sub 3}"
			" {\\caps up} {\\scaps small} {\\v secret}"
			"{\\field{\\*\\fldinst HYPERLINK \"https://example.org/?a=1&b=2\"}"
			"{\\fldrslt{\\ul site}}} end}");
		CHECK(FormatOf(document, "gone").strike);
		CHECK(FormatOf(document, "marked").highlight == 0xFFFF00);
		CHECK(FormatOf(document, "2").script == kSuperscript);
		CHECK(FormatOf(document, "3").script == kSubscript);
		CHECK(FormatOf(document, "up").caps && FormatOf(document, "small").smallCaps);
		CHECK(PlainText(document).find("secret") == std::string::npos);
		CHECK(FormatOf(document, "site").link == "https://example.org/?a=1&b=2");
		CHECK(FormatOf(document, "end").link.empty());
		CheckStable(document, __LINE__);
	}
	{
		// Tables, with cell widths, borders and shading.
		Document document = Parse(
			"{\\rtf1{\\colortbl;\\red200\\green200\\blue200;}Before\\par\n"
			"\\trowd\\clbrdrt\\brdrs\\clcbpat1\\cellx1000\\cellx2000 "
			"\\intbl a\\cell \\b b\\b0\\cell \\row\n"
			"\\trowd\\cellx1000\\cellx2000 \\intbl c\\par d\\cell \\cell \\row\n"
			"\\pard After\\par}");
		CHECK(PlainText(document) == "Before\na\tb\nc d\t\nAfter\n");
		CHECK(document.blocks.size() == 3 && document.blocks[1].IsTable());
		if (document.blocks.size() == 3 && document.blocks[1].rows.size() == 2) {
			const Cell& first = document.blocks[1].rows[0].cells[0];
			CHECK(first.right == 1000 && first.borders == kTop);
			CHECK(first.shading == 0xC8C8C8);
			CHECK(document.blocks[1].rows[1].cells[0].paragraphs.size() == 2);
		} else
			CHECK(false);
		CHECK(FormatOf(document, "b").bold && !FormatOf(document, "After").bold);
		CheckStable(document, __LINE__);
	}
	{
		// Pictures: PNG bytes survive, other kinds are carried along.
		Document document = Parse("{\\rtf1 a{\\pict\\pngblip\\picwgoal240\\pichgoal120 "
			"89504e47\n0d0a}b{\\pict\\wmetafile8\\picwgoal100\\pichgoal100 0102}c}");
		CHECK(document.pictures.size() == 2);
		if (document.pictures.size() == 2) {
			CHECK(document.pictures[0].mime == "image/png");
			CHECK(document.pictures[0].data == "\x89PNG\r\n");
			CHECK(document.pictures[0].width == 240 && document.pictures[0].height == 120);
			CHECK(document.pictures[1].mime.empty());
			CHECK(document.pictures[1].data.find("wmetafile8") != std::string::npos);
		}
		CheckStable(document, __LINE__);
	}
	{
		// What WebKit's editing produces.
		Document document = FromPage("<div>start <b>bold</b></div>"
			"<div><span style=\"font-weight: bold; color: rgb(200, 30, 30);\">"
			"red</span> <i><u>both</u></i> &amp;&nbsp;&lt;x&gt;</div>"
			"<div><br></div><div style=\"text-align: center;\">mid<br></div>"
			"<div><font face=\"Noto Serif\" color=\"#000000\">serif</font>"
			"<span style=\"font-size: 24px; background-color: rgb(255, 255, 255);\">"
			"big</span></div>");
		CHECK(PlainText(document)
			== "start bold\nred both &\xC2\xA0<x>\n\nmid\nserifbig\n");
		CHECK(FormatOf(document, "bold").bold && !FormatOf(document, "start").bold);
		CHECK(FormatOf(document, "red").color == 0xC81E1E);
		CHECK(FormatOf(document, "both").italic && FormatOf(document, "both").underline);
		CHECK(LineOf(document, "mid").align == kCenter);
		CHECK(FormatOf(document, "serif").color == -1);
		CHECK(FormatOf(document, "big").size == 36);
		CHECK(FormatOf(document, "big").highlight == -1);
		CHECK(document.fonts.size() == 1 && document.fonts[0].name == "Noto Serif");
	}
	{
		// Typing before the first block, and nested blocks.
		Document document = FromPage("loose<div class=\"p\" style=\"margin-left: 36pt;\">"
			"outer<div>inner</div></div>");
		CHECK(PlainText(document) == "loose\nouter\ninner\n");
		CHECK(LineOf(document, "inner").left == 720);
		CHECK(LineOf(document, "loose").left == 0);
	}
	{
		// A missing font is shown in a similar one, but keeps its name.
		Document document = Parse("{\\rtf1\\deff0{\\fonttbl{\\f0\\froman Times;}"
			"{\\f1\\fmodern Courier;}}one {\\f1 two}}");
		std::set<std::string> installed;
		installed.insert("noto serif");
		installed.insert("courier");
		std::string html = ToHtml(document, &installed);
		CHECK(html.find("font-family: 'Noto Serif', serif, 'Times'")
			!= std::string::npos);
		CHECK(html.find("font-family: 'Courier', monospace")
			!= std::string::npos);
		CHECK(Write(FromHtml(html, document, -1, -1)) == Write(document));
	}
	{
		// Classes the page adds for readability are not saved.
		Document document = FromPage("<div><span class=\"on-light\" "
			"style=\"background-color: rgb(255, 255, 0);\">marked</span></div>");
		CHECK(FormatOf(document, "marked").color == -1);
		CHECK(FormatOf(document, "marked").highlight == 0xFFFF00);
	}
	{
		// Markup that pasted pages bring along.
		Document document = FromPage("<!-- note --><div align=\"right\"><s>old</s> "
			"x<sup>2</sup> <sub>low</sub> <font color=\"#c00\">short</font></div>"
			"<div>&quot;q&apos; a &lt; b &gt; c</div>");
		CHECK(PlainText(document) == "old x2 low short\n\"q' a < b > c\n");
		CHECK(FormatOf(document, "old").strike);
		CHECK(FormatOf(document, "2").script == kSuperscript);
		CHECK(FormatOf(document, "low").script == kSubscript);
		CHECK(FormatOf(document, "short").color == 0xCC0000);
		CHECK(LineOf(document, "old").align == kRight);
		CheckStable(document, __LINE__);
	}
	{
		Document document = Parse("");
		CHECK(PlainText(document).empty());
		CHECK(PlainText(FromHtml(ToHtml(document), document, -1, -1)) == "\n");
	}

	// The sample files, and any files named on the command line.
	std::vector<std::string> files;
	files.push_back("../samples/documents/formatting.rtf");
	files.push_back("../samples/documents/rich-document.rtf");
	for (int i = 1; i < argc; i++)
		files.push_back(argv[i]);
	for (size_t i = 0; i < files.size(); i++) {
		std::ifstream in(files[i].c_str(), std::ios::binary);
		std::stringstream data;
		data << in.rdbuf();
		CHECK(!data.str().empty());
		Document document = Parse(data.str());
		CHECK(!document.blocks.empty());
		CheckStable(document, __LINE__);
	}

	if (sFailures == 0)
		printf("All rtf tests passed.\n");
	return sFailures == 0 ? 0 : 1;
}
