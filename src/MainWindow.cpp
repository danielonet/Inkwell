/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */

#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <Entry.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Mime.h>
#include <Path.h>
#include <Roster.h>
#include <ScrollView.h>
#include <String.h>
#include <TabView.h>

#include <ctype.h>
#include <stdlib.h>

#include "EditorView.h"
#include "Icons.h"
#include "MarkdownView.h"
#include "Settings.h"
#include "SidebarView.h"
#include "SpellService.h"
#include "Theme.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MainWindow"


enum {
	MSG_OPEN_FOLDER		= 'opfd',
	MSG_FOLDER_CHOSEN	= 'fdch',
	MSG_OPEN_ITEM		= 'opit',
	MSG_SAVE			= 'save',
	MSG_CLOSE_TAB		= 'clst',
	MSG_OPEN_FILES		= 'opfl',
	MSG_SET_VIEW_MODE	= 'vmod',
	MSG_TOGGLE_SIDEBAR	= 'tgsb',
	MSG_TAB_SELECTED	= 'tbsl',
	MSG_SET_THEME		= 'sthm',
	MSG_BOLD			= 'bold',
	MSG_ITALIC			= 'ital',
	MSG_UNDERLINE		= 'undl',
	MSG_BIGGER			= 'bigr',
	MSG_SMALLER			= 'smlr',
	MSG_TOGGLE_SPELL	= 'tgsp',
	MSG_SET_LANGUAGE	= 'stlg'
};


static const char* kViewModeIds[3] = {"editor", "split", "preview"};


static ViewMode
LoadViewMode()
{
	BString id = Settings::GetString("markdown_view");
	for (int i = 0; i < 3; i++) {
		if (id == kViewModeIds[i])
			return (ViewMode)i;
	}
	return VIEW_SPLIT;
}


static BMessage*
ViewModeMessage(ViewMode mode)
{
	BMessage* message = new BMessage(MSG_SET_VIEW_MODE);
	message->AddInt32("mode", mode);
	return message;
}


// A small icon-only button; the tooltip says what it does.
static BButton*
ToggleButton(const char* name, ToolbarIcon icon, const char* toolTip,
	BMessage* message)
{
	BButton* button = new BButton(name, "", message);
	button->SetBehavior(BButton::B_TOGGLE_BEHAVIOR);
	button->SetFlat(true);
	button->SetToolTip(toolTip);

	float iconSize = be_control_look->ComposeIconSize(B_MINI_ICON).Width() + 1;
	BBitmap* bitmap = CreateToolbarIcon(icon, iconSize);
	if (bitmap != NULL) {
		button->SetIcon(bitmap,
			B_CREATE_ACTIVE_ICON_BITMAP | B_CREATE_DISABLED_ICON_BITMAPS);
		delete bitmap;
	}

	float side = iconSize + 10;
	button->SetExplicitSize(BSize(side, side));
	return button;
}


namespace {

// BTabView does not report tab changes; the view buttons need to follow them.
class DocumentTabView : public BTabView {
public:
	DocumentTabView()
		:
		BTabView("tabs", B_WIDTH_FROM_LABEL)
	{
	}

	virtual void Select(int32 tab)
	{
		BTabView::Select(tab);
		if (Window() != NULL)
			Window()->PostMessage(MSG_TAB_SELECTED);
	}
};

}	// namespace


