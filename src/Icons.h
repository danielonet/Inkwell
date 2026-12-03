/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef ICONS_H
#define ICONS_H

class BBitmap;


enum ToolbarIcon {
	ICON_SIDEBAR,
	ICON_EDITOR,
	ICON_SPLIT,
	ICON_PREVIEW
};


// Draws a square toolbar icon in the system's control text color. Needs a
// running BApplication. The caller owns the bitmap; NULL on failure.
BBitmap*	CreateToolbarIcon(ToolbarIcon icon, float size);

#endif	// ICONS_H
