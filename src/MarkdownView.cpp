/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "MarkdownView.h"

#include <string.h>

#include <vector>

#include <Message.h>

#include "MarkdownHtml.h"


MarkdownView::MarkdownView(const char* name)
	:
	WebHost(name, "preview.html")
{
	SetTheme(ThemeAt(THEME_SYSTEM));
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
MarkdownView::SetLinkTarget(const BMessenger& target)
{
	fLinkTarget = target;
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


// "inkwell-link:<n>:<url>"
void
MarkdownView::PageTitle(const BString& title)
{
	// Again, in case the page was changed while an earlier one was loading.
	if (title == "inkwell-ready")
		_Send();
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
MarkdownView::_Send()
{
	std::vector<std::string> arguments;
	arguments.push_back(fHtml);
	arguments.push_back(fBase.String());
	arguments.push_back(fColors.String());
	Call("inkwellUpdate", arguments, 0);
}
