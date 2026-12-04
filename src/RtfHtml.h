/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef RTF_HTML_H
#define RTF_HTML_H

// Platform independent conversion between the RTF document model and the HTML
// of the editable page (preview/editor.html). No Haiku headers, see tests/.

#include <set>
#include <string>

#include "Rtf.h"


namespace rtf {

// The content of the editable area. With `installed` (font family names in
// lower case), a font that is missing is shown in a similar one; a web view
// does not reliably fall back by itself.
std::string ToHtml(const Document& document,
	const std::set<std::string>* installed = NULL);

// Reads the editable area back (as WebKit serializes it, including what its
// editing commands produce). `base` is the document the page was made from;
// everything that is not on the page (headers, page size, ...) comes from it.
// Text in `textColor` and backgrounds in `paperColor` (0xRRGGBB, -1 = none)
// are the theme's, so they are not stored.
Document FromHtml(const std::string& html, const Document& base,
	int textColor, int paperColor);

}	// namespace rtf

#endif	// RTF_HTML_H
