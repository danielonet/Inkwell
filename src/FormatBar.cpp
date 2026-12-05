/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "FormatBar.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <PopUpMenu.h>
#include <Window.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "FormatBar"


namespace {

enum Icon {
	kSave, kUndo, kRedo, kCut, kCopy, kPaste, kFont, kSize, kBold, kItalic,
	kUnderline, kStrike, kSuper, kSub, kClear, kColor, kHighlight,
	kAlignLeft, kAlignCenter, kAlignRight, kAlignJustify, kBullets,
	kNumbers, kOutdent, kIndent
};


struct Item {
	Icon		icon;
	int32			group;
	int32			priority;	// the lowest leave the bar first
	const char*	command;
	const char*	argument;
	const char*	label;
};


// In the order shown.
const Item kItems[] = {
	{kSave, 0, 55, "save", "", B_TRANSLATE_MARK("Save")},
	{kUndo, 1, 60, "undo", "", B_TRANSLATE_MARK("Undo")},
	{kRedo, 1, 59, "redo", "", B_TRANSLATE_MARK("Redo")},
	{kCut, 2, 28, "cut", "", B_TRANSLATE_MARK("Cut")},
	{kCopy, 2, 29, "copy", "", B_TRANSLATE_MARK("Copy")},
	{kPaste, 2, 30, "paste", "", B_TRANSLATE_MARK("Paste")},
	{kFont, 3, 88, "font", "", B_TRANSLATE_MARK("Font")},
	{kSize, 3, 90, "size", "", B_TRANSLATE_MARK("Font size")},
	{kBold, 4, 100, "bold", "", B_TRANSLATE_MARK("Bold")},
	{kItalic, 4, 99, "italic", "", B_TRANSLATE_MARK("Italic")},
	{kUnderline, 4, 98, "underline", "", B_TRANSLATE_MARK("Underline")},
	{kStrike, 4, 40, "strikeThrough", "", B_TRANSLATE_MARK("Strikethrough")},
	{kSuper, 4, 20, "superscript", "", B_TRANSLATE_MARK("Superscript")},
	{kSub, 4, 19, "subscript", "", B_TRANSLATE_MARK("Subscript")},
	{kClear, 4, 18, "removeFormat", "",
		B_TRANSLATE_MARK("Clear formatting")},
	{kColor, 5, 70, "color", "", B_TRANSLATE_MARK("Text color")},
	{kHighlight, 5, 65, "highlight", "", B_TRANSLATE_MARK("Highlight")},
	{kAlignLeft, 6, 80, "align", "left", B_TRANSLATE_MARK("Align left")},
	{kAlignCenter, 6, 79, "align", "center", B_TRANSLATE_MARK("Center")},
	{kAlignRight, 6, 78, "align", "right", B_TRANSLATE_MARK("Align right")},
	{kAlignJustify, 6, 50, "align", "justify", B_TRANSLATE_MARK("Justify")},
	{kBullets, 7, 76, "bullet", "", B_TRANSLATE_MARK("Bulleted list")},
	{kNumbers, 7, 75, "number", "", B_TRANSLATE_MARK("Numbered list")},
	{kOutdent, 7, 44, "outdent", "", B_TRANSLATE_MARK("Decrease indent")},
	{kIndent, 7, 45, "indent", "", B_TRANSLATE_MARK("Increase indent")}
};
const int32 kItemCount = static_cast<int32>(sizeof(kItems) / sizeof(kItems[0]));

const int32 kSizes[] = {8, 9, 10, 11, 12, 14, 16, 18, 20, 24, 28, 36, 48, 72};

struct Swatch {
	const char*	label;
	const char*	value;	// "" = none / automatic
};

const Swatch kTextColors[] = {
	{B_TRANSLATE_MARK("Automatic"), ""},
	{B_TRANSLATE_MARK("Black"), "#000000"},
	{B_TRANSLATE_MARK("Dark gray"), "#555555"},
	{B_TRANSLATE_MARK("Gray"), "#808080"},
	{B_TRANSLATE_MARK("Red"), "#c81e1e"},
	{B_TRANSLATE_MARK("Orange"), "#e68214"},
	{B_TRANSLATE_MARK("Green"), "#1e8c3c"},
	{B_TRANSLATE_MARK("Teal"), "#008c8c"},
	{B_TRANSLATE_MARK("Blue"), "#285ac8"},
	{B_TRANSLATE_MARK("Purple"), "#823caa"},
	{B_TRANSLATE_MARK("Brown"), "#8b4513"},
	{B_TRANSLATE_MARK("White"), "#ffffff"},
	{NULL, NULL}
};

const Swatch kHighlights[] = {
	{B_TRANSLATE_MARK("No highlight"), ""},
	{B_TRANSLATE_MARK("Yellow"), "#ffff00"},
	{B_TRANSLATE_MARK("Green"), "#80ff80"},
	{B_TRANSLATE_MARK("Cyan"), "#80ffff"},
	{B_TRANSLATE_MARK("Pink"), "#ff99cc"},
	{B_TRANSLATE_MARK("Orange"), "#ffc000"},
	{B_TRANSLATE_MARK("Gray"), "#d0d0d0"},
	{NULL, NULL}
};


rgb_color
ParseColor(const std::string& value, rgb_color fallback)
{
	if (value.size() != 7 || value[0] != '#')
		return fallback;
	long number = strtol(value.c_str() + 1, NULL, 16);
	rgb_color color = {static_cast<uint8>(number >> 16), static_cast<uint8>(number >> 8),
		static_cast<uint8>(number), 255};
	return color;
}


// A menu item with a square of the color in front.
class SwatchItem : public BMenuItem {
public:
	SwatchItem(const char* label, const char* value, BMessage* message)
		:
		BMenuItem(label, message),
		fValue(value)
	{
	}

protected:
	virtual void GetContentSize(float* width, float* height)
	{
		BMenuItem::GetContentSize(width, height);
		*width += *height + 6;
	}

