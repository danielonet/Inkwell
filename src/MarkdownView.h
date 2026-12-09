/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef MARKDOWN_VIEW_H
#define MARKDOWN_VIEW_H


#include <string>

#include <Messenger.h>
#include <String.h>

#include "Theme.h"
#include "WebHost.h"


// Sent to the link target when a link is clicked; string field "url".
enum {
	MSG_LINK_CLICKED	= 'lnkc'
};


/*! Read-only view of rendered Markdown, with code colors and diagrams. */
class MarkdownView : public WebHost {
public:
	explicit					MarkdownView(const char* name);

			void				SetMarkdown(const char* text, size_t length);
			void				SetTheme(const Theme& theme);
	/*! Gets MSG_LINK_CLICKED, and MSG_SET_READING from the button in the corner. */
			void				SetLinkTarget(const BMessenger& target);
	/*! The button in the corner, and with READING_ON a column laid out for reading. */
			void				SetReading(ReadingState state);
	/*! Where relative picture paths start. */
			void				SetFolder(const char* path);
	/*! The size of the text in percent. */
			void				SetZoom(int percent);
	/*! Whether pictures may be fetched with https. Off at first. */
			void				SetWebImages(bool allowed);

protected:
	virtual	void				PageTitle(const BString& title) override;

private:
			void				_Send();
			void				_SendReading();
			void				_CopyToClipboard(const std::string& text);

			BMessenger			fLinkTarget;
			std::string			fHtml;
			BString				fBase;		// file: URL of the folder
			BString				fColors;
			int					fZoom;
			ReadingState		fReading;
};


#endif	// MARKDOWN_VIEW_H
