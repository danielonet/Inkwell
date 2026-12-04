/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef MARKDOWN_VIEW_H
#define MARKDOWN_VIEW_H

#include <Messenger.h>
#include <String.h>

#include <string>

#include "Theme.h"
#include "WebHost.h"


// Sent to the link target when a link is clicked; string field "url".
enum {
	MSG_LINK_CLICKED	= 'lnkc'
};


// Read-only view showing rendered Markdown, with highlighted code and Mermaid
// diagrams.
class MarkdownView : public WebHost {
public:
								MarkdownView(const char* name);

			void				SetMarkdown(const char* text, size_t length);
			void				SetTheme(const Theme& theme);
			void				SetLinkTarget(const BMessenger& target);
			// Folder that relative picture paths start from.
			void				SetFolder(const char* path);
			// Whether pictures may be fetched with https. Off at first.
			void				SetWebImages(bool allowed);

protected:
	virtual	void				PageTitle(const BString& title);

private:
			void				_Send();

			BMessenger			fLinkTarget;
			std::string			fHtml;
			BString				fBase;		// file: URL of the folder
			BString				fColors;
};

#endif	// MARKDOWN_VIEW_H
