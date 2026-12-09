/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "MainWindow.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <Alert.h>
#include <Application.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Mime.h>
#include <Node.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <String.h>
#include <StringView.h>
#include <TabView.h>

#include "DocumentInfoWindow.h"
#include "EditBar.h"
#include "EditorView.h"
#include "FileActions.h"
#include "FileIcons.h"
#include "FindWindow.h"
#include "FormatBar.h"
#include "GoToLineWindow.h"
#include "HelpFiles.h"
#include "HelpTopics.h"
#include "MarkdownView.h"
#include "NameWindow.h"
#include "PagedText.h"
#include "PagedView.h"
#include "PrintText.h"
#include "RichTextView.h"
#include "Settings.h"
#include "SidebarView.h"
#include "SpellService.h"
#include "TabBudget.h"
#include "TextFacts.h"
#include "Theme.h"
#include "UnsupportedWindow.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MainWindow"


enum {
	MSG_OPEN_FOLDER		= 'opfd',
	MSG_FOLDER_CHOSEN	= 'fdch',
	MSG_OPEN_ITEM		= 'opit',
	MSG_SAVE			= 'save',
	MSG_CLOSE_TAB		= 'clst',
	MSG_TAB_MENU		= 'tbmn',
	MSG_TAB_LIST		= 'tbls',
	MSG_TAB_TIP			= 'tbtp',
	MSG_PICK_TAB		= 'tbpk',
	MSG_PRETTIFY		= 'prty',
	MSG_ALIGN_COLUMNS	= 'alcl',
	MSG_COMPACT_COLUMNS	= 'cpcl',
	MSG_INDENT_TABS		= 'intb',
	MSG_INDENT_SPACES	= 'insp',
	MSG_FIX_TAB_INDENT	= 'fxtb',
	MSG_OPEN_FILES		= 'opfl',
	MSG_NEW_FILE		= 'nwfl',
	MSG_NEW_FILE_CHOSEN	= 'nwfc',
	MSG_SAVE_AS			= 'svas',
	MSG_SAVE_AS_CHOSEN	= 'svac',
	MSG_REVERT			= 'rvrt',
	MSG_SAVE_ALL		= 'svll',
	MSG_CLOSE_ALL		= 'clll',
	MSG_OPEN_RECENT		= 'oprc',
	MSG_CLEAR_RECENT	= 'clrc',
	MSG_NEXT_TAB		= 'nxtb',
	MSG_PREVIOUS_TAB	= 'pvtb',
	MSG_DELETE_SELECTION = 'dlsl',
	MSG_TOGGLE_TOOLBAR	= 'tgtb',
	MSG_SELECT_TAB		= 'sltb',
	MSG_BAR_TICK		= 'brtk',
	MSG_NEW_FOLDER		= 'nwfd',
	MSG_NEW_FOLDER_NAMED = 'nfdn',
	MSG_RENAME_FILE		= 'rnfl',
	MSG_RENAME_FOLDER	= 'rnfd',
	MSG_RENAME_ITEM		= 'rnit',
	MSG_RENAMED			= 'rnmd',
	MSG_DELETE_FILE		= 'dlfl',
	MSG_DELETE_FOLDER	= 'dlfd',
	MSG_DELETE_ITEM		= 'dlit',
	MSG_TOGGLE_EDITOR	= 'tged',
	MSG_TOGGLE_PREVIEW	= 'tgpv',
	MSG_TOGGLE_READING	= 'tgrd',
	MSG_TOGGLE_SIDEBAR	= 'tgsb',
	MSG_TOGGLE_HIDDEN	= 'tghd',
	MSG_TOGGLE_WARNING	= 'tgwn',
	MSG_TOGGLE_SYNTAX	= 'tgsx',
	MSG_TOGGLE_WEB_IMAGES	= 'tgwi',
	MSG_TAB_SELECTED	= 'tbsl',
	MSG_SET_THEME		= 'sthm',
	MSG_TOGGLE_SPELL	= 'tgsp',
	MSG_SET_LANGUAGE	= 'stlg',
	MSG_REDO			= 'redo',
	MSG_CHECK_DISK		= 'ckdk',
	MSG_TOGGLE_STATUS	= 'tgst',
	MSG_TOGGLE_NUMBERS	= 'tgln',
	MSG_STATUS_UPDATE	= 'stup',
	MSG_HELP_PAGE		= 'hlpg',
	MSG_HELP_TYPE		= 'hlty',
	MSG_OPEN_SAMPLES	= 'opsm',
	MSG_DOCUMENT_INFO	= 'dcin'
};


static const char* const kViewModeIds[3] = {"editor", "split", "preview"};


static ViewMode
LoadViewMode()
{
	BString id = Settings::GetString("markdown_view");
	for (int32 i = 0; i < 3; i++) {
		if (id == kViewModeIds[i])
			return static_cast<ViewMode>(i);
	}
	return VIEW_SPLIT;
}


static void ShowError(const char* text);


namespace {

// A tab with the icon of its file's type before the name and a close button
// after it.
class DocumentTab : public BTab {
public:
	explicit DocumentTab(FileType type)
		:
		BTab(),
		fType(type),
		fUnloaded(false)
	{
	}

	// A file that is not in memory has its name dimmed.
	void SetUnloaded(bool unloaded) { fUnloaded = unloaded; }

	// The room the icon and the gap after it take.
	static float IconRoom(BView* owner)
	{
		return FileIcons::Width(FileIcons::Height(owner))
			+ be_control_look->DefaultLabelSpacing();
	}

	// The room the close button and the gap before it take.
	static float CloseRoom(BView* owner)
	{
		return CloseSize(owner) + be_control_look->DefaultLabelSpacing();
	}

	// Where the close button is in a tab covering `frame`.
	static BRect CloseRect(BView* owner, BRect frame)
	{
		float size = CloseSize(owner);
		BRect rect;
		rect.right = floorf(frame.right
			- be_control_look->DefaultLabelSpacing());
		rect.left = rect.right - size + 1;
		rect.top = floorf(frame.top + (frame.Height() + 1 - size) / 2);
		rect.bottom = rect.top + size - 1;
		return rect;
	}

	virtual void DrawLabel(BView* owner, BRect frame)
	{
		float height = FileIcons::Height(owner);
		float room = IconRoom(owner);
		BRect text(frame);
		text.left += room;
		text.right -= CloseRoom(owner);
		if (fUnloaded) {
			rgb_color base = ui_color(B_PANEL_BACKGROUND_COLOR);
			rgb_color dim = Blend(base, ui_color(B_PANEL_TEXT_COLOR), 0.55f);
			be_control_look->DrawLabel(owner, Label(), text, text, base, 0,
				BAlignment(B_ALIGN_CENTER, B_ALIGN_MIDDLE), &dim);
		} else
			BTab::DrawLabel(owner, text);

		// The name is centered in what is left; the icon goes just before it.
		float nameWidth = owner->StringWidth(Label());
		BRect icon;
		icon.left = floorf(text.left + (text.Width() - nameWidth) / 2 - room);
		if (icon.left < frame.left + 2)
			icon.left = frame.left + 2;
		icon.top = floorf(frame.top + (frame.Height() + 1 - height) / 2);
		icon.right = icon.left + FileIcons::Width(height) - 1;
		icon.bottom = icon.top + height - 1;
		FileIcons::DrawFile(owner, icon, fType);

		BRect cross = CloseRect(owner, frame);
		cross.InsetBy(floorf(cross.Width() / 4), floorf(cross.Height() / 4));
		owner->PushState();
		owner->SetDrawingMode(B_OP_OVER);
		owner->SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		owner->SetPenSize(1.5f);
		owner->StrokeLine(cross.LeftTop(), cross.RightBottom());
		owner->StrokeLine(cross.LeftBottom(), cross.RightTop());
		owner->PopState();
	}

private:
	static float CloseSize(BView* owner)
	{
		return FileIcons::Height(owner);
	}

	FileType	fType;
	bool		fUnloaded;
};


// A small bubble beside the pointer, like a tooltip. The system's tooltip class is private, so
// the delay and the place are done here. It never takes the focus or the mouse.
class PathBubble : public BWindow {
public:
	PathBubble(const char* text, BPoint where)
		:
		BWindow(BRect(0, 0, 10, 10), "path", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_MOVABLE | B_NOT_CLOSABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
				| B_NOT_RESIZABLE | B_AVOID_FOCUS | B_NO_WORKSPACE_ACTIVATION
				| B_NOT_ANCHORED_ON_ACTIVATE)
	{
		// Laid out by hand: it is only one line.
		font_height height;
		be_plain_font->GetHeight(&height);
		float textWidth = ceilf(be_plain_font->StringWidth(text));
		float textHeight = ceilf(height.ascent + height.descent + height.leading);
		ResizeTo(textWidth + 12, textHeight + 6);

		BView* background = new BView(Bounds(), "background", B_FOLLOW_ALL, B_WILL_DRAW);
		background->SetViewColor(ui_color(B_TOOL_TIP_BACKGROUND_COLOR));
		AddChild(background);
		BStringView* label = new BStringView(BRect(6, 3, 6 + textWidth, 3 + textHeight),
			"label", text);
		label->SetViewColor(ui_color(B_TOOL_TIP_BACKGROUND_COLOR));
		label->SetLowColor(ui_color(B_TOOL_TIP_BACKGROUND_COLOR));
		label->SetHighColor(ui_color(B_TOOL_TIP_TEXT_COLOR));
		background->AddChild(label);

		// Below and right of the pointer, kept on the screen.
		BRect screen = BScreen(this).Frame();
		float left = std::min(where.x + 12, screen.right - Frame().Width());
		float top = where.y + 22;
		if (top + Frame().Height() > screen.bottom)
			top = where.y - Frame().Height() - 6;
		MoveTo(std::max(left, screen.left), top);
	}
};


// BTabView does not report tab changes; the View menu needs to follow them. It does not scroll
// either: with more tabs than fit, arrows at both ends move them, and so does the mouse wheel
// over the tabs. A right click on an arrow lists all the tabs.
// After the pointer rests on a tab for two seconds, a bubble shows the file's path.
class DocumentTabView : public BTabView {
public:
	DocumentTabView()
		:
		BTabView("tabs", B_WIDTH_FROM_LABEL),
		fScroll(0),
		fHoverTab(-1),
		fTipRunner(NULL),
		fBubble(NULL)
	{
	}

	virtual ~DocumentTabView()
	{
		delete fTipRunner;
		_HideBubble();
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
	{
		int32 hover = -1;
		if (transit != B_EXITED_VIEW && where.y <= TabHeight()) {
			for (int32 i = 0; i < CountTabs(); i++) {
				if (TabFrame(i).Contains(where)) {
					hover = i;
					break;
				}
			}
		}
		if (hover != fHoverTab) {
			fHoverTab = hover;
			_HideBubble();
			delete fTipRunner;
			fTipRunner = NULL;
			if (hover >= 0) {
				BMessage tip(MSG_TAB_TIP);
				fTipRunner = new BMessageRunner(BMessenger(this), &tip, kTipDelay, 1);
			}
		}
		BTabView::MouseMoved(where, transit, drag);
	}

	virtual void Select(int32 tab)
	{
		BTabView::Select(tab);
		_ScrollToTab(tab);
		if (Window() != NULL)
			Window()->PostMessage(MSG_TAB_SELECTED);
	}

	virtual void MessageReceived(BMessage* message)
	{
		float delta;
		if (message->what == MSG_TAB_TIP) {
			_ShowPath();
			return;
		}
		if (message->what == B_MOUSE_WHEEL_CHANGED && _Overflows()) {
			BPoint where;
			uint32 buttons;
			GetMouse(&where, &buttons, false);
			if (where.y <= TabHeight()) {
				if (message->FindFloat("be:wheel_delta_y", &delta) != B_OK)
					delta = 0;
				float across;
				if (message->FindFloat("be:wheel_delta_x", &across) == B_OK && across != 0)
					delta = across;
				_ScrollBy(delta * _Step());
				return;
			}
		}
		BTabView::MessageReceived(message);
	}

	// The close button, or a middle click anywhere on a tab, closes it. A
	// right click opens the tab's menu.
	virtual void MouseDown(BPoint where)
	{
		_HideBubble();
		delete fTipRunner;
		fTipRunner = NULL;
		fHoverTab = -1;
		int32 buttons = 0;
		if (Window()->CurrentMessage() != NULL)
			Window()->CurrentMessage()->FindInt32("buttons", &buttons);

		if (_Overflows() && where.y <= TabHeight()) {
			bool left = _ArrowRect(true).Contains(where);
			if (left || _ArrowRect(false).Contains(where)) {
				if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
					BMessage list(MSG_TAB_LIST);
					list.AddPoint("where", ConvertToScreen(where));
					Window()->PostMessage(&list);
				} else
					_ScrollBy(left ? -_Step() : _Step());
				return;
			}
		}

		for (int32 i = 0; i < CountTabs(); i++) {
			BRect frame = TabFrame(i);
			if (!frame.Contains(where))
				continue;
			if ((buttons & B_TERTIARY_MOUSE_BUTTON) != 0
				|| DocumentTab::CloseRect(this, frame).Contains(where)) {
				BMessage close(MSG_CLOSE_TAB);
				close.AddInt32("tab", i);
				Window()->PostMessage(&close);
				return;
			}
			if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
				// Select first, to show which file the menu is about.
				Select(i);
				Invalidate();
				BMessage menu(MSG_TAB_MENU);
				menu.AddInt32("tab", i);
				menu.AddPoint("where", ConvertToScreen(where));
				Window()->PostMessage(&menu);
				return;
			}
		}
		BTabView::MouseDown(where);
	}

