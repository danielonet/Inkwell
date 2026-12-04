/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef RICH_TEXT_VIEW_H
#define RICH_TEXT_VIEW_H

#include <Messenger.h>

#include <string>

#include "Rtf.h"
#include "Theme.h"
#include "WebHost.h"

class BMessageRunner;
class FormatBar;


// Sent to the notify target by the toolbar's save button.
enum {
	MSG_RICH_SAVE	= 'rsav'
};


// Editor for rich text: the document is shown, formatted, on an editable web
// page. The page holds the text while it is open; the RTF is made from it when
// saving.
class RichTextView : public WebHost {
public:
								RichTextView(const char* name);
	virtual						~RichTextView();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

			status_t			Load(const std::string& data);
			// The document as RTF, and the state it was taken from.
			status_t			Serialize(std::string& rtf, long& version);
			void				SetSaved(long version);

			bool				IsModified() const { return fModified; }
			// Asks the page, in case a change has not been reported yet.
			bool				CheckModified();

	// Gets MSG_MODIFIED_CHANGED, MSG_LINK_CLICKED and MSG_SPELLING_CHANGED.
			void				SetNotifyTarget(const BMessenger& target);

			void				ApplyTheme(const Theme& theme);
			void				SetSpellChecking(bool active);

	// A toolbar or menu command: "bold", "italic", "underline",
	// "strikeThrough", "superscript", "subscript", "removeFormat", "bigger",
	// "smaller", "size" (points), "font" (family name), "color" and
	// "highlight" ("#rrggbb" or empty), "align" ("left", ...), "bullet",
	// "number", "indent", "outdent", "undo", "redo", "cut", "copy", "paste"
	// or "save".
			void				Format(const char* command,
									const char* argument = "");
	// B_UNDO, B_REDO, B_CUT, B_COPY, B_PASTE or B_SELECT_ALL.
			void				Edit(uint32 what);

protected:
	virtual	void				PageTitle(const BString& title);

private:
			void				_Command(const char* name,
									const std::string& argument
										= std::string());
			long				_Version();
			void				_SetModified(bool modified);
			void				_ScheduleSpellCheck();
			void				_RunSpellCheck();
			void				_ShowSuggestions(const BString& details);

			FormatBar*			fBar;
			rtf::Document		fDocument;	// as loaded
			BMessenger			fTarget;
			bool				fModified;
			long				fSavedVersion;
			int					fTextColor;
			int					fPaperColor;
			bool				fSpellActive;
			BMessageRunner*		fSpellRunner;
};

#endif	// RICH_TEXT_VIEW_H
