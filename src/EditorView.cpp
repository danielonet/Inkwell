/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "EditorView.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <string>

#include <Catalog.h>
#include <File.h>
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Region.h>
#include <ScrollBar.h>
#include <ScrollView.h>
#include <SplitView.h>
#include <Window.h>

#include "FileIcons.h"
#include "LineNumberView.h"
#include "MarkdownView.h"
#include "PagedText.h"
#include "PagedView.h"
#include "RichTextView.h"
#include "SpellService.h"
#include "TabBudget.h"
#include "TextSearch.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "EditorView"


static const bigtime_t kPreviewDelay = 250000;	// 0.25 s after the last edit
static const bigtime_t kSpellDelay = 500000;	// 0.5 s after the last edit
static const size_t kMaxSpellCheckBytes = 2 * 1024 * 1024;
// Larger files are shown without code colors, to keep typing quick.
static const int32 kMaxHighlightBytes = 512 * 1024;
static const int32 kTabColumns = 4;
static const uint8_t kUnknownKind = 0xFF;	// new text, color not yet set

enum {
	MSG_SPELL_CHECK		= 'spck',
	MSG_SPELL_REPLACE	= 'sprp',
	MSG_SPELL_ADD		= 'spad',
	MSG_HIGHLIGHT		= 'hlit',
	MSG_PAINT			= 'pnts',
	MSG_FIX_INDENTATION	= 'fxin'
};


// #pragma mark - EditorText


EditorText::EditorText(const char* name)
	:
	BTextView(name),
	fModified(false),
	fTextColor(ui_color(B_DOCUMENT_TEXT_COLOR)),
	fSquiggleColor(ThemeAt(THEME_SYSTEM).squiggle),
	fSpellActive(false),
	fMarkdown(false),
	fSpellRunner(NULL),
	fType(FILE_UNKNOWN),
	fSyntax(FILE_UNKNOWN),
	fColoring(true),
	fHighlightPending(false),
	fPaintPending(false),
	fCanSwap(false),
	fSwapIsRedo(false),
	fRewriting(false),
	fGutter(NULL),
	fFont(*be_fixed_font),
	fZoom(100),
	fShowSpaces(false),
	fShowBreaks(false)
{
	Theme theme = ThemeAt(THEME_SYSTEM);
	for (int32 i = 0; i < SYNTAX_COUNT; i++)
		fSyntaxColors[i] = theme.syntax[i];
}


EditorText::~EditorText()
{
	delete fSpellRunner;
}


void
EditorText::SetModified(bool modified)
{
	if (fModified == modified)
		return;

	fModified = modified;
	if (fTarget.IsValid())
		fTarget.SendMessage(MSG_MODIFIED_CHANGED);
}


int32
EditorText::TabColumns() const
{
	float width = fFont.StringWidth("m");
	return width > 0 ? static_cast<int32>(TabWidth() / width + 0.5f) : 0;
}


void
EditorText::SetZoom(int percent)
{
	if (percent == fZoom)
		return;
	fZoom = percent;
	fFont = *be_fixed_font;
	fFont.SetSize(be_fixed_font->Size() * static_cast<float>(percent) / 100.0f);
	SetFontAndColor(&fFont, B_FONT_ALL, &fTextColor);
	SetTabWidth(kTabColumns * fFont.StringWidth("m"));
	// The font went into every run, and with it the colors.
	if (fSyntax != FILE_UNKNOWN)
		_Recolor();
	if (fGutter != NULL)
		fGutter->SetTextFont(fFont);
	Invalidate();
}


void
EditorText::SetInvisibles(bool tabsAndSpaces, bool lineBreaks)
{
	if (tabsAndSpaces == fShowSpaces && lineBreaks == fShowBreaks)
		return;
	fShowSpaces = tabsAndSpaces;
	fShowBreaks = lineBreaks;
	Invalidate();
}


void
EditorText::SetNotifyTarget(const BMessenger& target)
{
	fTarget = target;
}


void
EditorText::SetChangeTarget(const BMessenger& target)
{
	fChangeTarget = target;
}


void
EditorText::ApplyTheme(const Theme& theme)
{
	fTextColor = theme.text;
	fSquiggleColor = theme.squiggle;

	for (int32 i = 0; i < SYNTAX_COUNT; i++)
		fSyntaxColors[i] = theme.syntax[i];

	SetViewColor(theme.background);
	SetLowColor(theme.background);
	// The style new text gets (and all of it, in a view without styles).
	SetFontAndColor(&fFont, B_FONT_ALL, &fTextColor);
	SetTabWidth(kTabColumns * fFont.StringWidth("m"));
	if (fSyntax != FILE_UNKNOWN)
		_Recolor();
	Invalidate();
}


void
EditorText::InsertText(const char* text, int32 length, int32 offset,
	const text_run_array* runs)
{
	// Pasted text brings no fonts or colors of its own into colored code.
	BTextView::InsertText(text, length, offset,
		fSyntax != FILE_UNKNOWN ? NULL : runs);
	if (fSyntax != FILE_UNKNOWN) {
		size_t at = static_cast<size_t>(offset) < fKinds.size() ? offset : fKinds.size();
		fKinds.insert(fKinds.begin() + at, length, kUnknownKind);
		fWanted.clear();
	}
	if (_NeedsAnalysis())
		_ScheduleHighlight();
	_ForgetRewrite();
	SetModified(true);
	if (fGutter != NULL)
		fGutter->Refresh();
	if (fChangeTarget.IsValid())
		fChangeTarget.SendMessage(MSG_TEXT_CHANGED);
	if (fSpellActive) {
		_ShiftMisspellings(offset, length);
		_ScheduleSpellCheck();
	}
}


void
EditorText::DeleteText(int32 fromOffset, int32 toOffset)
{
	BTextView::DeleteText(fromOffset, toOffset);
	if (fSyntax != FILE_UNKNOWN) {
		if (fromOffset >= 0 && toOffset > fromOffset
			&& static_cast<size_t>(toOffset) <= fKinds.size()) {
			fKinds.erase(fKinds.begin() + fromOffset,
				fKinds.begin() + toOffset);
		}
		fWanted.clear();
	}
	if (_NeedsAnalysis())
		_ScheduleHighlight();
	_ForgetRewrite();
	SetModified(true);
	if (fGutter != NULL)
		fGutter->Refresh();
	if (fChangeTarget.IsValid())
		fChangeTarget.SendMessage(MSG_TEXT_CHANGED);
	if (fSpellActive) {
		// Drop what overlaps the removed text, then close the gap.
		int32 removed = toOffset - fromOffset;
		std::vector<spell::Range> kept;
		for (size_t i = 0; i < fMisspelled.size(); i++) {
			const spell::Range& range = fMisspelled[i];
			if (static_cast<int32>(range.end) <= fromOffset) {
				kept.push_back(range);
			} else if (static_cast<int32>(range.begin) >= toOffset) {
				spell::Range moved;
				moved.begin = range.begin - removed;
				moved.end = range.end - removed;
				kept.push_back(moved);
			}
		}
		fMisspelled.swap(kept);
		_ScheduleSpellCheck();
	}
}


