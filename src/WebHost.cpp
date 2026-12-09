/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "WebHost.h"

#include <ctype.h>
#include <string.h>

#include <map>

#include <Application.h>
#include <Autolock.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Handler.h>
#include <Layout.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <OS.h>
#include <Path.h>
#include <Roster.h>
#include <WebPage.h>
#include <WebView.h>
#include <WebViewConstants.h>
#include <Window.h>

// Not <JavaScriptCore/JavaScript.h>: it includes a header that is not shipped.
#include <JavaScriptCore/JSContextRef.h>
#include <JavaScriptCore/JSObjectRef.h>
#include <JavaScriptCore/JSStringRef.h>
#include <JavaScriptCore/JSValueRef.h>


// haikuwebkit_devel's WebFrame.h includes WebKit-internal headers that the
// package does not ship, so declare the one exported method that is needed.
class BWebFrame {
public:
	JSGlobalContextRef	GlobalContext() const;
};


enum {
	MSG_BRIDGE_ADOPT	= 'brad',	// the view asks for the web view
	MSG_WEB_VIEW		= 'wbvw',	// the answer, to the view
	MSG_BRIDGE_LOAD		= 'brld',	// the web view is in a window
	MSG_BRIDGE_CALL		= 'brcl',
	MSG_BRIDGE_QUIT		= 'brqt',
	MSG_BRIDGE_PAGE		= 'brpg',
	MSG_PAGE_TITLE		= 'pgtt'	// to the view
};


static const bigtime_t kCallTimeout = 10000000;


BString
FileUrl(const char* path)
{
	static const char* const kHex = "0123456789ABCDEF";
	BString url("file://");
	for (const char* c = path; *c != '\0'; c++) {
		uint8 byte = static_cast<uint8>(*c);
		if (isalnum(byte) && byte < 128)
			url.Append(*c, 1);
		else if (strchr("/-_.~", *c) != NULL)
			url.Append(*c, 1);
		else {
			const char escape[4] = {'%', kHex[byte >> 4], kHex[byte & 15], '\0'};
			url << escape;
		}
	}
	return url;
}


static bool
HasPage(BPath path, const char* name, BPath* page)
{
	if (path.Append(name) != B_OK || !BEntry(path.Path()).Exists())
		return false;
	*page = path;
	return true;
}


// A program run from the source folder uses the pages there, which match it
// even if another version is installed; otherwise the installed pages.
static status_t
FindPage(const char* name, BPath* page)
{
	app_info info;
	if (be_app->GetAppInfo(&info) == B_OK) {
		BPath folder(&info.ref);
		for (int32 i = 0; i < 2; i++) {
			if (folder.GetParent(&folder) != B_OK)
				break;
			BPath path(folder);
			if (path.Append("preview") == B_OK && HasPage(path, name, page))
				return B_OK;
		}
	}

	const directory_which kDataFolders[] = {B_USER_NONPACKAGED_DATA_DIRECTORY,
		B_USER_DATA_DIRECTORY, B_SYSTEM_DATA_DIRECTORY};
	for (size_t i = 0; i < 3; i++) {
		BPath path;
		if (find_directory(kDataFolders[i], &path) == B_OK
			&& path.Append("Inkwell/preview") == B_OK
			&& HasPage(path, name, page)) {
			return B_OK;
		}
	}
	return B_ENTRY_NOT_FOUND;
}


