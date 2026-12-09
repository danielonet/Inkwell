/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef RICH_TEXT_VIEW_H
#define RICH_TEXT_VIEW_H


#include <string>

#include <Messenger.h>

#include "Rtf.h"
#include "Theme.h"
#include "WebHost.h"

class BMessageRunner;
class FormatBar;


// Sent to the notify target by the toolbar's save button.
enum {
	MSG_RICH_SAVE	= 'rsav'
};


/*! Rich text editing on a web page; RTF is made from the page when saving. */
class RichTextView : public WebHost {
public:
	explicit					RichTextView(const char* name);
	virtual						~RichTextView();

	virtual	void				AttachedToWindow() override;
	virtual	void				MessageReceived(BMessage* message) override;

	/*! B_BAD_DATA if the data is not RTF. */
			status_t			Load(const std::string& data);
	/*! The document as RTF, and the version it was taken from. */
			status_t			Serialize(std::string& rtf, int32& version);
			void				SetSaved(int32 version);

			bool				IsModified() const { return fModified; }
	/*! Asks the page, in case a change has not been reported yet. */
			bool				CheckModified();
			void				MarkModified() { _SetModified(true); }

	/*!
		Gets MSG_MODIFIED_CHANGED, MSG_LINK_CLICKED, MSG_SPELLING_CHANGED and MSG_SET_READING.
	*/
			void				SetNotifyTarget(const BMessenger& target);

			void				ApplyTheme(const Theme& theme);
			void				SetSpellChecking(bool active);
	/*!
		Read: the page can't be changed, the toolbar is hidden and a pencil offers editing.
		Edited: the toolbar is back, and an eye offers reading.
	*/
			void				SetReading(bool reading);

	/*!
		A command of inkwellCommand() in preview/editor.js, or "cut", "copy", "paste" or "save".
	*/
			void				Format(const char* command,
									const char* argument = "");
	/*! B_UNDO, B_REDO, B_CUT, B_COPY, B_PASTE or B_SELECT_ALL. */
			void				Edit(uint32 what);

protected:
	virtual	void				PageTitle(const BString& title) override;

private:
			void				_Command(const char* name,
									const std::string& argument
										= std::string());
			int32				_Version();
			void				_SetModified(bool modified);
			void				_ScheduleSpellCheck();
			void				_RunSpellCheck();
			void				_ShowSuggestions(const BString& details);

private:
			FormatBar*			fBar;
			rtf::Document		fDocument;	// as loaded
			BMessenger			fTarget;
			bool				fModified;
			int32				fSavedVersion;
			int32					fTextColor;
			int32					fPaperColor;
			bool				fSpellActive;
			BMessageRunner*		fSpellRunner;
			bool				fReading;
};


#endif	// RICH_TEXT_VIEW_H