MainWindow::MainWindow()
	:
	BWindow(BRect(100, 100, 1000, 700), B_TRANSLATE_SYSTEM_NAME("Inkwell"),
		B_TITLED_WINDOW, B_AUTO_UPDATE_SIZE_LIMITS),
	fMenuBar(NULL),
	fSidebar(NULL),
	fTabView(NULL),
	fSidebarScroll(NULL),
	fSidebarItem(NULL),
	fSidebarButton(NULL),
	fSidebarShown(true),
	fPreferredMode(LoadViewMode()),
	fThemeMenu(NULL),
	fFormatMenu(NULL),
	fSpellItem(NULL),
	fLanguageMenu(NULL),
	fThemeIndex(ThemeIndexForId(Settings::LoadTheme().String())),
	fFilePanel(NULL),
	fFolderPanel(NULL)
{
	fMenuBar = _BuildMenuBar();

	fSidebar = new SidebarView("sidebar");
	fSidebar->SetInvocationMessage(new BMessage(MSG_OPEN_ITEM));
	fSidebar->SetTarget(this);

	fSidebarScroll = new BScrollView("sidebar scroll", fSidebar,
		B_WILL_DRAW | B_FRAME_EVENTS, false, true, B_FANCY_BORDER);

	fTabView = new DocumentTabView();

	fSidebarButton = ToggleButton("sidebar button", ICON_SIDEBAR,
		B_TRANSLATE("Show or hide the sidebar (Alt+0)"),
		new BMessage(MSG_TOGGLE_SIDEBAR));
	fModeButtons[VIEW_EDITOR] = ToggleButton("editor button", ICON_EDITOR,
		B_TRANSLATE("Editor only (Alt+1)"), ViewModeMessage(VIEW_EDITOR));
	fModeButtons[VIEW_SPLIT] = ToggleButton("split button", ICON_SPLIT,
		B_TRANSLATE("Editor and preview (Alt+2)"), ViewModeMessage(VIEW_SPLIT));
	fModeButtons[VIEW_PREVIEW] = ToggleButton("preview button", ICON_PREVIEW,
		B_TRANSLATE("Preview only (Alt+3)"), ViewModeMessage(VIEW_PREVIEW));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar)
		.AddGroup(B_HORIZONTAL, 0)
			.SetInsets(B_USE_SMALL_SPACING, 2, B_USE_SMALL_SPACING, 2)
			.Add(fSidebarButton)
			.AddGlue()
			.Add(fModeButtons[VIEW_EDITOR])
			.Add(fModeButtons[VIEW_SPLIT])
			.Add(fModeButtons[VIEW_PREVIEW])
		.End()
		.AddSplit(B_HORIZONTAL, 0)
			.Add(fSidebarScroll, 1)
			.Add(fTabView, 3)
		.End();

	BMessenger target(this);
	fFilePanel = new BFilePanel(B_OPEN_PANEL, &target, NULL, B_FILE_NODE,
		true, new BMessage(B_REFS_RECEIVED));
	fFolderPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL,
		B_DIRECTORY_NODE, false, new BMessage(MSG_FOLDER_CHOSEN));

	_SetSidebarShown(Settings::GetBool("sidebar", true));
	_UpdateViewControls();
}


MainWindow::~MainWindow()
{
	delete fFilePanel;
	delete fFolderPanel;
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
			FileItem* item = fSidebar->SelectedItem();
			if (item != NULL && !item->IsDirectory())
				_OpenFile(item->Ref());
			break;
		}

		case MSG_SAVE:
			_SaveCurrent();
			break;

		case MSG_CLOSE_TAB:
			_CloseCurrentTab();
			break;

		case MSG_OPEN_FILES:
			fFilePanel->Show();
			break;

		case B_REFS_RECEIVED:
			_OpenRefs(message);
			break;

		case MSG_SET_VIEW_MODE:
		{
			int32 mode;
			if (message->FindInt32("mode", &mode) == B_OK
				&& mode >= VIEW_EDITOR && mode <= VIEW_PREVIEW) {
				_SetViewMode((ViewMode)mode);
			}
			break;
		}

		case MSG_TOGGLE_SIDEBAR:
			_SetSidebarShown(!fSidebarShown);
			Settings::SetBool("sidebar", fSidebarShown);
			break;

		case MSG_TAB_SELECTED:
		{
			_UpdateViewControls();
			EditorView* editor = _CurrentEditor();
			if (editor != NULL)
				editor->FocusVisiblePane();
			break;
		}

		case MSG_SET_THEME:
		{
			int32 index;
			if (message->FindInt32("index", &index) == B_OK)
				_SetTheme((int)index);
			break;
		}

		case MSG_BOLD:
		case MSG_ITALIC:
		case MSG_UNDERLINE:
		case MSG_BIGGER:
		case MSG_SMALLER:
		{
			EditorView* editor = _CurrentEditor();
			if (editor == NULL || !editor->IsRtf())
				break;
			if (message->what == MSG_BOLD)
				editor->TextView()->ToggleFace(B_BOLD_FACE);
			else if (message->what == MSG_ITALIC)
				editor->TextView()->ToggleFace(B_ITALIC_FACE);
			else if (message->what == MSG_UNDERLINE)
				editor->TextView()->ToggleFace(B_UNDERSCORE_FACE);
			else
				editor->TextView()->ChangeSize(message->what == MSG_BIGGER
					? 1.0f : -1.0f);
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
		if (editor == NULL || !editor->IsModified())
			continue;

		fTabView->Select(i);
		if (!_ConfirmClose(editor))
			return false;
	}

	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


