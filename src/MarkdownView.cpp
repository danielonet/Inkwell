/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */

#include "MarkdownView.h"

#include <Application.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Handler.h>
#include <Layout.h>
#include <LayoutBuilder.h>
#include <Path.h>
#include <Roster.h>
#include <WebPage.h>
#include <WebView.h>
#include <WebViewConstants.h>

#include <ctype.h>
#include <string.h>

// Not <JavaScriptCore/JavaScript.h>: it includes a header that is not shipped.
#include <JavaScriptCore/JSContextRef.h>
#include <JavaScriptCore/JSObjectRef.h>
#include <JavaScriptCore/JSStringRef.h>
#include <JavaScriptCore/JSValueRef.h>

#include "MarkdownHtml.h"


// haikuwebkit_devel's WebFrame.h includes WebKit-internal headers that the
// package does not ship, so declare the one exported method that is needed.
class BWebFrame {
public:
	JSGlobalContextRef	GlobalContext() const;
};


enum {
	MSG_BRIDGE_CONTENT	= 'brct',
	MSG_BRIDGE_TARGET	= 'brtg',
	MSG_BRIDGE_QUIT		= 'brqt',
	MSG_BRIDGE_ADOPT	= 'brad',	// the view asks for the web view
	MSG_WEB_VIEW		= 'wbvw',	// the answer, to the view
	MSG_BRIDGE_LOAD		= 'brld'	// the web view is in a window
};


// "file:///..." for an absolute path.
static BString
FileUrl(const char* path)
{
	static const char* const kHex = "0123456789ABCDEF";
	BString url("file://");
	for (const char* c = path; *c != '\0'; c++) {
		uint8 byte = (uint8)*c;
		if (isalnum(byte) && byte < 128)
			url.Append(*c, 1);
		else if (strchr("/-_.~", *c) != NULL)
			url.Append(*c, 1);
		else {
			char escape[4] = {'%', kHex[byte >> 4], kHex[byte & 15], '\0'};
			url << escape;
		}
	}
	return url;
}


static bool
HasPreviewPage(BPath path, BPath* page)
{
	if (path.Append("preview.html") != B_OK || !BEntry(path.Path()).Exists())
		return false;
	*page = path;
	return true;
}


// The installed page, else the one in the source folder the program runs from.
static status_t
FindPreviewPage(BPath* page)
{
	const directory_which kDataFolders[] = {B_USER_NONPACKAGED_DATA_DIRECTORY,
		B_USER_DATA_DIRECTORY, B_SYSTEM_DATA_DIRECTORY};
	for (size_t i = 0; i < 3; i++) {
		BPath path;
		if (find_directory(kDataFolders[i], &path) == B_OK
			&& path.Append("Inkwell/preview") == B_OK
			&& HasPreviewPage(path, page)) {
			return B_OK;
		}
	}

	app_info info;
	status_t status = be_app->GetAppInfo(&info);
	if (status != B_OK)
		return status;
	BPath folder(&info.ref);
	for (int i = 0; i < 2; i++) {
		if (folder.GetParent(&folder) != B_OK)
			break;
		BPath path(folder);
		if (path.Append("preview") == B_OK && HasPreviewPage(path, page))
			return B_OK;
	}
	return B_ENTRY_NOT_FOUND;
}


// Owns the web view and talks to its page. WebKit only works when pages are
// created and scripted on the application thread, so this handler lives there;
// the view reaches it with messages.
class PreviewBridge : public BHandler {
public:
	PreviewBridge()
		:
		BHandler("preview bridge"),
		fWebView(NULL),
		fLoading(false),
		fReady(false)
	{
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case MSG_BRIDGE_CONTENT:
				fContent = *message;
				_Update();
				break;

			case MSG_BRIDGE_TARGET:
				message->FindMessenger("target", &fLinkTarget);
				break;

			case MSG_BRIDGE_ADOPT:
			{
				BMessenger view;
				if (message->FindMessenger("view", &view) != B_OK)
					break;
				if (fWebView == NULL)
					_CreateWebView();
				BMessage answer(MSG_WEB_VIEW);
				answer.AddPointer("web view", fWebView);
				view.SendMessage(&answer);
				break;
			}

			// Pages loaded before the view is in a window never finish.
			case MSG_BRIDGE_LOAD:
				if (!fLoading)
					_Load();
				break;

			case MSG_BRIDGE_QUIT:
				// The view has removed the web view from its window by now.
				if (fWebView != NULL)
					fWebView->Shutdown();
				Looper()->RemoveHandler(this);
				delete this;
				break;

			case TITLE_CHANGED:
			{
				BString title;
				if (message->FindString("title", &title) == B_OK)
					_TitleChanged(title);
				break;
			}

			default:
				// Other notifications from the page are of no interest.
				break;
		}
	}

