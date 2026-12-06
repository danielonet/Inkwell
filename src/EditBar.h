/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef EDIT_BAR_H
#define EDIT_BAR_H


#include <vector>

#include <Messenger.h>
#include <View.h>


// What the buttons and the menus ask the window to do, besides B_UNDO, B_REDO, B_CUT, B_COPY and
// B_PASTE.
enum {
	MSG_FIND			= 'fnd1',
	MSG_FIND_NEXT		= 'fnd2',
	MSG_FIND_PREVIOUS	= 'fnd3',
	MSG_ZOOM_IN			= 'zmin',
	MSG_ZOOM_OUT		= 'zmou',
	MSG_ZOOM_RESET		= 'zmrs',
	MSG_TOGGLE_SPACES	= 'tgws',
	MSG_TOGGLE_BREAKS	= 'tgbr',
	MSG_TOGGLE_WRAP		= 'tgwr',
	MSG_PRINT			= 'prnt',
	MSG_PAGE_SETUP		= 'pgst'
};


/*! What the buttons of the text bar show. */
struct EditBarState {
	bool	canUndo;
	bool	canRedo;
	bool	canCut;
	bool	canCopy;
	bool	canPaste;
	bool	canFind;
	bool	canZoom;
	int		zoom;			// percent
	bool	showSpaces;
	bool	showBreaks;
	bool	wordWrap;
	bool	canPrint;
};


/*! The toolbar of every file except rich text: undo, find, zoom, clipboard and invisible marks. */
class EditBar : public BView {
public:
								EditBar();

	/*! Receives the buttons' messages. */
			void				SetTarget(const BMessenger& target);
			void				SetState(const EditBarState& state);

	virtual	void				GetPreferredSize(float* width, float* height);
	virtual	void				Draw(BRect updateRect);
	virtual	void				AttachedToWindow();
	virtual	void				FrameResized(float width, float height);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseUp(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);

private:
			void				_Layout();
			float				_Width(int32 item) const;
			int32				_ItemAt(BPoint where) const;
			bool				_IsEnabled(int32 item) const;
			bool				_IsActive(int32 item) const;
			void				_DrawItem(int32 item, BRect frame);
			void				_DrawIcon(int32 item, BRect frame, rgb_color ink);

private:
			BMessenger			fTarget;
			EditBarState		fState;
			std::vector<BRect>	fFrames;
			std::vector<float>	fSeparators;
			float				fButton;
			int32				fHover;
			int32				fPressed;
};


#endif	// EDIT_BAR_H