// #pragma mark - EditorText: code colors and indentation


void
EditorText::SetFileType(FileType type)
{
	fType = type;
	fSyntax = CanHighlight(type) ? type : FILE_UNKNOWN;
	SetStylable(fSyntax != FILE_UNKNOWN);
}


void
EditorText::SetColoring(bool on)
{
	if (fColoring == on)
		return;
	fColoring = on;
	if (_NeedsAnalysis())
		_ScheduleHighlight();
}


void
EditorText::AttachedToWindow()
{
	BTextView::AttachedToWindow();
	fHighlightPending = false;
	fPaintPending = false;
	if (_NeedsAnalysis())
		_ScheduleHighlight();
}


void
EditorText::DetachedFromWindow()
{
	fHighlightPending = false;
	fPaintPending = false;
	BTextView::DetachedFromWindow();
}


void
EditorText::ScrollTo(BPoint where)
{
	BTextView::ScrollTo(where);
	if (fGutter != NULL)
		fGutter->Invalidate();
	_SchedulePaint();
}


void
EditorText::FrameResized(float width, float height)
{
	BTextView::FrameResized(width, height);
	if (fGutter != NULL)
		fGutter->Invalidate();
	_SchedulePaint();
}


bool
EditorText::_NeedsAnalysis() const
{
	return fSyntax != FILE_UNKNOWN || tidy::ChecksIndentation(fType);
}


// After the keystrokes that are waiting, so that a burst is looked at once.
void
EditorText::_ScheduleHighlight()
{
	if (fHighlightPending || Looper() == NULL)
		return;		// AttachedToWindow() schedules it later
	fHighlightPending = Looper()->PostMessage(MSG_HIGHLIGHT, this) == B_OK;
}


// Other text came into view.
void
EditorText::_SchedulePaint()
{
	if (fSyntax == FILE_UNKNOWN || fPaintPending || Looper() == NULL)
		return;
	fPaintPending = Looper()->PostMessage(MSG_PAINT, this) == B_OK;
}


// Forgets what is shown, so that everything is colored again.
void
EditorText::_Recolor()
{
	fKinds.assign(static_cast<size_t>(TextLength()), kUnknownKind);
	_ScheduleHighlight();
}


// Reads the whole text: what each byte is, and where indentation is wrong.
void
EditorText::_Analyze()
{
	size_t length = static_cast<size_t>(TextLength());
	bool small = length <= static_cast<size_t>(kMaxHighlightBytes);

	if (fSyntax != FILE_UNKNOWN) {
		if (fColoring && small)
			::Highlight(fSyntax, Text(), length, fWanted);	// not BTextView's
		else
			fWanted.assign(length, SYNTAX_TEXT);
		if (fKinds.size() != length)
			fKinds.assign(length, kUnknownKind);
		_Paint();
	}

	if (tidy::ChecksIndentation(fType)) {
		bool had = !fProblems.empty();
		fProblems.clear();
		if (small && IsEditable()) {
			fProblems = tidy::FindProblems(fType,
				std::string(Text(), length));
		}
		// Redrawn text loses its underlines, so put them back every time.
		if (had || !fProblems.empty())
			Invalidate();
	}
}


// Styling a long file at once takes many seconds, so only the text in view,
// and a screenful around it, gets its colors. The rest follows on scrolling.
void
EditorText::_Paint()
{
	int32 length = TextLength();
	if (length == 0 || fWanted.size() != static_cast<size_t>(length)
		|| fKinds.size() != static_cast<size_t>(length)) {
		return;		// the text changed; it is analyzed again first
	}

	BRect bounds = Bounds();
	float page = bounds.Height();
	float top = bounds.top > page ? bounds.top - page : 0;
	int32 firstLine = LineAt(BPoint(0, top));
	int32 lastLine = LineAt(BPoint(0, bounds.bottom + page));
	int32 from = OffsetAt(firstLine);
	int32 to = lastLine + 1 < CountLines() ? OffsetAt(lastLine + 1) : length;
	if (to > length)
		to = length;

	while (from < to && fWanted[from] == fKinds[from])
		from++;
	if (from >= to)
		return;
	while (fWanted[to - 1] == fKinds[to - 1])
		to--;

	int32 count = 1;
	for (int32 i = from + 1; i < to; i++) {
		if (fWanted[i] != fWanted[i - 1])
			count++;
	}
	text_run_array* runs = AllocRunArray(count);
	if (runs == NULL)
		return;
	int32 run = 0;
	for (int32 i = from; i < to; i++) {
		if (i > from && fWanted[i] == fWanted[i - 1])
			continue;
		runs->runs[run].offset = i - from;
		runs->runs[run].font = fFont;
		runs->runs[run].color = fWanted[i] == SYNTAX_TEXT
			? fTextColor : fSyntaxColors[fWanted[i]];
		run++;
	}
	SetRunArray(from, to, runs);
	FreeRunArray(runs);
	for (int32 i = from; i < to; i++)
		fKinds[i] = fWanted[i];
	if (!fProblems.empty())
		Invalidate();
}


const tidy::Problem*
EditorText::_ProblemAt(int32 offset) const
{
	for (size_t i = 0; i < fProblems.size(); i++) {
		if (static_cast<int32>(fProblems[i].begin) <= offset
			&& offset <= static_cast<int32>(fProblems[i].end)) {
			return &fProblems[i];
		}
	}
	return NULL;
}


