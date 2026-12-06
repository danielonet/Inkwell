/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef TAB_BUDGET_H
#define TAB_BUDGET_H


#include <stddef.h>
#include <stdint.h>

#include <vector>


// Which tabs to take out of memory when there are too many. No Haiku headers, so that it is
// tested on any computer.
namespace budget {

/*! What the budget needs to know about a tab. */
struct TabInfo {
	int64_t		bytes;		// estimated memory while loaded
	uint64_t	lastShown;	// a larger number is more recent
	bool		loaded;
	bool		keep;		// shown now, or holding changes that exist nowhere else
};

/*! About 128 MiB of text and previews. */
const int64_t kBudgetBytes = 128 * 1024 * 1024;

/*! Text in the editor, with the color bookkeeping and a preview if it has them. */
int64_t			EstimateBytes(int64_t textBytes, bool colored, bool preview);
int64_t			LoadedBytes(const std::vector<TabInfo>& tabs);

/*!
	The indexes of the tabs to unload, least recently shown first, so that the loaded ones fit in
	`limit`. Tabs that are not loaded or must be kept are never chosen, so the result may not be
	enough: see IsOverBudget().
*/
std::vector<size_t>	ChooseUnload(const std::vector<TabInfo>& tabs, int64_t limit);

/*! Whether the tabs still use more than `limit` after `unloaded` are taken out. */
bool			IsOverBudget(const std::vector<TabInfo>& tabs, const std::vector<size_t>& unloaded,
					int64_t limit);

}	// namespace budget


#endif	// TAB_BUDGET_H
