/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "SidebarView.h"

#include <math.h>
#include <strings.h>

#include <algorithm>
#include <vector>

#include <ControlLook.h>
#include <Directory.h>
#include <Message.h>
#include <MessageRunner.h>
#include <NodeMonitor.h>
#include <Path.h>
#include <Window.h>

#include "FileIcons.h"


static const bigtime_t kRefreshDelay = 300000;	// 0.3 s debounce

enum {
	MSG_REFRESH	= 'rfsh'
};


SidebarItem::SidebarItem(const char* text, uint32 outlineLevel, bool expanded)
	:
	BStringItem(text, outlineLevel, expanded)
{
}


// Like BStringItem::DrawItem, with the theme's colors instead of the system's
// list colors.
void
SidebarItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	DrawRow(owner, frame, complete, 0);
}


// Background and text, starting `indent` into the row.
void
SidebarItem::DrawRow(BView* owner, BRect frame, bool complete, float indent)
{
	SidebarView* sidebar = dynamic_cast<SidebarView*>(owner);
	if (sidebar == NULL || Text() == NULL) {
		BStringItem::DrawItem(owner, frame, complete);
		return;
	}

	const Theme& theme = sidebar->CurrentTheme();
	rgb_color lowColor = owner->LowColor();
	owner->SetLowColor(IsSelected() ? theme.listSelection
		: theme.listBackground);
	if (IsSelected() || complete)
		owner->FillRect(frame, B_SOLID_LOW);

	font_height height;
	owner->GetFontHeight(&height);
	float textHeight = ceilf(height.ascent) + ceilf(height.descent);
	float baseline = floorf(frame.top + (frame.Height() + 1 - textHeight) / 2)
		+ ceilf(height.ascent);

	owner->SetHighColor(IsSelected() ? theme.listSelectionText
		: theme.listText);
	owner->DrawString(Text(),
		BPoint(frame.left + indent + be_control_look->DefaultLabelSpacing(),
			baseline));
	owner->SetLowColor(lowColor);
}


FileItem::FileItem(const entry_ref& ref, bool isDirectory, bool expanded)
	:
	SidebarItem(ref.name, 0, expanded),
	fRef(ref),
	fIsDirectory(isDirectory),
	fLoaded(false),
	fType(FILE_UNKNOWN)
{
	if (!isDirectory)
		fType = FileIcons::TypeOf(ref);
}


// The icon goes before the name.
void
FileItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	float height = FileIcons::Height(owner);
	float width = FileIcons::Width(height);
	float spacing = be_control_look->DefaultLabelSpacing();
	DrawRow(owner, frame, complete, width + spacing);

	BRect icon;
	icon.left = floorf(frame.left + spacing / 2);
	icon.top = floorf(frame.top + (frame.Height() + 1 - height) / 2);
	icon.right = icon.left + width - 1;
	icon.bottom = icon.top + height - 1;
	if (fIsDirectory)
		FileIcons::DrawFolder(owner, icon, IsExpanded());
	else
		FileIcons::DrawFile(owner, icon, fType);
}


// Room for the icon, in height and in the width used for scrolling.
void
FileItem::Update(BView* owner, const BFont* font)
{
	SidebarItem::Update(owner, font);
	float height = FileIcons::Height(owner);
	if (Height() < height + 4)
		SetHeight(height + 4);
	SetWidth(Width() + FileIcons::Width(height)
		+ be_control_look->DefaultLabelSpacing());
}


namespace {

struct Entry {
	entry_ref	ref;
	bool		isDirectory;
};


// Folders first, then case-insensitive by name.
bool
CompareEntries(const Entry& a, const Entry& b)
{
	if (a.isDirectory != b.isDirectory)
		return a.isDirectory;
	return strcasecmp(a.ref.name, b.ref.name) < 0;
}


std::string
PathOf(const entry_ref& ref)
{
	BPath path(&ref);
	return path.InitCheck() == B_OK ? std::string(path.Path()) : std::string();
}


}	// namespace


