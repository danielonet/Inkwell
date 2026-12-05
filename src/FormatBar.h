/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef FORMAT_BAR_H
#define FORMAT_BAR_H


#include <map>
#include <string>
#include <vector>

#include <Messenger.h>
#include <String.h>
#include <View.h>

class BMenu;
class BPopUpMenu;


// A formatting command for the rich text editor: strings "command" and
// "argument". See RichTextView::Format().
enum {
	MSG_FORMAT	= 'frmt'
};


/*! The rich text toolbar; buttons that don't fit move into a menu. */
class FormatBar : public BView {
public:
								FormatBar();

	/*! Receives MSG_FORMAT. */
			void				SetTarget(const BMessenger& target);
	/*! "name=value;..." describing the text at the caret. */
			void				SetState(const BString& state);

	virtual	void				GetPreferredSize(float* width, float* height);
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);
	virtual	void				AttachedToWindow();
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseUp(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);

private:
			void				_Layout();
			float				_Width(int32 item) const;
			float				_TotalWidth(const std::vector<bool>& shown)
									const;
			int32					_ItemAt(BPoint where) const;
			bool				_IsActive(int32 item) const;
			bool				_IsEnabled(int32 item) const;
			std::string			_Value(const char* name) const;
			BMessage*			_Message(const char* command,
									const char* argument) const;
			void				_FillMenu(BMenu* menu, int32 item) const;
			void				_ShowMenu(BPopUpMenu* menu, BRect below);
			void				_ShowItemMenu(int32 item);
			void				_ShowOverflow();
			void				_DrawItem(int32 item, BRect frame);
			void				_DrawIcon(int32 item, BRect box,
									rgb_color ink);

private:
			BMessenger			fTarget;
			std::map<std::string, std::string> fState;
			std::vector<BRect>	fFrames;	// invalid: not shown
			std::vector<float>	fSeparators;
			BRect				fOverflow;
			float				fButton;	// size of an icon button
			int32					fHover;
			int32					fPressed;
};


#endif	// FORMAT_BAR_H
