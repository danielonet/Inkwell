/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef PAGED_VIEW_H
#define PAGED_VIEW_H


#include <vector>

#include <Entry.h>
#include <File.h>
#include <View.h>

#include "PagedText.h"
#include "Theme.h"

class BMessageRunner;
class BScrollBar;


/*!
	Shows a big text file read-only. Only the lines in view are read, through a small cache, and
	the line index is built a little at a time in the background.
*/
class PagedView : public BView {
public:
								PagedView(const entry_ref& ref);
	virtual						~PagedView();

			status_t			Open();

	virtual	void				AttachedToWindow();
	virtual	void				FrameResized(float width, float height);
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit, const BMessage* drag);
	virtual	void				MouseUp(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				ScrollTo(BPoint where);

			void				ApplyTheme(const Theme& theme);
	/*! 1 is the first line. */
			void				GoToLine(int32 line);
	/*! Lines found so far; all once IsIndexed(). */
			int64				LineCount() const;
			bool				IsIndexed() const;
			off_t				FileSize() const;
	/*! True, once, if the file has a new size: the index starts again. */
			bool				CheckDiskChange();
			BScrollBar*			ScrollBar() const { return fScrollBar; }
			void				SetGutterShown(bool show);
			void				SetTopLine(int64 line);
			int64				TopLine() const { return fTop; }

private:
			void				_Index();
			void				_UpdateScrollBar();
			void				_Copy();
			int64				_LineAt(float y) const;
			int32				_VisibleLines() const;
			float				_GutterWidth() const;
			void				_Scroll(int64 lines);

private:
	class FileSource : public paged::Source {
	public:
								FileSource(const entry_ref& ref);

		virtual	int64_t			Size() const;
		virtual	ssize_t			ReadAt(int64_t offset, void* buffer, size_t length) const;
				status_t		InitCheck() const { return fFile.InitCheck(); }

	private:
		mutable	BFile			fFile;
	};

			entry_ref			fRef;
			FileSource			fSource;
			paged::PagedText	fText;
			BScrollBar*			fScrollBar;
			BMessageRunner*		fIndexRunner;
			int64				fTop;			// the first line shown, from 0
			int64				fAnchor;		// selected lines, from 0; -1 for none
			int64				fSelectedTo;
			bool				fSelecting;
			bool				fGutterShown;
			rgb_color			fBackground;
			rgb_color			fTextColor;
};


#endif	// PAGED_VIEW_H