	virtual void DrawContent()
	{
		BMenu* menu = Menu();
		BPoint where = menu->PenLocation();
		float width;
		float height;
		BMenuItem::GetContentSize(&width, &height);
		BRect box(where.x, where.y + 1, where.x + height - 3,
			where.y + height - 2);
		rgb_color old = menu->HighColor();
		if (!fValue.empty()) {
			rgb_color color = ParseColor(fValue, old);
			menu->SetHighColor(color);
			menu->FillRect(box);
		}
		menu->SetHighColor(tint_color(ui_color(B_MENU_BACKGROUND_COLOR),
			B_DARKEN_3_TINT));
		menu->StrokeRect(box);
		menu->SetHighColor(old);
		menu->MovePenTo(where.x + height + 6, where.y);
		BMenuItem::DrawContent();
	}

private:
	std::string fValue;
};


void
SetTargets(BMenu* menu, const BMessenger& target)
{
	menu->SetTargetForItems(target);
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenu* submenu = menu->SubmenuAt(i);
		if (submenu != NULL)
			SetTargets(submenu, target);
	}
}


}	// namespace


FormatBar::FormatBar()
	:
	BView("format bar", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	fFrames(kItemCount),
	fButton(ceilf(be_plain_font->Size() * 2.0f)), fHover(-1), fPressed(-1)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	float height = fButton + 8;
	SetExplicitMinSize(BSize(fButton * 2, height));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, height));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, height));
}


void
FormatBar::SetTarget(const BMessenger& target)
{
	fTarget = target;
}