SidebarView::SidebarView(const char* name)
	:
	BOutlineListView(name, B_SINGLE_SELECTION_LIST),
	fShowHidden(false),
	fRefreshRunner(NULL),
	fTheme(ThemeAt(THEME_SYSTEM))
{
}


SidebarView::~SidebarView()
{
	stop_watching(this);
	delete fRefreshRunner;
	_Clear();
}


void
SidebarView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case B_NODE_MONITOR:
			_ScheduleRefresh();
			break;

		case MSG_REFRESH:
			delete fRefreshRunner;
			fRefreshRunner = NULL;
			_Refresh();
			break;

		default:
			BOutlineListView::MessageReceived(message);
			break;
	}
}


// Expanding happens inside the base class; look for newly expanded, not yet
// loaded folders afterwards.
void
SidebarView::MouseDown(BPoint where)
{
	int32 buttons = 0;
	BMessage* current = Window() != NULL ? Window()->CurrentMessage() : NULL;
	if (current != NULL)
		current->FindInt32("buttons", &buttons);
	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		int32 index = IndexOf(where);
		if (index >= 0)
			Select(index);
		else
			DeselectAll();
		BMessage menu(MSG_SIDEBAR_MENU);
		menu.AddPoint("where", ConvertToScreen(where));
		Window()->PostMessage(&menu);
		return;
	}

	BOutlineListView::MouseDown(where);
	_LoadExpanded();
}


void
SidebarView::KeyDown(const char* bytes, int32 numBytes)
{
	BOutlineListView::KeyDown(bytes, numBytes);
	_LoadExpanded();
}


void
SidebarView::SetFolder(const entry_ref& folder)
{
	fRoot = folder;
	fExpandedPaths.clear();
	_Rebuild();
}


void
SidebarView::SetShowHidden(bool show)
{
	if (show == fShowHidden)
		return;
	fShowHidden = show;
	_Refresh();		// keeps open folders and the selection
}


FileItem*
SidebarView::SelectedItem() const
{
	int32 index = CurrentSelection();
	if (index < 0)
		return NULL;
	return dynamic_cast<FileItem*>(ItemAt(index));
}


FileItem*
SidebarView::RootItem() const
{
	return dynamic_cast<FileItem*>(ItemAt(0));
}


void
SidebarView::ApplyTheme(const Theme& theme)
{
	fTheme = theme;
	SetViewColor(theme.listBackground);
	SetLowColor(theme.listBackground);
	Invalidate();
}


// In case the list view picks up the system list colors again on attach.
void
SidebarView::AttachedToWindow()
{
	BOutlineListView::AttachedToWindow();
	SetViewColor(fTheme.listBackground);
	SetLowColor(fTheme.listBackground);
}


// The same arrow BOutlineListView draws, but shaded from the sidebar's own
// background (not the panel color) so it stays visible on dark themes.
void
SidebarView::DrawLatch(BRect itemRect, int32 level, bool collapsed,
	bool /*highlighted*/, bool /*misTracked*/)
{
	BRect latchRect(LatchRect(itemRect, level));
	rgb_color base = fTheme.listBackground;
	float tint = base.red + base.green + base.blue <= 128 * 3
		? B_LIGHTEN_2_TINT : B_DARKEN_4_TINT;
	be_control_look->DrawArrowShape(this, latchRect, itemRect, base,
		collapsed ? BControlLook::B_RIGHT_ARROW : BControlLook::B_DOWN_ARROW,
		0, tint);
}


void
SidebarView::_Rebuild()
{
	stop_watching(this);
	_Clear();

	if (fRoot.device < 0)
		return;

	FileItem* root = new FileItem(fRoot, true, true);
	AddItem(root);
	_LoadChildren(root);
}