	// Every tab is wider than its name, to hold the icon and close button.
	virtual BRect TabFrame(int32 index) const
	{
		BRect frame = _FlatFrame(index);
		if (!frame.IsValid() || !_Overflows())
			return frame;
		frame.OffsetBy(_ArrowWidth() - _Offset(), 0);
		return frame;
	}

	virtual BRect DrawTabs()
	{
		BRect selected = BTabView::DrawTabs();
		if (_Overflows()) {
			_DrawArrow(true);
			_DrawArrow(false);
		}
		return selected;
	}

private:
	// Where a tab is with the tabs not scrolled.
	BRect _FlatFrame(int32 index) const
	{
		BRect frame = BTabView::TabFrame(index);
		if (!frame.IsValid())
			return frame;
		BView* self = const_cast<DocumentTabView*>(this);
		float room = DocumentTab::IconRoom(self)
			+ DocumentTab::CloseRoom(self);
		frame.OffsetBy(index * room, 0);
		frame.right += room;
		return frame;
	}

	float _ArrowWidth() const { return ceilf(TabHeight()); }

	bool _Overflows() const
	{
		int32 count = CountTabs();
		return count > 1 && _FlatFrame(count - 1).right > Bounds().Width();
	}

	float _MaxScroll() const
	{
		int32 count = CountTabs();
		if (count == 0)
			return 0;
		return std::max(0.0f, _FlatFrame(count - 1).right - (Bounds().Width() - _ArrowWidth()));
	}

	float _Offset() const { return std::min(std::max(fScroll, 0.0f), _MaxScroll()); }

	float _Step() const { return std::max(40.0f, Bounds().Width() / 4); }

	void _ScrollBy(float delta)
	{
		fScroll = std::min(std::max(_Offset() + delta, 0.0f), _MaxScroll());
		Invalidate();
	}

	// Scrolls just far enough to show the tab.
	void _ScrollToTab(int32 index)
	{
		BRect frame = _FlatFrame(index);
		if (!frame.IsValid() || !_Overflows())
			return;
		float visible = Bounds().Width() - 2 * _ArrowWidth();
		float offset = _Offset();
		if (frame.left < offset)
			fScroll = frame.left;
		else if (frame.right > offset + visible)
			fScroll = frame.right - visible;
		Invalidate();
	}

	BRect _ArrowRect(bool left) const
	{
		float width = _ArrowWidth();
		BRect rect(0, 0, width - 1, TabHeight());
		if (!left)
			rect.OffsetTo(Bounds().Width() - width + 1, 0);
		return rect;
	}

	void _DrawArrow(bool left)
	{
		BRect rect = _ArrowRect(left);
		rgb_color base = ui_color(B_PANEL_BACKGROUND_COLOR);
		SetHighColor(base);
		FillRect(rect);
		SetHighColor(tint_color(base, B_DARKEN_2_TINT));
		StrokeLine(left ? rect.RightTop() : rect.LeftTop(),
			left ? rect.RightBottom() : rect.LeftBottom());

		bool atEnd = left ? _Offset() <= 0 : _Offset() >= _MaxScroll();
		BRect arrow(rect);
		arrow.InsetBy(floorf(rect.Width() / 4), floorf(rect.Height() / 4));
		be_control_look->DrawArrowShape(this, arrow, rect, base,
			left ? BControlLook::B_LEFT_ARROW : BControlLook::B_RIGHT_ARROW,
			atEnd ? BControlLook::B_DISABLED : 0);
	}

	void _ShowPath()
	{
		BPoint where;
		uint32 buttons;
		GetMouse(&where, &buttons, false);
		if (fHoverTab < 0 || fHoverTab >= CountTabs()
			|| !TabFrame(fHoverTab).Contains(where)) {
			return;
		}
		const EditorView* editor = dynamic_cast<EditorView*>(TabAt(fHoverTab)->View());
		if (editor == NULL)
			return;
		BPath path(&editor->Ref());
		if (path.InitCheck() != B_OK)
			return;
		_HideBubble();
		fBubble = new PathBubble(path.Path(), ConvertToScreen(where));
		fBubble->Show();
	}

	void _HideBubble()
	{
		if (fBubble == NULL)
			return;
		if (fBubble->Lock())
			fBubble->Quit();
		fBubble = NULL;
	}

	static const bigtime_t kTipDelay = 2000000;		// 2 s

	float			fScroll;	// how far the tabs are moved to the left
	int32			fHoverTab;	// the tab the pointer is on
	BMessageRunner*	fTipRunner;
	PathBubble*		fBubble;
};

}	// namespace


static BMessage*
FormatMessage(const char* command, const char* argument = "")
{
	BMessage* message = new BMessage(MSG_FORMAT);
	message->AddString("command", command);
	message->AddString("argument", argument);
	return message;
}


MainWindow::MainWindow()
	:
	BWindow(BRect(100, 100, 1000, 700), B_TRANSLATE_SYSTEM_NAME("Inkwell"),
		B_TITLED_WINDOW, B_AUTO_UPDATE_SIZE_LIMITS),
	fMenuBar(NULL),
	fSidebar(NULL),
	fTabView(NULL),
	fSidebarScroll(NULL),
	fSidebarItem(NULL),
	fStatusItem(NULL),
	fNumbersItem(NULL),
	fGoToLineItem(NULL),
	fNewFolderItem(NULL),
	fSaveAsItem(NULL),
	fRevertItem(NULL),
	fSaveAllItem(NULL),
	fCloseAllItem(NULL),
	fRecentMenu(NULL),
	fWindowMenu(NULL),
	fUndoItem(NULL),
	fCutItem(NULL),
	fPasteItem(NULL),
	fDeleteItem(NULL),
	fFindItem(NULL),
	fFindNextItem(NULL),
	fFindPreviousItem(NULL),
	fToolbarItem(NULL),
	fZoomInItem(NULL),
	fZoomOutItem(NULL),
	fZoomResetItem(NULL),
	fSpacesItem(NULL),
	fBreaksItem(NULL),
	fWrapItem(NULL),
	fPrintItem(NULL),
	fPageSetupItem(NULL),
	fPrintSettings(NULL),
	fWordWrap(true),
	fEditBar(NULL),
	fBarRunner(NULL),
	fFindWindow(NULL),
	fFindText(),
	fFindCase(false),
	fZoom(100),
	fShowSpaces(false),
	fShowBreaks(false),
	fRenameFileItem(NULL),
	fDeleteFileItem(NULL),
	fRenameFolderItem(NULL),
	fDeleteFolderItem(NULL),
	fStatusPane(NULL),
	fStatusShown(true),
	fStatusBar(NULL),
	fStatusRunner(NULL),
	fHiddenItem(NULL),
	fWarnItem(NULL),
	fSyntaxItem(NULL),
	fEditorItem(NULL),
	fPreviewItem(NULL),
	fReadingItem(NULL),
	fSidebarShown(true),
	fWebImagesItem(NULL),
	fWebImages(Settings::GetBool("web_images", false)),
	fPreferredMode(LoadViewMode()),
	fThemeMenu(NULL),
	fFormatMenu(NULL),
	fRedoItem(NULL),
	fSpellItem(NULL),
	fTypeHelpItem(NULL),
	fLanguageMenu(NULL),
	fThemeIndex(ThemeIndexForId(Settings::LoadTheme().String())),
	fFilePanel(NULL),
	fFolderPanel(NULL),
	fNewFilePanel(NULL),
	fSaveAsPanel(NULL),
	fShownCount(0),
	fBudgetWarned(false)
{
	fMenuBar = _BuildMenuBar();

	fSidebar = new SidebarView("sidebar");
	fSidebar->SetInvocationMessage(new BMessage(MSG_OPEN_ITEM));
	fSidebar->SetTarget(this);

	fSidebarScroll = new BScrollView("sidebar scroll", fSidebar,
		B_WILL_DRAW | B_FRAME_EVENTS, false, true, B_FANCY_BORDER);

	fTabView = new DocumentTabView();

	// The facts about the file in front, below everything else.
	fStatusBar = new BStringView("status", "");
	fStatusBar->SetTruncation(B_TRUNCATE_END);
	fStatusBar->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
	fStatusBar->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fStatusPane = new BView("status pane", 0);
	BLayoutBuilder::Group<>(fStatusPane, B_VERTICAL, 0)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL, 0)
			.SetInsets(B_USE_SMALL_INSETS, 2, B_USE_SMALL_INSETS, 2)
			.Add(fStatusBar)
		.End();

	// The buttons of every file but rich text, which has a toolbar of its own.
	fEditBar = new EditBar();
	fEditBar->SetTarget(BMessenger(this));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar)
		.Add(fEditBar)
		.AddSplit(B_HORIZONTAL, 0)
			.Add(fSidebarScroll, 1)
			.Add(fTabView, 3)
		.End()
		.Add(fStatusPane);

	int zoom = atoi(Settings::GetString("zoom").String());
	fZoom = zoom >= 50 && zoom <= 400 ? zoom : 100;
	fShowSpaces = Settings::GetBool("show_spaces", false);
	fShowBreaks = Settings::GetBool("show_breaks", false);
	fToolbarItem->SetMarked(Settings::GetBool("toolbar", true));
	fSpacesItem->SetMarked(fShowSpaces);
	fBreaksItem->SetMarked(fShowBreaks);
	fWordWrap = Settings::GetBool("word_wrap", true);
	fWrapItem->SetMarked(fWordWrap);
	BMessage tick(MSG_BAR_TICK);
	fBarRunner = new BMessageRunner(BMessenger(this), &tick, 250000);

	// "Bigger" also without Shift on layouts where + is above =.
	AddShortcut('=', B_COMMAND_KEY, FormatMessage("bigger"));

	fSidebar->ApplyTheme(ThemeAt(fThemeIndex));
	bool hidden = Settings::GetBool("hidden_files", false);
	fSidebar->SetShowHidden(hidden);
	fHiddenItem->SetMarked(hidden);
	fWarnItem->SetMarked(UnsupportedWindow::ShouldWarn());
	fSyntaxItem->SetMarked(Settings::GetBool("syntax_colors", true));

	BMessenger target(this);
	fFilePanel = new BFilePanel(B_OPEN_PANEL, &target, NULL, B_FILE_NODE,
		true, new BMessage(B_REFS_RECEIVED));
	fFolderPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL,
		B_DIRECTORY_NODE, false, new BMessage(MSG_FOLDER_CHOSEN));

	fNewFilePanel = new BFilePanel(B_SAVE_PANEL, &target, NULL, B_FILE_NODE,
		false, new BMessage(MSG_NEW_FILE_CHOSEN));

	fSaveAsPanel = new BFilePanel(B_SAVE_PANEL, &target, NULL, B_FILE_NODE,
		false, new BMessage(MSG_SAVE_AS_CHOSEN));

	_SetSidebarShown(Settings::GetBool("sidebar", true));
	_ShowStatusBar(Settings::GetBool("status_bar", true));
	_UpdateViewControls();
}