// Says what is wrong with the underlined indentation, and offers the repair.
void
EditorText::_ShowProblem(BPoint where, const tidy::Problem& problem)
{
	const char* text;
	switch (problem.kind) {
		case tidy::TAB_IN_YAML:
			text = B_TRANSLATE("YAML does not allow tabs for indentation");
			break;
		case tidy::SPACES_IN_RECIPE:
			text = B_TRANSLATE("A Makefile recipe line needs a tab");
			break;
		default:
			text = B_TRANSLATE("Tabs and spaces are mixed");
			break;
	}

	BPopUpMenu* menu = new BPopUpMenu("indentation", false, false);
	BMenuItem* explanation = new BMenuItem(text, NULL);
	explanation->SetEnabled(false);
	menu->AddItem(explanation);
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Fix indentation in this file"),
		new BMessage(MSG_FIX_INDENTATION)));
	menu->SetTargetForItems(this);
	menu->Go(ConvertToScreen(where), true, true, true);
}


// #pragma mark - EditorText: rewriting


void
EditorText::Rewrite(const std::string& result)
{
	if (!IsEditable())
		return;
	std::string before(Text(), static_cast<size_t>(TextLength()));
	if (result == before)
		return;

	_Replace(result);
	fOtherText.swap(before);
	fCanSwap = true;
	fSwapIsRedo = false;
}


// The user's own edits end the chance to take a rewrite back.
bool
EditorText::UndoAvailable(bool* isRedo) const
{
	if (fCanSwap) {
		*isRedo = fSwapIsRedo;
		return true;
	}
	return UndoState(isRedo) != B_UNDO_UNAVAILABLE;
}


void
EditorText::_ForgetRewrite()
{
	if (fRewriting || !fCanSwap)
		return;
	fCanSwap = false;
	fOtherText.clear();
}


// Changes only the stretch that differs, and keeps the cursor on its line.
void
EditorText::_Replace(const std::string& result)
{
	const char* old = Text();
	size_t oldLength = static_cast<size_t>(TextLength());
	size_t newLength = result.size();

	size_t head = 0;
	while (head < oldLength && head < newLength && old[head] == result[head])
		head++;
	size_t tail = 0;
	while (tail < oldLength - head && tail < newLength - head
		&& old[oldLength - 1 - tail] == result[newLength - 1 - tail]) {
		tail++;
	}
	// Never cut a character in two.
	while (head > 0 && head < oldLength && (old[head] & 0xC0) == 0x80)
		head--;
	while (tail > 0 && (old[oldLength - tail] & 0xC0) == 0x80)
		tail--;

	int32 selectionStart;
	int32 selectionEnd;
	GetSelection(&selectionStart, &selectionEnd);
	size_t line = 0;
	for (int32 i = 0; i < selectionStart; i++) {
		if (old[i] == '\n')
			line++;
	}
	BPoint scrolled = Bounds().LeftTop();

	fRewriting = true;
	// BTextView would only remember half of a delete and insert.
	SetDoesUndo(false);
	// By offset: after Delete() of a selection, Insert() cannot be relied on
	// to continue at the same place.
	if (oldLength - tail > head)
		Delete(static_cast<int32>(head), static_cast<int32>(oldLength - tail));
	if (newLength - tail > head) {
		Insert(static_cast<int32>(head), result.data() + head,
			static_cast<int32>(newLength - tail - head));
	}
	SetDoesUndo(true);
	fRewriting = false;

	size_t cursor = 0;
	for (; line > 0; line--) {
		size_t next = result.find('\n', cursor);
		if (next == std::string::npos)
			break;
		cursor = next + 1;
	}
	Select(static_cast<int32>(cursor), static_cast<int32>(cursor));
	ScrollTo(scrolled);
}


// #pragma mark - EditorText: finding


bool
EditorText::FindText(const std::string& needle, bool forward, bool matchCase, bool* wrapped)
{
	std::string text(Text(), static_cast<size_t>(TextLength()));
	int32 start;
	int32 end;
	GetSelection(&start, &end);
	size_t at = textsearch::Find(text, needle, static_cast<size_t>(forward ? end : start),
		forward, matchCase, true, wrapped);
	if (at == textsearch::kNotFound)
		return false;

	Select(static_cast<int32>(at), static_cast<int32>(at + needle.size()));
	ScrollToSelection();
	// An inactive window does not redraw the old and the new selection by itself.
	Invalidate();
	return true;
}


bool
EditorText::ReplaceSelection(const std::string& needle, const std::string& replacement,
	bool matchCase)
{
	if (!IsEditable() || needle.empty())
		return false;
	int32 start;
	int32 end;
	GetSelection(&start, &end);
	if (end - start != static_cast<int32>(needle.size()))
		return false;
	std::string selected(Text() + start, static_cast<size_t>(end - start));
	if (textsearch::Find(selected, needle, 0, true, matchCase, false, NULL) != 0)
		return false;

	// By offset: after Delete() of a selection, Insert() cannot be relied on to continue at the
	// same place.
	Delete(start, end);
	Insert(start, replacement.data(), static_cast<int32>(replacement.size()));
	Select(start + static_cast<int32>(replacement.size()),
		start + static_cast<int32>(replacement.size()));
	return true;
}


int32
EditorText::ReplaceAll(const std::string& needle, const std::string& replacement, bool matchCase)
{
	if (!IsEditable())
		return 0;
	std::string text(Text(), static_cast<size_t>(TextLength()));
	std::vector<size_t> starts = textsearch::FindAll(text, needle, matchCase);
	if (starts.empty())
		return 0;

	std::string result;
	size_t from = 0;
	for (size_t i = 0; i < starts.size(); i++) {
		result.append(text, from, starts[i] - from);
		result += replacement;
		from = starts[i] + needle.size();
	}
	result.append(text, from, std::string::npos);
	Rewrite(result);
	return static_cast<int32>(starts.size());
}


// #pragma mark - EditorText: spell checking


void
EditorText::SetSpellChecking(bool active, bool markdown)
{
	fSpellActive = active;
	fMarkdown = markdown;

	delete fSpellRunner;
	fSpellRunner = NULL;

	if (active)
		_RunSpellCheck();
	else {
		fMisspelled.clear();
		Invalidate();
	}
}


void
EditorText::_ScheduleSpellCheck()
{
	if (fSpellRunner != NULL)
		return;

	BMessage check(MSG_SPELL_CHECK);
	fSpellRunner = new BMessageRunner(BMessenger(this), &check, kSpellDelay, 1);
	if (fSpellRunner->InitCheck() != B_OK) {
		delete fSpellRunner;
		fSpellRunner = NULL;
	}
}