// Some menu items only apply to certain kinds of file.
void
MainWindow::MenusBeginning()
{
	BWindow::MenusBeginning();

	EditorView* editor = _CurrentEditor();
	bool rtf = editor != NULL && editor->IsRtf();
	for (int32 i = 0; i < fFormatMenu->CountItems(); i++)
		fFormatMenu->ItemAt(i)->SetEnabled(rtf);

	for (int32 i = 0; i < fThemeMenu->CountItems(); i++)
		fThemeMenu->ItemAt(i)->SetMarked(i == fThemeIndex);

	SpellService& spelling = SpellService::Instance();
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


static const char*
_ThemeLabel(int index)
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
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Open files" B_UTF8_ELLIPSIS),
		new BMessage(MSG_OPEN_FILES), 'O'));
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Open folder" B_UTF8_ELLIPSIS),
		new BMessage(MSG_OPEN_FOLDER), 'O', B_SHIFT_KEY));
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Save"),
		new BMessage(MSG_SAVE), 'S'));
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Close tab"),
		new BMessage(MSG_CLOSE_TAB), 'W'));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new BMenuItem(B_TRANSLATE("Quit"),
		new BMessage(B_QUIT_REQUESTED), 'Q'));
	bar->AddItem(fileMenu);

	BMenu* viewMenu = new BMenu(B_TRANSLATE("View"));
	fSidebarItem = new BMenuItem(B_TRANSLATE("Sidebar"),
		new BMessage(MSG_TOGGLE_SIDEBAR), '0');
	viewMenu->AddItem(fSidebarItem);
	viewMenu->AddSeparatorItem();
	fModeItems[VIEW_EDITOR] = new BMenuItem(B_TRANSLATE("Editor only"),
		ViewModeMessage(VIEW_EDITOR), '1');
	fModeItems[VIEW_SPLIT] = new BMenuItem(B_TRANSLATE("Editor and preview"),
		ViewModeMessage(VIEW_SPLIT), '2');
	fModeItems[VIEW_PREVIEW] = new BMenuItem(B_TRANSLATE("Preview only"),
		ViewModeMessage(VIEW_PREVIEW), '3');
	for (int i = 0; i < 3; i++)
		viewMenu->AddItem(fModeItems[i]);
	viewMenu->AddSeparatorItem();

	fThemeMenu = new BMenu(B_TRANSLATE("Theme"));
	for (int i = 0; i < ThemeCount(); i++) {
		BMessage* message = new BMessage(MSG_SET_THEME);
		message->AddInt32("index", i);
		fThemeMenu->AddItem(new BMenuItem(_ThemeLabel(i), message));
	}
	viewMenu->AddItem(fThemeMenu);
	bar->AddItem(viewMenu);

	// Only enabled while a rich text (.rtf) tab is in front.
	fFormatMenu = new BMenu(B_TRANSLATE("Format"));
	fFormatMenu->AddItem(new BMenuItem(B_TRANSLATE("Bold"),
		new BMessage(MSG_BOLD), 'B'));
	fFormatMenu->AddItem(new BMenuItem(B_TRANSLATE("Italic"),
		new BMessage(MSG_ITALIC), 'I'));
	fFormatMenu->AddItem(new BMenuItem(B_TRANSLATE("Underline"),
		new BMessage(MSG_UNDERLINE), 'U'));
	fFormatMenu->AddSeparatorItem();
	fFormatMenu->AddItem(new BMenuItem(B_TRANSLATE("Bigger"),
		new BMessage(MSG_BIGGER), '+'));
	fFormatMenu->AddItem(new BMenuItem(B_TRANSLATE("Smaller"),
		new BMessage(MSG_SMALLER), '-'));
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

	return bar;
}


void
MainWindow::_OpenFile(const entry_ref& ref)
{
	// Already open? Just switch to it.
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor = dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor != NULL && editor->Ref() == ref) {
			fTabView->Select(i);
			return;
		}
	}

	EditorView* editor = new EditorView(ref);
	editor->ApplyTheme(ThemeAt(fThemeIndex));	// before Load: sets text color
	status_t status = editor->Load();
	if (status != B_OK) {
		delete editor;
		BAlert* alert = new BAlert(B_TRANSLATE("Error"),
			B_TRANSLATE("Could not open the file."), B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->Go();
		return;
	}

	editor->TextView()->SetNotifyTarget(BMessenger(this));
	editor->SetMode(fPreferredMode);
	fTabView->AddTab(editor);
	fTabView->Select(fTabView->CountTabs() - 1);
}


