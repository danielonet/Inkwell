/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef FILE_ICONS_H
#define FILE_ICONS_H

#include <Entry.h>
#include <Rect.h>

#include "FileType.h"

class BView;


// Small icons drawn in code, so they stay sharp at any font size. The view's
// drawing state is left as it was.
namespace FileIcons {

// By name; a script without an extension is told apart by its "#!" line.
FileType	TypeOf(const entry_ref& ref);

// The height of an icon next to text in `view`'s font; icons are a quarter
// wider than that.
float	Height(BView* view);
float	Width(float height);

void	DrawFile(BView* view, BRect rect, FileType type);
void	DrawFolder(BView* view, BRect rect, bool open);

}	// namespace FileIcons

#endif	// FILE_ICONS_H