MainWindow::~MainWindow()
{
	if (fFindWindow != NULL && fFindWindow->Lock())
		fFindWindow->Quit();
	delete fStatusRunner;
	delete fBarRunner;
	delete fPrintSettings;
	delete fFilePanel;
	delete fFolderPanel;
	delete fNewFilePanel;
	delete fSaveAsPanel;
	// Only now: a quitting application closes the panels' windows itself.
	be_app->PostMessage(B_QUIT_REQUESTED);
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_OPEN_FOLDER:
			fFolderPanel->Show();
			break;

		case MSG_FOLDER_CHOSEN:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK)
				_SetFolder(ref);
			break;
		}

		case MSG_OPEN_ITEM:
		{
			const FileItem* item = fSidebar->SelectedItem();
			if (item != NULL && !item->IsDirectory())
				_OpenFile(item->Ref());
			break;
		}

		case MSG_SAVE:
			_SaveCurrent();
			break;

		case MSG_CLOSE_TAB:
		{
			// A tab's close button names its tab; the menu means this one.
			// (Not "index": menu items add a field of that name.)
			int32 index;
			if (message->FindInt32("tab", &index) != B_OK)
				index = fTabView->Selection();
			_CloseTab(index);
			break;
		}

		case MSG_TAB_MENU:
		{
			int32 index;
			BPoint where;
			if (message->FindInt32("tab", &index) == B_OK
				&& message->FindPoint("where", &where) == B_OK) {
				_ShowTabMenu(index, where);
			}
			break;
		}

		case MSG_PRETTIFY:
		case MSG_ALIGN_COLUMNS:
		case MSG_COMPACT_COLUMNS:
		case MSG_INDENT_TABS:
		case MSG_INDENT_SPACES:
		case MSG_FIX_TAB_INDENT:
		{
			int32 index;
			if (message->FindInt32("tab", &index) == B_OK) {
				_Tidy(index, message->what,
					message->GetInt32("layout", tidy::LAYOUT_TABS));
			}
			break;
		}

		case MSG_OPEN_FILES:
			fFilePanel->Show();
			break;

		case MSG_NEW_FILE:
			_ShowNewFilePanel(message);
			break;

		case MSG_SAVE_AS:
			_ShowSaveAsPanel();
			break;

		case MSG_SAVE_AS_CHOSEN:
			_SaveAs(message);
			break;

		case MSG_NEW_FOLDER:
			_AskNewFolder(message);
			break;

		case MSG_NEW_FOLDER_NAMED:
			_MakeFolder(message);
			break;

		case MSG_RENAME_FILE:
		case MSG_RENAME_FOLDER:
		case MSG_RENAME_ITEM:
		case MSG_DELETE_FILE:
		case MSG_DELETE_FOLDER:
		case MSG_DELETE_ITEM:
		{
			// The menu items name no file: a file is the current tab's, a folder the
			// one selected in the sidebar. The sidebar's menu names its own.
			entry_ref ref;
			bool found = false;
			if (message->what == MSG_RENAME_FILE || message->what == MSG_DELETE_FILE) {
				const EditorView* editor = _CurrentEditor();
				if (editor != NULL) {
					ref = editor->Ref();
					found = true;
				}
			} else if (message->what == MSG_RENAME_FOLDER
				|| message->what == MSG_DELETE_FOLDER) {
				found = _SelectedFolder(&ref);
			} else
				found = message->FindRef("ref", &ref) == B_OK;
			if (!found)
				break;
			if (message->what == MSG_RENAME_FILE || message->what == MSG_RENAME_FOLDER
				|| message->what == MSG_RENAME_ITEM) {
				_AskRename(ref);
			} else
				_AskDelete(ref);
			break;
		}

		case MSG_RENAMED:
			_RenameTo(message);
			break;

		case MSG_SIDEBAR_MENU:
		{
			BPoint where;
			if (message->FindPoint("where", &where) == B_OK)
				_ShowSidebarMenu(where);
			break;
		}

		case MSG_NEW_FILE_CHOSEN:
			_CreateFile(message);
			break;

		case B_REFS_RECEIVED:
			_OpenRefs(message);
			break;

		case MSG_TOGGLE_EDITOR:
		case MSG_TOGGLE_PREVIEW:
			_TogglePane(message->what == MSG_TOGGLE_EDITOR);
			break;

		case MSG_TOGGLE_READING:
		{
			const EditorView* editor = _CurrentEditor();
			if (editor != NULL)
				_SetReading(!editor->IsReading());
			break;
		}

		case MSG_SET_READING:
			_SetReading(message->GetBool("reading", false));
			break;

		case MSG_TOGGLE_SIDEBAR:
			_SetSidebarShown(!fSidebarShown);
			Settings::SetBool("sidebar", fSidebarShown);
			break;

		case MSG_TOGGLE_HIDDEN:
		{
			bool show = !fHiddenItem->IsMarked();
			fHiddenItem->SetMarked(show);
			fSidebar->SetShowHidden(show);
			Settings::SetBool("hidden_files", show);
			break;
		}

		case MSG_TOGGLE_WARNING:
		{
			bool warn = !fWarnItem->IsMarked();
			fWarnItem->SetMarked(warn);
			UnsupportedWindow::SetShouldWarn(warn);
			break;
		}

		case UnsupportedWindow::MSG_OPEN_UNSUPPORTED:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) != B_OK)
				break;
			if (message->GetBool("never", false)) {
				fWarnItem->SetMarked(false);
				UnsupportedWindow::SetShouldWarn(false);
			}
			_OpenFile(ref, true);
			break;
		}

		case MSG_TOGGLE_SYNTAX:
		{
			bool on = !fSyntaxItem->IsMarked();
			fSyntaxItem->SetMarked(on);
			Settings::SetBool("syntax_colors", on);
			for (int32 i = 0; i < fTabView->CountTabs(); i++) {
				EditorView* editor
					= dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
				if (editor != NULL)
					editor->SetSyntaxColors(on);
			}
			_UpdateStatusBar();
			break;
		}

		case MSG_TOGGLE_WEB_IMAGES:
			fWebImages = !fWebImages;
			Settings::SetBool("web_images", fWebImages);
			for (int32 i = 0; i < fTabView->CountTabs(); i++) {
				EditorView* editor
					= dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
				if (editor != NULL)
					editor->SetWebImages(fWebImages);
			}
			break;

		case B_ABOUT_REQUESTED:
			be_app->PostMessage(B_ABOUT_REQUESTED);
			break;

		case MSG_TAB_SELECTED:
		{
			EditorView* editor = _CurrentEditor();
			if (editor != NULL) {
				// A tab that was taken out of memory is read again.
				if (editor->EnsureLoaded() != B_OK)
					ShowError(B_TRANSLATE("Could not open the file."));
				editor->SetLastShown(++fShownCount);
				_EnforceMemoryBudget();
			}
			_ApplyReading();
			_UpdateViewControls();
			_UpdateStatusBar();
			if (editor != NULL)
				editor->FocusVisiblePane();
			_CheckDisk();
			break;
		}

		case MSG_TAB_LIST:
		{
			BPoint where;
			if (message->FindPoint("where", &where) == B_OK)
				_ShowTabList(where);
			break;
		}

		case MSG_PICK_TAB:
		{
			int32 tab;
			if (message->FindInt32("tab", &tab) == B_OK && tab >= 0
				&& tab < fTabView->CountTabs()) {
				fTabView->Select(tab);
				fTabView->Invalidate();
			}
			break;
		}

		case MSG_CHECK_DISK:
			_CheckDisk();
			break;

		case MSG_HELP_PAGE:
		{
			const char* page;
			if (message->FindString("page", &page) == B_OK)
				_OpenHelp(page);
			break;
		}

		case MSG_HELP_TYPE:
		{
			const EditorView* editor = _CurrentEditor();
			if (editor != NULL)
				_OpenHelp(help::TypePage(editor->Type()).c_str());
			break;
		}

		case MSG_OPEN_SAMPLES:
			_OpenSamples();
			break;

		case MSG_DOCUMENT_INFO:
			(new DocumentInfoWindow(this, _DocumentFacts()))->Show();
			break;

		case MSG_SET_THEME:
		{
			int32 index;
			if (message->FindInt32("index", &index) == B_OK)
				_SetTheme(static_cast<int32>(index));
			break;
		}

		case MSG_FORMAT:
		{
			const EditorView* editor = _CurrentEditor();
			const char* command;
			const char* argument;
			if (editor != NULL && editor->IsRtf() && !editor->IsReading()
				&& message->FindString("command", &command) == B_OK
				&& message->FindString("argument", &argument) == B_OK) {
				editor->RichText()->Format(command, argument);
			}
			break;
		}

		case MSG_RICH_SAVE:
			_SaveCurrent();
			break;

		case B_UNDO:
		case MSG_REDO:
		case B_REDO:
		case B_CUT:
		case B_COPY:
		case B_PASTE:
		case B_SELECT_ALL:
		{
			bool redo = message->what == MSG_REDO || message->what == B_REDO;
			uint32 what = redo ? static_cast<uint32>(B_REDO) : message->what;
			const EditorView* editor = _CurrentEditor();
			// A document that is read can be copied, but not changed.
			if (editor != NULL && editor->IsReading() && what != B_COPY && what != B_SELECT_ALL)
				break;
			if (editor != NULL && editor->IsRtf()) {
				editor->RichText()->Edit(what);
			} else if (CurrentFocus() != NULL) {
				// A text has one step that Undo and Redo both toggle.
				bool isRedo = false;
				if (redo && (editor == NULL || !editor->UndoState(&isRedo) || !isRedo))
					break;
				// Handled at once, ahead of keys that are already waiting.
				BMessage forward(redo ? static_cast<uint32>(B_UNDO) : what);
				CurrentFocus()->MessageReceived(&forward);
			}
			break;
		}

		case MSG_DELETE_SELECTION:
		{
			EditorView* editor = _CurrentEditor();
			if (editor != NULL)
				editor->DeleteSelection();
			break;
		}

		case MSG_FIND:
			_ShowFind();
			break;

		case MSG_FIND_NEXT:
		case MSG_FIND_PREVIOUS:
		{
			if (fFindText.empty()) {
				_ShowFind();
				break;
			}
			BMessage find(MSG_FIND_ACTION);
			find.AddString("action", message->what == MSG_FIND_NEXT ? "next" : "previous");
			find.AddString("find", fFindText.c_str());
			find.AddString("replace", "");
			find.AddBool("case", fFindCase);
			_FindAction(&find);
			break;
		}

		case MSG_FIND_ACTION:
			_FindAction(message);
			break;

		case MSG_FIND_CLOSED:
			fFindWindow = NULL;
			break;

		case MSG_ZOOM_IN:
			_SetZoom(facts::NextZoom(fZoom, true));
			break;

		case MSG_ZOOM_OUT:
			_SetZoom(facts::NextZoom(fZoom, false));
			break;

		case MSG_ZOOM_RESET:
			_SetZoom(100);
			break;

		case MSG_TOGGLE_SPACES:
		case MSG_TOGGLE_BREAKS:
		{
			if (message->what == MSG_TOGGLE_SPACES)
				fShowSpaces = !fShowSpaces;
			else
				fShowBreaks = !fShowBreaks;
			Settings::SetBool("show_spaces", fShowSpaces);
			Settings::SetBool("show_breaks", fShowBreaks);
			fSpacesItem->SetMarked(fShowSpaces);
			fBreaksItem->SetMarked(fShowBreaks);
			for (int32 i = 0; i < fTabView->CountTabs(); i++) {
				EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
				if (editor != NULL)
					editor->SetInvisibles(fShowSpaces, fShowBreaks);
			}
			_UpdateEditBar();
			break;
		}

		case MSG_TOGGLE_WRAP:
			fWordWrap = !fWordWrap;
			Settings::SetBool("word_wrap", fWordWrap);
			fWrapItem->SetMarked(fWordWrap);
			for (int32 i = 0; i < fTabView->CountTabs(); i++) {
				EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
				if (editor != NULL)
					editor->SetWordWrap(fWordWrap);
			}
			_UpdateEditBar();
			break;

		case MSG_PRINT:
			_Print(false);
			break;

		case MSG_PAGE_SETUP:
			_Print(true);
			break;

		case MSG_TOGGLE_TOOLBAR:
			fToolbarItem->SetMarked(!fToolbarItem->IsMarked());
			Settings::SetBool("toolbar", fToolbarItem->IsMarked());
			_UpdateEditBar();
			break;

		case MSG_BAR_TICK:
			_UpdateEditBar();
			break;

		case MSG_REVERT:
			_Revert();
			break;

		case MSG_SAVE_ALL:
			_SaveAll();
			break;

		case MSG_CLOSE_ALL:
			_CloseAllTabs();
			break;

		case MSG_NEXT_TAB:
			_SelectTabBy(1);
			break;

		case MSG_PREVIOUS_TAB:
			_SelectTabBy(-1);
			break;

		case MSG_OPEN_RECENT:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK)
				_OpenFile(ref);
			break;
		}

		case MSG_CLEAR_RECENT:
			Settings::SetString("recent", "");
			break;

		case MSG_SELECT_TAB:
		{
			int32 tab;
			if (message->FindInt32("tab", &tab) == B_OK && tab >= 0
				&& tab < fTabView->CountTabs()) {
				fTabView->Select(tab);
			}
			break;
		}

		case MSG_TOGGLE_SPELL:
			SpellService::Instance().SetEnabled(
				!SpellService::Instance().IsEnabled());
			_RefreshSpelling();
			break;

		case MSG_SET_LANGUAGE:
		{
			const char* id;
			if (message->FindString("id", &id) == B_OK
				&& SpellService::Instance().SetLanguage(id)) {
				_RefreshSpelling();
			}
			break;
		}

		case MSG_SPELLING_CHANGED:
			_RefreshSpelling();
			break;

		case MSG_LINK_CLICKED:
		{
			const char* url;
			if (message->FindString("url", &url) == B_OK)
				_OpenLink(url);
			break;
		}

		case MSG_MODIFIED_CHANGED:
			_UpdateTabLabels();
			break;

		case MSG_FACTS_CHANGED:
			_ScheduleStatusBar();
			break;

		case MSG_STATUS_UPDATE:
			delete fStatusRunner;
			fStatusRunner = NULL;
			_UpdateStatusBar();
			break;

		case MSG_ASK_LINE:
		{
			// From a tab's menu: that tab first.
			int32 tab;
			if (message->FindInt32("tab", &tab) == B_OK && tab >= 0
				&& tab < fTabView->CountTabs()) {
				fTabView->Select(tab);
			}
			_AskLine();
			break;
		}

		case MSG_GO_TO_LINE:
		{
			EditorView* editor = _CurrentEditor();
			int32 line;
			if (editor != NULL && !editor->IsReading()
				&& message->FindInt32("line", &line) == B_OK) {
				editor->GoToLine(line);
			}
			break;
		}

		case MSG_TOGGLE_NUMBERS:
		{
			bool on = !fNumbersItem->IsMarked();
			fNumbersItem->SetMarked(on);
			Settings::SetBool("line_numbers", on);
			for (int32 i = 0; i < fTabView->CountTabs(); i++) {
				EditorView* editor
					= dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
				if (editor != NULL)
					editor->SetLineNumbers(on);
			}
			break;
		}

		case MSG_TOGGLE_STATUS:
			_ShowStatusBar(fStatusItem == NULL || !fStatusItem->IsMarked());
			Settings::SetBool("status_bar", fStatusItem->IsMarked());
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
MainWindow::QuitRequested()
{
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor
			= dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor == NULL || !editor->CheckModified())
			continue;

		fTabView->Select(i);
		if (!_ConfirmClose(editor))
			return false;
	}

	return true;
}


// Coming back from another program may mean it changed the file on show.
void
MainWindow::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	if (active)
		PostMessage(MSG_CHECK_DISK);
}


// Some menu items only apply to certain kinds of file.
void
MainWindow::MenusBeginning()
{
	BWindow::MenusBeginning();

	_UpdateViewControls();
	_FillRecentMenu();
	_FillWindowMenu();

	for (int32 i = 0; i < fThemeMenu->CountItems(); i++)
		fThemeMenu->ItemAt(i)->SetMarked(i == fThemeIndex);

	const SpellService& spelling = SpellService::Instance();
	fSpellItem->SetMarked(spelling.IsEnabled());
	for (int32 i = 0; i < fLanguageMenu->CountItems(); i++) {
		BMenuItem* item = fLanguageMenu->ItemAt(i);
		const char* id;
		BMessage* message = item->Message();
		item->SetMarked(message != NULL
			&& message->FindString("id", &id) == B_OK
			&& spelling.CurrentLanguage() == id);
	}
}


