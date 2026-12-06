/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "TabBudget.h"

#include <algorithm>


namespace budget {

namespace {

// A web view and its page, as a guess until it is measured.
const int64_t kPreviewBytes = 8 * 1024 * 1024;


struct ByAge {
	explicit ByAge(const std::vector<TabInfo>& tabs)
		:
		fTabs(tabs)
	{
	}

	bool operator()(size_t a, size_t b) const
	{
		return fTabs[a].lastShown < fTabs[b].lastShown;
	}

	const std::vector<TabInfo>&	fTabs;
};

}	// namespace


int64_t
EstimateBytes(int64_t textBytes, bool colored, bool preview)
{
	// The text, and two bytes of bookkeeping for each byte when colored.
	int64_t bytes = textBytes * (colored ? 3 : 1);
	return bytes + (preview ? kPreviewBytes : 0);
}


int64_t
LoadedBytes(const std::vector<TabInfo>& tabs)
{
	int64_t total = 0;
	for (size_t i = 0; i < tabs.size(); i++) {
		if (tabs[i].loaded)
			total += tabs[i].bytes;
	}
	return total;
}


std::vector<size_t>
ChooseUnload(const std::vector<TabInfo>& tabs, int64_t limit)
{
	std::vector<size_t> candidates;
	for (size_t i = 0; i < tabs.size(); i++) {
		if (tabs[i].loaded && !tabs[i].keep)
			candidates.push_back(i);
	}
	std::stable_sort(candidates.begin(), candidates.end(), ByAge(tabs));

	std::vector<size_t> chosen;
	int64_t total = LoadedBytes(tabs);
	for (size_t i = 0; i < candidates.size() && total > limit; i++) {
		chosen.push_back(candidates[i]);
		total -= tabs[candidates[i]].bytes;
	}
	return chosen;
}


bool
IsOverBudget(const std::vector<TabInfo>& tabs, const std::vector<size_t>& unloaded, int64_t limit)
{
	int64_t total = LoadedBytes(tabs);
	for (size_t i = 0; i < unloaded.size(); i++)
		total -= tabs[unloaded[i]].bytes;
	return total > limit;
}

}	// namespace budget