void
FormatBar::SetState(const BString& state)
{
	fState.clear();
	std::string text(state.String());
	size_t begin = 0;
	while (begin < text.size()) {
		size_t end = text.find(';', begin);
		// The font name comes last and may contain anything.
		if (end == std::string::npos
			|| text.compare(begin, 5, "font=") == 0) {
			end = text.size();
		}
		size_t equals = text.find('=', begin);
		if (equals != std::string::npos && equals < end) {
			fState[text.substr(begin, equals - begin)]
				= text.substr(equals + 1, end - equals - 1);
		}
		begin = end + 1;
	}
	Invalidate();
}


void
FormatBar::GetPreferredSize(float* width, float* height)
{
	if (width != NULL)
		*width = _TotalWidth(std::vector<bool>(kItemCount, true));
	if (height != NULL)
		*height = fButton + 8;
}


void
FormatBar::AttachedToWindow()
{
	BView::AttachedToWindow();
	_Layout();
}


void
FormatBar::FrameResized(float, float)
{
	_Layout();
	Invalidate();
}


float
FormatBar::_Width(int32 item) const
{
	if (kItems[item].icon == kFont)
		return fButton * 5;
	if (kItems[item].icon == kSize)
		return fButton * 2;
	return fButton;
}


float
FormatBar::_TotalWidth(const std::vector<bool>& shown) const
{
	float width = 8;
	int32 group = -1;
	for (int32 i = 0; i < kItemCount; i++) {
		if (!shown[i])
			continue;
		if (group >= 0 && kItems[i].group != group)
			width += 9;
		group = kItems[i].group;
		width += _Width(i) + 1;
	}
	return width;
}


void
FormatBar::_Layout()
{
	float available = Bounds().Width();
	std::vector<bool> shown(kItemCount, true);
	bool overflow = _TotalWidth(shown) > available;

	if (overflow) {
		// Add the most used ones while they fit beside the overflow button.
		shown.assign(kItemCount, false);
		for (;;) {
			int32 best = -1;
			for (int32 i = 0; i < kItemCount; i++) {
				if (!shown[i]
					&& (best < 0 || kItems[i].priority > kItems[best].priority))
					best = i;
			}
			if (best < 0)
				break;
			shown[best] = true;
			if (_TotalWidth(shown) > available - fButton - 6) {
				shown[best] = false;
				break;
			}
		}
	}

	fSeparators.clear();
	float x = 4;
	int32 group = -1;
	for (int32 i = 0; i < kItemCount; i++) {
		if (!shown[i]) {
			fFrames[i] = BRect();
			continue;
		}
		if (group >= 0 && kItems[i].group != group) {
			fSeparators.push_back(x + 3);
			x += 9;
		}
		group = kItems[i].group;
		fFrames[i].Set(x, 4, x + _Width(i) - 1, 4 + fButton - 1);
		x += _Width(i) + 1;
	}
	fOverflow = BRect();
	if (overflow) {
		float right = Bounds().right - 4;
		fOverflow.Set(right - fButton + 1, 4, right, 4 + fButton - 1);
	}
}


std::string
FormatBar::_Value(const char* name) const
{
	std::map<std::string, std::string>::const_iterator found
		= fState.find(name);
	return found == fState.end() ? std::string() : found->second;
}


bool
FormatBar::_IsActive(int32 item) const
{
	const Item& info = kItems[item];
	switch (info.icon) {
		case kBold:
		case kItalic:
		case kUnderline:
		case kStrike:
		case kSuper:
		case kSub:
			return _Value(info.command) == "1";
		case kAlignLeft:
		case kAlignCenter:
		case kAlignRight:
		case kAlignJustify:
			return _Value("align") == info.argument;
		case kBullets:
		case kNumbers:
			return _Value("list") == info.command;
		default:
			return false;
	}
}


bool
FormatBar::_IsEnabled(int32 item) const
{
	if (kItems[item].icon == kUndo || kItems[item].icon == kRedo)
		return _Value(kItems[item].command) == "1";
	return true;
}


int32
FormatBar::_ItemAt(BPoint where) const
{
	for (int32 i = 0; i < kItemCount; i++) {
		if (fFrames[i].IsValid() && fFrames[i].Contains(where))
			return i;
	}
	return -1;
}