static const size_t kRecentFiles = 10;


static const char*
ThemeLabel(int32 index)
{
	switch (index) {
		case THEME_LIGHT:
			return B_TRANSLATE("Light");
		case THEME_DARK:
			return B_TRANSLATE("Dark");
		case THEME_SEPIA:
			return B_TRANSLATE("Sepia");
		case THEME_SEPIA_DARK:
			return B_TRANSLATE("Sepia dark");
		case THEME_DRACULA:
			return B_TRANSLATE("Dracula");
		default:
			return B_TRANSLATE("System colors");
	}
}


BMenuBar*
MainWindow::_BuildMenuBar()
{
	BMenuBar* bar = new BMenuBar("menu bar");

	BMenu* fileMenu = new BMenu(B_TRANSLATE("File"));
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("New file" B_UTF8_ELLIPSIS),
		new BMessage(MSG_NEW_FILE), 'N'));
	fNewFolderItem = new BMenuItem(B_TRANSLATE("New folder" B_UTF8_ELLIPSIS),
		new BMessage(MSG_NEW_FOLDER), 'N', B_SHIFT_KEY);
	fileMenu->AddItem(fNewFolderItem);
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Open files" B_UTF8_ELLIPSIS),
		new BMessage(MSG_OPEN_FILES), 'O'));
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Open folder" B_UTF8_ELLIPSIS),
		new BMessage(MSG_OPEN_FOLDER), 'O', B_SHIFT_KEY));
	fRecentMenu = new BMenu(B_TRANSLATE("Open recent"));
	fileMenu->AddItem(fRecentMenu);
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Save"),
		new BMessage(MSG_SAVE), 'S'));
	fSaveAsItem = new BMenuItem(B_TRANSLATE("Save as" B_UTF8_ELLIPSIS),
		new BMessage(MSG_SAVE_AS), 'S', B_SHIFT_KEY);
	fileMenu->AddItem(fSaveAsItem);
	fSaveAllItem = new BMenuItem(B_TRANSLATE("Save all"), new BMessage(MSG_SAVE_ALL), 'S',
		B_OPTION_KEY);
	fileMenu->AddItem(fSaveAllItem);
	fRevertItem = new BMenuItem(B_TRANSLATE("Revert to saved"), new BMessage(MSG_REVERT));
	fileMenu->AddItem(fRevertItem);
	fileMenu->AddSeparatorItem();
	fPageSetupItem = new BMenuItem(B_TRANSLATE("Page setup" B_UTF8_ELLIPSIS),
		new BMessage(MSG_PAGE_SETUP));
	fileMenu->AddItem(fPageSetupItem);
	fPrintItem = new BMenuItem(B_TRANSLATE("Print" B_UTF8_ELLIPSIS), new BMessage(MSG_PRINT),
		'P');
	fileMenu->AddItem(fPrintItem);
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Close tab"),
		new BMessage(MSG_CLOSE_TAB), 'W'));
	fCloseAllItem = new BMenuItem(B_TRANSLATE("Close all tabs"),
		new BMessage(MSG_CLOSE_ALL), 'W', B_SHIFT_KEY);
	fileMenu->AddItem(fCloseAllItem);
	fileMenu->AddSeparatorItem();
	fRenameFileItem = new BMenuItem(B_TRANSLATE("Rename file" B_UTF8_ELLIPSIS),
		new BMessage(MSG_RENAME_FILE));
	fileMenu->AddItem(fRenameFileItem);
	fDeleteFileItem = new BMenuItem(B_TRANSLATE("Delete file" B_UTF8_ELLIPSIS),
		new BMessage(MSG_DELETE_FILE));
	fileMenu->AddItem(fDeleteFileItem);
	fRenameFolderItem = new BMenuItem(B_TRANSLATE("Rename folder" B_UTF8_ELLIPSIS),
		new BMessage(MSG_RENAME_FOLDER));
	fileMenu->AddItem(fRenameFolderItem);
	fDeleteFolderItem = new BMenuItem(B_TRANSLATE("Delete folder" B_UTF8_ELLIPSIS),
		new BMessage(MSG_DELETE_FOLDER));
	fileMenu->AddItem(fDeleteFolderItem);
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("About Inkwell" B_UTF8_ELLIPSIS),
		new BMessage(B_ABOUT_REQUESTED)));
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Quit"),
		new BMessage(B_QUIT_REQUESTED), 'Q'));
	bar->AddItem(fileMenu);

	// Redo is for rich text; the plain editor's Undo toggles by itself.
	BMenu* editMenu = new BMenu(B_TRANSLATE("Edit"));
	fUndoItem = new BMenuItem(B_TRANSLATE("Undo"), new BMessage(B_UNDO), 'Z');
	editMenu->AddItem(fUndoItem);
	fRedoItem = new BMenuItem(B_TRANSLATE("Redo"), new BMessage(MSG_REDO),
		'Z', B_SHIFT_KEY);
	editMenu->AddItem(fRedoItem);
	editMenu->AddSeparatorItem();
	fCutItem = new BMenuItem(B_TRANSLATE("Cut"), new BMessage(B_CUT), 'X');
	editMenu->AddItem(fCutItem);
	editMenu->AddItem(new BMenuItem(B_TRANSLATE("Copy"),
		new BMessage(B_COPY), 'C'));
	fPasteItem = new BMenuItem(B_TRANSLATE("Paste"), new BMessage(B_PASTE), 'V');
	editMenu->AddItem(fPasteItem);
	fDeleteItem = new BMenuItem(B_TRANSLATE("Delete"), new BMessage(MSG_DELETE_SELECTION));
	editMenu->AddItem(fDeleteItem);
	editMenu->AddItem(new BMenuItem(B_TRANSLATE("Select all"),
		new BMessage(B_SELECT_ALL), 'A'));
	editMenu->AddSeparatorItem();
	fFindItem = new BMenuItem(B_TRANSLATE("Find and replace" B_UTF8_ELLIPSIS),
		new BMessage(MSG_FIND), 'F');
	editMenu->AddItem(fFindItem);
	fFindNextItem = new BMenuItem(B_TRANSLATE("Find next"), new BMessage(MSG_FIND_NEXT), 'F',
		B_SHIFT_KEY);
	editMenu->AddItem(fFindNextItem);
	fFindPreviousItem = new BMenuItem(B_TRANSLATE("Find previous"),
		new BMessage(MSG_FIND_PREVIOUS), 'F', B_SHIFT_KEY | B_OPTION_KEY);
	editMenu->AddItem(fFindPreviousItem);
	editMenu->AddSeparatorItem();
	fGoToLineItem = new BMenuItem(B_TRANSLATE("Go to line" B_UTF8_ELLIPSIS),
		new BMessage(MSG_ASK_LINE), 'G');
	editMenu->AddItem(fGoToLineItem);
	bar->AddItem(editMenu);

	BMenu* viewMenu = new BMenu(B_TRANSLATE("View"));
	fSidebarItem = new BMenuItem(B_TRANSLATE("Sidebar"),
		new BMessage(MSG_TOGGLE_SIDEBAR), '0');
	viewMenu->AddItem(fSidebarItem);
	fToolbarItem = new BMenuItem(B_TRANSLATE("Toolbar"), new BMessage(MSG_TOGGLE_TOOLBAR));
	viewMenu->AddItem(fToolbarItem);
	fStatusItem = new BMenuItem(B_TRANSLATE("Status bar"),
		new BMessage(MSG_TOGGLE_STATUS));
	viewMenu->AddItem(fStatusItem);
	fNumbersItem = new BMenuItem(B_TRANSLATE("Line numbers"),
		new BMessage(MSG_TOGGLE_NUMBERS));
	fNumbersItem->SetMarked(Settings::GetBool("line_numbers", true));
	viewMenu->AddItem(fNumbersItem);
	fHiddenItem = new BMenuItem(B_TRANSLATE("Show hidden files"),
		new BMessage(MSG_TOGGLE_HIDDEN));
	viewMenu->AddItem(fHiddenItem);
	fWarnItem = new BMenuItem(B_TRANSLATE("Warn before opening binary files"),
		new BMessage(MSG_TOGGLE_WARNING));
	viewMenu->AddItem(fWarnItem);
	viewMenu->AddSeparatorItem();
	// Markdown tabs only; a check mark shows which panes are visible.
	fEditorItem = new BMenuItem(B_TRANSLATE("Editor"),
		new BMessage(MSG_TOGGLE_EDITOR), '1');
	viewMenu->AddItem(fEditorItem);
	fPreviewItem = new BMenuItem(B_TRANSLATE("Preview"),
		new BMessage(MSG_TOGGLE_PREVIEW), '2');
	viewMenu->AddItem(fPreviewItem);
	// Markdown and rich text: only the document, read-only, without the bars around it.
	fReadingItem = new BMenuItem(B_TRANSLATE("Reading mode"),
		new BMessage(MSG_TOGGLE_READING), '3');
	viewMenu->AddItem(fReadingItem);
	// Off unless asked for: fetching tells a server that the file was opened.
	fWebImagesItem = new BMenuItem(B_TRANSLATE("Load web images"),
		new BMessage(MSG_TOGGLE_WEB_IMAGES));
	viewMenu->AddItem(fWebImagesItem);
	viewMenu->AddSeparatorItem();
	fSyntaxItem = new BMenuItem(B_TRANSLATE("Syntax colors"),
		new BMessage(MSG_TOGGLE_SYNTAX));
	viewMenu->AddItem(fSyntaxItem);
	fWrapItem = new BMenuItem(B_TRANSLATE("Word wrap"), new BMessage(MSG_TOGGLE_WRAP));
	viewMenu->AddItem(fWrapItem);
	fSpacesItem = new BMenuItem(B_TRANSLATE("Show tabs and spaces"),
		new BMessage(MSG_TOGGLE_SPACES));
	viewMenu->AddItem(fSpacesItem);
	fBreaksItem = new BMenuItem(B_TRANSLATE("Show line breaks"),
		new BMessage(MSG_TOGGLE_BREAKS));
	viewMenu->AddItem(fBreaksItem);
	viewMenu->AddSeparatorItem();
	fZoomInItem = new BMenuItem(B_TRANSLATE("Zoom in"), new BMessage(MSG_ZOOM_IN));
	viewMenu->AddItem(fZoomInItem);
	fZoomOutItem = new BMenuItem(B_TRANSLATE("Zoom out"), new BMessage(MSG_ZOOM_OUT));
	viewMenu->AddItem(fZoomOutItem);
	fZoomResetItem = new BMenuItem(B_TRANSLATE("Normal size"), new BMessage(MSG_ZOOM_RESET));
	viewMenu->AddItem(fZoomResetItem);
	viewMenu->AddSeparatorItem();

	fThemeMenu = new BMenu(B_TRANSLATE("Theme"));
	for (int32 i = 0; i < ThemeCount(); i++) {
		BMessage* message = new BMessage(MSG_SET_THEME);
		message->AddInt32("index", i);
		fThemeMenu->AddItem(new BMenuItem(ThemeLabel(i), message));
	}
	viewMenu->AddItem(fThemeMenu);
	bar->AddItem(viewMenu);

	// Only enabled while a rich text (.rtf) tab is in front.
	fFormatMenu = new BMenu(B_TRANSLATE("Format"));
	struct {
		const char*	label;
		const char*	command;
		const char*	argument;
		char		shortcut;
	} const kFormats[] = {
		{B_TRANSLATE("Bold"), "bold", "", 'B'},
		{B_TRANSLATE("Italic"), "italic", "", 'I'},
		{B_TRANSLATE("Underline"), "underline", "", 'U'},
		{B_TRANSLATE("Strikethrough"), "strikeThrough", "", 0},
		{B_TRANSLATE("Superscript"), "superscript", "", 0},
		{B_TRANSLATE("Subscript"), "subscript", "", 0},
		{NULL, NULL, NULL, 0},
		{B_TRANSLATE("Bigger"), "bigger", "", '+'},
		{B_TRANSLATE("Smaller"), "smaller", "", '-'},
		{NULL, NULL, NULL, 0},
		{B_TRANSLATE("Align left"), "align", "left", 'L'},
		{B_TRANSLATE("Center"), "align", "center", 'E'},
		{B_TRANSLATE("Align right"), "align", "right", 'R'},
		{B_TRANSLATE("Justify"), "align", "justify", 'J'},
		{NULL, NULL, NULL, 0},
		{B_TRANSLATE("Bulleted list"), "bullet", "", 0},
		{B_TRANSLATE("Numbered list"), "number", "", 0},
		{B_TRANSLATE("Increase indent"), "indent", "", 0},
		{B_TRANSLATE("Decrease indent"), "outdent", "", 0},
		{NULL, NULL, NULL, 0},
		{B_TRANSLATE("Clear formatting"), "removeFormat", "", 0}
	};
	for (size_t i = 0; i < sizeof(kFormats) / sizeof(kFormats[0]); i++) {
		if (kFormats[i].label == NULL) {
			fFormatMenu->AddSeparatorItem();
			continue;
		}
		fFormatMenu->AddItem(new BMenuItem(kFormats[i].label,
			FormatMessage(kFormats[i].command, kFormats[i].argument),
			kFormats[i].shortcut));
	}
	bar->AddItem(fFormatMenu);

	BMenu* spellingMenu = new BMenu(B_TRANSLATE("Spelling"));
	fSpellItem = new BMenuItem(B_TRANSLATE("Check spelling while typing"),
		new BMessage(MSG_TOGGLE_SPELL));
	spellingMenu->AddItem(fSpellItem);

	// Dictionaries found on disk; users can add their own (see README).
	fLanguageMenu = new BMenu(B_TRANSLATE("Language"));
	const std::vector<SpellService::Language>& languages
		= SpellService::Instance().Languages();
	for (size_t i = 0; i < languages.size(); i++) {
		BMessage* message = new BMessage(MSG_SET_LANGUAGE);
		message->AddString("id", languages[i].id.String());
		fLanguageMenu->AddItem(new BMenuItem(languages[i].id.String(),
			message));
	}
	if (languages.empty()) {
		BMenuItem* none = new BMenuItem(B_TRANSLATE("No dictionaries found"),
			NULL);
		none->SetEnabled(false);
		fLanguageMenu->AddItem(none);
	}
	spellingMenu->AddItem(fLanguageMenu);
	bar->AddItem(spellingMenu);

	fWindowMenu = new BMenu(B_TRANSLATE("Window"));
	fWindowMenu->AddItem(new BMenuItem(B_TRANSLATE("Next tab"), new BMessage(MSG_NEXT_TAB),
		B_PAGE_DOWN));
	fWindowMenu->AddItem(new BMenuItem(B_TRANSLATE("Previous tab"),
		new BMessage(MSG_PREVIOUS_TAB), B_PAGE_UP));
	bar->AddItem(fWindowMenu);

	bar->AddItem(_BuildHelpMenu());

	return bar;
}


