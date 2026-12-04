// Unit tests for the Markdown to HTML conversion. Run: make -C tests test
#include "../src/MarkdownHtml.h"

#include <stdio.h>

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
	// HTML in a document is shown, never run.
	CHECK_HAS("<script>alert(1)</script>", "&lt;script&gt;");
	CHECK_HAS("a <img src=x onerror=y> b", "&lt;img");

	if (sFailures == 0)
		printf("All markdown tests passed.\n");
	return sFailures == 0 ? 0 : 1;
}
