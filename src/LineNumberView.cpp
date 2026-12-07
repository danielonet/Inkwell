/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "LineNumberView.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <Font.h>
#include <TextView.h>


static const int32 kMinimumDigits = 3;
static const float kPadding = 6;


LineNumberView::LineNumberView(BTextView* text)
	:
	BView("line numbers", B_WILL_DRAW),
	fText(text),
	fBackground(ui_color(B_PANEL_BACKGROUND_COLOR)),
	fNumber(ui_color(B_PANEL_TEXT_COLOR)),
	fDigits(0),
	fFont(*be_fixed_font)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetFont(&fFont);
	_UpdateWidth();
}


void
LineNumberView::ApplyTheme(const Theme& theme)
{
	fBackground = Blend(theme.background, theme.text, 0.06f);
	fNumber = Blend(theme.background, theme.text, 0.55f);
	Invalidate();
}


void
LineNumberView::SetTextFont(const BFont& font)
{
	fFont = font;
	SetFont(&fFont);
	fDigits = 0;		// the width is figured again
	Refresh();
}


void
LineNumberView::Refresh()
{
	_UpdateWidth();
	Invalidate();
}


// Room for the number of the last line.
void
LineNumberView::_UpdateWidth()
{
	const char* text = fText->Text();
	int32 length = fText->TextLength();
	int32 lines = 1;
	for (int32 i = 0; i < length; i++) {
		if (text[i] == '\n')
			lines++;
	}
	char digits[16];
	int32 count = snprintf(digits, sizeof(digits), "%d", static_cast<int>(lines));
	if (count < kMinimumDigits)
		count = kMinimumDigits;
	if (count == fDigits)
		return;

	fDigits = count;
	float width = ceilf(fFont.StringWidth("0") * count) + 2 * kPadding;
	SetExplicitMinSize(BSize(width, 0));
	SetExplicitMaxSize(BSize(width, B_SIZE_UNLIMITED));
	SetExplicitPreferredSize(BSize(width, B_SIZE_UNSET));
	InvalidateLayout();
}


void
LineNumberView::Draw(BRect updateRect)
{
	SetHighColor(fBackground);
	FillRect(updateRect);

	const char* text = fText->Text();
	int32 length = fText->TextLength();
	int32 visualLines = fText->CountLines();
	if (visualLines <= 0)
		return;

	font_height height;
	fFont.GetHeight(&height);
	float ascent = ceilf(height.ascent);

	// The first line in view, and the number of the paragraph it belongs to.
	int32 first = fText->LineAt(BPoint(0, fText->Bounds().top));
	if (first < 0)
		first = 0;
	int32 number = 1;
	int32 firstOffset = fText->OffsetAt(first);
	for (int32 i = 0; i < firstOffset && i < length; i++) {
		if (text[i] == '\n')
			number++;
	}

	SetFont(&fFont);
	SetHighColor(fNumber);
	SetLowColor(fBackground);
	float right = Bounds().right - kPadding;
	for (int32 line = first; line < visualLines; line++) {
		int32 offset = fText->OffsetAt(line);
		bool starts = offset == 0 || (offset <= length && text[offset - 1] == '\n');
		if (starts && line > first)
			number++;

		BPoint top = ConvertFromScreen(fText->ConvertToScreen(fText->PointAt(offset)));
		if (top.y > updateRect.bottom)
			break;
		if (!starts)
			continue;

		char label[16];
		snprintf(label, sizeof(label), "%d", static_cast<int>(number));
		DrawString(label, BPoint(right - fFont.StringWidth(label), top.y + ascent));
	}
}
