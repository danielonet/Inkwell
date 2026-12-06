/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef BAR_ICONS_H
#define BAR_ICONS_H


#include <GraphicsDefs.h>
#include <Rect.h>

class BView;


/*! The pictures that the rich text bar and the text bar have in common. */
namespace baricons {

enum Icon {
	ICON_UNDO,
	ICON_REDO,
	ICON_CUT,
	ICON_COPY,
	ICON_PASTE
};

/*! Draws `icon` in the middle of `frame`, a button `button` pixels wide, in `ink` on `behind`. */
void	Draw(BView* view, Icon icon, BRect frame, float button, rgb_color ink, rgb_color behind);

}	// namespace baricons


#endif	// BAR_ICONS_H