static BMenuItem*
PageItem(const char* label, const char* page)
{
	BMessage* message = new BMessage(MSG_HELP_PAGE);
	message->AddString("page", page);
	return new BMenuItem(label, message);
}


// Opened the same way as a link in a preview.
static BMenuItem*
WebItem(const char* label, const char* url)
{
	BMessage* message = new BMessage(MSG_LINK_CLICKED);
	message->AddString("url", url);
	return new BMenuItem(label, message);
}


BMenu*
MainWindow::_BuildHelpMenu()
{
	BMenu* menu = new BMenu(B_TRANSLATE("Help"));
	menu->AddItem(PageItem(B_TRANSLATE("User manual" B_UTF8_ELLIPSIS), "index.html"));
	fTypeHelpItem = new BMenuItem("", new BMessage(MSG_HELP_TYPE));
	menu->AddItem(fTypeHelpItem);
	menu->AddItem(PageItem(B_TRANSLATE("Keyboard shortcuts" B_UTF8_ELLIPSIS),
		"shortcuts.html"));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Open sample files"),
		new BMessage(MSG_OPEN_SAMPLES)));
	menu->AddSeparatorItem();
	menu->AddItem(WebItem(B_TRANSLATE("Report a bug" B_UTF8_ELLIPSIS), help::kBugUrl));
	menu->AddItem(WebItem(B_TRANSLATE("Request a feature" B_UTF8_ELLIPSIS),
		help::kRequestUrl));
	menu->AddItem(WebItem(B_TRANSLATE("What's new" B_UTF8_ELLIPSIS), help::kReleasesUrl));
	menu->AddItem(WebItem(B_TRANSLATE("Inkwell on GitHub" B_UTF8_ELLIPSIS),
		help::kRepositoryUrl));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Document information" B_UTF8_ELLIPSIS),
		new BMessage(MSG_DOCUMENT_INFO)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("About Inkwell" B_UTF8_ELLIPSIS),
		new BMessage(B_ABOUT_REQUESTED)));
	return menu;
}


void
MainWindow::_OpenHelp(const char* page)
{
	if (HelpFiles::OpenPage(page) != B_OK)
		ShowError(B_TRANSLATE("The manual could not be opened."));
}


void
MainWindow::_OpenSamples()
{
	entry_ref folder;
	if (HelpFiles::FindSamples(folder) == B_OK)
		_SetFolder(folder);
	else
		ShowError(B_TRANSLATE("The sample files were not found."));
}


// What "Document information" says about the file in front and the window.
BString
MainWindow::_DocumentFacts() const
{
	BString facts;
	const EditorView* editor = _CurrentEditor();
	if (editor == NULL)
		facts << B_TRANSLATE("No file is open.") << "\n";
	else {
		BPath path(&editor->Ref());
		facts << B_TRANSLATE("File: ") << path.Path() << "\n";
		facts << B_TRANSLATE("Type: ") << help::TypeTitle(editor->Type()) << "\n";

		BFile file(&editor->Ref(), B_READ_ONLY);
		off_t size;
		if (file.InitCheck() == B_OK && file.GetSize(&size) == B_OK) {
			facts << B_TRANSLATE("Size on disk: ") << static_cast<int64>(size) << " "
				<< B_TRANSLATE("bytes") << "\n";
		}
		if (editor->LineCount() >= 0)
			facts << B_TRANSLATE("Lines: ") << editor->LineCount() << "\n";
		if (editor->IsReadOnly())
			facts << B_TRANSLATE("Read-only") << "\n";
		if (editor->IsReading())
			facts << B_TRANSLATE("Reading mode") << "\n";
		if (editor->IsModified())
			facts << B_TRANSLATE("Has unsaved changes") << "\n";
	}
	facts << "\n" << B_TRANSLATE("Open tabs: ") << fTabView->CountTabs() << "\n";
	facts << B_TRANSLATE("Theme: ") << ThemeLabel(fThemeIndex) << "\n";
	return facts;
}


// Rich text may hold binary data and has its own reader.
static bool
IsBinaryFile(const entry_ref& ref)
{
	BEntry entry(&ref, true);
	if (!entry.IsFile() || FileIcons::TypeOf(ref) == FILE_RTF)
		return false;
	BFile file(&entry, B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return false;
	char buffer[16384];
	ssize_t length = file.Read(buffer, sizeof(buffer));
	return length > 0 && LooksBinary(buffer, static_cast<size_t>(length));
}


// Whether both name one file, also by way of a link.
static bool
IsSameFile(const entry_ref& first, const entry_ref& second)
{
	if (first == second)
		return true;
	BEntry firstEntry(&first, true);
	BEntry secondEntry(&second, true);
	node_ref firstNode;
	node_ref secondNode;
	return firstEntry.GetNodeRef(&firstNode) == B_OK
		&& secondEntry.GetNodeRef(&secondNode) == B_OK
		&& firstNode == secondNode;
}


void
MainWindow::_OpenFile(const entry_ref& ref, bool unsupportedAccepted, bool reading)
{
	// Already open? Just switch to it.
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		const EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor != NULL && IsSameFile(editor->Ref(), ref)) {
			fTabView->Select(i);
			fTabView->Invalidate();
			Activate();
			return;
		}
	}

	// Big files are not loaded: a viewer reads the lines it shows. Very big ones are not
	// supported, which the user is told every time.
	off_t size = 0;
	BEntry(&ref, true).GetSize(&size);
	paged::SizeClass sizeClass = paged::ClassifySize(size);
	if (sizeClass == paged::SIZE_HUGE && !unsupportedAccepted) {
		(new UnsupportedWindow(this, ref, true))->Show();
		return;
	}

	bool binary = IsBinaryFile(ref);
	if (binary && !unsupportedAccepted && UnsupportedWindow::ShouldWarn()) {
		(new UnsupportedWindow(this, ref))->Show();
		return;		// opened if the user asks for it
	}

	EditorView* editor = new EditorView(ref, sizeClass != paged::SIZE_EDITOR);
	editor->ApplyTheme(ThemeAt(fThemeIndex));	// before Load: sets text color
	editor->SetWebImages(fWebImages);
	editor->SetSyntaxColors(fSyntaxItem->IsMarked());
	editor->SetLineNumbers(fNumbersItem->IsMarked());
	_ApplyViewSettings(editor);
	status_t status = editor->Load();
	if (status != B_OK) {
		delete editor;
		BAlert* alert = new BAlert(B_TRANSLATE("Error"),
			B_TRANSLATE("Could not open the file."), B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->Go();
		return;
	}

	editor->SetNotifyTarget(BMessenger(this));
	editor->SetMode(fPreferredMode);
	_AddRecent(ref);
	if (binary)
		editor->SetReadOnly();
	if (reading)
		editor->SetReading(true);
	fTabView->AddTab(editor, new DocumentTab(FileIcons::TypeOf(ref)));
	fTabView->Select(fTabView->CountTabs() - 1);
	// After the last tab was closed, BTabView does not draw the next one.
	fTabView->Invalidate();
	// At once, so that the bars of the window are not seen around a document that is read.
	_ApplyReading();
}


// The folder that new files and folders go in: the one selected in the sidebar (or the
// one that holds the selected file), else the folder of the current tab, else the sidebar's.
bool
MainWindow::_DefaultFolder(entry_ref* folder) const
{
	const FileItem* item = fSidebar->SelectedItem();
	if (item != NULL) {
		if (item->IsDirectory()) {
			*folder = item->Ref();
			return true;
		}
		return fileactions::ParentOf(item->Ref(), folder) == B_OK;
	}

	const EditorView* editor = _CurrentEditor();
	if (editor != NULL && fileactions::ParentOf(editor->Ref(), folder) == B_OK)
		return true;

	const FileItem* root = fSidebar->RootItem();
	if (root == NULL)
		return false;
	*folder = root->Ref();
	return true;
}


// A folder of the sidebar that can be renamed or deleted: any but the one at the top.
bool
MainWindow::_SelectedFolder(entry_ref* folder) const
{
	const FileItem* item = fSidebar->SelectedItem();
	if (item == NULL || !item->IsDirectory() || item->OutlineLevel() == 0)
		return false;
	*folder = item->Ref();
	return true;
}


// Asks for the name and the folder of a new file. The message may name the folder.
void
MainWindow::_ShowNewFilePanel(const BMessage* message)
{
	entry_ref folder;
	if (message->FindRef("folder", &folder) == B_OK || _DefaultFolder(&folder))
		fNewFilePanel->SetPanelDirectory(&folder);
	fNewFilePanel->SetButtonLabel(B_DEFAULT_BUTTON, B_TRANSLATE("Create"));
	fNewFilePanel->Show();
}


// Asks for a new name and place for the current file, which starts out as its own.
void
MainWindow::_ShowSaveAsPanel()
{
	const EditorView* editor = _CurrentEditor();
	if (editor == NULL || editor->IsReadOnly() || editor->IsPaged())
		return;

	entry_ref folder;
	if (fileactions::ParentOf(editor->Ref(), &folder) == B_OK)
		fSaveAsPanel->SetPanelDirectory(&folder);
	fSaveAsPanel->SetSaveText(editor->Ref().name);
	fSaveAsPanel->SetButtonLabel(B_DEFAULT_BUTTON, B_TRANSLATE("Save"));
	fSaveAsPanel->Show();
}


// Writes the tab's text, with any unsaved changes, to the chosen file, and shows that file
// in its place. The old file stays as it was on the disk.
void
MainWindow::_SaveAs(const BMessage* message)
{
	entry_ref folder;
	const char* name;
	EditorView* editor = _CurrentEditor();
	if (editor == NULL || message->FindRef("directory", &folder) != B_OK
		|| message->FindString("name", &name) != B_OK) {
		return;
	}

	entry_ref target;
	BDirectory directory(&folder);
	if (BEntry(&directory, name).GetRef(&target) != B_OK) {
		ShowError(B_TRANSLATE("Could not save the file."));
		return;
	}

	if (target == editor->Ref()) {
		_SaveCurrent();
		return;
	}

	// Another tab showing that file would go stale under the write.
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		const EditorView* other = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (other != NULL && other != editor && IsSameFile(other->Ref(), target)) {
			ShowError(B_TRANSLATE("That file is open in another tab. Close the tab first."));
			return;
		}
	}

	if (editor->SaveCopy(target) != B_OK) {
		ShowError(B_TRANSLATE("Could not save the file."));
		return;
	}
	bool reading = editor->IsReading();
	_CloseTab(fTabView->Selection(), true);
	_OpenFile(target, false, reading);
}


void
MainWindow::_AskNewFolder(const BMessage* message)
{
	entry_ref folder;
	if (message->FindRef("folder", &folder) != B_OK && !_DefaultFolder(&folder))
		return;

	BMessage* reply = new BMessage(MSG_NEW_FOLDER_NAMED);
	reply->AddRef("folder", &folder);
	(new NameWindow(this, B_TRANSLATE("New folder"), B_TRANSLATE("Name:"),
		B_TRANSLATE("untitled folder"), B_TRANSLATE("Create"), reply))->Show();
}


void
MainWindow::_MakeFolder(const BMessage* message)
{
	entry_ref folder;
	const char* name;
	if (message->FindRef("folder", &folder) != B_OK
		|| message->FindString("name", &name) != B_OK) {
		return;
	}

	status_t status = fileactions::MakeFolder(folder, name);
	if (status == B_FILE_EXISTS)
		ShowError(B_TRANSLATE("A file or folder with that name already exists."));
	else if (status != B_OK)
		ShowError(B_TRANSLATE("Could not create the folder."));
}


// The tabs that show `item` or, for a folder, any file below it.
void
MainWindow::_TabsInside(const entry_ref& item, std::vector<int32>* tabs, bool* modified) const
{
	*modified = false;
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor == NULL || !fileactions::IsInside(editor->Ref(), item))
			continue;
		tabs->push_back(i);
		if (editor->CheckModified())
			*modified = true;
	}
}


void
MainWindow::_AskRename(const entry_ref& ref)
{
	// An open file is reopened under its new name, so what was typed must be saved first.
	std::vector<int32> tabs;
	bool modified;
	_TabsInside(ref, &tabs, &modified);
	if (modified && !BEntry(&ref).IsDirectory()) {
		ShowError(B_TRANSLATE("The file has unsaved changes. Save it before renaming it."));
		return;
	}

	BMessage* reply = new BMessage(MSG_RENAMED);
	reply->AddRef("ref", &ref);
	(new NameWindow(this, B_TRANSLATE("Rename"), B_TRANSLATE("Name:"), ref.name,
		B_TRANSLATE("Rename"), reply))->Show();
}


