/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "Theme.h"

#include <string.h>

#include <InterfaceDefs.h>


static rgb_color
Rgb(uint8 red, uint8 green, uint8 blue)
{
	rgb_color color = {red, green, blue, 255};
	return color;
}


// Spelling squiggles: a deep red reads well on light backgrounds but almost
// disappears on dark ones, which get a lighter red instead.
static const rgb_color kSquiggleOnLight = {0xC8, 0x1E, 0x1E, 255};
static const rgb_color kSquiggleOnDark = {0xFF, 0x6B, 0x6B, 255};


bool
IsDark(const rgb_color& color)
{
	return color.red * 299 + color.green * 587 + color.blue * 114 < 128000;
}


rgb_color
Blend(const rgb_color& a, const rgb_color& b, float amount)
{
	return Rgb(static_cast<uint8>(a.red + (b.red - a.red) * amount),
		static_cast<uint8>(a.green + (b.green - a.green) * amount),
		static_cast<uint8>(a.blue + (b.blue - a.blue) * amount));
}


int32
ThemeCount()
{
	return THEME_COUNT;
}


Theme
ThemeAt(int32 index)
{
	Theme theme;
	bool fixed = true;
	switch (index) {
		case THEME_LIGHT:
			theme.id = "light";
			theme.background = Rgb(0xFF, 0xFF, 0xFF);
			theme.text = Rgb(0x1E, 0x1E, 0x1E);
			theme.link = Rgb(0x0B, 0x5F, 0xB0);
			theme.quote = Rgb(0x6B, 0x6B, 0x6B);
			theme.squiggle = kSquiggleOnLight;
			break;

		case THEME_DARK:
			theme.id = "dark";
			theme.background = Rgb(0x1E, 0x1E, 0x1E);
			theme.text = Rgb(0xD8, 0xD8, 0xD8);
			theme.link = Rgb(0x6C, 0xB6, 0xFF);
			theme.quote = Rgb(0x9A, 0x9A, 0x9A);
			theme.squiggle = kSquiggleOnDark;
			break;

		case THEME_SEPIA:
			theme.id = "sepia";
			theme.background = Rgb(0xF4, 0xEC, 0xD8);
			theme.text = Rgb(0x3B, 0x2F, 0x20);
			theme.link = Rgb(0x8A, 0x4B, 0x08);
			theme.quote = Rgb(0x7A, 0x6A, 0x55);
			theme.squiggle = kSquiggleOnLight;
			break;

		case THEME_SEPIA_DARK:
			theme.id = "sepia-dark";
			theme.background = Rgb(0x2A, 0x22, 0x19);
			theme.text = Rgb(0xE6, 0xD9, 0xBF);
			theme.link = Rgb(0xE0, 0xA4, 0x58);
			theme.quote = Rgb(0xA8, 0x96, 0x7B);
			theme.squiggle = kSquiggleOnDark;
			break;

		case THEME_DRACULA:
			// Dracula palette (draculatheme.com). Its "comment" color is too
			// faint for body text, so quotes use Dracula purple instead.
			theme.id = "dracula";
			theme.background = Rgb(0x28, 0x2A, 0x36);
			theme.text = Rgb(0xF8, 0xF8, 0xF2);
			theme.link = Rgb(0x8B, 0xE9, 0xFD);
			theme.quote = Rgb(0xBD, 0x93, 0xF9);
			theme.squiggle = Rgb(0xFF, 0x55, 0x55);	// Dracula red
			break;

		default:
			fixed = false;
			theme.id = "system";
			theme.background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
			theme.text = ui_color(B_DOCUMENT_TEXT_COLOR);
			theme.link = ui_color(B_LINK_TEXT_COLOR);
			theme.quote = Blend(theme.text, theme.background, 0.4f);
			theme.squiggle = IsDark(theme.background) ? kSquiggleOnDark
				: kSquiggleOnLight;
			theme.listBackground = ui_color(B_LIST_BACKGROUND_COLOR);
			theme.listText = ui_color(B_LIST_ITEM_TEXT_COLOR);
			theme.listSelection = ui_color(B_LIST_SELECTED_BACKGROUND_COLOR);
			theme.listSelectionText = ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR);
			break;
	}

	// "System colors" borrows the code colors that suit its background.
	const char* palette = fixed ? theme.id
		: IsDark(theme.background) ? "dark" : "light";
	theme.syntax[SYNTAX_TEXT] = theme.text;
	for (int32 i = SYNTAX_TEXT + 1; i < SYNTAX_COUNT; i++) {
		uint32 color = SyntaxColor(palette, static_cast<SyntaxKind>(i));
		theme.syntax[i] = Rgb(color >> 16, (color >> 8) & 0xFF, color & 0xFF);
	}

	if (fixed) {
		// The sidebar matches the editor; the selected row is tinted with the
		// link color.
		theme.listBackground = theme.background;
		theme.listText = theme.text;
		theme.listSelection = Blend(theme.background, theme.link, 0.3f);
		theme.listSelectionText = theme.text;
	}
	return theme;
}


int32
ThemeIndexForId(const char* id)
{
	if (id == NULL)
		return THEME_SYSTEM;
	for (int32 i = 0; i < THEME_COUNT; i++) {
		if (strcmp(ThemeAt(i).id, id) == 0)
			return i;
	}
	return THEME_SYSTEM;
}


bool
SameColor(const rgb_color& a, const rgb_color& b)
{
	return a.red == b.red && a.green == b.green && a.blue == b.blue;
}
