#include <stdio.h>

// Unit tests for the Markdown to HTML conversion. Run: make -C tests test
#include "../src/MarkdownHtml.h"

static int sFailures = 0;

static std::string
Html(const std::string& source)
{
	return markdown::ToHtml(source.data(), source.size());
}


#define CHECK_HAS(source, part) \
	do { \
		std::string html = Html(source); \
		if (html.find(part) == std::string::npos) { \
			printf("FAIL line %d: no \"%s\" in:\n%s\n", __LINE__, part, \
				html.c_str()); \
			sFailures++; \
		} \
	} while (0)

int
main()
{
	CHECK_HAS("# One", "<h1>One</h1>");
	CHECK_HAS("###### Six", "<h6>Six</h6>");
	CHECK_HAS("Under\n=====", "<h1>Under</h1>");
	CHECK_HAS("**b** *i* ~~s~~", "<strong>b</strong> <em>i</em> <del>s</del>");
	CHECK_HAS("> a\n> > b", "<blockquote>\n<p>a</p>\n<blockquote>");
	CHECK_HAS("| a | b |\n|:--|--:|\n| 1 | *2* |", "<table>");
	CHECK_HAS("| a | b |\n|:--|--:|\n| 1 | *2* |",
		"<td align=\"right\"><em>2</em></td>");
	CHECK_HAS("- [x] done", "task-list-item");
	CHECK_HAS("- one\ncontinued", "<li>one\ncontinued</li>");
	CHECK_HAS("```mermaid\nflowchart TD\n```",
		"<pre><code class=\"language-mermaid\">flowchart TD");
	CHECK_HAS("```cpp\nint a;\n```\n\n```sh\nls\n```", "</pre>\n<pre>");
	CHECK_HAS("[x](other%20file.md)", "<a href=\"other%20file.md\">x</a>");
	CHECK_HAS("[a][r]\n\n[r]: https://example.com",
		"<a href=\"https://example.com\">a</a>");
	CHECK_HAS("![icon](i.png)", "<img src=\"i.png\" alt=\"icon\"");
	CHECK_HAS("- [x] done", "type=\"checkbox\"");
	CHECK_HAS("- [x] done", "disabled");

	// Simple HTML is kept.
	CHECK_HAS("<div align=\"center\">\n\n# T\n\n</div>",
		"<div align=\"center\">\n<h1>T</h1>\n</div>");
	CHECK_HAS("<img src=\"a.png\" alt=\"A\" width=\"128\">",
		"<img src=\"a.png\" alt=\"A\" width=\"128\">");
	CHECK_HAS("a<br>b<BR/>c", "a<br>b<br>c");
	CHECK_HAS("<picture><source srcset=x><img src=y></picture>",
		"<img src=\"y\">");
	CHECK_HAS("a <!-- note --> b", "<p>a  b</p>");

	// Anything else is shown, never run.
	CHECK_HAS("<script>alert(1)</script>", "&lt;script>");
	CHECK_HAS("a <iframe src=x></iframe> b", "&lt;iframe");
	CHECK_HAS("a <img src=x onerror=y> b", "<img src=\"x\">");
	CHECK_HAS("<p style=\"x\" onclick='y' id=z>t</p>", "<p>t</p>");
	CHECK_HAS("a <input type=text> b", "&lt;input");
	CHECK_HAS("a <img alt='\"><script>' src=x> b",
		"<img alt=\"&quot;&gt;&lt;script&gt;\" src=\"x\">");
	CHECK_HAS("<div>\n<img src=x\n", "&lt;img");
	CHECK_HAS("std::vector<int> v", "vector&lt;int>");
	CHECK_HAS("`<br>`", "<code>&lt;br&gt;</code>");

	if (sFailures == 0)
		printf("All markdown tests passed.\n");
	return sFailures == 0 ? 0 : 1;
}
