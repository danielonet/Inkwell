/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCUMENT_INFO_WINDOW_H
#define DOCUMENT_INFO_WINDOW_H


#include <String.h>
#include <Window.h>

class BTextView;


/*! Facts about the current file and the program, to read or copy into a bug report. */
class DocumentInfoWindow : public BWindow {
public:
	/*! `facts` are lines about the document and the window; memory and versions are added. */
								DocumentInfoWindow(BWindow* parent, const BString& facts);

	virtual	void				MessageReceived(BMessage* message);

private:
			BTextView*			fText;
};


#endif	// DOCUMENT_INFO_WINDOW_H
