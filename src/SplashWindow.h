/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef SPLASH_WINDOW_H
#define SPLASH_WINDOW_H


#include <String.h>
#include <Window.h>

class BCheckBox;


/*! The welcome window, also shown by File > About Inkwell. */
class SplashWindow : public BWindow {
public:
								SplashWindow();

	virtual	void				MessageReceived(BMessage* message);

	static	bool				ShowAtStartup();
	/*! "Version 1.2.3", as recorded in the program's resources. */
	static	BString				VersionText();

private:
			BCheckBox*			fDontShow;
};


#endif	// SPLASH_WINDOW_H
