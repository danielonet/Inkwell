/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "MarkdownView.h"

#include <string.h>

#include <vector>

#include <Clipboard.h>
#include <Message.h>

#include "MarkdownHtml.h"
#include "TextFacts.h"


// Calls kept until the page has loaded, made in this order.
enum {
	SLOT_CONTENT,
	SLOT_READING
};


MarkdownView::MarkdownView(const char* name)
	:
	WebHost(name, "preview.html"),
	fZoom(100),
	fReading(READING_OFF)
{
	SetTheme(ThemeAt(THEME_SYSTEM));
	_SendReading();
}


void
MarkdownView::SetMarkdown(const char* text, size_t length)
{
	fHtml = markdown::ToHtml(text, length);
	_Send();
}


static BString
Hex(const rgb_color& color)
{
	BString hex;
	hex.SetToFormat("#%02x%02x%02x", color.red, color.green, color.blue);
	return hex;
}


void
MarkdownView::SetTheme(const Theme& theme)
{
	bool dark = IsDark(theme.background);
	fColors = "";
	fColors << Hex(theme.background) << ' ' << Hex(theme.text) << ' '
		<< Hex(theme.link) << ' ' << Hex(theme.quote) << ' '
		<< Hex(Blend(theme.background, theme.text, 0.07f)) << ' '
		<< Hex(Blend(theme.background, theme.text, 0.25f)) << ' '
		<< (dark ? "1" : "0");
	SetViewColor(theme.background);
	_Send();
}


void
MarkdownView::SetZoom(int percent)
{
	if (percent == fZoom)
		return;
	fZoom = percent;
	_Send();
}


void
MarkdownView::SetLinkTarget(const BMessenger& target)
{
	fLinkTarget = target;
}


void
MarkdownView::SetReading(ReadingState state)
{
	if (state == fReading)
		return;
	fReading = state;
	_SendReading();
}


void
MarkdownView::SetFolder(const char* path)
{
	fBase = FileUrl(path);
	fBase << '/';
}


// The two pages differ in what their content security policy lets them load.
void
MarkdownView::SetWebImages(bool allowed)
{
	SetPage(allowed ? "preview-web.html" : "preview.html");
	_Send();
}


// "inkwell-link:<n>:<url>" or "inkwell-copy:<n>:<percent-encoded text>"
void
MarkdownView::PageTitle(const BString& title)
{
	// Again, in case the page was changed while an earlier one was loading.
	if (title == "inkwell-ready") {
		_Send();
		_SendReading();
	}
	BMessage request;
	if (ReadingRequest(title, request)) {
		fLinkTarget.SendMessage(&request);
		return;
	}
	if (title.StartsWith("inkwell-copy:")) {
		int32 start = title.FindFirst(':', strlen("inkwell-copy:"));
		if (start >= 0)
			_CopyToClipboard(facts::DecodePercent(title.String() + start + 1));
		return;
	}
	if (!title.StartsWith("inkwell-link:"))
		return;
	int32 colon = title.FindFirst(':', strlen("inkwell-link:"));
	if (colon < 0)
		return;
	BMessage clicked(MSG_LINK_CLICKED);
	clicked.AddString("url", title.String() + colon + 1);
	fLinkTarget.SendMessage(&clicked);
}


void
MarkdownView::_CopyToClipboard(const std::string& text)
{
	if (!be_clipboard->Lock())
		return;
	be_clipboard->Clear();
	BMessage* data = be_clipboard->Data();
	if (data != NULL) {
		data->AddData("text/plain", B_MIME_TYPE, text.c_str(), text.size());
		be_clipboard->Commit();
	}
	be_clipboard->Unlock();
}


void
MarkdownView::_Send()
{
	std::vector<std::string> arguments;
	arguments.push_back(fHtml);
	arguments.push_back(fBase.String());
	arguments.push_back(fColors.String());
	BString zoom;
	zoom << static_cast<int32>(fZoom);
	arguments.push_back(zoom.String());
	Call("inkwellUpdate", arguments, SLOT_CONTENT);
}


void
MarkdownView::_SendReading()
{
	SendReading(fReading, SLOT_READING);
}
