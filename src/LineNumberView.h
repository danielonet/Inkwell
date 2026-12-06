/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef LINE_NUMBER_VIEW_H
#define LINE_NUMBER_VIEW_H


#include <Font.h>
#include <View.h>

#include "Theme.h"

class BTextView;


/*! Line numbers beside a text view, in step with its scrolling. Wrapped lines are numbered once. */
class LineNumberView : public BView {
public:
	explicit					LineNumberView(BTextView* text);

	virtual	void				Draw(BRect updateRect);

			void				ApplyTheme(const Theme& theme);
	/*! Call when the text, its scrolling or its size changed. */
			void				Refresh();
	/*! The font of the text; the numbers follow its size. */
			void				SetTextFont(const BFont& font);

private:
			void				_UpdateWidth();

private:
			BTextView*			fText;
			rgb_color			fBackground;
			rgb_color			fNumber;
			int32				fDigits;
			BFont				fFont;
};


#endif	// LINE_NUMBER_VIEW_H
