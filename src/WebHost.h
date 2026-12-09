/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef WEB_HOST_H
#define WEB_HOST_H


#include <string>
#include <vector>

#include <Messenger.h>
#include <String.h>
#include <View.h>

class BWebView;
class WebBridge;


// Sent to the window when the button in the corner of a document's page is clicked; bool
// "reading" is what the user asks for.
enum {
	MSG_SET_READING	= 'strd'
};


// How a document's page is shown. Its button in the top right corner offers the other way: a
// pencil while the document is read, an eye while it is edited.
enum ReadingState {
	READING_NONE,	// no button
	READING_OFF,
	READING_ON
};


/*! "file:///..." for an absolute path. */
BString FileUrl(const char* path);


/*! A view showing a page of the preview folder in a web view. */
class WebHost : public BView {
public:
	/*! BWebPage::InitializeOnce() must have been called. */
								WebHost(const char* name, const char* page);
	virtual						~WebHost();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MakeFocus(bool focus = true);

protected:
			void				SetPage(const char* page);

	virtual	void				PageTitle(const BString& title);

			void				Call(const char* function,
									const std::vector<std::string>& arguments,
									int32 slot = -1);
			status_t			CallForResult(const char* function,
									std::string& result);

			void				SendReading(ReadingState state, int32 slot);
	static	bool				ReadingRequest(const BString& title,
									BMessage& request);

			BWebView*			WebView() const { return fWebView; }

private:
			BWebView*			fWebView;	// NULL until it arrives
			WebBridge*			fBridge;	// only used on its own thread
			BMessenger			fBridgeMessenger;
			bool				fWantsFocus;
};


#endif	// WEB_HOST_H
