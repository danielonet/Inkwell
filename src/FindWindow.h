/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef FIND_WINDOW_H
#define FIND_WINDOW_H


#include <Window.h>

class BCheckBox;
class BStringView;
class BTextControl;


// Sent to the parent window: strings "find" and "replace", bool "case", and "action", which is
// "next", "previous", "replace" or "all".
enum {
	MSG_FIND_ACTION		= 'fnda',
	MSG_FIND_CLOSED		= 'fndc',
	MSG_FIND_STATUS		= 'fnds'	// sent to this window: string "text"
};


/*! A small window to find and replace text in the current tab, which stays open beside it. */
class FindWindow : public BWindow {
public:
								FindWindow(BWindow* parent, const char* find);

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

	/*! Puts `find` in the field, selected, and brings the window forward. */
			void				Reopen(const char* find);

private:
			void				_Send(const char* action);

private:
			BWindow*			fParent;
			BTextControl*		fFind;
			BTextControl*		fReplace;
			BCheckBox*			fCase;
			BStringView*		fStatus;
};


#endif	// FIND_WINDOW_H
