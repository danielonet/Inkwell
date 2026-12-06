/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "PagedView.h"

#include <math.h>
#include <stdio.h>

#include <algorithm>

#include <Clipboard.h>
#include <Font.h>
#include <MessageRunner.h>
#include <ScrollBar.h>
#include <String.h>
#include <Window.h>

#include "EditorView.h"


static const uint32 MSG_INDEX_STEP = 'pgix';
static const bigtime_t kIndexInterval = 20000;
static const size_t kIndexBytes = 2 * 1024 * 1024;		// per step
static const int64 kMaxCopyLines = 100000;
static const float kPadding = 6;
static const int32 kMinimumDigits = 4;


PagedView::FileSource::FileSource(const entry_ref& ref)
	:
	fFile(&ref, B_READ_ONLY)
{
}


int64_t
PagedView::FileSource::Size() const
{
	off_t size = 0;
	if (fFile.GetSize(&size) != B_OK)
		return 0;
	return size;
}


ssize_t
PagedView::FileSource::ReadAt(int64_t offset, void* buffer, size_t length) const
{
	return fFile.ReadAt(offset, buffer, length);
}


PagedView::PagedView(const entry_ref& ref)
	:
	BView("paged text", B_WILL_DRAW | B_FRAME_EVENTS | B_NAVIGABLE),
	fRef(ref),
	fSource(ref),
	fText(fSource),
	fScrollBar(NULL),
	fIndexRunner(NULL),
	fTop(0),
	fAnchor(-1),
	fSelectedTo(-1),
	fSelecting(false),
	fGutterShown(true),
	fBackground(ui_color(B_DOCUMENT_BACKGROUND_COLOR)),
	fTextColor(ui_color(B_DOCUMENT_TEXT_COLOR))
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetFont(be_fixed_font);
	fScrollBar = new BScrollBar("paged scroll", this, 0, 0, B_VERTICAL);
}


PagedView::~PagedView()
{
	delete fIndexRunner;
}


status_t
PagedView::Open()
{
	return fSource.InitCheck();
}


void
PagedView::AttachedToWindow()
{
	BView::AttachedToWindow();
	_UpdateScrollBar();
	delete fIndexRunner;
	fIndexRunner = new BMessageRunner(BMessenger(this), new BMessage(MSG_INDEX_STEP),
		kIndexInterval);
}


void
PagedView::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	_UpdateScrollBar();
	Invalidate();
}


void
PagedView::ApplyTheme(const Theme& theme)
{
	fBackground = theme.background;
	fTextColor = theme.text;
	Invalidate();
}


void
PagedView::SetGutterShown(bool show)
{
	fGutterShown = show;
	Invalidate();
}


int64
PagedView::LineCount() const
{
	return fText.LineCount();
}


bool
PagedView::IsIndexed() const
{
	return fText.IsIndexed();
}


off_t
PagedView::FileSize() const
{
	return fText.Size();
}


bool
PagedView::CheckDiskChange()
{
	if (!fText.HasChanged())
		return false;
	fText.Reset();
	fAnchor = -1;
	_Index();
	return true;
}


int32
PagedView::_VisibleLines() const
{
	font_height height;
	be_fixed_font->GetHeight(&height);
	float line = ceilf(height.ascent + height.descent + height.leading);
	return std::max<int32>(1, static_cast<int32>(Bounds().Height() / line));
}


float
PagedView::_GutterWidth() const
{
	if (!fGutterShown)
		return 0;
	int32 digits = kMinimumDigits;
	char text[32];
	int32 count = snprintf(text, sizeof(text), "%lld", static_cast<long long>(fText.LineCount()));
	digits = std::max(digits, count);
	return ceilf(be_fixed_font->StringWidth("0") * digits) + 2 * kPadding;
}


void
PagedView::_UpdateScrollBar()
{
	if (fScrollBar == NULL)
		return;
	int64 lines = fText.LineCount();
	int32 visible = _VisibleLines();
	float most = static_cast<float>(std::max<int64>(0, lines - visible));
	fScrollBar->SetRange(0, most);
	fScrollBar->SetProportion(lines > 0 ? std::min(1.0f, static_cast<float>(visible) / lines) : 1);
	fScrollBar->SetSteps(1, static_cast<float>(std::max<int32>(1, visible - 1)));
	fScrollBar->SetValue(static_cast<float>(fTop));
}


// Indexes a little more of the file, keeping the window responsive.
void
PagedView::_Index()
{
	if (fText.IsIndexed()) {
		delete fIndexRunner;
		fIndexRunner = NULL;
		return;
	}
	fText.Step(kIndexBytes);
	_UpdateScrollBar();
	Invalidate();
	if (fText.IsIndexed()) {
		delete fIndexRunner;
		fIndexRunner = NULL;
		if (Window() != NULL)
			Window()->PostMessage(MSG_FACTS_CHANGED);
	}
}


// The scroll bar moves lines, not pixels.
void
PagedView::ScrollTo(BPoint where)
{
	int64 line = static_cast<int64>(where.y);
	if (line != fTop)
		SetTopLine(line);
}


void
PagedView::SetTopLine(int64 line)
{
	int64 last = std::max<int64>(0, fText.LineCount() - 1);
	fTop = std::max<int64>(0, std::min(line, last));
	_UpdateScrollBar();
	Invalidate();
}


void
PagedView::GoToLine(int32 line)
{
	SetTopLine(static_cast<int64>(line) - 1);
	// A line beyond what is indexed yet: index until it is there.
	while (!fText.IsIndexed() && fText.LineCount() < line)
		fText.Step(kIndexBytes);
	SetTopLine(static_cast<int64>(line) - 1);
}