// #pragma mark - menus


BMessage*
FormatBar::_Message(const char* command, const char* argument) const
{
	BMessage* message = new BMessage(MSG_FORMAT);
	message->AddString("command", command);
	message->AddString("argument", argument);
	return message;
}


// The choices of a font, size or color button.
void
FormatBar::_FillMenu(BMenu* menu, int32 item) const
{
	const Item& info = kItems[item];
	if (info.icon == kFont) {
		std::string current = _Value("font");
		int32 count = count_font_families();
		for (int32 i = 0; i < count; i++) {
			font_family family;
			if (get_font_family(i, &family) != B_OK)
				continue;
			BMenuItem* entry = new BMenuItem(family,
				_Message(info.command, family));
			entry->SetMarked(strcasecmp(family, current.c_str()) == 0);
			menu->AddItem(entry);
		}
	} else if (info.icon == kSize) {
		double current = atof(_Value("size").c_str());
		for (size_t i = 0; i < sizeof(kSizes) / sizeof(kSizes[0]); i++) {
			BString number;
			number << kSizes[i];
			const char* text = number.String();
			BMenuItem* entry = new BMenuItem(text,
				_Message(info.command, text));
			entry->SetMarked(current == kSizes[i]);
			menu->AddItem(entry);
		}
	} else {
		const Swatch* swatch = info.icon == kColor ? kTextColors : kHighlights;
		std::string current = _Value(info.command);
		for (; swatch->label != NULL; swatch++) {
			BMenuItem* entry = new SwatchItem(
				B_TRANSLATE_NOCOLLECT(swatch->label), swatch->value,
				_Message(info.command, swatch->value));
			entry->SetMarked(current == swatch->value);
			menu->AddItem(entry);
		}
	}
}


void
FormatBar::_ShowMenu(BPopUpMenu* menu, BRect below)
{
	// A tooltip would cover the menu.
	HideToolTip();
	SetToolTip(static_cast<const char*>(NULL));
	SetTargets(menu, fTarget);
	BPoint where = ConvertToScreen(below.LeftBottom());
	// Asynchronous: the menu deletes itself when it closes.
	menu->Go(where, true, true, true);
}


void
FormatBar::_ShowItemMenu(int32 item)
{
	BPopUpMenu* menu = new BPopUpMenu("choices", false, false);
	_FillMenu(menu, item);
	_ShowMenu(menu, fFrames[item]);
}


void
FormatBar::_ShowOverflow()
{
	BPopUpMenu* menu = new BPopUpMenu("more", false, false);
	int32 group = -1;
	for (int32 i = 0; i < kItemCount; i++) {
		if (fFrames[i].IsValid())
			continue;
		const Item& info = kItems[i];
		if (group >= 0 && info.group != group)
			menu->AddSeparatorItem();
		group = info.group;

		const char* label = B_TRANSLATE_NOCOLLECT(info.label);
		if (info.icon == kFont || info.icon == kSize || info.icon == kColor
			|| info.icon == kHighlight) {
			BMenu* choices = new BMenu(label);
			_FillMenu(choices, i);
			menu->AddItem(choices);
		} else {
			BMenuItem* entry = new BMenuItem(label,
				_Message(info.command, info.argument));
			entry->SetMarked(_IsActive(i));
			entry->SetEnabled(_IsEnabled(i));
			menu->AddItem(entry);
		}
	}
	_ShowMenu(menu, fOverflow);
}


// #pragma mark - mouse


static bool
OpensMenu(int32 item)
{
	Icon icon = kItems[item].icon;
	return icon == kFont || icon == kSize || icon == kColor
		|| icon == kHighlight;
}


