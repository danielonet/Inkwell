/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "EditBar.h"

#include <math.h>
#include <stdio.h>

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <String.h>
#include <Window.h>

#include "BarIcons.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "EditBar"


namespace {

enum Icon {
	kUndo, kRedo, kFind, kFindNext, kBigger, kSmaller, kZoom, kCut, kCopy, kPaste, kSpaces,
	kBreaks, kWrap, kPrint
};


struct Item {
	Icon		icon;
	int32		group;
	uint32		what;
	const char*	label;
};


// In the order shown.
const Item kItems[] = {
	{kUndo, 0, B_UNDO, B_TRANSLATE_MARK("Undo")},
	{kRedo, 0, B_REDO, B_TRANSLATE_MARK("Redo")},
	{kFind, 1, MSG_FIND, B_TRANSLATE_MARK("Find and replace")},
	{kFindNext, 1, MSG_FIND_NEXT, B_TRANSLATE_MARK("Find next")},
	{kBigger, 2, MSG_ZOOM_IN, B_TRANSLATE_MARK("Bigger")},
	{kSmaller, 2, MSG_ZOOM_OUT, B_TRANSLATE_MARK("Smaller")},
	{kZoom, 2, MSG_ZOOM_RESET, B_TRANSLATE_MARK("Normal size")},
	{kCut, 3, B_CUT, B_TRANSLATE_MARK("Cut")},
	{kCopy, 3, B_COPY, B_TRANSLATE_MARK("Copy")},
	{kPaste, 3, B_PASTE, B_TRANSLATE_MARK("Paste")},
	{kSpaces, 4, MSG_TOGGLE_SPACES, B_TRANSLATE_MARK("Show tabs and spaces")},
	{kBreaks, 4, MSG_TOGGLE_BREAKS, B_TRANSLATE_MARK("Show line breaks")},
	{kWrap, 4, MSG_TOGGLE_WRAP, B_TRANSLATE_MARK("Word wrap")},
	{kPrint, 5, MSG_PRINT, B_TRANSLATE_MARK("Print")}
};
const int32 kItemCount = static_cast<int32>(sizeof(kItems) / sizeof(kItems[0]));

}	// namespace


EditBar::EditBar()
	:
	BView("edit bar", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fFrames(kItemCount),
	fButton(ceilf(be_plain_font->Size() * 2.0f)),
	fHover(-1),
	fPressed(-1)
{
	EditBarState none = {false, false, false, false, false, false, false, 100, false, false};
	fState = none;
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	float height = fButton + 8;
	SetExplicitMinSize(BSize(fButton * 2, height));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, height));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, height));
}


void
EditBar::SetTarget(const BMessenger& target)
{
	fTarget = target;
}


void
EditBar::SetState(const EditBarState& state)
{
	if (state.canUndo == fState.canUndo && state.canRedo == fState.canRedo
		&& state.canCut == fState.canCut && state.canCopy == fState.canCopy
		&& state.canPaste == fState.canPaste && state.canFind == fState.canFind
		&& state.canZoom == fState.canZoom && state.zoom == fState.zoom
		&& state.showSpaces == fState.showSpaces && state.showBreaks == fState.showBreaks
		&& state.wordWrap == fState.wordWrap && state.canPrint == fState.canPrint) {
		return;
	}
	fState = state;
	Invalidate();
}


void
EditBar::GetPreferredSize(float* width, float* height)
{
	float total = 8;
	int32 group = -1;
	for (int32 i = 0; i < kItemCount; i++) {
		if (group >= 0 && kItems[i].group != group)
			total += 9;
		group = kItems[i].group;
		total += _Width(i) + 1;
	}
	if (width != NULL)
		*width = total;
	if (height != NULL)
		*height = fButton + 8;
}


void
EditBar::AttachedToWindow()
{
	BView::AttachedToWindow();
	_Layout();
}


void
EditBar::FrameResized(float, float)
{
	Invalidate();
}


float
EditBar::_Width(int32 item) const
{
	return kItems[item].icon == kZoom ? fButton * 1.8f : fButton;
}


