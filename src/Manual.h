/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef MANUAL_H
#define MANUAL_H


#include <map>
#include <set>
#include <string>
#include <vector>


// Builds the user manual's pages from the texts in help/src and what the code
// knows about file types. Used by tools/make_help.cpp, not by the program. No
// Haiku headers.
namespace manual {

// Contents by file name.
typedef std::map<std::string, std::string> Files;

/*!
	The pages, icons and search index. `sources` holds help/src; `pictures` the names in the
	manual's images folder. Missing texts, dead links and pictures without a description are
	added to `problems`.
*/
Files	Build(const Files& sources, const std::set<std::string>& pictures,
			std::vector<std::string>& problems);

}	// namespace manual


#endif	// MANUAL_H