void
PagedView::_Scroll(int64 lines)
{
	int64 most = std::max<int64>(0, fText.LineCount() - _VisibleLines());
	SetTopLine(std::max<int64>(0, std::min(fTop + lines, most)));
}


void
PagedView::Draw(BRect updateRect)
{
	SetLowColor(fBackground);
	SetHighColor(fBackground);
	FillRect(updateRect);

	font_height height;
	be_fixed_font->GetHeight(&height);
	float ascent = ceilf(height.ascent);
	float lineHeight = ceilf(height.ascent + height.descent + height.leading);
	int32 visible = _VisibleLines() + 1;

	std::vector<std::string> lines;
	fText.Lines(fTop, visible, lines);

	float gutter = _GutterWidth();
	rgb_color gutterBack = Blend(fBackground, fTextColor, 0.06f);
	rgb_color number = Blend(fBackground, fTextColor, 0.55f);
	rgb_color selection = Blend(fBackground, ui_color(B_CONTROL_HIGHLIGHT_COLOR), 0.5f);
	int64 from = std::min(fAnchor, fSelectedTo);
	int64 to = std::max(fAnchor, fSelectedTo);

	if (gutter > 0) {
		SetHighColor(gutterBack);
		FillRect(BRect(0, updateRect.top, gutter - 1, updateRect.bottom));
	}

	SetFont(be_fixed_font);
	float width = Bounds().Width() - gutter - kPadding;
	for (size_t i = 0; i < lines.size(); i++) {
		float top = static_cast<float>(i) * lineHeight;
		if (top > updateRect.bottom || top + lineHeight < updateRect.top)
			continue;
		int64 line = fTop + static_cast<int64>(i);
		bool selected = fAnchor >= 0 && line >= from && line <= to;
		if (selected) {
			SetHighColor(selection);
			FillRect(BRect(gutter, top, Bounds().right, top + lineHeight - 1));
		}

		if (gutter > 0) {
			char label[32];
			snprintf(label, sizeof(label), "%lld", static_cast<long long>(line + 1));
			SetHighColor(number);
			SetLowColor(gutterBack);
			DrawString(label, BPoint(gutter - kPadding - be_fixed_font->StringWidth(label),
				top + ascent));
		}

		BString text(lines[i].c_str());
		text.ReplaceAll("\t", "    ");
		be_fixed_font->TruncateString(&text, B_TRUNCATE_END, width);
		SetHighColor(fTextColor);
		SetLowColor(selected ? selection : fBackground);
		DrawString(text.String(), BPoint(gutter + kPadding, top + ascent));
	}
}


int64
PagedView::_LineAt(float y) const
{
	font_height height;
	be_fixed_font->GetHeight(&height);
	float lineHeight = ceilf(height.ascent + height.descent + height.leading);
	int64 line = fTop + static_cast<int64>(floorf(y / lineHeight));
	return std::max<int64>(0, std::min(line, fText.LineCount() - 1));
}


void
PagedView::MouseDown(BPoint where)
{
	MakeFocus();
	fAnchor = _LineAt(where.y);
	fSelectedTo = fAnchor;
	fSelecting = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
	Invalidate();
}


void
PagedView::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	if (!fSelecting)
		return;
	if (where.y < 0)
		_Scroll(-1);
	else if (where.y > Bounds().Height())
		_Scroll(1);
	fSelectedTo = _LineAt(where.y);
	Invalidate();
}


void
PagedView::MouseUp(BPoint where)
{
	fSelecting = false;
}


void
PagedView::KeyDown(const char* bytes, int32 numBytes)
{
	int32 page = std::max<int32>(1, _VisibleLines() - 1);
	switch (bytes[0]) {
		case B_UP_ARROW:
			_Scroll(-1);
			break;
		case B_DOWN_ARROW:
			_Scroll(1);
			break;
		case B_PAGE_UP:
			_Scroll(-page);
			break;
		case B_PAGE_DOWN:
			_Scroll(page);
			break;
		case B_HOME:
			SetTopLine(0);
			break;
		case B_END:
			_Scroll(fText.LineCount());
			break;
		default:
			BView::KeyDown(bytes, numBytes);
			break;
	}
}


// Copies the selected lines, as many as are sensible.
void
PagedView::_Copy()
{
	if (fAnchor < 0)
		return;
	int64 from = std::min(fAnchor, fSelectedTo);
	int64 count = std::min<int64>(std::max(fAnchor, fSelectedTo) - from + 1, kMaxCopyLines);

	std::vector<std::string> lines;
	fText.Lines(from, static_cast<int>(count), lines);
	std::string text;
	for (size_t i = 0; i < lines.size(); i++) {
		text += lines[i];
		text += '\n';
	}

	if (!be_clipboard->Lock())
		return;
	be_clipboard->Clear();
	BMessage* data = be_clipboard->Data();
	if (data != NULL) {
		data->AddData("text/plain", B_MIME_TYPE, text.data(), text.size());
		be_clipboard->Commit();
	}
	be_clipboard->Unlock();
}


void
PagedView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_INDEX_STEP:
			_Index();
			break;

		case B_COPY:
			_Copy();
			break;

		case B_SELECT_ALL:
			fAnchor = 0;
			fSelectedTo = std::max<int64>(0, fText.LineCount() - 1);
			Invalidate();
			break;

		case B_MOUSE_WHEEL_CHANGED:
		{
			float delta;
			if (message->FindFloat("be:wheel_delta_y", &delta) == B_OK)
				_Scroll(static_cast<int64>(delta * 3));
			break;
		}

		default:
			BView::MessageReceived(message);
			break;
	}
}
