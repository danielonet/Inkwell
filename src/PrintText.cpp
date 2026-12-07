/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "PrintText.h"

#include <vector>

#include <Font.h>
#include <PrintJob.h>
#include <Rect.h>
#include <TextView.h>
#include <Window.h>


namespace {

// A page's worth of lines, as the top and the bottom of the text on it.
struct Page {
	float	top;
	float	bottom;
};


const float kPrintFontSize = 10;
// Kept free on every side, whatever margins the printer setup has (a PDF has none at first).
const float kPrintInset = 36;


bool
Configure(BPrintJob& job, BMessage** settings, bool page)
{
	if (*settings != NULL)
		job.SetSettings(new BMessage(**settings));
	if (page ? job.ConfigPage() != B_OK : job.ConfigJob() != B_OK)
		return false;
	delete *settings;
	*settings = job.Settings();
	return true;
}


}	// namespace


status_t
PageSetup(BMessage** settings)
{
	BPrintJob job("Inkwell");
	return Configure(job, settings, true) ? B_OK : B_CANCELED;
}


status_t
PrintText(const char* jobName, const std::string& text, BMessage** settings)
{
	BPrintJob job(jobName);
	if (*settings == NULL && !Configure(job, settings, true))
		return B_CANCELED;
	if (!Configure(job, settings, false))
		return B_CANCELED;

	BRect printable = job.PrintableRect();
	float width = printable.Width() - 2 * kPrintInset;
	float height = printable.Height() - 2 * kPrintInset;

	// The text is laid out in a view that is never shown, as wide as the paper.
	BFont font(be_fixed_font);
	font.SetSize(kPrintFontSize);
	BRect frame(0, 0, width, height);
	BWindow* window = new BWindow(frame, "print", B_UNTYPED_WINDOW, B_NOT_ZOOMABLE);
	BTextView* view = new BTextView(frame, "print text", BRect(0, 0, width, height),
		B_FOLLOW_NONE, B_WILL_DRAW);
	window->AddChild(view);
	view->SetStylable(false);
	view->SetWordWrap(true);
	rgb_color black = {0, 0, 0, 255};
	view->SetFontAndColor(&font, B_FONT_ALL, &black);
	view->SetViewColor(255, 255, 255);
	view->SetTabWidth(4 * font.StringWidth(" "));
	view->SetText(text.c_str(), static_cast<int32>(text.size()));
	view->MakeEditable(false);

	// A page ends at the last line that fits.
	std::vector<Page> pages;
	int32 lines = view->CountLines();
	float top = 0;
	for (int32 line = 0; line < lines; line++) {
		float bottom = view->TextHeight(0, line);
		if (bottom - top > height && line > 0) {
			Page page = {top, view->TextHeight(0, line - 1)};
			pages.push_back(page);
			top = page.bottom;
		}
	}
	Page last = {top, view->TextHeight(0, lines > 0 ? lines - 1 : 0)};
	pages.push_back(last);

	int32 first = job.FirstPage() > 0 ? job.FirstPage() : 1;
	int32 end = job.LastPage() > 0 ? job.LastPage() : static_cast<int32>(pages.size());
	status_t status = B_OK;
	job.BeginJob();
	for (int32 i = first; i <= end && i <= static_cast<int32>(pages.size()); i++) {
		const Page& page = pages[static_cast<size_t>(i - 1)];
		job.DrawView(view, BRect(0, page.top, width, page.bottom),
			BPoint(printable.left + kPrintInset, printable.top + kPrintInset));
		job.SpoolPage();
		if (!job.CanContinue()) {
			status = B_CANCELED;
			break;
		}
	}
	if (status == B_OK)
		job.CommitJob();

	window->Lock();
	window->Quit();
	return status;
}
