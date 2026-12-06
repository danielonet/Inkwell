/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <stdio.h>

#include "../src/TabBudget.h"

using budget::TabInfo;


static int sFailures = 0;


static void
Check(bool ok, const char* what)
{
	if (!ok) {
		printf("FAILED: %s\n", what);
		sFailures++;
	}
}


static TabInfo
Tab(int64_t bytes, uint64_t shown, bool loaded = true, bool keep = false)
{
	TabInfo info;
	info.bytes = bytes;
	info.lastShown = shown;
	info.loaded = loaded;
	info.keep = keep;
	return info;
}


int
main()
{
	Check(budget::EstimateBytes(100, false, false) == 100, "plain text");
	Check(budget::EstimateBytes(100, true, false) == 300, "colors cost two bytes a byte");
	Check(budget::EstimateBytes(0, false, true) > 1024 * 1024, "a preview costs most");

	std::vector<TabInfo> tabs;
	Check(budget::LoadedBytes(tabs) == 0, "no tabs");
	Check(budget::ChooseUnload(tabs, 0).empty(), "nothing to choose");

	tabs.push_back(Tab(40, 5));
	tabs.push_back(Tab(30, 1));
	tabs.push_back(Tab(50, 3, false));		// not loaded: costs nothing
	tabs.push_back(Tab(20, 2));
	tabs.push_back(Tab(10, 9, true, true));	// kept
	Check(budget::LoadedBytes(tabs) == 100, "only loaded tabs count");
	Check(budget::ChooseUnload(tabs, 100).empty(), "within the budget");

	std::vector<size_t> chosen = budget::ChooseUnload(tabs, 80);
	Check(chosen.size() == 1 && chosen[0] == 1, "the oldest goes first");
	Check(!budget::IsOverBudget(tabs, chosen, 80), "that is enough");

	chosen = budget::ChooseUnload(tabs, 50);
	Check(chosen.size() == 2 && chosen[0] == 1 && chosen[1] == 3, "then the next oldest");

	chosen = budget::ChooseUnload(tabs, 5);
	Check(chosen.size() == 3 && chosen[2] == 0, "all that may go");
	Check(budget::IsOverBudget(tabs, chosen, 5), "the kept tab alone is too much");
	Check(!budget::IsOverBudget(tabs, chosen, 10), "but not for a larger budget");

	if (sFailures > 0) {
		printf("%d tab budget test(s) failed.\n", sFailures);
		return 1;
	}
	printf("All tab budget tests passed.\n");
	return 0;
}