void
EditBar::_Layout()
{
	fSeparators.clear();
	float x = 4;
	int32 group = -1;
	for (int32 i = 0; i < kItemCount; i++) {
		if (group >= 0 && kItems[i].group != group) {
			fSeparators.push_back(x + 3);
			x += 9;
		}
		group = kItems[i].group;
		fFrames[i].Set(x, 4, x + _Width(i) - 1, 4 + fButton - 1);
		x += _Width(i) + 1;
	}
}


bool
EditBar::_IsEnabled(int32 item) const
{
	switch (kItems[item].icon) {
		case kUndo:
			return fState.canUndo;
		case kRedo:
			return fState.canRedo;
		case kFind:
		case kFindNext:
			return fState.canFind;
		case kBigger:
		case kSmaller:
		case kZoom:
		case kSpaces:
		case kBreaks:
		case kWrap:
			return fState.canZoom;
		case kPrint:
			return fState.canPrint;
		case kCut:
			return fState.canCut;
		case kCopy:
			return fState.canCopy;
		case kPaste:
			return fState.canPaste;
	}
	return true;
}


bool
EditBar::_IsActive(int32 item) const
{
	return (kItems[item].icon == kSpaces && fState.showSpaces)
		|| (kItems[item].icon == kBreaks && fState.showBreaks)
		|| (kItems[item].icon == kWrap && fState.wordWrap);
}


int32
EditBar::_ItemAt(BPoint where) const
{
	for (int32 i = 0; i < kItemCount; i++) {
		if (fFrames[i].Contains(where))
			return i;
	}
	return -1;
}


void
EditBar::MouseDown(BPoint where)
{
	int32 item = _ItemAt(where);
	if (item < 0 || !_IsEnabled(item))
		return;
	fPressed = item;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	Invalidate(fFrames[item]);
}


void
EditBar::MouseUp(BPoint where)
{
	int32 pressed = fPressed;
	fPressed = -1;
	if (pressed < 0)
		return;
	Invalidate(fFrames[pressed]);
	if (_ItemAt(where) == pressed && fTarget.IsValid())
		fTarget.SendMessage(kItems[pressed].what);
}


void
EditBar::MouseMoved(BPoint where, uint32 transit, const BMessage*)
{
	int32 hover = transit == B_EXITED_VIEW ? -1 : _ItemAt(where);
	if (hover == fHover)
		return;
	fHover = hover;
	if (hover < 0)
		SetToolTip(static_cast<const char*>(NULL));
	else
		SetToolTip(B_TRANSLATE_NOCOLLECT(kItems[hover].label));
	Invalidate();
}


void
EditBar::Draw(BRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	SetHighColor(tint_color(panel, B_DARKEN_2_TINT));
	StrokeLine(Bounds().LeftBottom(), Bounds().RightBottom());
	for (size_t i = 0; i < fSeparators.size(); i++)
		StrokeLine(BPoint(fSeparators[i], 7), BPoint(fSeparators[i], fButton));

	for (int32 i = 0; i < kItemCount; i++)
		_DrawItem(i, fFrames[i]);
}


void
EditBar::_DrawItem(int32 item, BRect frame)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color ink = ui_color(B_PANEL_TEXT_COLOR);
	bool enabled = _IsEnabled(item);

	if (_IsActive(item) || fPressed == item) {
		SetHighColor(tint_color(panel, B_DARKEN_2_TINT));
		FillRoundRect(frame, 3, 3);
	}
	if (enabled && (fHover == item || _IsActive(item))) {
		SetHighColor(tint_color(panel, B_DARKEN_2_TINT));
		StrokeRoundRect(frame, 3, 3);
	}
	if (!enabled)
		ink = mix_color(ink, panel, 165);
	_DrawIcon(item, frame, ink);
}


