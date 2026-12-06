/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "NameWindow.h"

#include <string>

#include <Alert.h>
#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <String.h>
#include <TextControl.h>
#include <TextView.h>

#include "FileType.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NameWindow"


static const uint32 MSG_OK = 'nmok';


static const char*
ProblemText(NameProblem problem)
{
	switch (problem) {
		case NAME_EMPTY:
			return B_TRANSLATE("The name is empty.");
		case NAME_HAS_SLASH:
			return B_TRANSLATE("A name cannot contain a slash (/).");
		case NAME_IS_DOTS:
			return B_TRANSLATE("A name cannot be \".\" or \"..\".");
		default:
			return B_TRANSLATE("The name is too long.");
	}
}


NameWindow::NameWindow(BWindow* parent, const char* title, const char* label,
	const char* initial, const char* button, BMessage* reply)
	:
	BWindow(BRect(0, 0, 100, 100), title, B_TITLED_WINDOW_LOOK,
		B_FLOATING_SUBSET_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fParent(parent),
	fReply(reply),
	fName(NULL)
{
	AddToSubset(parent);

	fName = new BTextControl("name", label, initial, NULL);
	fName->SetExplicitMinSize(BSize(300, B_SIZE_UNSET));

	BButton* ok = new BButton("ok", button, new BMessage(MSG_OK));
	BButton* cancel = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(B_QUIT_REQUESTED));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fName)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(cancel)
			.Add(ok)
		.End();

	SetDefaultButton(ok);
	CenterIn(parent->Frame());
}


NameWindow::~NameWindow()
{
	delete fReply;
}


void
NameWindow::Show()
{
	BWindow::Show();
	// Called from another window's thread, so this one's looper is not locked.
	if (Lock()) {
		fName->MakeFocus();
		// Without the extension, which is rarely what is meant to change.
		BString text(fName->Text());
		int32 dot = text.FindLast('.');
		if (dot > 0)
			fName->TextView()->Select(0, dot);
		else
			fName->TextView()->SelectAll();
		Unlock();
	}
}


void
NameWindow::MessageReceived(BMessage* message)
{
	if (message->what != MSG_OK) {
		BWindow::MessageReceived(message);
		return;
	}

	NameProblem problem = CheckFileName(fName->Text());
	if (problem != NAME_OK) {
		BAlert* alert = new BAlert(B_TRANSLATE("Name"), ProblemText(problem),
			B_TRANSLATE("OK"), NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->Go();
		fName->MakeFocus();
		return;
	}

	fReply->RemoveName("name");
	fReply->AddString("name", fName->Text());
	fParent->PostMessage(fReply);
	PostMessage(B_QUIT_REQUESTED);
}