void
EditorText::_RunSpellCheck()
{
	fMisspelled.clear();

	const spell::Dictionary* dictionary
		= SpellService::Instance().Dictionary();
	if (dictionary != NULL && static_cast<size_t>(TextLength()) <= kMaxSpellCheckBytes) {
		fMisspelled = spell::FindMisspellings(*dictionary,
			std::string(Text(), static_cast<size_t>(TextLength())), fMarkdown);
	}
	Invalidate();
}


// Text was inserted at `offset`: keep the underlines on the right words until
// the next check runs. A word that was edited in the middle is dropped.
void
EditorText::_ShiftMisspellings(int32 offset, int32 delta)
{
	std::vector<spell::Range> kept;
	for (size_t i = 0; i < fMisspelled.size(); i++) {
		spell::Range range = fMisspelled[i];
		if (static_cast<int32>(range.end) <= offset) {
			kept.push_back(range);
		} else if (static_cast<int32>(range.begin) >= offset) {
			range.begin += delta;
			range.end += delta;
			kept.push_back(range);
		}
	}
	fMisspelled.swap(kept);
}


const spell::Range*
EditorText::_MisspellingAt(int32 offset) const
{
	for (size_t i = 0; i < fMisspelled.size(); i++) {
		if (static_cast<int32>(fMisspelled[i].begin) <= offset
			&& offset <= static_cast<int32>(fMisspelled[i].end)) {
			return &fMisspelled[i];
		}
	}
	return NULL;
}


void
EditorText::Draw(BRect updateRect)
{
	BTextView::Draw(updateRect);
	if (fSpellActive) {
		for (size_t i = 0; i < fMisspelled.size(); i++) {
			_DrawSquiggle(static_cast<int32>(fMisspelled[i].begin),
				static_cast<int32>(fMisspelled[i].end), updateRect);
		}
	}
	for (size_t i = 0; i < fProblems.size(); i++) {
		_DrawSquiggle(static_cast<int32>(fProblems[i].begin), static_cast<int32>(fProblems[i].end),
			updateRect);
	}
	if (fShowSpaces || fShowBreaks)
		_DrawInvisibles(updateRect);
	_DrawInactiveSelection(updateRect);
}


// A search finds from a window beside this one, which does not draw the selection by itself.
void
EditorText::_DrawInactiveSelection(BRect updateRect)
{
	int32 start;
	int32 end;
	GetSelection(&start, &end);
	if (end <= start || (Window() != NULL && Window()->IsActive()))
		return;

	BRegion region;
	GetTextRegion(start, end, &region);
	BRegion visible(updateRect);
	region.IntersectWith(&visible);
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	rgb_color color = fTextColor;
	color.alpha = 110;
	SetHighColor(color);
	FillRegion(&region);
	PopState();
}


// Small marks in a faint color over the tabs, spaces and line breaks that can be seen.
void
EditorText::_DrawInvisibles(BRect updateRect)
{
	int32 length = TextLength();
	if (length == 0)
		return;
	int32 first = OffsetAt(BPoint(0, updateRect.top));
	int32 last = OffsetAt(BPoint(Bounds().right, updateRect.bottom));
	if (last < first || last >= length)
		last = length - 1;

	const char* text = Text();
	PushState();
	SetFont(&fFont);
	SetDrawingMode(B_OP_OVER);
	SetHighColor(mix_color(fTextColor, ViewColor(), 140));
	for (int32 i = first; i <= last; i++) {
		char c = text[i];
		bool space = c == ' ' || c == '\t';
		bool lineBreak = c == '\n' || c == '\r';
		if ((!space || !fShowSpaces) && (!lineBreak || !fShowBreaks))
			continue;

		float height;
		BPoint at = PointAt(i, &height);
		BPoint next = PointAt(i + 1);
		// A mark at the end of a wrapped line has no room measured by the next character.
		float width = next.y == at.y && next.x > at.x ? next.x - at.x : fFont.StringWidth("m");
		const char* mark = c == '\t' ? "\xE2\x86\x92" : c == ' ' ? "\xC2\xB7"
			: c == '\n' ? "\xC2\xB6" : "\xE2\x86\x90";
		_DrawMark(mark, BPoint(at.x, at.y), width);
	}
	PopState();
}


void
EditorText::_DrawMark(const char* mark, BPoint at, float width)
{
	font_height metrics;
	fFont.GetHeight(&metrics);
	float markWidth = fFont.StringWidth(mark);
	float x = at.x + (width > markWidth ? (width - markWidth) / 2 : 0);
	DrawString(mark, BPoint(floorf(x), at.y + ceilf(metrics.ascent)));
}


void
EditorText::_DrawSquiggle(int32 begin, int32 end, BRect updateRect)
{
	float startHeight;
	float endHeight;
	BPoint start = PointAt(begin, &startHeight);
	BPoint stop = PointAt(end, &endHeight);
	if (start.y != stop.y)
		return;		// wrapped across lines: skip the underline

	float y = start.y + startHeight - 1;
	if (y < updateRect.top - 2 || y > updateRect.bottom + 2)
		return;

	// Zigzag, two pixels per half wave; wide enough to see under one space.
	float right = stop.x > start.x + 6 ? stop.x : start.x + 6;
	PushState();
	SetHighColor(fSquiggleColor);
	bool up = false;
	BPoint previous(start.x, y);
	for (float x = start.x + 2; x < right + 2; x += 2) {
		BPoint next(x < right ? x : right, up ? y : y - 2);
		StrokeLine(previous, next);
		previous = next;
		up = !up;
	}
	PopState();
}


void
EditorText::MouseDown(BPoint where)
{
	int32 buttons = 0;
	BMessage* current = Window() != NULL ? Window()->CurrentMessage() : NULL;
	if (current != NULL)
		current->FindInt32("buttons", &buttons);

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		const tidy::Problem* problem = _ProblemAt(OffsetAt(where));
		if (problem != NULL) {
			_ShowProblem(where, *problem);
			return;
		}
	}

	if (fSpellActive && (buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		const spell::Range* range = _MisspellingAt(OffsetAt(where));
		if (range != NULL) {
			_ShowSuggestions(where, *range);
			return;
		}
	}

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		MakeFocus();
		_ShowContextMenu(where);
		return;
	}
	BTextView::MouseDown(where);
}


