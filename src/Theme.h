/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef THEME_H
#define THEME_H


#include <GraphicsDefs.h>

#include "Highlight.h"


/*! Colors for the editor, the preview and the sidebar. */
struct Theme {
	const char*	id;			// stable name stored in the settings file
	rgb_color	background;
	rgb_color	text;
	rgb_color	link;
	rgb_color	quote;
	rgb_color	squiggle;	// underline for misspelled words
	rgb_color	syntax[SYNTAX_COUNT];	// code colors, by SyntaxKind

	// File sidebar
	rgb_color	listBackground;
	rgb_color	listText;
	rgb_color	listSelection;		// background of the selected row
	rgb_color	listSelectionText;
};


// Menu order. The settings file stores Theme::id, not the index, so themes
// can be added or reordered freely.
enum {
	THEME_SYSTEM = 0,
	THEME_LIGHT,
	THEME_DARK,
	THEME_SEPIA,
	THEME_SEPIA_DARK,
	THEME_DRACULA,
	THEME_COUNT
};


int32			ThemeCount();
/*! Out of range gives the system theme. */
Theme		ThemeAt(int32 index);
/*! THEME_SYSTEM if the id is unknown. */
int32			ThemeIndexForId(const char* id);
bool		SameColor(const rgb_color& a, const rgb_color& b);
bool		IsDark(const rgb_color& color);
/*! `amount` (0..1) of `b` mixed into `a`. */
rgb_color	Blend(const rgb_color& a, const rgb_color& b, float amount);


#endif	// THEME_H