// Files and folders from the open panel, Tracker or the command line.
void
MainWindow::_OpenRefs(const BMessage* message)
{
	entry_ref ref;
	for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
		BEntry entry(&ref, true);
		entry_ref target;
		if (entry.InitCheck() != B_OK || entry.GetRef(&target) != B_OK)
			continue;

		if (entry.IsDirectory())
			_SetFolder(target);
		else
			_OpenFile(target);
	}
}


void
MainWindow::_SetFolder(const entry_ref& folder)
{
	fSidebar->SetFolder(folder);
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


void
MainWindow::_SetSidebarShown(bool show)
{
	if (show != fSidebarShown) {
		fSidebarShown = show;
		if (show)
			fSidebarScroll->Show();
		else
			fSidebarScroll->Hide();
	}
	_UpdateViewControls();
}


// Keeps the buttons and View menu in step with the window.
void
MainWindow::_UpdateViewControls()
{
	fSidebarButton->SetValue(fSidebarShown ? B_CONTROL_ON : B_CONTROL_OFF);
	fSidebarItem->SetMarked(fSidebarShown);

	EditorView* editor = _CurrentEditor();
	bool markdown = editor != NULL && editor->IsMarkdown();
	for (int i = 0; i < 3; i++) {
		bool active = markdown && editor->Mode() == (ViewMode)i;
		fModeButtons[i]->SetEnabled(markdown);
		fModeButtons[i]->SetValue(active ? B_CONTROL_ON : B_CONTROL_OFF);
		fModeItems[i]->SetEnabled(markdown);
		fModeItems[i]->SetMarked(active);
	}
}


void
MainWindow::_SaveCurrent()
{
	EditorView* editor = _CurrentEditor();
	if (editor == NULL)
		return;

	if (editor->Save() != B_OK) {
		BAlert* alert = new BAlert(B_TRANSLATE("Error"),
			B_TRANSLATE("Could not save the file."), B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->Go();
	}
}


void
MainWindow::_CloseCurrentTab()
{
	int32 selection = fTabView->Selection();
	if (selection < 0)
		return;

	EditorView* editor = _CurrentEditor();
	if (editor != NULL && !_ConfirmClose(editor))
		return;

	// The caller owns the removed tab; deleting it also deletes its view.
	BTab* tab = fTabView->RemoveTab(selection);
	delete tab;
	_UpdateViewControls();
}


EditorView*
MainWindow::_CurrentEditor() const
{
	int32 selection = fTabView->Selection();
	if (selection < 0)
		return NULL;
	return dynamic_cast<EditorView*>(fTabView->TabAt(selection)->View());
}


// Asks what to do with unsaved changes. Returns false if closing should be
// aborted (user cancelled, or saving failed).
bool
MainWindow::_ConfirmClose(EditorView* editor)
{
	if (!editor->IsModified())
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
		EditorView* editor = dynamic_cast<EditorView*>(tab->View());
		if (editor == NULL)
			continue;

		BString label;
		if (editor->IsModified())
			label << B_UTF8_BULLET << " ";
		label << editor->Ref().name;
		tab->SetLabel(label.String());
	}
	fTabView->Invalidate();
}


void
MainWindow::_SetTheme(int index)
{
	if (index < 0 || index >= ThemeCount())
		return;

	fThemeIndex = index;
	Theme theme = ThemeAt(index);
	for (int32 i = 0; i < fTabView->CountTabs(); i++) {
		EditorView* editor
			= dynamic_cast<EditorView*>(fTabView->TabAt(i)->View());
		if (editor != NULL)
			editor->ApplyTheme(theme);
	}
	Settings::SaveTheme(theme.id);
}


static BString
DecodePercent(const BString& in)
{
	BString out;
	for (int32 i = 0; i < in.Length(); i++) {
		if (in[i] == '%' && i + 2 < in.Length() && isxdigit(in[i + 1])
			&& isxdigit(in[i + 2])) {
			char hex[3] = {in[i + 1], in[i + 2], 0};
			out << (char)strtol(hex, NULL, 16);
			i += 2;
		} else
			out << in[i];
	}
	return out;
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
		if (!isalnum((unsigned char)link[i]) && link[i] != '+'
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
		EditorView* editor = _CurrentEditor();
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