// The usual editing commands, and Go to line.
void
EditorText::_ShowContextMenu(BPoint where)
{
	BPopUpMenu* menu = new BPopUpMenu("text", false, false);
	bool redo = false;
	bool canUndo = UndoState(&redo) != B_UNDO_UNAVAILABLE;
	int32 start;
	int32 end;
	GetSelection(&start, &end);
	bool selected = end > start;

	BMenuItem* item = new BMenuItem(redo ? B_TRANSLATE("Redo") : B_TRANSLATE("Undo"),
		new BMessage(B_UNDO));
	item->SetEnabled(canUndo && IsEditable());
	menu->AddItem(item);
	menu->AddSeparatorItem();
	item = new BMenuItem(B_TRANSLATE("Cut"), new BMessage(B_CUT));
	item->SetEnabled(selected && IsEditable());
	menu->AddItem(item);
	item = new BMenuItem(B_TRANSLATE("Copy"), new BMessage(B_COPY));
	item->SetEnabled(selected);
	menu->AddItem(item);
	item = new BMenuItem(B_TRANSLATE("Paste"), new BMessage(B_PASTE));
	item->SetEnabled(IsEditable());
	menu->AddItem(item);
	menu->AddItem(new BMenuItem(B_TRANSLATE("Select all"), new BMessage(B_SELECT_ALL)));
	menu->SetTargetForItems(this);

	menu->AddSeparatorItem();
	BMenuItem* go = new BMenuItem(B_TRANSLATE("Go to line" B_UTF8_ELLIPSIS),
		new BMessage(MSG_ASK_LINE), 'G');
	go->SetTarget(Window());
	menu->AddItem(go);
	// Asynchronous: the menu deletes itself when it closes.
	menu->Go(ConvertToScreen(where), true, true, true);
}


void
EditorText::_ShowSuggestions(BPoint where, const spell::Range& range)
{
	const spell::Dictionary* dictionary
		= SpellService::Instance().Dictionary();
	if (dictionary == NULL)
		return;

	std::string word(Text() + range.begin, range.end - range.begin);
	std::vector<std::string> suggestions = dictionary->Suggest(word);

	BPopUpMenu* menu = new BPopUpMenu("spelling", false, false);
	for (size_t i = 0; i < suggestions.size(); i++) {
		BMessage* message = new BMessage(MSG_SPELL_REPLACE);
		message->AddInt32("begin", static_cast<int32>(range.begin));
		message->AddInt32("end", static_cast<int32>(range.end));
		message->AddString("word", word.c_str());
		message->AddString("replacement", suggestions[i].c_str());
		menu->AddItem(new BMenuItem(suggestions[i].c_str(), message));
	}
	if (suggestions.empty()) {
		BMenuItem* none = new BMenuItem(B_TRANSLATE("(no suggestions)"), NULL);
		none->SetEnabled(false);
		menu->AddItem(none);
	}
	menu->AddSeparatorItem();

	BMessage* add = new BMessage(MSG_SPELL_ADD);
	add->AddString("word", word.c_str());
	menu->AddItem(new BMenuItem(B_TRANSLATE("Add to dictionary"), add));

	menu->SetTargetForItems(this);
	// Asynchronous: the menu deletes itself when it closes.
	menu->Go(ConvertToScreen(where), true, true, true);
}


void
EditorText::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_HIGHLIGHT:
			fHighlightPending = false;
			_Analyze();
			break;

		case MSG_PAINT:
			fPaintPending = false;
			_Paint();
			break;

		case MSG_FIX_INDENTATION:
			Rewrite(tidy::FixProblems(fType,
				std::string(Text(), static_cast<size_t>(TextLength()))));
			break;

		case B_UNDO:
			if (fCanSwap) {
				// Like BTextView, a second Undo brings the change back.
				std::string current(Text(), static_cast<size_t>(TextLength()));
				_Replace(fOtherText);
				fOtherText.swap(current);
				fSwapIsRedo = !fSwapIsRedo;
			} else
				BTextView::MessageReceived(message);
			break;

		case MSG_SPELL_CHECK:
			delete fSpellRunner;
			fSpellRunner = NULL;
			if (fSpellActive)
				_RunSpellCheck();
			break;

		case MSG_SPELL_REPLACE:
		{
			int32 begin;
			int32 end;
			const char* word;
			const char* replacement;
			if (message->FindInt32("begin", &begin) != B_OK
				|| message->FindInt32("end", &end) != B_OK
				|| message->FindString("word", &word) != B_OK
				|| message->FindString("replacement", &replacement) != B_OK) {
				break;
			}

			// The text may have changed while the menu was open.
			if (begin < 0 || end > TextLength() || end <= begin
				|| std::string(Text() + begin, end - begin) != word) {
				break;
			}
			std::string result(Text(), static_cast<size_t>(TextLength()));
			result.replace(begin, end - begin, replacement);
			Rewrite(result);
			int32 cursor = begin + static_cast<int32>(strlen(replacement));
			Select(cursor, cursor);
			break;
		}

		case MSG_SPELL_ADD:
		{
			const char* word;
			if (message->FindString("word", &word) != B_OK)
				break;
			SpellService::Instance().AddPersonalWord(word);
			_RunSpellCheck();
			// Other open tabs should forget the word too.
			if (fTarget.IsValid())
				fTarget.SendMessage(MSG_SPELLING_CHANGED);
			break;
		}

		default:
			BTextView::MessageReceived(message);
			break;
	}
}


// #pragma mark - EditorView


static status_t
ReadContents(const entry_ref& ref, std::string& contents)
{
	BFile file(&ref, B_READ_ONLY);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;

	off_t size;
	status = file.GetSize(&size);
	if (status != B_OK)
		return status;

	contents.assign(static_cast<size_t>(size), '\0');
	if (size > 0) {
		ssize_t read = file.Read(&contents[0], static_cast<size_t>(size));
		if (read < 0)
			return static_cast<status_t>(read);
		// Saving a file that was read in part would cut it short.
		if (static_cast<off_t>(read) != size)
			return B_IO_ERROR;
	}
	return B_OK;
}


