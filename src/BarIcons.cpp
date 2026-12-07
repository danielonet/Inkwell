/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "BarIcons.h"

#include <math.h>

#include <View.h>


namespace baricons {


void
Draw(BView* view, Icon icon, BRect frame, float button, rgb_color ink, rgb_color behind)
{
	view->SetHighColor(ink);
	view->SetLowColor(behind);
	view->SetDrawingMode(B_OP_OVER);

	// Icons are drawn on a 16 x 16 grid in the middle of the button.
	float unit = floorf(button * 0.7f) / 16;
	float originX = floorf(frame.left + (frame.Width() + 1 - 16 * unit) / 2);
	float originY = floorf(frame.top + (frame.Height() + 1 - 16 * unit) / 2);
	auto point = [=](float x, float y) {
		return BPoint(originX + x * unit, originY + y * unit);
	};
	auto area = [=](float left, float top, float right, float bottom) {
		return BRect(point(left, top), point(right, bottom));
	};

	switch (icon) {
		case ICON_UNDO:
		case ICON_REDO:
		{
			bool undo = icon == ICON_UNDO;
			view->SetPenSize(1.6f);
			view->StrokeArc(point(8, 10), 5.5f * unit, 5 * unit, 0, 180);
			view->SetPenSize(1);
			float x = undo ? 2.5f : 13.5f;
			view->FillTriangle(point(x - 3, 8), point(x + 3, 8), point(x, 13));
			break;
		}

		case ICON_CUT:
			view->StrokeLine(point(4, 1.5f), point(10.5f, 11));
			view->StrokeLine(point(12, 1.5f), point(5.5f, 11));
			view->StrokeEllipse(point(4, 12.5f), 2.2f * unit, 2.2f * unit);
			view->StrokeEllipse(point(12, 12.5f), 2.2f * unit, 2.2f * unit);
			break;

		case ICON_COPY:
			view->StrokeRect(area(2, 1.5f, 10, 11.5f));
			view->SetHighColor(behind);
			view->FillRect(area(6, 5, 14, 15));
			view->SetHighColor(ink);
			view->StrokeRect(area(6, 5, 14, 15));
			break;

		case ICON_PASTE:
			view->StrokeRoundRect(area(2, 2.5f, 12, 14.5f), 2, 2);
			view->FillRect(area(5, 1, 9, 4));
			view->SetHighColor(behind);
			view->FillRect(area(7, 7, 15, 15.5f));
			view->SetHighColor(ink);
			view->StrokeRect(area(7, 7, 15, 15.5f));
			view->StrokeLine(point(9, 10), point(13, 10));
			view->StrokeLine(point(9, 12.5f), point(13, 12.5f));
			break;
	}

	view->SetPenSize(1);
	view->SetDrawingMode(B_OP_COPY);
}


}	// namespace baricons
