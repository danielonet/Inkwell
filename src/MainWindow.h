/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H


#include <string>
#include <vector>

#include <String.h>
#include <Window.h>

#include "EditorView.h"

class BFilePanel;
class EditBar;
class FindWindow;
class BMenu;
class BMenuBar;
class BMenuItem;
class BMessageRunner;
class BScrollView;
class BStringView;
class BTabView;
class SidebarView;


/*! The main window: menus, the file sidebar and the tabs. */
class MainWindow : public BWindow {
public:
								MainWindow();
	virtual						~MainWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();
	virtual	void				MenusBeginning();
	virtual	void				WindowActivated(bool active);

private:
			BMenuBar*			_BuildMenuBar();
			void				_OpenFile(const entry_ref& ref,
									bool unsupportedAccepted = false,
									bool reading = false);
			void				_OpenRefs(const BMessage* message);
			void				_SetFolder(const entry_ref& folder);
			void				_CreateFile(const BMessage* message);
			void				_ShowNewFilePanel(const BMessage* message);
			bool				_DefaultFolder(entry_ref* folder) const;
			bool				_SelectedFolder(entry_ref* folder) const;
			void				_ShowSaveAsPanel();
			void				_SaveAs(const BMessage* message);
			void				_AskNewFolder(const BMessage* message);
			void				_MakeFolder(const BMessage* message);
			void				_AskRename(const entry_ref& ref);
			void				_RenameTo(const BMessage* message);
			void				_AskDelete(const entry_ref& ref);
			void				_ShowSidebarMenu(BPoint where);
			void				_UpdateEditBar();
			void				_SetZoom(int percent);
			void				_ApplyViewSettings(EditorView* editor);
			void				_ShowFind();
			void				_FindAction(const BMessage* message);
			void				_FindStatus(const char* text);
			void				_Print(bool setupOnly);
			void				_Revert();
			void				_CloseAllTabs();
			void				_SaveAll();
			void				_AddRecent(const entry_ref& ref);
			void				_FillRecentMenu();
			void				_FillWindowMenu();
			void				_SelectTabBy(int32 step);
			void				_TabsInside(const entry_ref& item, std::vector<int32>* tabs,
									bool* modified) const;
			void				_SetViewMode(ViewMode mode);
			void				_TogglePane(bool editorPane);
			void				_SetSidebarShown(bool show);
			void				_SetReading(bool reading);
			void				_ApplyReading();
			void				_UpdateViewControls();
			void				_UpdateStatusBar();
			void				_ScheduleStatusBar();
			void				_ShowStatusBar(bool show);
			void				_AskLine();
			void				_SaveCurrent();
			void				_CheckDisk();
			BMenu*				_BuildHelpMenu();
			void				_OpenHelp(const char* page);
			void				_OpenSamples();
			BString				_DocumentFacts() const;
			void				_CloseTab(int32 index, bool force = false);
			void				_ShowTabMenu(int32 index, BPoint where);
			void				_Tidy(int32 index, uint32 command,
									int32 layout);
			EditorView*			_CurrentEditor() const;
			bool				_ConfirmClose(EditorView* editor);
			void				_OpenLink(const char* url);
			void				_SetTheme(int32 index);
			void				_RefreshSpelling();
			void				_UpdateTabLabels();
			void				_ShowTabList(BPoint where);
			void				_EnforceMemoryBudget();

private:
			BMenuBar*			fMenuBar;
			SidebarView*		fSidebar;
			BTabView*			fTabView;
			BScrollView*		fSidebarScroll;
			BMenuItem*			fSidebarItem;
			BMenuItem*			fStatusItem;
			BMenuItem*			fNumbersItem;
			BMenuItem*			fGoToLineItem;
			BMenuItem*			fNewFolderItem;
			BMenuItem*			fSaveAsItem;
			BMenuItem*			fRevertItem;
			BMenuItem*			fSaveAllItem;
			BMenuItem*			fCloseAllItem;
			BMenu*				fRecentMenu;
			BMenu*				fWindowMenu;
			BMenuItem*			fUndoItem;
			BMenuItem*			fCutItem;
			BMenuItem*			fPasteItem;
			BMenuItem*			fDeleteItem;
			BMenuItem*			fFindItem;
			BMenuItem*			fFindNextItem;
			BMenuItem*			fFindPreviousItem;
			BMenuItem*			fToolbarItem;
			BMenuItem*			fZoomInItem;
			BMenuItem*			fZoomOutItem;
			BMenuItem*			fZoomResetItem;
			BMenuItem*			fSpacesItem;
			BMenuItem*			fBreaksItem;
			BMenuItem*			fWrapItem;
			BMenuItem*			fPrintItem;
			BMenuItem*			fPageSetupItem;
			BMessage*			fPrintSettings;
			bool				fWordWrap;
			EditBar*			fEditBar;
			BMessageRunner*		fBarRunner;
			FindWindow*			fFindWindow;
			std::string			fFindText;
			bool				fFindCase;
			int					fZoom;
			bool				fShowSpaces;
			bool				fShowBreaks;
			BMenuItem*			fRenameFileItem;
			BMenuItem*			fDeleteFileItem;
			BMenuItem*			fRenameFolderItem;
			BMenuItem*			fDeleteFolderItem;
			BView*				fStatusPane;
			bool				fStatusShown;
			BStringView*		fStatusBar;
			BMessageRunner*		fStatusRunner;
			BMenuItem*			fHiddenItem;	// dot files in the sidebar
			BMenuItem*			fWarnItem;		// before opening binary files
			BMenuItem*			fSyntaxItem;	// code colors
			BMenuItem*			fEditorItem;
			BMenuItem*			fPreviewItem;
			BMenuItem*			fReadingItem;
			bool				fSidebarShown;
			BMenuItem*			fWebImagesItem;
			bool				fWebImages;		// https pictures in previews
			ViewMode			fPreferredMode;	// for newly opened files
			BMenu*				fThemeMenu;
			BMenu*				fFormatMenu;
			BMenuItem*			fRedoItem;
			BMenuItem*			fSpellItem;
			BMenuItem*			fTypeHelpItem;	// "Help for ... files"
			BMenu*				fLanguageMenu;
			int32					fThemeIndex;
			BFilePanel*			fFilePanel;
			BFilePanel*			fFolderPanel;
			BFilePanel*			fNewFilePanel;
			BFilePanel*			fSaveAsPanel;
			uint64				fShownCount;	// tabs shown so far, to tell which was shown last
			bool				fBudgetWarned;
};


#endif	// MAIN_WINDOW_H
