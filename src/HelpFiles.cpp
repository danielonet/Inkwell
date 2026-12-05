/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "HelpFiles.h"

#include <Application.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>
#include <Roster.h>
#include <String.h>


// Looks for `leaf` beside the program (a source folder: the program is in
// objects.*/), then in the folders of the given kinds.
static status_t
Find(const char* sourceLeaf, const char* installedLeaf, const directory_which* folders,
	size_t count, entry_ref& found)
{
	app_info info;
	if (be_app->GetAppInfo(&info) == B_OK) {
		BPath app(&info.ref);
		BPath folder;
		if (app.GetParent(&folder) == B_OK && folder.GetParent(&folder) == B_OK
			&& folder.Append(sourceLeaf) == B_OK) {
			BEntry entry(folder.Path());
			if (entry.Exists())
				return entry.GetRef(&found);
		}
	}

	for (size_t i = 0; i < count; i++) {
		BPath path;
		if (find_directory(folders[i], &path) != B_OK || path.Append(installedLeaf) != B_OK)
			continue;
		BEntry entry(path.Path());
		if (entry.Exists())
			return entry.GetRef(&found);
	}
	return B_ENTRY_NOT_FOUND;
}


status_t
HelpFiles::OpenPage(const char* page)
{
	const directory_which kFolders[] = {
		B_USER_NONPACKAGED_DOCUMENTATION_DIRECTORY, B_USER_DOCUMENTATION_DIRECTORY,
		B_SYSTEM_NONPACKAGED_DOCUMENTATION_DIRECTORY, B_SYSTEM_DOCUMENTATION_DIRECTORY
	};
	BString source("help/en/");
	source << page;
	BString installed("packages/inkwell/help/en/");
	installed << page;
	entry_ref ref;
	status_t status = Find(source.String(), installed.String(), kFolders,
		sizeof(kFolders) / sizeof(kFolders[0]), ref);
	if (status != B_OK)
		return status;

	// The preferred application for web pages, normally the browser.
	BMessage open(B_REFS_RECEIVED);
	open.AddRef("refs", &ref);
	status = be_roster->Launch("text/html", &open);
	return status == B_ALREADY_RUNNING ? B_OK : status;
}


status_t
HelpFiles::FindSamples(entry_ref& folder)
{
	const directory_which kFolders[] = {
		B_USER_NONPACKAGED_DATA_DIRECTORY, B_USER_DATA_DIRECTORY, B_SYSTEM_DATA_DIRECTORY
	};
	return Find("samples", "Inkwell/samples", kFolders,
		sizeof(kFolders) / sizeof(kFolders[0]), folder);
}