void
MainWindow::_RenameTo(const BMessage* message)
{
	entry_ref ref;
	const char* name;
	if (message->FindRef("ref", &ref) != B_OK || message->FindString("name", &name) != B_OK)
		return;
	if (strcmp(name, ref.name) == 0)
		return;

	bool isFolder = BEntry(&ref).IsDirectory();
	std::vector<int32> tabs;
	bool modified;
	_TabsInside(ref, &tabs, &modified);
	if (modified && !isFolder) {
		ShowError(B_TRANSLATE("The file has unsaved changes. Save it before renaming it."));
		return;
	}

	entry_ref renamed;
	status_t status = fileactions::Rename(ref, name, &renamed);
	if (status == B_FILE_EXISTS) {
		ShowError(B_TRANSLATE("A file or folder with that name already exists."));
		return;
	}
	if (status != B_OK) {
		ShowError(B_TRANSLATE("Could not rename it."));
		return;
	}

	// A folder's files are named by their folder's node, so their tabs stay as they are.
	// A file's tab is opened again, because its name may change how the file is shown.
	if (!isFolder && !tabs.empty()) {
		const EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(tabs[0])->View());
		bool reading = editor != NULL && editor->IsReading();
		_CloseTab(tabs[0], true);
		_OpenFile(renamed, false, reading);
	}
}


