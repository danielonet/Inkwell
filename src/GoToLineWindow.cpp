/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "GoToLineWindow.h"

#include <stdlib.h>

#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <String.h>
#include <TextControl.h>
#include <TextView.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "GoToLineWindow"


static const uint32 MSG_OK = 'gook';


GoToLineWindow::GoToLineWindow(BWindow* parent, int32 current, int32 last)
	:
	BWindow(BRect(0, 0, 100, 100), B_TRANSLATE("Go to line"), B_TITLED_WINDOW_LOOK,
		B_FLOATING_SUBSET_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fParent(parent),
	fLast(last < 1 ? 1 : last),
	fLine(NULL)
{
	AddToSubset(parent);

	BString label(B_TRANSLATE("Line (1 to %last%):"));
	BString lastText;
	lastText << fLast;
	label.ReplaceFirst("%last%", lastText);

	BString start;
	start << current;
	fLine = new BTextControl("line", label.String(), start.String(), NULL);
	// Digits only.
	for (int c = 32; c < 127; c++) {
		if (c < '0' || c > '9')
			fLine->TextView()->DisallowChar(c);
	}

	BButton* ok = new BButton("ok", B_TRANSLATE("Go"), new BMessage(MSG_OK));
	BButton* cancel = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(B_QUIT_REQUESTED));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fLine)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(cancel)
			.Add(ok)
		.End();

	SetDefaultButton(ok);
	CenterIn(parent->Frame());
}


void
GoToLineWindow::Show()
{
	BWindow::Show();
	// Called from another window's thread, so this one's looper is not locked.
	if (Lock()) {
		fLine->MakeFocus();
		fLine->TextView()->SelectAll();
		Unlock();
	}
}


void
GoToLineWindow::MessageReceived(BMessage* message)
{
	if (message->what != MSG_OK) {
		BWindow::MessageReceived(message);
		return;
	}

	int32 line = static_cast<int32>(strtol(fLine->Text(), NULL, 10));
	if (line < 1)
		line = 1;
	if (line > fLast)
		line = fLast;

	BMessage go(MSG_GO_TO_LINE);
	go.AddInt32("line", line);
	fParent->PostMessage(&go);
	PostMessage(B_QUIT_REQUESTED);
}
