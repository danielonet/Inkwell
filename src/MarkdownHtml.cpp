/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */

#include "MarkdownHtml.h"

#include "md4c-html.h"


namespace markdown {

static void
Append(const MD_CHAR* text, MD_SIZE size, void* output)
{
	static_cast<std::string*>(output)->append(text, size);
}


std::string
ToHtml(const char* source, size_t length)
{
	std::string html;
	if (md_html(source, (MD_SIZE)length, &Append, &html,
			MD_DIALECT_GITHUB | MD_FLAG_NOHTML,
			MD_HTML_FLAG_SKIP_UTF8_BOM) != 0) {
		return "<p>The preview could not be created.</p>";
	}
	return html;
}

}	// namespace markdown
