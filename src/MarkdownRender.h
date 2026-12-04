/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef MARKDOWN_RENDER_H
#define MARKDOWN_RENDER_H

// Platform independent Markdown -> styled plain text. No Haiku headers here,
// so it can be unit tested anywhere (see tests/).
//
// Supported: ATX headings, paragraphs, bullet/numbered lists (nested by
// indentation), block quotes (nested), pipe tables, fenced code blocks,
// horizontal rules, and
// inline **bold**, *italic*, ***both***, `code`, [links](url), <autolinks>, ![images](url)
// (alt text only) and backslash escapes.

#include <string>
#include <vector>


namespace markdown {

struct Style {
	Style()
		:
		bold(false), italic(false), code(false), link(false), quote(false),
		table(false), heading(0), url(-1)
	{
	}

	bool bold;
	bool italic;
	bool code;
	bool link;
	bool quote;
	bool table;			// laid out in columns: needs a fixed width font
	int heading;		// 0 = not a heading, else 1..6
	int url;			// index into Document::urls for links, else -1

	bool operator==(const Style& o) const
	{
		return bold == o.bold && italic == o.italic && code == o.code
			&& link == o.link && quote == o.quote && table == o.table
			&& heading == o.heading && url == o.url;
	}
};


// The style applies from `offset` until the next run starts.
struct Run {
	size_t	offset;
	Style	style;
};


struct Document {
	std::string					text;
	std::vector<Run>			runs;
	std::vector<std::string>	urls;		// link targets, see Style::url
};


// Tables wider than `tableWidth` characters have their cells wrapped.
Document Render(const std::string& source, size_t tableWidth = 72);

}	// namespace markdown

#endif	// MARKDOWN_RENDER_H
