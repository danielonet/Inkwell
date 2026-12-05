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

/*!
	The content of the editable area. A font missing from `installed` (lower case names) is
	shown in a similar one.
*/
std::string ToHtml(const Document& document,
	const std::set<std::string>* installed = NULL);

/*!
	Reads the editable area back; what the page lacks comes from `base`. The theme colors
	(0xRRGGBB, -1 = none) are not stored.
*/
Document FromHtml(const std::string& html, const Document& base,
	int textColor, int paperColor);

}	// namespace rtf


#endif	// RTF_HTML_H
