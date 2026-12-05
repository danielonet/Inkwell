/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef MARKDOWN_HTML_H
#define MARKDOWN_HTML_H


// Platform independent Markdown -> HTML fragment, using md4c. No Haiku headers
// here, so it can be unit tested anywhere (see tests/).
//
// CommonMark plus tables, task lists, strikethrough and bare web links. Of the
// HTML in the source only simple formatting tags and their harmless attributes
// are kept (see MarkdownHtml.cpp); other tags are shown as text, because the
// preview runs scripts and opens files from anywhere.

#include <stddef.h>

#include <string>


namespace markdown {

/*! An HTML fragment. Of HTML in the source only harmless formatting is kept. */
std::string ToHtml(const char* source, size_t length);

}	// namespace markdown


#endif	// MARKDOWN_HTML_H
