/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef FILE_ACTIONS_H
#define FILE_ACTIONS_H


#include <Entry.h>


/*! Changes to files and folders on the disk. */
namespace fileactions {

/*! Makes the folder `name` in `parent`. B_FILE_EXISTS if the name is taken. */
status_t	MakeFolder(const entry_ref& parent, const char* name);

/*! Renames a file or folder. Fills `renamed` on success; B_FILE_EXISTS if the name is taken. */
status_t	Rename(const entry_ref& ref, const char* name, entry_ref* renamed);

/*! Moves a file or folder to the Trash, where Tracker's Put Back finds it again. */
status_t	MoveToTrash(const entry_ref& ref);

/*! The folder that holds `ref`. */
status_t	ParentOf(const entry_ref& ref, entry_ref* parent);

/*! Whether `item` is `folder` or lies somewhere below it. */
bool		IsInside(const entry_ref& item, const entry_ref& folder);

}	// namespace fileactions


#endif	// FILE_ACTIONS_H