void
FormatBar::MouseDown(BPoint where)
{
	if (fOverflow.IsValid() && fOverflow.Contains(where)) {
		_ShowOverflow();
		return;
	}
	int32 item = _ItemAt(where);
	if (item < 0 || !_IsEnabled(item))
		return;
	if (OpensMenu(item)) {
		_ShowItemMenu(item);
		return;
	}
	fPressed = item;
	SetMouseEventMask(B_POINTER_EVENTS);
	Invalidate(fFrames[item]);
}


void
FormatBar::MouseUp(BPoint where)
{
	if (fPressed < 0)
		return;
	int32 item = fPressed;
	fPressed = -1;
	Invalidate();
	if (_ItemAt(where) == item) {
		BMessage* message = _Message(kItems[item].command,
			kItems[item].argument);
		fTarget.SendMessage(message);
		delete message;
	}
}


void
FormatBar::MouseMoved(BPoint where, uint32 transit, const BMessage*)
{
	int32 hover = transit == B_EXITED_VIEW ? -1 : _ItemAt(where);
	if (transit != B_EXITED_VIEW && fOverflow.IsValid()
		&& fOverflow.Contains(where)) {
		hover = kItemCount;
	}
	if (hover == fHover)
		return;
	fHover = hover;
	if (hover < 0)
		SetToolTip(static_cast<const char*>(NULL));
	else if (hover == kItemCount)
		SetToolTip(B_TRANSLATE("More formatting"));
	else
		SetToolTip(B_TRANSLATE_NOCOLLECT(kItems[hover].label));
	Invalidate();
}


// #pragma mark - drawing


void
FormatBar::Draw(BRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	SetHighColor(tint_color(panel, B_DARKEN_2_TINT));
	StrokeLine(Bounds().LeftBottom(), Bounds().RightBottom());
	for (size_t i = 0; i < fSeparators.size(); i++) {
		StrokeLine(BPoint(fSeparators[i], 7),
			BPoint(fSeparators[i], fButton));
	}

	for (int32 i = 0; i < kItemCount; i++) {
		if (fFrames[i].IsValid())
			_DrawItem(i, fFrames[i]);
	}

	if (fOverflow.IsValid()) {
		if (fHover == kItemCount) {
			SetHighColor(tint_color(panel, B_DARKEN_2_TINT));
			StrokeRoundRect(fOverflow, 3, 3);
		}
		// A double chevron.
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		SetPenSize(1.5f);
		float step = fButton / 8;
		BPoint center(fOverflow.left + fOverflow.Width() / 2,
			fOverflow.top + fOverflow.Height() / 2);
		for (int32 k = 0; k < 2; k++) {
			float x = center.x - 1.6f * step + k * 2 * step;
			StrokeLine(BPoint(x, center.y - 1.6f * step), BPoint(x + 1.4f * step, center.y));
			StrokeLine(BPoint(x + 1.4f * step, center.y), BPoint(x, center.y + 1.6f * step));
		}
		SetPenSize(1);
	}
}


void
FormatBar::_DrawItem(int32 item, BRect frame)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color ink = ui_color(B_PANEL_TEXT_COLOR);
	bool box = OpensMenu(item)
		&& (kItems[item].icon == kFont || kItems[item].icon == kSize);

	if (_IsActive(item) || fPressed == item) {
		SetHighColor(tint_color(panel, B_DARKEN_2_TINT));
		FillRoundRect(frame, 3, 3);
	}
	if (box) {
		SetHighColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
		FillRoundRect(frame.InsetByCopy(0, 1), 3, 3);
		ink = ui_color(B_DOCUMENT_TEXT_COLOR);
	}
	if (box || fHover == item || _IsActive(item)) {
		SetHighColor(tint_color(panel, B_DARKEN_2_TINT));
		StrokeRoundRect(box ? frame.InsetByCopy(0, 1) : frame, 3, 3);
	}

	if (!_IsEnabled(item)) {
		ink = mix_color(ink, panel, 165);
	}
	_DrawIcon(item, frame, ink);
}


