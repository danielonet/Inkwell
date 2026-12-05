/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef WEB_HOST_H
#define WEB_HOST_H

#include <Messenger.h>
#include <String.h>
#include <View.h>

#include <string>
#include <vector>

class BWebView;
class WebBridge;


// "file:///..." for an absolute path.
BString FileUrl(const char* path);


// A view showing one of the pages in the preview folder in a web view. The
// application calls functions of the page's script; the page reports back
// through its title. BWebPage::InitializeOnce() must have been called.
//
// WebKit only works on the application thread, so a handler living there owns
// the web view; this view reaches it with messages.
class WebHost : public BView {
public:
								WebHost(const char* name, const char* page);
	virtual						~WebHost();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MakeFocus(bool focus = true);

protected:
	// Changes to another page of the preview folder. Calls with a slot made
	// from now on are kept for it.
			void				SetPage(const char* page);

	// A title the page set, "inkwell-...".
	virtual	void				PageTitle(const BString& title);

	// Calls a function of the page. A call with a `slot` made before the page
	// has loaded is kept (the latest per slot) and made when it has.
			void				Call(const char* function,
									const std::vector<std::string>& arguments,
									int slot = -1);
	// Calls and waits for the result. Fails if the page has not loaded.
			status_t			CallForResult(const char* function,
									std::string& result);

			BWebView*			WebView() const { return fWebView; }

private:
			BWebView*			fWebView;	// NULL until it arrives
			WebBridge*			fBridge;	// only used on its own thread
			BMessenger			fBridgeMessenger;
			bool				fWantsFocus;
};

#endif	// WEB_HOST_H