EditorView::EditorView(const entry_ref& ref, bool paged)
	:
	BView(ref.name, B_FRAME_EVENTS),
	fRef(ref),
	fType(FileIcons::TypeOf(ref)),
	fText(NULL),
	fWrapBar(NULL),
	fTextScroll(NULL),
	fGutter(NULL),
	fRich(NULL),
	fPreview(NULL),
	fSplit(NULL),
	fMode(VIEW_EDITOR),
	fPaged(NULL),
	fReadOnly(false),
	fReading(false),
	fWordWrap(true),
	fUnloaded(false),
	fSyntaxOn(false),
	fUnloadedLine(0),
	fUnloadedScroll(0, 0),
	fLastShown(0),
	fGutterShown(true),
	fPreviewRunner(NULL),
	fDiskHash(0)
{
	if (paged) {
		fPaged = new PagedView(ref);
		fReadOnly = true;
		BLayoutBuilder::Group<>(this, B_HORIZONTAL, 0)
			.Add(fPaged)
			.Add(fPaged->ScrollBar());
		return;
	}

	if (fType == FILE_RTF) {
		fRich = new RichTextView("rich text");
		BLayoutBuilder::Group<>(this, B_VERTICAL, 0).Add(fRich);
		return;
	}

	fText = new EditorText("text");
	fText->SetWordWrap(true);
	fText->SetStylable(false);
	fText->SetDoesUndo(true);
	fText->SetFontAndColor(be_fixed_font);
	fText->SetFileType(fType);


	// The text with its line numbers on the left.
	fGutter = new LineNumberView(fText);
	fText->SetGutter(fGutter);
	fTextScroll = new BScrollView("editor scroll", fText, B_WILL_DRAW | B_FRAME_EVENTS, false,
		true, B_FANCY_BORDER);

	// A bar below the text for lines that run on: it only takes room without word wrap.
	fWrapBar = new BScrollBar("editor hscroll", fText, 0, 0, B_HORIZONTAL);
	fWrapBar->Hide();
	BView* column = new BView("editor column", 0);
	BLayoutBuilder::Group<>(column, B_VERTICAL, 0)
		.Add(fTextScroll)
		.Add(fWrapBar);
	BView* editorPane = new BView("editor pane", 0);
	BLayoutBuilder::Group<>(editorPane, B_HORIZONTAL, 0)
		.Add(fGutter)
		.Add(column);

	if (fType == FILE_MARKDOWN) {
		fPreview = new MarkdownView("preview");
		BPath folder(&ref);
		if (folder.GetParent(&folder) == B_OK)
			fPreview->SetFolder(folder.Path());
		fMode = VIEW_SPLIT;

		fSplit = new BSplitView(B_HORIZONTAL, 0);
		fSplit->AddChild(editorPane, 1);
		fSplit->AddChild(fPreview, 1);
		BLayoutBuilder::Group<>(this, B_VERTICAL, 0).Add(fSplit);
	} else {
		BLayoutBuilder::Group<>(this, B_VERTICAL, 0).Add(editorPane);
	}
}


EditorView::~EditorView()
{
	delete fPreviewRunner;
}


void
EditorView::AttachedToWindow()
{
	BView::AttachedToWindow();
	if (fText != NULL)
		fText->SetChangeTarget(BMessenger(this));
	if (fPreview != NULL) {
		// Link clicks are handled by the window (it knows the other tabs).
		fPreview->SetLinkTarget(BMessenger(Window()));
	}
}


void
EditorView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_TEXT_CHANGED:
			_SchedulePreviewUpdate();
			if (Window() != NULL)
				Window()->PostMessage(MSG_FACTS_CHANGED);
			break;

		case MSG_PREVIEW_UPDATE:
			delete fPreviewRunner;
			fPreviewRunner = NULL;
			_UpdatePreview();
			break;

		default:
			BView::MessageReceived(message);
			break;
	}
}


bool
EditorView::IsModified() const
{
	if (fPaged != NULL)
		return false;
	return fRich != NULL ? fRich->IsModified() : fText->IsModified();
}


bool
EditorView::CheckModified()
{
	if (fPaged != NULL)
		return false;
	return fRich != NULL ? fRich->CheckModified() : fText->IsModified();
}


void
EditorView::SetNotifyTarget(const BMessenger& target)
{
	if (fRich != NULL)
		fRich->SetNotifyTarget(target);
	else if (fText != NULL)
		fText->SetNotifyTarget(target);
}


void
EditorView::SetMode(ViewMode mode)
{
	if (fPreview == NULL)
		return;

	bool previewWasHidden = fMode == VIEW_EDITOR;
	fMode = mode;

	// The split view's collapsed state is the only record of visibility (it
	// also changes when a pane is dragged shut), so always set both panes.
	// Expand before collapsing so that one pane is visible throughout.
	if (mode != VIEW_PREVIEW)
		fSplit->SetItemCollapsed(0, false);
	if (mode != VIEW_EDITOR)
		fSplit->SetItemCollapsed(1, false);
	if (mode == VIEW_PREVIEW)
		fSplit->SetItemCollapsed(0, true);
	if (mode == VIEW_EDITOR)
		fSplit->SetItemCollapsed(1, true);

	if (previewWasHidden)
		_UpdatePreview();
}


// Keystrokes must never go to a hidden editor.
void
EditorView::FocusVisiblePane()
{
	if (fPaged != NULL) {
		fPaged->MakeFocus(true);
	} else if (fRich != NULL) {
		fRich->MakeFocus(true);
	} else if (fMode == VIEW_PREVIEW) {
		fText->MakeFocus(false);
		fPreview->MakeFocus(true);
	} else
		fText->MakeFocus(true);
}


void
EditorView::UpdateSpelling()
{
	const SpellService& service = SpellService::Instance();
	// A name that says nothing leaves it to the type found otherwise.
	bool prose = SpellService::IsProseFile(fRef.name)
		|| (FileTypeForName(fRef.name) == FILE_UNKNOWN
			&& (fType == FILE_TEXT || fType == FILE_MARKDOWN || fType == FILE_RTF));
	bool active = !fReadOnly && !fReading && service.IsEnabled() && prose
		&& service.Dictionary() != NULL;
	if (fRich != NULL)
		fRich->SetSpellChecking(active);
	else if (fText != NULL)
		fText->SetSpellChecking(active, fPreview != NULL);
}


void
EditorView::SetWebImages(bool allowed)
{
	if (fPreview != NULL)
		fPreview->SetWebImages(allowed);
}


void
EditorView::SetSyntaxColors(bool on)
{
	fSyntaxOn = on;
	// Binary files stay plain.
	if (fText != NULL)
		fText->SetColoring(on && !fReadOnly);
}


void
EditorView::ApplyTheme(const Theme& theme)
{
	if (fPaged != NULL)
		fPaged->ApplyTheme(theme);
	else if (fRich != NULL)
		fRich->ApplyTheme(theme);
	else {
		fText->ApplyTheme(theme);
		fGutter->ApplyTheme(theme);
	}
	if (fPreview != NULL)
		fPreview->SetTheme(theme);
}