void
FormatBar::_DrawIcon(int32 item, BRect frame, rgb_color ink)
{
	const Icon icon = kItems[item].icon;
	rgb_color behind = ui_color(B_PANEL_BACKGROUND_COLOR);
	SetHighColor(ink);
	SetLowColor(behind);
	SetDrawingMode(B_OP_OVER);

	// Icons are drawn on a 16 x 16 grid in the middle of the button.
	float unit = floorf(fButton * 0.7f) / 16;
	float originX = floorf(frame.left + (frame.Width() + 1 - 16 * unit) / 2);
	float originY = floorf(frame.top + (frame.Height() + 1 - 16 * unit) / 2);
	auto point = [=](float x, float y) {
		return BPoint(originX + x * unit, originY + y * unit);
	};
	auto area = [=](float left, float top, float right, float bottom) {
		return BRect(point(left, top), point(right, bottom));
	};

	BFont font(be_plain_font);
	font_height metrics;
	be_plain_font->GetHeight(&metrics);
	float baseline = floorf(frame.top + (frame.Height() + metrics.ascent
		- metrics.descent) / 2 + 0.5f);

	switch (icon) {
		case kFont:
		case kSize:
		{
			BString text(_Value(icon == kFont ? "font" : "size").c_str());
			SetFont(&font);
			font.TruncateString(&text, B_TRUNCATE_END,
				frame.Width() - fButton * 0.8f);
			SetLowColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
			DrawString(text.String(), BPoint(frame.left + 6, baseline));
			float x = frame.right - 8;
			float y = frame.top + frame.Height() / 2;
			FillTriangle(BPoint(x - 3, y - 1), BPoint(x + 3, y - 1),
				BPoint(x, y + 3));
			break;
		}

		case kBold:
		case kItalic:
		case kUnderline:
		case kStrike:
		case kSuper:
		case kSub:
		case kColor:
		case kClear:
		{
			const char* letter = icon == kBold ? "B" : icon == kItalic ? "I"
				: icon == kUnderline ? "U" : icon == kStrike ? "S"
				: icon == kColor ? "A" : icon == kClear ? "T" : "x";
			if (icon == kBold)
				font = BFont(be_bold_font);
			else if (icon == kItalic)
				font.SetFace(B_ITALIC_FACE);
			font.SetSize(be_plain_font->Size() * 1.25f);
			SetFont(&font);
			float width = font.StringWidth(letter);
			bool small = icon == kSuper || icon == kSub || icon == kClear;
			float x = floorf(originX + (16 * unit - width) / 2 - (small ? 2 * unit : 0));
			DrawString(letter, BPoint(x, originY + 12.5f * unit));
			if (icon == kUnderline)
				StrokeLine(point(3.5f, 15), point(12.5f, 15));
			else if (icon == kStrike)
				StrokeLine(point(2.5f, 8), point(13.5f, 8));
			else if (icon == kSuper || icon == kSub) {
				font.SetSize(be_plain_font->Size() * 0.75f);
				SetFont(&font);
				DrawString("2", BPoint(x + width + 1,
					originY + (icon == kSuper ? 7 : 16) * unit));
			} else if (icon == kClear) {
				SetPenSize(1.5f);
				StrokeLine(point(10, 10), point(15, 15));
				StrokeLine(point(15, 10), point(10, 15));
			} else if (icon == kColor) {
				SetHighColor(ParseColor(_Value("color"), ink));
				FillRect(area(1.5f, 13.5f, 14.5f, 16));
			}
			break;
		}

		case kHighlight:
		{
			// A marker pen over its stripe.
			BPoint pen[4] = {point(9, 1), point(14, 6), point(8, 12), point(3, 7)};
			StrokePolygon(pen, 4);
			FillTriangle(point(3, 7), point(8, 12), point(2, 12));
			rgb_color yellow = {255, 255, 0, 255};
			SetHighColor(ParseColor(_Value("highlight"), yellow));
			FillRect(area(1.5f, 13.5f, 14.5f, 16));
			SetHighColor(tint_color(behind, B_DARKEN_3_TINT));
			StrokeRect(area(1.5f, 13.5f, 14.5f, 16));
			break;
		}

		case kAlignLeft:
		case kAlignCenter:
		case kAlignRight:
		case kAlignJustify:
		{
			static const float kLengths[4] = {13, 8, 13, 8};
			for (int32 line = 0; line < 4; line++) {
				float length = icon == kAlignJustify ? 13 : kLengths[line];
				float left = icon == kAlignCenter ? 8 - length / 2
					: icon == kAlignRight ? 14.5f - length : 1.5f;
				float y = 3 + line * 3.4f;
				FillRect(area(left, y, left + length, y + 0.8f));
			}
			break;
		}

		case kBullets:
		case kNumbers:
			for (int32 line = 0; line < 3; line++) {
				float y = 3.5f + line * 4.5f;
				FillRect(area(6, y - 0.4f, 15, y + 0.4f));
				if (icon == kBullets)
					FillEllipse(point(2.5f, y), 1.4f * unit, 1.4f * unit);
				else {
					font.SetSize(unit * 6);
					SetFont(&font);
					char digit[2] = {static_cast<char>('1' + line), 0};
					DrawString(digit, point(1, y + 2.2f));
				}
			}
			break;

		case kIndent:
		case kOutdent:
			FillRect(area(1.5f, 2.5f, 14.5f, 3.3f));
			FillRect(area(8, 6, 14.5f, 6.8f));
			FillRect(area(8, 9.5f, 14.5f, 10.3f));
			FillRect(area(1.5f, 13, 14.5f, 13.8f));
			if (icon == kIndent)
				FillTriangle(point(1.5f, 5), point(6, 8.2f), point(1.5f, 11.5f));
			else
				FillTriangle(point(6, 5), point(1.5f, 8.2f), point(6, 11.5f));
			break;

		case kSave:
			// A diskette.
			StrokeRoundRect(area(1.5f, 1.5f, 14.5f, 14.5f), 2, 2);
			StrokeRect(area(4.5f, 1.5f, 11.5f, 6));
			FillRect(area(8.5f, 2.5f, 10, 5));
			StrokeRect(area(3.5f, 9, 12.5f, 14.5f));
			break;

		case kUndo:
		case kRedo:
		{
			bool undo = icon == kUndo;
			SetPenSize(1.6f);
			StrokeArc(point(8, 10), 5.5f * unit, 5 * unit, 0, 180);
			SetPenSize(1);
			float x = undo ? 2.5f : 13.5f;
			FillTriangle(point(x - 3, 8), point(x + 3, 8), point(x, 13));
			break;
		}

		case kCut:
			StrokeLine(point(4, 1.5f), point(10.5f, 11));
			StrokeLine(point(12, 1.5f), point(5.5f, 11));
			StrokeEllipse(point(4, 12.5f), 2.2f * unit, 2.2f * unit);
			StrokeEllipse(point(12, 12.5f), 2.2f * unit, 2.2f * unit);
			break;

		case kCopy:
			StrokeRect(area(2, 1.5f, 10, 11.5f));
			SetHighColor(behind);
			FillRect(area(6, 5, 14, 15));
			SetHighColor(ink);
			StrokeRect(area(6, 5, 14, 15));
			break;

		case kPaste:
			StrokeRoundRect(area(2, 2.5f, 12, 14.5f), 2, 2);
			FillRect(area(5, 1, 9, 4));
			SetHighColor(behind);
			FillRect(area(7, 7, 15, 15.5f));
			SetHighColor(ink);
			StrokeRect(area(7, 7, 15, 15.5f));
			StrokeLine(point(9, 10), point(13, 10));
			StrokeLine(point(9, 12.5f), point(13, 12.5f));
			break;
	}

	SetPenSize(1);
	SetDrawingMode(B_OP_COPY);
}
