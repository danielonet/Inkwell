/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef SIDEBAR_VIEW_H
#define SIDEBAR_VIEW_H


#include <set>
#include <string>

#include <Entry.h>
#include <ListItem.h>
#include <OutlineListView.h>

#include "FileType.h"
#include "Theme.h"

class BMessageRunner;


// Sent to the window on a right click, with the clicked row selected and "where", the
// place on the screen, so that the window can show a menu there.
enum {
	MSG_SIDEBAR_MENU	= 'sdmn'
};


/*! A row drawn in the colors of the sidebar's theme. */
class SidebarItem : public BStringItem {
public:
	explicit					SidebarItem(const char* text,
									uint32 outlineLevel = 0,
									bool expanded = true);

	virtual	void				DrawItem(BView* owner, BRect frame,
									bool complete = false);

protected:
			void				DrawRow(BView* owner, BRect frame,
									bool complete, float indent);
};


/*! A file or folder of the tree. */
class FileItem : public SidebarItem {
public:
								FileItem(const entry_ref& ref, bool isDirectory,
									bool expanded = false);

	virtual	void				DrawItem(BView* owner, BRect frame,
									bool complete = false) override;
	virtual	void				Update(BView* owner, const BFont* font);

			const entry_ref&	Ref() const { return fRef; }
			bool				IsDirectory() const { return fIsDirectory; }

	/*! Whether a folder's contents have been read. */
			bool				IsLoaded() const { return fLoaded; }
			void				SetLoaded(bool loaded) { fLoaded = loaded; }

private:
			entry_ref			fRef;
			bool				fIsDirectory;
			bool				fLoaded;
			FileType			fType;		// chooses a file's icon
};


/*! The folder tree; folders are read when first expanded and follow the disk. */
class SidebarView : public BOutlineListView {
public:
	explicit					SidebarView(const char* name);
	virtual						~SidebarView();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);

			void				SetFolder(const entry_ref& folder);
	/*! Files and folders whose names start with a dot. */
			void				SetShowHidden(bool show);
			FileItem*			SelectedItem() const;
	/*! The folder shown at the top of the tree, or NULL when none is open. */
			FileItem*			RootItem() const;

			void				ApplyTheme(const Theme& theme);
			const Theme&		CurrentTheme() const { return fTheme; }

protected:
	virtual	void				DrawLatch(BRect itemRect, int32 level,
									bool collapsed, bool highlighted,
									bool misTracked);

private:
			void				_Rebuild();
			void				_Refresh();
			void				_ScheduleRefresh();
			void				_Clear();
			void				_LoadChildren(FileItem* directory);
			void				_LoadExpanded();
			void				_AddDirectory(FileItem* parent);

private:
			entry_ref			fRoot;
			bool				fShowHidden;
			std::set<std::string> fExpandedPaths;
			BMessageRunner*		fRefreshRunner;
			Theme				fTheme;
};


#endif	// SIDEBAR_VIEW_H
