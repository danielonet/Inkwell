/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef GO_TO_LINE_WINDOW_H
#define GO_TO_LINE_WINDOW_H


#include <Window.h>

class BTextControl;


// Sent to the parent window with the chosen line as "line".
enum {
	MSG_GO_TO_LINE		= 'goln'
};


/*! Asks for a line number, then tells the parent window to go there. */
class GoToLineWindow : public BWindow {
public:
								GoToLineWindow(BWindow* parent, int32 current, int32 last);

	virtual	void				Show();
	virtual	void				MessageReceived(BMessage* message);

private:
			BWindow*			fParent;
			int32				fLast;
			BTextControl*		fLine;
};


#endif	// GO_TO_LINE_WINDOW_H