private:
	void _CreateWebView()
	{
		fWebView = new BWebView("web");
		fWebView->SetExplicitMinSize(BSize(100, 50));
	}

	void _Load()
	{
		fLoading = true;
		fWebView->WebPage()->SetListener(BMessenger(this));

		BPath page;
		if (FindPreviewPage(&page) == B_OK)
			fWebView->LoadURL(FileUrl(page.Path()).String(), false);
		else {
			fWebView->LoadURL("data:text/plain,The preview files were not "
				"found.", false);
		}
	}

	void _TitleChanged(const BString& title)
	{
		if (title == "inkwell-ready") {
			fReady = true;
			_Update();
		} else if (title.StartsWith("inkwell-link:")) {
			int32 colon = title.FindFirst(':', strlen("inkwell-link:"));
			if (colon < 0)
				return;
			BMessage clicked(MSG_LINK_CLICKED);
			clicked.AddString("url", title.String() + colon + 1);
			fLinkTarget.SendMessage(&clicked);
		}
	}

	void _Update()
	{
		if (!fReady || fContent.what != MSG_BRIDGE_CONTENT)
			return;

		JSGlobalContextRef context
			= fWebView->WebPage()->MainFrame()->GlobalContext();
		if (context == NULL)
			return;

		JSStringRef name = JSStringCreateWithUTF8CString("inkwellUpdate");
		JSValueRef value = JSObjectGetProperty(context,
			JSContextGetGlobalObject(context), name, NULL);
		JSStringRelease(name);
		if (value == NULL || !JSValueIsObject(context, value))
			return;
		JSObjectRef function = JSValueToObject(context, value, NULL);

		const char* const kFields[] = {"html", "base", "colors"};
		JSValueRef arguments[3];
		for (int i = 0; i < 3; i++) {
			const char* text = "";
			fContent.FindString(kFields[i], &text);
			JSStringRef string = JSStringCreateWithUTF8CString(text);
			arguments[i] = JSValueMakeString(context, string);
			JSStringRelease(string);
		}
		JSObjectCallAsFunction(context, function, NULL, 3, arguments, NULL);
	}

	BWebView*	fWebView;
	bool		fLoading;
	bool		fReady;
	BMessage	fContent;
	BMessenger	fLinkTarget;
};


MarkdownView::MarkdownView(const char* name)
	:
	BView(name, 0),
	fWebView(NULL)
{
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0);
	SetExplicitMinSize(BSize(100, 50));

	PreviewBridge* bridge = new PreviewBridge();
	if (be_app->Lock()) {
		be_app->AddHandler(bridge);
		be_app->Unlock();
	}
	fBridgeMessenger = BMessenger(bridge);

	SetTheme(ThemeAt(0));
}


MarkdownView::~MarkdownView()
{
	// The bridge shuts the web view down on the application thread; the view
	// hierarchy must not delete it.
	if (fWebView != NULL)
		fWebView->RemoveSelf();
	fBridgeMessenger.SendMessage(MSG_BRIDGE_QUIT);
}


// Asked on every attach: the answer is lost if the tab is switched away before
// it arrives.
void
MarkdownView::AttachedToWindow()
{
	BView::AttachedToWindow();
	if (fWebView == NULL) {
		BMessage adopt(MSG_BRIDGE_ADOPT);
		adopt.AddMessenger("view", BMessenger(this));
		fBridgeMessenger.SendMessage(&adopt);
	}
}


void
MarkdownView::MessageReceived(BMessage* message)
{
	if (message->what != MSG_WEB_VIEW) {
		BView::MessageReceived(message);
		return;
	}

	void* pointer;
	if (fWebView == NULL
		&& message->FindPointer("web view", &pointer) == B_OK) {
		fWebView = static_cast<BWebView*>(pointer);
		GetLayout()->AddView(fWebView);
		fBridgeMessenger.SendMessage(MSG_BRIDGE_LOAD);
	}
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


// `amount` of `b` mixed into `a` (0..1).
static rgb_color
Blend(const rgb_color& a, const rgb_color& b, float amount)
{
	rgb_color color = a;
	color.red = (uint8)(a.red + (b.red - a.red) * amount);
	color.green = (uint8)(a.green + (b.green - a.green) * amount);
	color.blue = (uint8)(a.blue + (b.blue - a.blue) * amount);
	return color;
}


void
MarkdownView::SetTheme(const Theme& theme)
{
	bool dark = theme.background.red * 299 + theme.background.green * 587
		+ theme.background.blue * 114 < 128000;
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
	BMessage message(MSG_BRIDGE_TARGET);
	message.AddMessenger("target", target);
	fBridgeMessenger.SendMessage(&message);
}


void
MarkdownView::SetFolder(const char* path)
{
	fBase = FileUrl(path);
	fBase << '/';
}


void
MarkdownView::MakeFocus(bool focus)
{
	if (fWebView != NULL)
		fWebView->MakeFocus(focus);
	else
		BView::MakeFocus(focus);
}


void
MarkdownView::_Send()
{
	BMessage message(MSG_BRIDGE_CONTENT);
	message.AddString("html", fHtml.c_str());
	message.AddString("base", fBase);
	message.AddString("colors", fColors);
	fBridgeMessenger.SendMessage(&message);
}
