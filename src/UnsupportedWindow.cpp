/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "UnsupportedWindow.h"

#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <String.h>
#include <StringView.h>

#include "Settings.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "UnsupportedWindow"


static const char* const kSettingKey = "warn_binary";
static const uint32 MSG_OPEN_PRESSED = 'oppr';


static BStringView*
Line(const char* text, const BFont* font = be_plain_font)
{
	BStringView* view = new BStringView(NULL, text);
	view->SetFont(font);
	return view;
}


UnsupportedWindow::UnsupportedWindow(BWindow* parent, const entry_ref& ref, bool tooBig)
	:
	BWindow(BRect(0, 0, 100, 100),
		tooBig ? B_TRANSLATE("File too big") : B_TRANSLATE("File type not supported"),
		B_TITLED_WINDOW_LOOK, B_MODAL_SUBSET_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
	fRef(ref),
	fTarget(parent),
	fNever(new BCheckBox("never", B_TRANSLATE("Never show this again"), NULL))
{
	AddToSubset(parent);

	BString heading(tooBig ? B_TRANSLATE("\"%name%\" is too big to be supported.")
		: B_TRANSLATE("\"%name%\" is not a supported file type."));
	BString name(ref.name);
	be_bold_font->TruncateString(&name, B_TRUNCATE_MIDDLE,
		be_bold_font->StringWidth("m") * 24);
	heading.ReplaceFirst("%name%", name);

	BButton* cancel = new BButton("cancel", B_TRANSLATE("Cancel"),
		new BMessage(B_QUIT_REQUESTED));
	BButton* open = new BButton("open", B_TRANSLATE("Open anyway"),
		new BMessage(MSG_OPEN_PRESSED));

	BLayoutBuilder::Group<> layout(this, B_VERTICAL, B_USE_SMALL_SPACING);
	layout.SetInsets(B_USE_WINDOW_INSETS);
	layout.Add(Line(heading.String(), be_bold_font));
	if (tooBig) {
		layout.Add(Line(B_TRANSLATE("Files above 20 MB are not supported.")))
			.Add(Line(B_TRANSLATE("You can still open it to look at it. It opens read-only,")))
			.Add(Line(B_TRANSLATE("showing only the lines on screen, and may be slow.")))
			.AddStrut(B_USE_DEFAULT_SPACING);
		fNever->Hide();
	} else {
		layout.Add(Line(B_TRANSLATE("It is a binary file, such as a picture or a program.")))
			.Add(Line(B_TRANSLATE("You can still open it to look inside. It opens read-only,")))
			.Add(Line(B_TRANSLATE("so that Inkwell cannot damage it.")))
			.AddStrut(B_USE_DEFAULT_SPACING);
	}
	layout.Add(fNever)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(cancel)
			.Add(open)
		.End();

	SetDefaultButton(cancel);
	CenterIn(parent->Frame());
}


void
UnsupportedWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_OPEN_PRESSED:
		{
			BMessage open(MSG_OPEN_UNSUPPORTED);
			open.AddRef("refs", &fRef);
			open.AddBool("never", fNever->Value() == B_CONTROL_ON);
			fTarget.SendMessage(&open);
			PostMessage(B_QUIT_REQUESTED);
			break;
		}

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
UnsupportedWindow::ShouldWarn()
{
	return Settings::GetBool(kSettingKey, true);
}


void
UnsupportedWindow::SetShouldWarn(bool warn)
{
	Settings::SetBool(kSettingKey, warn);
}