void
EditBar::_DrawIcon(int32 item, BRect frame, rgb_color ink)
{
	const Icon icon = kItems[item].icon;
	rgb_color behind = ui_color(B_PANEL_BACKGROUND_COLOR);

	switch (icon) {
		case kUndo:
			baricons::Draw(this, baricons::ICON_UNDO, frame, fButton, ink, behind);
			return;
		case kRedo:
			baricons::Draw(this, baricons::ICON_REDO, frame, fButton, ink, behind);
			return;
		case kCut:
			baricons::Draw(this, baricons::ICON_CUT, frame, fButton, ink, behind);
			return;
		case kCopy:
			baricons::Draw(this, baricons::ICON_COPY, frame, fButton, ink, behind);
			return;
		case kPaste:
			baricons::Draw(this, baricons::ICON_PASTE, frame, fButton, ink, behind);
			return;
		default:
			break;
	}

	SetHighColor(ink);
	SetLowColor(behind);
	SetDrawingMode(B_OP_OVER);

	float unit = floorf(fButton * 0.7f) / 16;
	float originX = floorf(frame.left + (frame.Width() + 1 - 16 * unit) / 2);
	float originY = floorf(frame.top + (frame.Height() + 1 - 16 * unit) / 2);
	auto point = [=](float x, float y) {
		return BPoint(originX + x * unit, originY + y * unit);
	};

	BFont font(be_plain_font);
	font_height metrics;
	be_plain_font->GetHeight(&metrics);
	float baseline = floorf(frame.top + (frame.Height() + metrics.ascent - metrics.descent) / 2
		+ 0.5f);

	switch (icon) {
		case kFind:
		case kFindNext:
			// A magnifying glass; for the next match, an arrow beside it.
			SetPenSize(1.6f);
			StrokeEllipse(point(6.5f, 6.5f), 4.2f * unit, 4.2f * unit);
			StrokeLine(point(9.8f, 9.8f), point(14, 14));
			SetPenSize(1);
			if (icon == kFindNext) {
				FillTriangle(point(10, 1.5f), point(15, 1.5f), point(12.5f, 5));
			}
			break;

		case kBigger:
		case kSmaller:
		{
			font.SetSize(be_plain_font->Size() * 1.25f);
			SetFont(&font);
			float width = font.StringWidth("A");
			DrawString("A", BPoint(floorf(originX + 1 * unit), originY + 13 * unit));
			SetPenSize(1.4f);
			float x = originX + (2 + width / unit) * unit + 2;
			if (x + 6 * unit > frame.right)
				x = frame.right - 6 * unit;
			float y = originY + 5 * unit;
			StrokeLine(BPoint(x, y), BPoint(x + 5 * unit, y));
			if (icon == kBigger)
				StrokeLine(BPoint(x + 2.5f * unit, y - 2.5f * unit),
					BPoint(x + 2.5f * unit, y + 2.5f * unit));
			SetPenSize(1);
			break;
		}

		case kZoom:
		{
			char label[16];
			snprintf(label, sizeof(label), "%d%%", static_cast<int>(fState.zoom));
			SetFont(&font);
			float width = font.StringWidth(label);
			DrawString(label, BPoint(floorf(frame.left + (frame.Width() + 1 - width) / 2),
				baseline));
			break;
		}

		case kSpaces:
		{
			// A tab arrow and a space dot, the way they are marked in the text.
			font.SetSize(be_plain_font->Size() * 1.2f);
			SetFont(&font);
			const char* mark = "\xE2\x86\x92\xC2\xB7";
			float width = font.StringWidth(mark);
			DrawString(mark, BPoint(floorf(frame.left + (frame.Width() + 1 - width) / 2),
				baseline));
			break;
		}

		case kBreaks:
		{
			font.SetSize(be_plain_font->Size() * 1.3f);
			SetFont(&font);
			const char* mark = "\xC2\xB6";
			float width = font.StringWidth(mark);
			DrawString(mark, BPoint(floorf(frame.left + (frame.Width() + 1 - width) / 2),
				baseline));
			break;
		}

		case kWrap:
			// Two lines, the second one running off to the right and coming back below.
			SetPenSize(1.4f);
			StrokeLine(point(1, 3), point(15, 3));
			StrokeLine(point(1, 8), point(14, 8));
			StrokeLine(point(14, 8), point(14, 12.5f));
			StrokeLine(point(14, 12.5f), point(7, 12.5f));
			SetPenSize(1);
			FillTriangle(point(5, 12.5f), point(8, 10), point(8, 15));
			break;

		case kPrint:
			// A printer: the paper above, the body, the paper coming out.
			SetPenSize(1.2f);
			StrokeRect(BRect(point(4, 1), point(12, 6)));
			StrokeRect(BRect(point(1, 6), point(15, 12)));
			StrokeRect(BRect(point(4, 10), point(12, 15)));
			SetPenSize(1);
			break;

		default:
			break;
	}

	SetPenSize(1);
	SetDrawingMode(B_OP_COPY);
}
