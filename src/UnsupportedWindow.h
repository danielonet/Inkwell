/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef UNSUPPORTED_WINDOW_H
#define UNSUPPORTED_WINDOW_H


#include <Entry.h>
#include <Messenger.h>
#include <Window.h>

class BCheckBox;


/*!
	Warns about a binary file. "Open anyway" sends MSG_OPEN_UNSUPPORTED with "refs" and the bool
	"never".
*/
class UnsupportedWindow : public BWindow {
public:
	static	const uint32		MSG_OPEN_UNSUPPORTED = 'opun';

								UnsupportedWindow(BWindow* parent,
									const entry_ref& ref);

	virtual	void				MessageReceived(BMessage* message);

	static	bool				ShouldWarn();
	static	void				SetShouldWarn(bool warn);

private:
			entry_ref			fRef;
			BMessenger			fTarget;
			BCheckBox*			fNever;
};


#endif	// UNSUPPORTED_WINDOW_H
