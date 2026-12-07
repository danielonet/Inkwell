/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef TEXT_SEARCH_H
#define TEXT_SEARCH_H


#include <stddef.h>

#include <string>
#include <vector>


// Finding text in text. Offsets are bytes of UTF-8. Without `matchCase`, only the letters A to Z
// are treated as equal in both cases. No Haiku headers, so that it is tested on any computer.
namespace textsearch {

const size_t kNotFound = static_cast<size_t>(-1);

/*!
	Forward: the first match starting at or after `from`. Backward: the last match that ends at
	or before `from`. With `wrap`, a search that finds nothing starts again at the other end of
	the text, and `wrapped` (if not NULL) says so. kNotFound if nothing matches.
*/
size_t					Find(const std::string& text, const std::string& needle, size_t from,
							bool forward, bool matchCase, bool wrap, bool* wrapped);

/*! The start of every match that does not overlap an earlier one. */
std::vector<size_t>		FindAll(const std::string& text, const std::string& needle,
							bool matchCase);

}	// namespace textsearch


#endif	// TEXT_SEARCH_H