// Typing fires many edits; render once they pause.
void
EditorView::_SchedulePreviewUpdate()
{
	if (fMode == VIEW_EDITOR || fPreviewRunner != NULL)
		return;

	BMessage update(MSG_PREVIEW_UPDATE);
	fPreviewRunner = new BMessageRunner(BMessenger(this), &update,
		kPreviewDelay, 1);
	if (fPreviewRunner->InitCheck() != B_OK) {
		delete fPreviewRunner;
		fPreviewRunner = NULL;
	}
}


void
EditorView::_UpdatePreview()
{
	if (fPreview == NULL || fMode == VIEW_EDITOR)
		return;
	fPreview->SetMarkdown(fText->Text(), static_cast<size_t>(fText->TextLength()));
}


status_t
EditorView::Load()
{
	if (fPaged != NULL)
		return fPaged->Open();

	std::string buffer;
	status_t status = ReadContents(fRef, buffer);
	if (status != B_OK)
		return status;

	if (fRich != NULL) {
		status = fRich->Load(buffer);
		if (status != B_OK)
			return status;
	} else {
		fText->SetText(buffer.c_str(), static_cast<int32>(buffer.size()));
		fText->SetModified(false);
	}
	fDiskHash = std::hash<std::string>()(buffer);

	_UpdatePreview();
	UpdateSpelling();
	return B_OK;
}


bool
EditorView::HasProblems() const
{
	return fText != NULL && fText->HasProblems();
}


void
EditorView::SetZoom(int percent)
{
	if (fText != NULL)
		fText->SetZoom(percent);
	if (fPreview != NULL)
		fPreview->SetZoom(percent);
}


void
EditorView::SetInvisibles(bool tabsAndSpaces, bool lineBreaks)
{
	if (fText != NULL)
		fText->SetInvisibles(tabsAndSpaces, lineBreaks);
}


bool
EditorView::FindText(const std::string& needle, bool forward, bool matchCase, bool* wrapped)
{
	if (fText == NULL || needle.empty())
		return false;
	return fText->FindText(needle, forward, matchCase, wrapped);
}


bool
EditorView::ReplaceSelection(const std::string& needle, const std::string& replacement,
	bool matchCase)
{
	return fText != NULL && fText->ReplaceSelection(needle, replacement, matchCase);
}


int32
EditorView::ReplaceAll(const std::string& needle, const std::string& replacement, bool matchCase)
{
	return fText != NULL ? fText->ReplaceAll(needle, replacement, matchCase) : 0;
}


std::string
EditorView::SelectedText() const
{
	if (fText == NULL)
		return std::string();
	int32 start;
	int32 end;
	fText->GetSelection(&start, &end);
	return std::string(fText->Text() + start, static_cast<size_t>(end - start));
}


void
EditorView::SetWordWrap(bool wrap)
{
	if (fText == NULL)
		return;
	if (wrap == fWordWrap)
		return;
	fWordWrap = wrap;
	fText->SetWordWrap(wrap);
	if (wrap && !fWrapBar->IsHidden())
		fWrapBar->Hide();
	else if (!wrap && fWrapBar->IsHidden())
		fWrapBar->Show();
	fText->Invalidate();
	if (fGutter != NULL)
		fGutter->Invalidate();
}


std::string
EditorView::PlainText() const
{
	return fText != NULL ? _Text() : std::string();
}


bool
EditorView::UndoState(bool* isRedo) const
{
	*isRedo = false;
	if (fText == NULL)
		return false;
	return fText->UndoAvailable(isRedo);
}


bool
EditorView::HasSelection() const
{
	if (fText == NULL)
		return false;
	int32 start;
	int32 end;
	fText->GetSelection(&start, &end);
	return end > start;
}


void
EditorView::DeleteSelection()
{
	if (fText != NULL && fText->IsEditable() && HasSelection())
		fText->Delete();
}


void
EditorView::GoToLine(int32 line)
{
	if (fPaged != NULL) {
		fPaged->GoToLine(line);
		return;
	}
	if (fText == NULL)
		return;
	const char* text = fText->Text();
	int32 length = fText->TextLength();
	int32 offset = 0;
	for (int32 current = 1; current < line; current++) {
		const char* next = static_cast<const char*>(memchr(text + offset, '\n',
			static_cast<size_t>(length - offset)));
		if (next == NULL)
			break;
		offset = static_cast<int32>(next - text) + 1;
	}
	fText->Select(offset, offset);
	fText->ScrollToSelection();
	fText->MakeFocus();
}


void
EditorView::SetLineNumbers(bool show)
{
	if (fPaged != NULL) {
		fPaged->SetGutterShown(show);
		return;
	}
	if (fGutter == NULL || show == fGutterShown)
		return;
	fGutterShown = show;
	if (show)
		fGutter->Show();
	else
		fGutter->Hide();
	InvalidateLayout();
}


bool
EditorView::Measure(facts::TextFacts& result) const
{
	if (fText == NULL)
		return false;
	result = facts::Measure(fText->Text(), static_cast<size_t>(fText->TextLength()));
	return true;
}


int32
EditorView::TabColumns() const
{
	return fText != NULL ? fText->TabColumns() : 0;
}


int32
EditorView::LineCount() const
{
	if (fPaged != NULL)
		return static_cast<int32>(std::min<int64>(fPaged->LineCount(), 0x7FFFFFFF));
	if (fText == NULL)
		return -1;
	std::string text = _Text();
	// A last line without a line break counts too.
	bool open = !text.empty() && text[text.size() - 1] != '\n';
	return static_cast<int32>(std::count(text.begin(), text.end(), '\n')) + (open ? 1 : 0);
}


std::string
EditorView::_Text() const
{
	return std::string(fText->Text(), static_cast<size_t>(fText->TextLength()));
}


bool
EditorView::Prettify(tidy::Layout layout, size_t& errorLine)
{
	if (fText == NULL || fReadOnly)
		return true;
	std::string result;
	if (!tidy::Prettify(fType, _Text(), result, errorLine, layout))
		return false;
	fText->Rewrite(result);
	return true;
}


void
EditorView::AlignColumns()
{
	if (fText != NULL && !fReadOnly)
		fText->Rewrite(tidy::AlignColumns(fType, _Text()));
}