// Rebuild after a disk change, remembering what the user had open.
void
SidebarView::_Refresh()
{
	std::string selected;
	const FileItem* current = SelectedItem();
	if (current != NULL)
		selected = PathOf(current->Ref());

	fExpandedPaths.clear();
	for (int32 i = 0; i < FullListCountItems(); i++) {
		FileItem* item = dynamic_cast<FileItem*>(FullListItemAt(i));
		if (item != NULL && item->IsDirectory() && item->IsExpanded())
			fExpandedPaths.insert(PathOf(item->Ref()));
	}

	_Rebuild();

	if (selected.empty())
		return;
	for (int32 i = 0; i < FullListCountItems(); i++) {
		FileItem* item = dynamic_cast<FileItem*>(FullListItemAt(i));
		if (item != NULL && PathOf(item->Ref()) == selected) {
			int32 visibleIndex = IndexOf(item);
			if (visibleIndex >= 0)
				Select(visibleIndex);
			break;
		}
	}
}


// A single operation (e.g. a copy) fires many events; wait until they stop.
void
SidebarView::_ScheduleRefresh()
{
	if (fRefreshRunner != NULL)
		return;

	BMessage refresh(MSG_REFRESH);
	fRefreshRunner = new BMessageRunner(BMessenger(this), &refresh,
		kRefreshDelay, 1);
	if (fRefreshRunner->InitCheck() != B_OK) {
		delete fRefreshRunner;
		fRefreshRunner = NULL;
	}
}


void
SidebarView::_Clear()
{
	// RemoveItem() on a parent drops its subitems from the list without
	// deleting them, so collect every item first and delete them all.
	std::vector<BListItem*> items;
	for (int32 i = 0; i < FullListCountItems(); i++)
		items.push_back(FullListItemAt(i));

	MakeEmpty();
	for (size_t i = 0; i < items.size(); i++)
		delete items[i];
}


// Reads a folder's contents from disk and starts watching it.
void
SidebarView::_LoadChildren(FileItem* directoryItem)
{
	if (directoryItem->IsLoaded())
		return;
	directoryItem->SetLoaded(true);

	// Drop the placeholder that made the folder expandable.
	for (;;) {
		BListItem* placeholder = ItemUnderAt(directoryItem, true, 0);
		if (placeholder == NULL)
			break;
		RemoveItem(placeholder);
		delete placeholder;
	}

	_AddDirectory(directoryItem);
}


// Load folders the user has just expanded.
void
SidebarView::_LoadExpanded()
{
	for (int32 i = 0; i < FullListCountItems(); i++) {
		FileItem* item = dynamic_cast<FileItem*>(FullListItemAt(i));
		if (item != NULL && item->IsDirectory() && item->IsExpanded()
			&& !item->IsLoaded()) {
			_LoadChildren(item);
		}
	}
}


void
SidebarView::_AddDirectory(FileItem* parent)
{
	BDirectory directory(&parent->Ref());
	if (directory.InitCheck() != B_OK)
		return;

	// Failing to watch (e.g. watch limit reached) only costs live updates.
	node_ref nodeRef;
	if (directory.GetNodeRef(&nodeRef) == B_OK)
		watch_node(&nodeRef, B_WATCH_DIRECTORY, this);

	std::vector<Entry> entries;
	entry_ref ref;
	while (directory.GetNextRef(&ref) == B_OK) {
		if (!fShowHidden && ref.name[0] == '.')
			continue;

		// Don't traverse symlinks: avoids loops in the tree.
		BEntry entry(&ref, false);
		Entry child;
		child.ref = ref;
		child.isDirectory = entry.IsDirectory();
		entries.push_back(child);
	}
	std::sort(entries.begin(), entries.end(), CompareEntries);

	// AddUnder() puts an item first among its siblings, so add the last first.
	for (size_t i = entries.size(); i-- > 0;) {
		bool expanded = entries[i].isDirectory
			&& fExpandedPaths.count(PathOf(entries[i].ref)) > 0;
		FileItem* item = new FileItem(entries[i].ref, entries[i].isDirectory,
			expanded);
		AddUnder(item, parent);

		if (!entries[i].isDirectory)
			continue;
		if (expanded)
			_LoadChildren(item);
		else
			AddUnder(new SidebarItem(B_UTF8_ELLIPSIS), item);
	}
}