void
MainWindow::_AskDelete(const entry_ref& ref)
{
	std::vector<int32> tabs;
	bool modified;
	_TabsInside(ref, &tabs, &modified);
	bool isFolder = BEntry(&ref).IsDirectory();

	BString text;
	text.SetToFormat(isFolder
		? B_TRANSLATE("Move the folder \"%s\" and everything in it to the Trash?")
		: B_TRANSLATE("Move the file \"%s\" to the Trash?"), ref.name);
	if (!tabs.empty()) {
		text << "\n\n" << B_TRANSLATE("Its open tabs will be closed.");
		if (modified)
			text << " " << B_TRANSLATE("Their unsaved changes will be lost.");
	}

	BAlert* alert = new BAlert(B_TRANSLATE("Delete"), text.String(),
		B_TRANSLATE("Cancel"), B_TRANSLATE("Move to Trash"), NULL, B_WIDTH_AS_USUAL,
		B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	// Enter alone must not throw away changes.
	if (modified)
		alert->SetDefaultButton(alert->ButtonAt(0));
	if (alert->Go() != 1)
		return;

	if (fileactions::MoveToTrash(ref) != B_OK) {
		ShowError(B_TRANSLATE("Could not move it to the Trash."));
		return;
	}

	// Last tab first, so that the numbers of the others stay right.
	for (int32 i = static_cast<int32>(tabs.size()) - 1; i >= 0; i--)
		_CloseTab(tabs[i], true);
}


// What a right click in the sidebar offers, for the selected row or, on empty space, for
// the folder at the top.
void
MainWindow::_ShowSidebarMenu(BPoint where)
{
	const FileItem* item = fSidebar->SelectedItem();
	entry_ref folder;
	if (item == NULL && fSidebar->RootItem() != NULL)
		folder = fSidebar->RootItem()->Ref();
	else if (!_DefaultFolder(&folder))
		return;

	BPopUpMenu* menu = new BPopUpMenu("sidebar", false, false);
	BMessage* newFile = new BMessage(MSG_NEW_FILE);
	newFile->AddRef("folder", &folder);
	menu->AddItem(new BMenuItem(B_TRANSLATE("New file" B_UTF8_ELLIPSIS), newFile));
	BMessage* newFolder = new BMessage(MSG_NEW_FOLDER);
	newFolder->AddRef("folder", &folder);
	menu->AddItem(new BMenuItem(B_TRANSLATE("New folder" B_UTF8_ELLIPSIS), newFolder));

	// Not the folder at the top: the sidebar is built on it.
	if (item != NULL && item->OutlineLevel() > 0) {
		menu->AddSeparatorItem();
		BMessage* rename = new BMessage(MSG_RENAME_ITEM);
		rename->AddRef("ref", &item->Ref());
		menu->AddItem(new BMenuItem(B_TRANSLATE("Rename" B_UTF8_ELLIPSIS), rename));
		BMessage* remove = new BMessage(MSG_DELETE_ITEM);
		remove->AddRef("ref", &item->Ref());
		menu->AddItem(new BMenuItem(B_TRANSLATE("Delete" B_UTF8_ELLIPSIS), remove));
	}
	menu->SetTargetForItems(this);
	// Asynchronous: the menu deletes itself when it closes.
	menu->Go(where, true, true, true);
}


// Makes an empty file, or leaves an existing one as it is, and opens it in a tab.
void
MainWindow::_CreateFile(const BMessage* message)
{
	entry_ref folder;
	const char* name;
	if (message->FindRef("directory", &folder) != B_OK
		|| message->FindString("name", &name) != B_OK) {
		return;
	}

	BDirectory directory(&folder);
	BFile file;
	status_t status = directory.InitCheck();
	if (status == B_OK)
		status = directory.CreateFile(name, &file, true);
	if (status == B_FILE_EXISTS)
		status = B_OK;
	BEntry entry(&directory, name);
	entry_ref ref;
	if (status == B_OK)
		status = entry.GetRef(&ref);
	if (status != B_OK) {
		BAlert* alert = new BAlert(B_TRANSLATE("Error"),
			B_TRANSLATE("Could not create the file."), B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->Go();
		return;
	}

	_OpenFile(ref);
}


// Files and folders from the open panel, Tracker or the command line.
void
MainWindow::_OpenRefs(const BMessage* message)
{
	// Set for files from Tracker, see InkwellApp::RefsReceived().
	bool reading = message->GetBool("reading", false);
	entry_ref ref;
	for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
		BEntry entry(&ref, true);
		entry_ref target;
		if (entry.InitCheck() != B_OK || entry.GetRef(&target) != B_OK)
			continue;

		if (entry.IsDirectory())
			_SetFolder(target);
		else
			_OpenFile(target, false, reading);
	}
}


void
MainWindow::_SetFolder(const entry_ref& folder)
{
	fSidebar->SetFolder(folder);
	// A folder is opened to be seen, which reading the tab in front does not allow.
	_SetReading(false);
	_SetSidebarShown(true);
}


// Applies to the current Markdown tab and to files opened from now on.
void
MainWindow::_SetViewMode(ViewMode mode)
{
	EditorView* editor = _CurrentEditor();
	if (editor != NULL && editor->IsMarkdown()) {
		editor->SetMode(mode);
		editor->FocusVisiblePane();
		fPreferredMode = mode;
		Settings::SetString("markdown_view", kViewModeIds[mode]);
	}
	_UpdateViewControls();
}


// Shows or hides one pane of the current Markdown tab. The last visible pane
// stays: hiding it would leave the tab empty.
void
MainWindow::_TogglePane(bool editorPane)
{
	const EditorView* editor = _CurrentEditor();
	if (editor == NULL || !editor->IsMarkdown())
		return;

	bool showEditor = editor->Mode() != VIEW_PREVIEW;
	bool showPreview = editor->Mode() != VIEW_EDITOR;
	if (editorPane)
		showEditor = !showEditor;
	else
		showPreview = !showPreview;

	if (showEditor && showPreview)
		_SetViewMode(VIEW_SPLIT);
	else if (showEditor)
		_SetViewMode(VIEW_EDITOR);
	else if (showPreview)
		_SetViewMode(VIEW_PREVIEW);
}


void
MainWindow::_SetSidebarShown(bool show)
{
	fSidebarShown = show;
	_ApplyReading();
	_UpdateViewControls();
}


// Reading shows only the document of the tab in front, read-only, without the bars around it.
void
MainWindow::_SetReading(bool reading)
{
	EditorView* editor = _CurrentEditor();
	if (editor == NULL || !editor->CanRead() || editor->IsReading() == reading)
		return;
	editor->SetReading(reading);
	_ApplyReading();
	_UpdateViewControls();
	editor->FocusVisiblePane();
}


// The sidebar, the toolbar and the status bar are shown as chosen in the View menu, except
// while the tab in front is read. Views are compared with their own state: the window is
// hidden until it has been shown.
void
MainWindow::_ApplyReading()
{
	const EditorView* editor = _CurrentEditor();
	bool reading = editor != NULL && editor->IsReading();

	bool sidebar = fSidebarShown && !reading;
	if (sidebar == fSidebarScroll->IsHidden(fSidebarScroll)) {
		if (sidebar)
			fSidebarScroll->Show();
		else
			fSidebarScroll->Hide();
	}

	bool status = fStatusShown && !reading;
	if (status == fStatusPane->IsHidden(fStatusPane)) {
		if (status) {
			fStatusPane->Show();
			_UpdateStatusBar();
		} else
			fStatusPane->Hide();
		// Without this the window keeps the room for the bar.
		GetLayout()->InvalidateLayout();
	}

	_UpdateEditBar();
}


// Keeps the View menu's check marks in step with the window.
void
MainWindow::_UpdateViewControls()
{
	fSidebarItem->SetMarked(fSidebarShown);
	fWebImagesItem->SetMarked(fWebImages);

	// Other files have no preview: they always show just the editor.
	const EditorView* editor = _CurrentEditor();
	bool markdown = editor != NULL && editor->IsMarkdown();

	// A document that is read is shown alone, and stays as it is.
	bool reading = editor != NULL && editor->IsReading();
	fReadingItem->SetMarked(reading);
	fReadingItem->SetEnabled(editor != NULL && editor->CanRead());
	fSidebarItem->SetEnabled(!reading);
	fToolbarItem->SetEnabled(!reading);
	fStatusItem->SetEnabled(!reading);
	fUndoItem->SetEnabled(!reading);
	fCutItem->SetEnabled(!reading);
	fPasteItem->SetEnabled(!reading);
	bool showEditor = editor != NULL
		&& (!markdown || editor->Mode() != VIEW_PREVIEW);
	bool showPreview = markdown && editor->Mode() != VIEW_EDITOR;

	// Rich text commands. Set here too, so that their shortcuts work without
	// the menu having been opened since the last tab change.
	bool rtf = editor != NULL && editor->IsRtf() && !reading;
	bool plain = editor != NULL && !editor->IsRtf() && !editor->IsPaged();
	bool text = plain && !reading;
	bool isRedo = false;
	bool canUndo = text && editor->UndoState(&isRedo);
	fRedoItem->SetEnabled(rtf || (canUndo && isRedo));
	fDeleteItem->SetEnabled(text && !editor->IsReadOnly() && editor->HasSelection());
	fFindItem->SetEnabled(text);
	fFindNextItem->SetEnabled(text);
	fFindPreviousItem->SetEnabled(text);
	fZoomInItem->SetEnabled(editor != NULL && !editor->IsRtf());
	fZoomOutItem->SetEnabled(editor != NULL && !editor->IsRtf());
	fZoomResetItem->SetEnabled(editor != NULL && !editor->IsRtf());
	fSpacesItem->SetEnabled(text);
	fBreaksItem->SetEnabled(text);
	fWrapItem->SetEnabled(text);
	fPrintItem->SetEnabled(plain);
	fPageSetupItem->SetEnabled(plain);
	fRevertItem->SetEnabled(editor != NULL && !editor->IsRtf() && !editor->IsPaged());
	fCloseAllItem->SetEnabled(fTabView->CountTabs() > 0);
	fSaveAllItem->SetEnabled(fTabView->CountTabs() > 0);
	for (int32 i = 0; i < fFormatMenu->CountItems(); i++)
		fFormatMenu->ItemAt(i)->SetEnabled(rtf);

	BString typeHelp(B_TRANSLATE("Help for %type% files" B_UTF8_ELLIPSIS));
	typeHelp.ReplaceFirst("%type%",
		help::TypeTitle(editor != NULL ? editor->Type() : FILE_UNKNOWN));
	fTypeHelpItem->SetLabel(typeHelp.String());
	fTypeHelpItem->SetEnabled(editor != NULL);
	fGoToLineItem->SetEnabled(editor != NULL && !editor->IsRtf() && !reading);

	entry_ref folder;
	fNewFolderItem->SetEnabled(_DefaultFolder(&folder));
	fSaveAsItem->SetEnabled(editor != NULL && !editor->IsReadOnly() && !editor->IsPaged());
	fRenameFileItem->SetEnabled(editor != NULL);
	fDeleteFileItem->SetEnabled(editor != NULL);
	bool folderSelected = _SelectedFolder(&folder);
	fRenameFolderItem->SetEnabled(folderSelected);
	fDeleteFolderItem->SetEnabled(folderSelected);

	fEditorItem->SetMarked(showEditor);
	fPreviewItem->SetMarked(showPreview);
	// The only visible pane can't be switched off.
	fEditorItem->SetEnabled(markdown && showPreview && !reading);
	fPreviewItem->SetEnabled(markdown && showEditor && !reading);
	_UpdateStatusBar();
}


// The line to go to, in the file in front.
void
MainWindow::_AskLine()
{
	const EditorView* editor = _CurrentEditor();
	if (editor == NULL || editor->IsRtf() || editor->IsReading())
		return;
	(new GoToLineWindow(this, 1, editor->LineCount()))->Show();
}


void
MainWindow::_ShowStatusBar(bool show)
{
	fStatusItem->SetMarked(show);
	fStatusShown = show;
	_ApplyReading();
}


// Typing fires many edits; count once they pause.
void
MainWindow::_ScheduleStatusBar()
{
	if (fStatusRunner != NULL || !fStatusShown)
		return;

	BMessage update(MSG_STATUS_UPDATE);
	fStatusRunner = new BMessageRunner(BMessenger(this), &update, 300000, 1);
	if (fStatusRunner->InitCheck() != B_OK) {
		delete fStatusRunner;
		fStatusRunner = NULL;
	}
}


static BString
Number(const char* label, size_t value)
{
	BString text(label);
	text.ReplaceFirst("%d", BString() << static_cast<int32>(value));
	return text;
}


// What is known about the file in front: its type, size, counts, encoding,
// line endings, indentation, and the language of its colors.
void
MainWindow::_UpdateStatusBar()
{
	if (!fStatusShown)
		return;
	const EditorView* editor = _CurrentEditor();
	if (editor == NULL) {
		fStatusBar->SetText("");
		return;
	}

	BString text(help::TypeTitle(editor->Type()));
	const char* const kSeparator = "  " B_UTF8_BULLET "  ";
	facts::TextFacts counts;
	if (!editor->Measure(counts)) {
		// Rich text is edited in a web page; only the file is known.
		BFile file(&editor->Ref(), B_READ_ONLY);
		off_t size;
		if (file.InitCheck() == B_OK && file.GetSize(&size) == B_OK) {
			text << kSeparator
				<< facts::FormatSize(static_cast<uint64_t>(size)).c_str();
		}
		if (editor->IsPaged()) {
			text << kSeparator << Number(B_TRANSLATE("Lines: %d"), editor->LineCount());
			if (!editor->Paged()->IsIndexed())
				text << "+";
			text << kSeparator << B_TRANSLATE("Large file, read-only");
		}
		fStatusBar->SetText(text);
		return;
	}

	text << kSeparator << facts::FormatSize(counts.bytes).c_str();
	text << kSeparator << Number(B_TRANSLATE("Lines: %d"), counts.lines);
	text << kSeparator << Number(B_TRANSLATE("Words: %d"), counts.words);
	text << kSeparator << Number(B_TRANSLATE("Characters: %d"), counts.characters);

	switch (counts.encoding) {
		case facts::ENCODING_ASCII:
			text << kSeparator << B_TRANSLATE("ASCII");
			break;
		case facts::ENCODING_UTF8:
			text << kSeparator << B_TRANSLATE("UTF-8");
			break;
		case facts::ENCODING_UTF8_BOM:
			text << kSeparator << B_TRANSLATE("UTF-8 with BOM");
			break;
		case facts::ENCODING_INVALID:
			text << kSeparator << B_TRANSLATE("Not valid UTF-8");
			break;
	}

	switch (counts.lineEnding) {
		case facts::ENDING_NONE:
			break;
		case facts::ENDING_LF:
			text << kSeparator << B_TRANSLATE_COMMENT("LF", "Unix line endings");
			break;
		case facts::ENDING_CRLF:
			text << kSeparator
				<< B_TRANSLATE_COMMENT("CRLF", "Windows line endings");
			break;
		case facts::ENDING_CR:
			text << kSeparator
				<< B_TRANSLATE_COMMENT("CR", "Old Mac line endings");
			break;
		case facts::ENDING_MIXED:
			text << kSeparator << B_TRANSLATE("Mixed line endings");
			break;
	}

	switch (counts.indentation) {
		case facts::INDENT_NONE:
			break;
		case facts::INDENT_TABS:
			text << kSeparator << B_TRANSLATE("Indent with tabs");
			break;
		case facts::INDENT_SPACES:
			text << kSeparator;
			if (counts.indentWidth > 0) {
				text << Number(B_TRANSLATE("Indent with %d spaces"),
					counts.indentWidth);
			} else
				text << B_TRANSLATE("Indent with spaces");
			break;
		case facts::INDENT_MIXED:
			text << kSeparator << B_TRANSLATE("Mixed indentation");
			break;
	}
	text << kSeparator << Number(B_TRANSLATE("Tab width: %d"), editor->TabColumns());

	if (CanHighlight(editor->Type())) {
		text << kSeparator;
		if (fSyntaxItem->IsMarked())
			text << B_TRANSLATE("Colors: ") << help::TypeTitle(editor->Type());
		else
			text << B_TRANSLATE("Colors off");
	}
	fStatusBar->SetText(text);
}


void
MainWindow::_SaveCurrent()
{
	EditorView* editor = _CurrentEditor();
	if (editor == NULL)
		return;

	if (editor->IsReadOnly()) {
		BAlert* alert = new BAlert(B_TRANSLATE("Read-only"),
			B_TRANSLATE("This file is binary and opened read-only, so it "
				"is not saved."), B_TRANSLATE("OK"));
		alert->Go();
		return;
	}

	if (editor->Save() != B_OK) {
		BAlert* alert = new BAlert(B_TRANSLATE("Error"),
			B_TRANSLATE("Could not save the file."), B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->Go();
	}
}


// Offers to load the current tab's file again if it has changed on disk.
void
MainWindow::_CheckDisk()
{
	EditorView* editor = _CurrentEditor();
	if (editor == NULL)
		return;
	bool modified = editor->CheckModified();
	if (!editor->CheckDiskChange())
		return;

	BString text;
	text.SetToFormat(B_TRANSLATE("\"%s\" has changed on the disk. Load it "
		"from the disk?"), editor->Ref().name);
	if (modified)
		text << "\n\n" << B_TRANSLATE("Your unsaved changes will be lost.");

	BAlert* alert = new BAlert(B_TRANSLATE("File changed"), text.String(),
		B_TRANSLATE("No"), B_TRANSLATE("Yes"), NULL, B_WIDTH_AS_USUAL,
		B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	// Enter alone must not throw away changes.
	if (modified)
		alert->SetDefaultButton(alert->ButtonAt(0));

	if (alert->Go() != 1) {
		editor->MarkModified();
		return;
	}
	if (editor->Reload() != B_OK) {
		editor->MarkModified();
		ShowError(B_TRANSLATE("Could not open the file."));
	}
}


void
MainWindow::_CloseTab(int32 index, bool force)
{
	BTab* tab = fTabView->TabAt(index);
	if (tab == NULL)
		return;

	// Show the file that is being asked about.
	EditorView* editor = dynamic_cast<EditorView*>(tab->View());
	if (!force && editor != NULL && editor->CheckModified()) {
		fTabView->Select(index);
		if (!_ConfirmClose(editor))
			return;
	}

	int32 selection = fTabView->Selection();
	if (index < selection)
		selection--;

	// The caller owns the removed tab; deleting it also deletes its view.
	delete fTabView->RemoveTab(index);

	int32 count = fTabView->CountTabs();
	if (count > 0)
		fTabView->Select(selection < count ? selection : count - 1);
	// BTabView does not redraw when its last tab goes, leaving it on screen.
	fTabView->Invalidate();
	_ApplyReading();
	_UpdateViewControls();
}


static void
AddTabItem(BMenu* menu, const char* label, uint32 what, int32 tab,
	bool enabled = true)
{
	BMessage* message = new BMessage(what);
	message->AddInt32("tab", tab);
	BMenuItem* item = new BMenuItem(label, message);
	item->SetEnabled(enabled);
	menu->AddItem(item);
}


// JSON is written in several common ways, so Prettify asks which.
static BMenu*
JsonLayoutMenu(BHandler* target, int32 tab)
{
	const char* const labels[] = {
		B_TRANSLATE("2 spaces (JavaScript, npm)"),
		B_TRANSLATE("4 spaces (Python)"),
		B_TRANSLATE("Tabs"),
		B_TRANSLATE("Minified (one line)")
	};
	const tidy::Layout layouts[] = {tidy::LAYOUT_TWO_SPACES,
		tidy::LAYOUT_FOUR_SPACES, tidy::LAYOUT_TABS, tidy::LAYOUT_COMPACT};

	BMenu* menu = new BMenu(B_TRANSLATE("Prettify"));
	for (int32 i = 0; i < 4; i++) {
		BMessage* message = new BMessage(MSG_PRETTIFY);
		message->AddInt32("tab", tab);
		message->AddInt32("layout", layouts[i]);
		menu->AddItem(new BMenuItem(labels[i], message));
	}
	menu->SetTargetForItems(target);
	return menu;
}


// Layout commands for text files; rich text has its toolbar instead.
void
MainWindow::_ShowTabMenu(int32 index, BPoint where)
{
	BTab* tab = fTabView->TabAt(index);
	const EditorView* editor = tab != NULL
		? dynamic_cast<EditorView*>(tab->View()) : NULL;
	if (editor == NULL)
		return;

	BPopUpMenu* menu = new BPopUpMenu("tab", false, false);
	if (!editor->IsRtf()) {
		FileType type = editor->Type();
		bool editable = !editor->IsReadOnly() && !editor->IsReading();
		if (editable && type == FILE_JSON)
			menu->AddItem(JsonLayoutMenu(this, index));
		else {
			AddTabItem(menu, B_TRANSLATE("Prettify"), MSG_PRETTIFY, index,
				editable && tidy::CanPrettify(type));
		}
		if (tidy::CanAlignColumns(type)) {
			AddTabItem(menu, B_TRANSLATE("Align columns"), MSG_ALIGN_COLUMNS,
				index, editable);
			AddTabItem(menu, B_TRANSLATE("Compact columns"),
				MSG_COMPACT_COLUMNS, index, editable);
		}
		AddTabItem(menu, B_TRANSLATE("Indent with tabs"), MSG_INDENT_TABS,
			index, editable && tidy::CanIndentWithTabs(type));
		AddTabItem(menu, B_TRANSLATE("Indent with spaces"),
			MSG_INDENT_SPACES, index,
			editable && tidy::CanIndentWithSpaces(type));
		if (tidy::ChecksIndentation(type)) {
			AddTabItem(menu, B_TRANSLATE("Fix indentation"),
				MSG_FIX_TAB_INDENT, index, editor->HasProblems());
		}
		menu->AddSeparatorItem();
		AddTabItem(menu, B_TRANSLATE("Go to line" B_UTF8_ELLIPSIS), MSG_ASK_LINE, index,
			!editor->IsReading());
		menu->AddSeparatorItem();
	}
	AddTabItem(menu, B_TRANSLATE("Close tab"), MSG_CLOSE_TAB, index);
	menu->SetTargetForItems(this);
	// Asynchronous: the menu deletes itself when it closes.
	menu->Go(where, true, true, true);
}


void
MainWindow::_Tidy(int32 index, uint32 command, int32 layout)
{
	BTab* tab = fTabView->TabAt(index);
	EditorView* editor = tab != NULL
		? dynamic_cast<EditorView*>(tab->View()) : NULL;
	if (editor == NULL)
		return;

	switch (command) {
		case MSG_PRETTIFY:
		{
			size_t line = 0;
			if (!editor->Prettify(static_cast<tidy::Layout>(layout), line)) {
				BString text;
				text.SetToFormat(B_TRANSLATE("The file could not be "
					"prettified: there is a mistake near line %d. Nothing "
					"was changed."), static_cast<int32>(line));
				ShowError(text.String());
			}
			break;
		}
		case MSG_ALIGN_COLUMNS:
			editor->AlignColumns();
			break;
		case MSG_COMPACT_COLUMNS:
			editor->CompactColumns();
			break;
		case MSG_INDENT_TABS:
			editor->IndentWithTabs();
			break;
		case MSG_INDENT_SPACES:
			editor->IndentWithSpaces();
			break;
		case MSG_FIX_TAB_INDENT:
			editor->FixIndentation();
			break;
	}
}


EditorView*
MainWindow::_CurrentEditor() const
{
	// With the last tab closed, Selection() can still name an index.
	BTab* tab = fTabView->TabAt(fTabView->Selection());
	return tab != NULL ? dynamic_cast<EditorView*>(tab->View()) : NULL;
}


// Asks what to do with unsaved changes. Returns false if closing should be
// aborted (user cancelled, or saving failed).
bool
MainWindow::_ConfirmClose(EditorView* editor)
{
	if (!editor->CheckModified())
		return true;

	BString text;
	text.SetToFormat(B_TRANSLATE("Save changes to \"%s\" before closing?"),
		editor->Ref().name);

	BAlert* alert = new BAlert(B_TRANSLATE("Unsaved changes"), text.String(),
		B_TRANSLATE("Cancel"), B_TRANSLATE("Don't save"), B_TRANSLATE("Save"),
		B_WIDTH_AS_USUAL, B_OFFSET_SPACING, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);

	switch (alert->Go()) {
		case 0:
			return false;
		case 2:
			if (editor->Save() != B_OK) {
				BAlert* error = new BAlert(B_TRANSLATE("Error"),
					B_TRANSLATE("Could not save the file."),
					B_TRANSLATE("OK"), NULL, NULL, B_WIDTH_AS_USUAL,
					B_STOP_ALERT);
				error->Go();
				return false;
			}
			return true;
		default:
			return true;
	}
}


// Show a bullet in front of the names of tabs with unsaved changes.
void
MainWindow::_UpdateTabLabels()
{
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		BTab* tab = fTabView->TabAt(i);
		const EditorView* editor = dynamic_cast<EditorView*>(tab->View());
		if (editor == NULL)
			continue;

		BString label;
		if (editor->IsModified())
			label << B_UTF8_BULLET << " ";
		label << editor->Ref().name;
		tab->SetLabel(label.String());
		DocumentTab* document = dynamic_cast<DocumentTab*>(tab);
		if (document != NULL)
			document->SetUnloaded(!editor->IsLoaded());
	}
	fTabView->Invalidate();
}


// When the open files take more memory than the budget, the ones shown longest ago are taken
// out of memory; they are read again when their tab is shown. Tabs with changes are kept.
void
MainWindow::_EnforceMemoryBudget()
{
	std::vector<budget::TabInfo> infos;
	std::vector<EditorView*> editors;
	EditorView* current = _CurrentEditor();
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor == NULL)
			continue;
		budget::TabInfo info;
		info.bytes = editor->MemoryEstimate();
		info.lastShown = editor->LastShown();
		info.loaded = editor->IsLoaded();
		info.keep = editor == current || !editor->CanUnload();
		infos.push_back(info);
		editors.push_back(editor);
	}

	std::vector<size_t> chosen = budget::ChooseUnload(infos, budget::kBudgetBytes);
	for (size_t i = 0; i < chosen.size(); i++)
		editors[chosen[i]]->Unload();
	if (!chosen.empty())
		_UpdateTabLabels();

	// Nothing more can go: say so once, until the memory use falls again.
	bool over = budget::IsOverBudget(infos, chosen, budget::kBudgetBytes);
	if (over && !fBudgetWarned) {
		fBudgetWarned = true;
		BAlert* alert = new BAlert(B_TRANSLATE("Memory"),
			B_TRANSLATE("The open files use a lot of memory, and none of them can be taken out "
				"of it: they have unsaved changes or are being shown. Save or close some "
				"tabs."),
			B_TRANSLATE("OK"), NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->Go(NULL);
	} else if (!over)
		fBudgetWarned = false;
}


// All the tabs by name, for when they do not fit in the window.
void
MainWindow::_ShowTabList(BPoint where)
{
	BPopUpMenu* menu = new BPopUpMenu("tabs", false, false);
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		BMessage* pick = new BMessage(MSG_PICK_TAB);
		pick->AddInt32("tab", i);
		BMenuItem* item = new BMenuItem(fTabView->TabAt(i)->Label(), pick);
		item->SetMarked(i == fTabView->Selection());
		menu->AddItem(item);
	}
	menu->SetTargetForItems(this);
	// Asynchronous: the menu deletes itself when it closes.
	menu->Go(where, true, true, true);
}


