/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef NAME_WINDOW_H
#define NAME_WINDOW_H


#include <Window.h>

class BTextControl;


/*! Asks for the name of a file or folder, then sends `reply`, with the name added as
	"name", to the parent window. Takes over `reply`. */
class NameWindow : public BWindow {
public:
								NameWindow(BWindow* parent, const char* title,
									const char* label, const char* initial,
									const char* button, BMessage* reply);
	virtual						~NameWindow();

	virtual	void				Show();
	virtual	void				MessageReceived(BMessage* message);

private:
			BWindow*			fParent;
			BMessage*			fReply;
			BTextControl*		fName;
};


#endif	// NAME_WINDOW_H