// WebKit only works on the application thread, so this handler, which lives
// there, owns the web view; WebHost reaches it with messages.
class WebBridge : public BHandler {
public:
	explicit WebBridge(const char* page)
		:
		BHandler("web bridge"),
		fPage(page),
		fWebView(NULL),
		fLoading(false),
		fReady(false)
	{
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case MSG_BRIDGE_ADOPT:
			{
				if (message->FindMessenger("view", &fView) != B_OK)
					break;
				if (fWebView == NULL) {
					fWebView = new BWebView("web");
					fWebView->SetExplicitMinSize(BSize(100, 50));
				}
				BMessage answer(MSG_WEB_VIEW);
				answer.AddPointer("web view", fWebView);
				fView.SendMessage(&answer);
				break;
			}

			// Pages loaded before the view is in a window never finish.
			case MSG_BRIDGE_LOAD:
				if (!fLoading)
					_Load();
				break;

			case MSG_BRIDGE_PAGE:
			{
				const char* page;
				if (message->FindString("page", &page) != B_OK || fPage == page)
					break;
				fPage = page;
				if (fLoading) {
					fReady = false;
					_Load();
				}
				break;
			}

			case MSG_BRIDGE_CALL:
			{
				int32 slot = -1;
				message->FindInt32("slot", &slot);
				if (message->IsSourceWaiting()) {
					BMessage reply(B_REPLY);
					std::string result;
					status_t status = Invoke(*message, &result);
					reply.AddInt32("status", status);
					reply.AddData("result", B_RAW_TYPE, result.data(),
						result.size());
					message->SendReply(&reply);
				} else if (fReady)
					Invoke(*message, NULL);
				else if (slot >= 0)
					fPending[slot] = *message;
				break;
			}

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

	status_t Invoke(const BMessage& call, std::string* result)
	{
		if (!fReady || fWebView == NULL)
			return B_NO_INIT;
		JSGlobalContextRef context
			= fWebView->WebPage()->MainFrame()->GlobalContext();
		const char* function;
		if (context == NULL || call.FindString("function", &function) != B_OK)
			return B_ERROR;

		JSStringRef name = JSStringCreateWithUTF8CString(function);
		JSValueRef value = JSObjectGetProperty(context,
			JSContextGetGlobalObject(context), name, NULL);
		JSStringRelease(name);
		if (value == NULL || !JSValueIsObject(context, value))
			return B_NAME_NOT_FOUND;
		JSObjectRef object = JSValueToObject(context, value, NULL);

		std::vector<JSValueRef> arguments;
		const char* text;
		for (int32 i = 0; call.FindString("argument", i, &text) == B_OK; i++) {
			JSStringRef string = JSStringCreateWithUTF8CString(text);
			arguments.push_back(JSValueMakeString(context, string));
			JSStringRelease(string);
		}

		JSValueRef exception = NULL;
		JSValueRef returned = JSObjectCallAsFunction(context, object, NULL,
			arguments.size(), arguments.empty() ? NULL : &arguments[0],
			&exception);
		if (returned == NULL || exception != NULL)
			return B_ERROR;
		if (result == NULL || !JSValueIsString(context, returned))
			return B_OK;

		JSStringRef string = JSValueToStringCopy(context, returned, NULL);
		if (string == NULL)
			return B_ERROR;
		std::vector<char> buffer(JSStringGetMaximumUTF8CStringSize(string));
		size_t size = JSStringGetUTF8CString(string, &buffer[0],
			buffer.size());
		JSStringRelease(string);
		result->assign(&buffer[0], size > 0 ? size - 1 : 0);
		return B_OK;
	}

private:
	void _Load()
	{
		fLoading = true;
		fWebView->WebPage()->SetListener(BMessenger(this));

		BPath page;
		if (FindPage(fPage.String(), &page) == B_OK)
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
			std::map<int32, BMessage>::iterator pending = fPending.begin();
			for (; pending != fPending.end(); ++pending)
				Invoke(pending->second, NULL);
			fPending.clear();
		}
		if (title.StartsWith("inkwell-")) {
			BMessage message(MSG_PAGE_TITLE);
			message.AddString("title", title);
			fView.SendMessage(&message);
		}
	}

	BString						fPage;
	BWebView*					fWebView;
	bool						fLoading;
	bool						fReady;
	std::map<int32, BMessage>	fPending;
	BMessenger					fView;
};


// #pragma mark - WebHost


WebHost::WebHost(const char* name, const char* page)
	:
	BView(name, 0),
	fWebView(NULL),
	fBridge(new WebBridge(page)),
	fWantsFocus(false)
{
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0);
	SetExplicitMinSize(BSize(100, 50));
	// Whatever else is in the view, before the web view arrives, must not
	// limit the size of the window.
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));

	{
		BAutolock lock(be_app);
		if (lock.IsLocked())
			be_app->AddHandler(fBridge);
	}
	fBridgeMessenger = BMessenger(fBridge);
}


WebHost::~WebHost()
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
WebHost::AttachedToWindow()
{
	BView::AttachedToWindow();
	BMessage adopt(MSG_BRIDGE_ADOPT);
	adopt.AddMessenger("view", BMessenger(this));
	fBridgeMessenger.SendMessage(&adopt);
}