void
MainWindow::_SetTheme(int32 index)
{
	if (index < 0 || index >= ThemeCount())
		return;

	fThemeIndex = index;
	Theme theme = ThemeAt(index);
	fSidebar->ApplyTheme(theme);
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor
			= dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor != NULL)
			editor->ApplyTheme(theme);
	}
	Settings::SaveTheme(theme.id);
}


static BString
DecodePercent(const BString& text)
{
	BString result;
	for (int32 i = 0; i < text.Length(); i++) {
		if (text[i] == '%' && i + 2 < text.Length()
			&& isxdigit(static_cast<unsigned char>(text[i + 1]))
			&& isxdigit(static_cast<unsigned char>(text[i + 2]))) {
			const char hex[3] = {text[i + 1], text[i + 2], 0};
			result << static_cast<char>(strtol(hex, NULL, 16));
			i += 2;
		} else
			result << text[i];
	}
	return result;
}


static void
ShowError(const char* text)
{
	BAlert* alert = new BAlert(B_TRANSLATE("Error"), text, B_TRANSLATE("OK"),
		NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
	alert->Go();
}


// Web and mail links go to the preferred application; anything else is a
// file path relative to the current document, opened in a new tab.
void
MainWindow::_OpenLink(const char* url)
{
	BString link(url);

	int32 colon = link.FindFirst(':');
	bool hasScheme = colon > 1;
	for (int32 i = 0; hasScheme && i < colon; i++) {
		if (!isalnum(static_cast<unsigned char>(link[i])) && link[i] != '+'
			&& link[i] != '.' && link[i] != '-') {
			hasScheme = false;
		}
	}

	if (hasScheme) {
		BString scheme(link.String(), colon);
		scheme.ToLower();
		BString mimeType("application/x-vnd.Be.URL.");
		mimeType << scheme;

		const char* argv[1] = {link.String()};
		if (be_roster->Launch(mimeType.String(), 1, argv) != B_OK) {
			ShowError(B_TRANSLATE("No application is set up to open this "
				"kind of link."));
		}
		return;
	}

	// Strip "#fragment" and "?query"; in-page anchors have nothing to open.
	int32 cut = link.FindFirst('#');
	if (cut >= 0)
		link.Truncate(cut);
	cut = link.FindFirst('?');
	if (cut >= 0)
		link.Truncate(cut);
	if (link.Length() == 0)
		return;
	link = DecodePercent(link);

	BPath target;
	if (link[0] == '/') {
		target.SetTo(link.String());
	} else {
		const EditorView* editor = _CurrentEditor();
		if (editor == NULL)
			return;
		BPath document(&editor->Ref());
		BPath folder;
		if (document.GetParent(&folder) != B_OK)
			return;
		target.SetTo(folder.Path(), link.String(), true);
	}

	BEntry entry(target.Path(), true);
	entry_ref ref;
	if (entry.InitCheck() == B_OK && entry.IsFile()
		&& entry.GetRef(&ref) == B_OK) {
		_OpenFile(ref);
	} else
		ShowError(B_TRANSLATE("The linked file could not be found."));
}


// After toggling spell checking, switching language or adding a word.
void
MainWindow::_RefreshSpelling()
{
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor
			= dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor != NULL)
			editor->UpdateSpelling();
	}
}


// What the buttons of the bar show, and whether it is shown at all.
void
MainWindow::_UpdateEditBar()
{
	const EditorView* editor = _CurrentEditor();
	bool text = editor != NULL && !editor->IsRtf();
	bool wanted = text && !editor->IsReading() && fToolbarItem->IsMarked();
	if (wanted == fEditBar->IsHidden(fEditBar))
		wanted ? fEditBar->Show() : fEditBar->Hide();
	if (!wanted)
		return;

	bool editable = !editor->IsPaged() && !editor->IsReadOnly();
	bool isRedo = false;
	bool canUndo = editor->UndoState(&isRedo);
	EditBarState state;
	state.canUndo = canUndo && !isRedo;
	state.canRedo = canUndo && isRedo;
	state.canCut = editable && editor->HasSelection();
	state.canCopy = !editor->IsPaged() && editor->HasSelection();
	state.canPaste = editable;
	state.canFind = !editor->IsPaged();
	state.canZoom = !editor->IsPaged();
	state.zoom = fZoom;
	state.showSpaces = fShowSpaces;
	state.showBreaks = fShowBreaks;
	state.wordWrap = fWordWrap;
	state.canPrint = !editor->IsPaged();
	fEditBar->SetState(state);
}


void
MainWindow::_SetZoom(int percent)
{
	if (percent == fZoom)
		return;
	fZoom = percent;
	Settings::SetString("zoom", BString() << percent);
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor != NULL)
			editor->SetZoom(fZoom);
	}
	_UpdateEditBar();
}


// A tab that is new starts like the others.
void
MainWindow::_ApplyViewSettings(EditorView* editor)
{
	editor->SetZoom(fZoom);
	editor->SetInvisibles(fShowSpaces, fShowBreaks);
	editor->SetWordWrap(fWordWrap);
}


void
MainWindow::_ShowFind()
{
	EditorView* editor = _CurrentEditor();
	if (editor == NULL || editor->IsRtf() || editor->IsPaged() || editor->IsReading())
		return;

	std::string selected = editor->SelectedText();
	if (selected.empty() || selected.find('\n') != std::string::npos)
		selected = fFindText;
	else
		fFindText = selected;

	if (fFindWindow == NULL) {
		fFindWindow = new FindWindow(this, fFindText.c_str());
		fFindWindow->Show();
	} else {
		fFindWindow->Reopen(fFindText.c_str());
	}
}


void
MainWindow::_FindAction(const BMessage* message)
{
	const char* action = NULL;
	const char* find = NULL;
	const char* replace = "";
	if (message->FindString("action", &action) != B_OK
		|| message->FindString("find", &find) != B_OK) {
		return;
	}
	message->FindString("replace", &replace);
	bool matchCase = message->GetBool("case", false);
	fFindText = find;
	fFindCase = matchCase;

	EditorView* editor = _CurrentEditor();
	if (editor == NULL || editor->IsRtf() || editor->IsPaged() || editor->IsReading()) {
		_FindStatus(B_TRANSLATE("Nothing to search here."));
		return;
	}
	if (fFindText.empty())
		return;

	bool wrapped = false;
	BString status;
	if (strcmp(action, "all") == 0) {
		int32 count = editor->ReplaceAll(fFindText, replace, matchCase);
		if (count > 0) {
			status.SetToFormat(B_TRANSLATE("%d replaced."), static_cast<int>(count));
		} else {
			status = B_TRANSLATE("Not found.");
		}
	} else {
		bool forward = strcmp(action, "previous") != 0;
		if (strcmp(action, "replace") == 0)
			editor->ReplaceSelection(fFindText, replace, matchCase);
		if (!editor->FindText(fFindText, forward, matchCase, &wrapped))
			status = B_TRANSLATE("Not found.");
		else if (wrapped)
			status = B_TRANSLATE("Started again from the other end.");
	}
	_FindStatus(status.String());
}


void
MainWindow::_FindStatus(const char* text)
{
	if (fFindWindow == NULL)
		return;
	BMessage status(MSG_FIND_STATUS);
	status.AddString("text", text);
	fFindWindow->PostMessage(&status);
}


// Prints the text of the tab in front, or only asks for the page. Markdown prints as its source.
void
MainWindow::_Print(bool setupOnly)
{
	EditorView* editor = _CurrentEditor();
	if (editor == NULL || editor->IsRtf() || editor->IsPaged())
		return;

	status_t status = setupOnly ? PageSetup(&fPrintSettings)
		: PrintText(editor->Ref().name, editor->PlainText(), &fPrintSettings);
	if (status != B_OK && status != B_CANCELED) {
		ShowError(B_TRANSLATE("Could not print. Is a printer set up? Add one, such as PDF Writer, "
			"in the Printers preferences."));
	}
}


void
MainWindow::_Revert()
{
	EditorView* editor = _CurrentEditor();
	if (editor == NULL || editor->IsRtf() || editor->IsPaged())
		return;

	if (editor->CheckModified()) {
		BString text;
		text.SetToFormat(B_TRANSLATE("Go back to the saved version of \"%s\"? Your unsaved "
			"changes will be lost."), editor->Ref().name);
		BAlert* alert = new BAlert(B_TRANSLATE("Revert to saved"), text.String(),
			B_TRANSLATE("Cancel"), B_TRANSLATE("Revert"), NULL, B_WIDTH_AS_USUAL,
			B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		alert->SetDefaultButton(alert->ButtonAt(0));
		if (alert->Go() != 1)
			return;
	}
	if (editor->Reload() != B_OK)
		ShowError(B_TRANSLATE("Could not open the file."));
}


// Stops at the first tab whose unsaved changes the user keeps.
void
MainWindow::_CloseAllTabs()
{
	for (int32 i = fTabView->CountTabs() - 1; i >= 0; i--) {
		int32 before = fTabView->CountTabs();
		_CloseTab(i);
		if (fTabView->CountTabs() == before)
			return;
	}
}


void
MainWindow::_SaveAll()
{
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor == NULL || editor->IsReadOnly() || !editor->CheckModified())
			continue;
		if (editor->Save() != B_OK) {
			fTabView->Select(i);
			ShowError(B_TRANSLATE("Could not save the file."));
			return;
		}
	}
}


// The last files opened, newest first, as paths one to a line.
void
MainWindow::_AddRecent(const entry_ref& ref)
{
	BPath path(&ref);
	if (path.InitCheck() != B_OK)
		return;

	std::vector<std::string> paths;
	paths.push_back(path.Path());
	BString saved = Settings::GetString("recent");
	size_t start = 0;
	std::string all = saved.String();
	while (start < all.size() && paths.size() < kRecentFiles) {
		size_t end = all.find('\n', start);
		if (end == std::string::npos)
			end = all.size();
		std::string line = all.substr(start, end - start);
		if (!line.empty() && line != paths[0])
			paths.push_back(line);
		start = end + 1;
	}

	std::string joined;
	for (size_t i = 0; i < paths.size(); i++)
		joined += (i > 0 ? "\n" : "") + paths[i];
	Settings::SetString("recent", joined.c_str());
}


void
MainWindow::_FillRecentMenu()
{
	while (fRecentMenu->CountItems() > 0)
		delete fRecentMenu->RemoveItem(static_cast<int32>(0));

	std::string all = Settings::GetString("recent").String();
	size_t start = 0;
	while (start < all.size()) {
		size_t end = all.find('\n', start);
		if (end == std::string::npos)
			end = all.size();
		std::string line = all.substr(start, end - start);
		start = end + 1;

		entry_ref ref;
		if (line.empty() || get_ref_for_path(line.c_str(), &ref) != B_OK
			|| !BEntry(&ref).Exists()) {
			continue;
		}
		BMessage* open = new BMessage(MSG_OPEN_RECENT);
		open->AddRef("refs", &ref);
		fRecentMenu->AddItem(new BMenuItem(ref.name, open));
	}

	if (fRecentMenu->CountItems() == 0) {
		BMenuItem* none = new BMenuItem(B_TRANSLATE("No recent files"), NULL);
		none->SetEnabled(false);
		fRecentMenu->AddItem(none);
		return;
	}
	fRecentMenu->AddSeparatorItem();
	fRecentMenu->AddItem(new BMenuItem(B_TRANSLATE("Clear list"),
		new BMessage(MSG_CLEAR_RECENT)));
}


// The next and previous tab stay; the open files follow them.
void
MainWindow::_FillWindowMenu()
{
	while (fWindowMenu->CountItems() > 2)
		delete fWindowMenu->RemoveItem(2);

	int32 count = fTabView->CountTabs();
	if (count > 0)
		fWindowMenu->AddSeparatorItem();
	for (int32 i = 0; i < count; i++) {
		const EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor == NULL)
			continue;
		BMessage* select = new BMessage(MSG_SELECT_TAB);
		select->AddInt32("tab", i);
		BMenuItem* item = new BMenuItem(editor->Ref().name, select);
		item->SetMarked(i == fTabView->Selection());
		fWindowMenu->AddItem(item);
	}
}


void
MainWindow::_SelectTabBy(int32 step)
{
	int32 count = fTabView->CountTabs();
	if (count < 2)
		return;
	fTabView->Select((fTabView->Selection() + step + count) % count);
}