void
EditorView::CompactColumns()
{
	if (fText != NULL && !fReadOnly)
		fText->Rewrite(tidy::CompactColumns(fType, _Text()));
}


void
EditorView::IndentWithTabs()
{
	if (fText != NULL && !fReadOnly)
		fText->Rewrite(tidy::IndentWithTabs(fType, _Text()));
}


void
EditorView::IndentWithSpaces()
{
	if (fText != NULL && !fReadOnly)
		fText->Rewrite(tidy::IndentWithSpaces(fType, _Text()));
}


void
EditorView::FixIndentation()
{
	if (fText != NULL && !fReadOnly)
		fText->Rewrite(tidy::FixProblems(fType, _Text()));
}


void
EditorView::SetReadOnly()
{
	if (fText == NULL)
		return;
	fReadOnly = true;
	fText->MakeEditable(false);
	fText->SetColoring(false);
	// A binary file has no words to check, and is shown as it is.
	if (fPreview != NULL) {
		SetMode(VIEW_EDITOR);
		fPreview->SetReading(READING_NONE);
	}
}


bool
EditorView::CanRead() const
{
	return HasReadingMode(fType) && fPaged == NULL && !fReadOnly;
}


// A Markdown file is edited with its text beside the preview, which keeps the eye in view.
void
EditorView::SetReading(bool reading)
{
	if (!CanRead() || reading == fReading)
		return;
	fReading = reading;
	if (fRich != NULL)
		fRich->SetReading(reading);
	else {
		fText->MakeEditable(!reading);
		SetMode(reading ? VIEW_PREVIEW : VIEW_SPLIT);
		fPreview->SetReading(reading ? READING_ON : READING_OFF);
	}
	UpdateSpelling();
}


status_t
EditorView::Save()
{
	return _WriteTo(fRef, true);
}


status_t
EditorView::SaveCopy(const entry_ref& target)
{
	return _WriteTo(target, false);
}


// Writes the text to `ref`. The document counts as saved only when that is its own file.
status_t
EditorView::_WriteTo(const entry_ref& ref, bool isOwnFile)
{
	if (fReadOnly)
		return B_READ_ONLY;

	// Get the content first, before the file is touched.
	std::string rich;
	int32 version = 0;
	if (fRich != NULL) {
		status_t status = fRich->Serialize(rich, version);
		if (status != B_OK)
			return status;
	}

	const char* data = fRich != NULL ? rich.data() : fText->Text();
	size_t length = fRich != NULL ? rich.size() : static_cast<size_t>(fText->TextLength());

	BFile file(&ref, B_WRITE_ONLY | B_CREATE_FILE);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;

	// Room first: a full disk must not cost what the file holds now.
	off_t oldSize;
	status = file.GetSize(&oldSize);
	if (status != B_OK)
		return status;
	if (static_cast<off_t>(length) > oldSize) {
		status = file.SetSize(length);
		if (status != B_OK)
			return status;
	}

	ssize_t written = file.Write(data, length);
	if (written < 0)
		return static_cast<status_t>(written);
	if (static_cast<size_t>(written) != length)
		return B_IO_ERROR;
	status = file.SetSize(length);
	if (status != B_OK)
		return status;
	if (!isOwnFile)
		return B_OK;
	fDiskHash = std::hash<std::string>()(std::string(data, length));

	if (fRich != NULL)
		fRich->SetSaved(version);
	else
		fText->SetModified(false);
	return B_OK;
}


// Compares contents, not times: rewriting the same text is no change. A file
// that is gone or unreadable is left alone; saving writes it again.
bool
EditorView::CheckDiskChange()
{
	// A big file is never read whole: a new size means the line index starts again.
	if (fPaged != NULL) {
		fPaged->CheckDiskChange();
		return false;
	}
	// An unloaded file is read when it is shown again.
	if (fUnloaded)
		return false;

	std::string contents;
	if (ReadContents(fRef, contents) != B_OK)
		return false;
	size_t hash = std::hash<std::string>()(contents);
	if (hash == fDiskHash)
		return false;
	fDiskHash = hash;
	return true;
}


status_t
EditorView::Reload()
{
	if (fText == NULL)
		return Load();
	fUnloaded = false;

	int32 start;
	int32 end;
	fText->GetSelection(&start, &end);
	int32 line = fText->LineAt(start);
	BPoint scrolled = fText->Bounds().LeftTop();

	status_t status = Load();
	if (status != B_OK)
		return status;

	// Undo steps of the old text do not fit the new one.
	fText->SetDoesUndo(false);
	fText->SetDoesUndo(true);
	fText->GoToLine(line);
	fText->ScrollTo(scrolled);
	fText->ScrollToSelection();
	return B_OK;
}


void
EditorView::MarkModified()
{
	if (fRich != NULL)
		fRich->MarkModified();
	else if (!fReadOnly)
		fText->SetModified(true);
}


bool
EditorView::CanUnload()
{
	return fText != NULL && !fUnloaded && !fReadOnly && !CheckModified();
}


int64
EditorView::MemoryEstimate() const
{
	if (fUnloaded)
		return 0;
	if (fPaged != NULL)
		return static_cast<int64>(paged::kBlockSize) * paged::kMaxBlocks;
	int64 length = fText != NULL ? fText->TextLength() : 0;
	bool colored = fSyntaxOn && !fReadOnly && length <= kMaxHighlightBytes;
	return budget::EstimateBytes(length, colored, fPreview != NULL || fRich != NULL);
}


void
EditorView::Unload()
{
	if (!CanUnload())
		return;

	int32 start;
	int32 end;
	fText->GetSelection(&start, &end);
	fUnloadedLine = fText->LineAt(start);
	fUnloadedScroll = fText->Bounds().LeftTop();

	fText->SetText("", 0);
	fText->SetDoesUndo(false);
	fText->SetDoesUndo(true);
	fText->SetModified(false);
	if (fPreview != NULL)
		fPreview->SetMarkdown("", 0);
	fUnloaded = true;
}


status_t
EditorView::EnsureLoaded()
{
	if (!fUnloaded)
		return B_OK;

	fUnloaded = false;
	status_t status = Load();
	if (status != B_OK) {
		fUnloaded = true;
		return status;
	}
	fText->SetDoesUndo(false);
	fText->SetDoesUndo(true);
	fText->GoToLine(fUnloadedLine);
	fText->ScrollTo(fUnloadedScroll);
	fText->ScrollToSelection();
	return B_OK;
}
