/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "FileActions.h"

#include <string.h>

#include <Directory.h>
#include <FindDirectory.h>
#include <Node.h>
#include <Path.h>
#include <String.h>
#include <Volume.h>


namespace fileactions {


status_t
MakeFolder(const entry_ref& parent, const char* name)
{
	BDirectory directory(&parent);
	status_t status = directory.InitCheck();
	if (status != B_OK)
		return status;
	return directory.CreateDirectory(name, NULL);
}


status_t
Rename(const entry_ref& ref, const char* name, entry_ref* renamed)
{
	BEntry entry(&ref);
	status_t status = entry.InitCheck();
	if (status != B_OK)
		return status;
	// Never replaces another file.
	status = entry.Rename(name, false);
	if (status != B_OK)
		return status;
	return entry.GetRef(renamed);
}


status_t
MoveToTrash(const entry_ref& ref)
{
	BEntry entry(&ref);
	status_t status = entry.InitCheck();
	if (status != B_OK)
		return status;

	BPath original;
	entry.GetPath(&original);

	// The Trash of the volume the file is on, because a move can't leave its volume.
	BVolume volume(ref.device);
	BPath trashPath;
	status = find_directory(B_TRASH_DIRECTORY, &trashPath, true, &volume);
	if (status != B_OK)
		return status;
	BDirectory trash(trashPath.Path());
	status = trash.InitCheck();
	if (status != B_OK)
		return status;

	// A name that is taken gets a number, as Tracker does.
	BString name(ref.name);
	for (int32 number = 2; BEntry(&trash, name.String()).Exists(); number++)
		name.SetToFormat("%s %d", ref.name, static_cast<int>(number));

	status = entry.MoveTo(&trash, name.String());
	if (status != B_OK)
		return status;

	// Put Back reads where the file came from.
	BNode node(&entry);
	if (node.InitCheck() == B_OK && original.InitCheck() == B_OK) {
		const char* path = original.Path();
		node.WriteAttr("_trk/original_path", B_STRING_TYPE, 0, path, strlen(path) + 1);
	}
	return B_OK;
}


status_t
ParentOf(const entry_ref& ref, entry_ref* parent)
{
	BEntry entry(&ref);
	BEntry folder;
	status_t status = entry.GetParent(&folder);
	if (status != B_OK)
		return status;
	return folder.GetRef(parent);
}


bool
IsInside(const entry_ref& item, const entry_ref& folder)
{
	node_ref target;
	if (BEntry(&folder).GetNodeRef(&target) != B_OK)
		return false;

	BEntry entry(&item);
	while (entry.InitCheck() == B_OK) {
		node_ref node;
		if (entry.GetNodeRef(&node) != B_OK)
			return false;
		if (node == target)
			return true;
		BEntry parent;
		if (entry.GetParent(&parent) != B_OK)
			return false;
		entry = parent;
	}
	return false;
}


}	// namespace fileactions
