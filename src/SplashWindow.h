/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef SPLASH_WINDOW_H
#define SPLASH_WINDOW_H

#include <Window.h>

class BCheckBox;


// The welcome window: picture, name, version and credits. It is shown at
// startup until switched off, and again from File > About Inkwell.
class SplashWindow : public BWindow {
public:
								SplashWindow();

	virtual	void				MessageReceived(BMessage* message);

	static	bool				ShowAtStartup();

private:
			BCheckBox*			fDontShow;
};

#endif	// SPLASH_WINDOW_H
