/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "FindWindow.h"

#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "FindWindow"


static const uint32 MSG_NEXT = 'fnxt';
static const uint32 MSG_PREVIOUS = 'fprv';
static const uint32 MSG_REPLACE = 'frpl';
static const uint32 MSG_REPLACE_ALL = 'frla';


FindWindow::FindWindow(BWindow* parent, const char* find)
	:
	BWindow(BRect(0, 0, 100, 100), B_TRANSLATE("Find and replace"), B_TITLED_WINDOW_LOOK,
		B_FLOATING_SUBSET_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
	fParent(parent),
	fFind(NULL),
	fReplace(NULL),
	fCase(NULL),
	fStatus(NULL)
{
	AddToSubset(parent);

	fFind = new BTextControl("find", B_TRANSLATE("Find:"), find, NULL);
	fReplace = new BTextControl("replace", B_TRANSLATE("Replace with:"), "", NULL);
	fCase = new BCheckBox("case", B_TRANSLATE("Match case"), NULL);
	fStatus = new BStringView("status", "");
	fStatus->SetExplicitMinSize(BSize(240, B_SIZE_UNSET));

	BButton* previous = new BButton("previous", B_TRANSLATE("Previous"),
		new BMessage(MSG_PREVIOUS));
	BButton* next = new BButton("next", B_TRANSLATE("Next"), new BMessage(MSG_NEXT));
	BButton* replace = new BButton("replace button", B_TRANSLATE("Replace"),
		new BMessage(MSG_REPLACE));
	BButton* all = new BButton("all", B_TRANSLATE("Replace all"), new BMessage(MSG_REPLACE_ALL));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.AddGrid(B_USE_SMALL_SPACING, B_USE_SMALL_SPACING)
			.Add(fFind->CreateLabelLayoutItem(), 0, 0)
			.Add(fFind->CreateTextViewLayoutItem(), 1, 0)
			.Add(fReplace->CreateLabelLayoutItem(), 0, 1)
			.Add(fReplace->CreateTextViewLayoutItem(), 1, 1)
		.End()
		.Add(fCase)
		.AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
			.Add(previous)
			.Add(next)
			.AddStrut(B_USE_DEFAULT_SPACING)
			.Add(replace)
			.Add(all)
		.End()
		.Add(fStatus);

	SetDefaultButton(next);
	CenterIn(parent->Frame());
}


bool
FindWindow::QuitRequested()
{
	fParent->PostMessage(MSG_FIND_CLOSED);
	return true;
}


void
FindWindow::Reopen(const char* find)
{
	if (Lock()) {
		if (find != NULL && find[0] != '\0')
			fFind->SetText(find);
		fStatus->SetText("");
		fFind->MakeFocus();
		fFind->TextView()->SelectAll();
		Unlock();
	}
	Activate();
}


void
FindWindow::_Send(const char* action)
{
	BMessage message(MSG_FIND_ACTION);
	message.AddString("action", action);
	message.AddString("find", fFind->Text());
	message.AddString("replace", fReplace->Text());
	message.AddBool("case", fCase->Value() == B_CONTROL_ON);
	fParent->PostMessage(&message);
}


void
FindWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_NEXT:
			_Send("next");
			break;
		case MSG_PREVIOUS:
			_Send("previous");
			break;
		case MSG_REPLACE:
			_Send("replace");
			break;
		case MSG_REPLACE_ALL:
			_Send("all");
			break;
		case MSG_FIND_STATUS:
			fStatus->SetText(message->GetString("text", ""));
			break;
		default:
			BWindow::MessageReceived(message);
			break;
	}
}