void
WebHost::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_WEB_VIEW:
		{
			void* pointer;
			if (fWebView == NULL
				&& message->FindPointer("web view", &pointer) == B_OK) {
				fWebView = static_cast<BWebView*>(pointer);
				GetLayout()->AddView(fWebView);
				if (fWantsFocus)
					fWebView->MakeFocus(true);
				fBridgeMessenger.SendMessage(MSG_BRIDGE_LOAD);
			}
			break;
		}

		case MSG_PAGE_TITLE:
		{
			BString title;
			if (message->FindString("title", &title) == B_OK)
				PageTitle(title);
			break;
		}

		default:
			BView::MessageReceived(message);
			break;
	}
}


void
WebHost::MakeFocus(bool focus)
{
	fWantsFocus = focus;
	if (fWebView != NULL)
		fWebView->MakeFocus(focus);
	else
		BView::MakeFocus(focus);
}


// Calls with a slot made from now on are kept for the new page.
void
WebHost::SetPage(const char* page)
{
	BMessage message(MSG_BRIDGE_PAGE);
	message.AddString("page", page);
	fBridgeMessenger.SendMessage(&message);
}


// Gets the titles the page sets, "inkwell-...".
void
WebHost::PageTitle(const BString&)
{
}


static BMessage
CallMessage(const char* function, const std::vector<std::string>& arguments)
{
	BMessage message(MSG_BRIDGE_CALL);
	message.AddString("function", function);
	for (size_t i = 0; i < arguments.size(); i++)
		message.AddString("argument", arguments[i].c_str());
	return message;
}


// A call with a slot made before the page has loaded is kept (the latest per
// slot) and made when it has.
void
WebHost::Call(const char* function, const std::vector<std::string>& arguments,
	int32 slot)
{
	BMessage message = CallMessage(function, arguments);
	message.AddInt32("slot", slot);
	fBridgeMessenger.SendMessage(&message);
}


// Waits for the result. Fails if the page has not loaded.
status_t
WebHost::CallForResult(const char* function, std::string& result)
{
	BMessage message = CallMessage(function, std::vector<std::string>());

	// Quitting runs on the application thread: no message needed.
	if (find_thread(NULL) == be_app->Thread())
		return fBridge->Invoke(message, &result);

	// The application thread may need this window while it works on the
	// request, so the window is unlocked while waiting.
	BWindow* window = Window();
	int32 locks = 0;
	if (window != NULL) {
		while (window->IsLocked()) {
			window->Unlock();
			locks++;
		}
	}
	BMessage reply;
	status_t status = fBridgeMessenger.SendMessage(&message, &reply,
		kCallTimeout, kCallTimeout);
	for (int32 i = 0; i < locks; i++)
		window->Lock();

	if (status != B_OK)
		return status;
	int32 answer;
	if (reply.FindInt32("status", &answer) != B_OK)
		return B_ERROR;
	if (answer != B_OK)
		return answer;
	const void* data;
	ssize_t size;
	if (reply.FindData("result", B_RAW_TYPE, &data, &size) == B_OK)
		result.assign(static_cast<const char*>(data), static_cast<size_t>(size));
	else
		result.clear();
	return B_OK;
}


// The page of reading.js is told how the document is shown, and picks the pencil or the eye.
void
WebHost::SendReading(ReadingState state, int32 slot)
{
	const char* name = "";
	if (state == READING_ON)
		name = "read";
	else if (state == READING_OFF)
		name = "edit";
	Call("inkwellReading", std::vector<std::string>(1, name), slot);
}


// "inkwell-reading:<n>:read" or ":edit", from a click on the page's button.
bool
WebHost::ReadingRequest(const BString& title, BMessage& request)
{
	static const char* const kPrefix = "inkwell-reading:";
	if (!title.StartsWith(kPrefix))
		return false;
	int32 colon = title.FindFirst(':', strlen(kPrefix));
	if (colon < 0)
		return false;
	BString action(title.String() + colon + 1);
	if (action != "read" && action != "edit")
		return false;
	request.MakeEmpty();
	request.what = MSG_SET_READING;
	request.AddBool("reading", action == "read");
	return true;
}
