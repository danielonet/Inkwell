/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef MARKDOWN_VIEW_H
#define MARKDOWN_VIEW_H

#include <Messenger.h>
#include <String.h>
#include <View.h>

#include <string>

#include "Theme.h"

class BWebView;
class PreviewBridge;


// Sent to the link target when a link is clicked; string field "url".
enum {
	MSG_LINK_CLICKED	= 'lnkc'
};


// Read-only view showing rendered Markdown in a web view, with highlighted code
// and Mermaid diagrams. BWebPage::InitializeOnce() must have been called.
class MarkdownView : public BView {
public:
								MarkdownView(const char* name);
	virtual						~MarkdownView();

			void				SetMarkdown(const char* text, size_t length);
			void				SetTheme(const Theme& theme);
			void				SetLinkTarget(const BMessenger& target);
			// Folder that relative picture paths start from.
			void				SetFolder(const char* path);

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MakeFocus(bool focus = true);

private:
			void				_Send();

			BWebView*			fWebView;	// NULL until it arrives
			BMessenger			fBridgeMessenger;
			std::string			fHtml;
			BString				fBase;		// file: URL of the folder
			BString				fColors;
};

#endif	// MARKDOWN_VIEW_H
