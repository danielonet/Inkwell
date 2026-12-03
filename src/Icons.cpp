/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */

#include "Icons.h"

#include <Bitmap.h>
#include <InterfaceDefs.h>
#include <View.h>


// All coordinates are on a 16 x 16 grid; the view's scale fits it to size.
static void
DrawWindowFrame(BView* view)
{
	view->StrokeRoundRect(BRect(1.5, 2.5, 14.5, 13.5), 1.5, 1.5);
}


static void
DrawIcon(BView* view, ToolbarIcon icon)
{
	switch (icon) {
		case ICON_SIDEBAR:
			DrawWindowFrame(view);
			view->FillRect(BRect(2, 3, 6, 13));
			break;

		case ICON_EDITOR:
			// A pencil.
			view->StrokeLine(BPoint(2.5, 13.5), BPoint(3.5, 10));
			view->StrokeLine(BPoint(3.5, 10), BPoint(11, 2.5));
			view->StrokeLine(BPoint(11, 2.5), BPoint(13.5, 5));
			view->StrokeLine(BPoint(13.5, 5), BPoint(6, 12.5));
			view->StrokeLine(BPoint(6, 12.5), BPoint(2.5, 13.5));
			view->StrokeLine(BPoint(9, 4.5), BPoint(11.5, 7));
			break;

		case ICON_SPLIT:
			DrawWindowFrame(view);
			view->StrokeLine(BPoint(8, 3), BPoint(8, 13));
			for (int y = 5; y <= 11; y += 3) {
				view->StrokeLine(BPoint(3.5, y), BPoint(6, y));
				view->StrokeLine(BPoint(10, y), BPoint(12.5, y));
			}
			break;

		case ICON_PREVIEW:
			// An eye.
		{
			BPoint top[4] = {BPoint(1, 8), BPoint(5, 2), BPoint(11, 2),
				BPoint(15, 8)};
			BPoint bottom[4] = {BPoint(1, 8), BPoint(5, 14), BPoint(11, 14),
				BPoint(15, 8)};
			view->StrokeBezier(top);
			view->StrokeBezier(bottom);
			view->FillEllipse(BPoint(8, 8), 2.2, 2.2);
			break;
		}
	}
}


BBitmap*
CreateToolbarIcon(ToolbarIcon icon, float size)
{
	BRect bounds(0, 0, size - 1, size - 1);
	BBitmap* bitmap = new BBitmap(bounds, B_BITMAP_ACCEPTS_VIEWS, B_RGBA32);
	if (bitmap->InitCheck() != B_OK || !bitmap->Lock()) {
		delete bitmap;
		return NULL;
	}

	BView* view = new BView(bounds, "icon", B_FOLLOW_NONE, B_WILL_DRAW);
	bitmap->AddChild(view);

	// Start fully transparent, then composite the strokes onto it.
	view->SetDrawingMode(B_OP_COPY);
	view->SetHighColor(0, 0, 0, 0);
	view->FillRect(bounds);

	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_COMPOSITE);
	view->SetHighColor(ui_color(B_CONTROL_TEXT_COLOR));
	view->SetScale(size / 16);
	view->SetPenSize(1.3);
	DrawIcon(view, icon);
	view->Sync();

	bitmap->RemoveChild(view);
	delete view;
	bitmap->Unlock();
	return bitmap;
}
