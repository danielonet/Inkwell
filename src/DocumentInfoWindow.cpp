/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "DocumentInfoWindow.h"

#include <sys/utsname.h>

#include <Button.h>
#include <Catalog.h>
#include <Clipboard.h>
#include <LayoutBuilder.h>
#include <OS.h>
#include <ScrollView.h>
#include <TextView.h>

#include "SplashWindow.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DocumentInfoWindow"


static const uint32 MSG_COPY_INFO = 'cpin';


// What this program's areas hold in memory, the web views' share included.
static uint64
MemoryUsed()
{
	uint64 bytes = 0;
	area_info area;
	ssize_t cookie = 0;
	while (get_next_area_info(B_CURRENT_TEAM, &cookie, &area) == B_OK)
		bytes += area.ram_size;
	return bytes;
}


static BString
ProgramFacts()
{
	BString facts;
	facts << "Inkwell: " << SplashWindow::VersionText() << "\n";

	BString memory;
	memory.SetToFormat(B_TRANSLATE("Memory used: %.1f MiB"),
		MemoryUsed() / (1024.0 * 1024.0));
	facts << memory << "\n";

	utsname system;
	if (uname(&system) >= 0) {
		facts << system.sysname << " " << system.release << " " << system.version << " "
			<< system.machine << "\n";
	}
	return facts;
}


DocumentInfoWindow::DocumentInfoWindow(BWindow* parent, const BString& facts)
	:
	BWindow(BRect(0, 0, 100, 100), B_TRANSLATE("Document information"),
		B_TITLED_WINDOW_LOOK, B_FLOATING_SUBSET_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fText(new BTextView("facts"))
{
	AddToSubset(parent);

	BString text(facts);
	text << "\n" << ProgramFacts();
	fText->SetText(text.String());
	fText->MakeEditable(false);
	fText->SetWordWrap(true);
	fText->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);

	BScrollView* scroll = new BScrollView("facts scroll", fText, 0, false, true);
	float em = be_plain_font->StringWidth("m");
	scroll->SetExplicitMinSize(BSize(em * 38, em * 20));

	BButton* copy = new BButton("copy", B_TRANSLATE("Copy"), new BMessage(MSG_COPY_INFO));
	BButton* close = new BButton("close", B_TRANSLATE("Close"),
		new BMessage(B_QUIT_REQUESTED));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(scroll)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(copy)
			.Add(close)
		.End();

	SetDefaultButton(close);
	CenterIn(parent->Frame());
}


void
DocumentInfoWindow::MessageReceived(BMessage* message)
{
	if (message->what != MSG_COPY_INFO) {
		BWindow::MessageReceived(message);
		return;
	}

	if (!be_clipboard->Lock())
		return;
	be_clipboard->Clear();
	BMessage* clip = be_clipboard->Data();
	if (clip != NULL) {
		clip->AddData("text/plain", B_MIME_TYPE, fText->Text(), fText->TextLength());
		be_clipboard->Commit();
	}
	be_clipboard->Unlock();
}
