# Single files and folders

## Single files

**File ▸ Open files…** opens one file or several, each in its own tab. Files can
also be opened from Tracker with **Open with…**, or named on the command line.

## Folders

**File ▸ Open folder…** shows a folder as a tree in the sidebar. Double-click a
file to open it. Folders are read when you expand them, and the tree follows
changes on disk.

![A folder in the sidebar, with an icon for each kind of file](images/folder.png)

| To | Do |
|---|---|
| Show or hide the sidebar | View ▸ Sidebar (Alt+0) |
| Show hidden (dot) files | View ▸ Show hidden files |

Inkwell does not remember the last folder after quitting.

## Tabs

- Close a tab with its ×, a middle click, or Alt+W. Inkwell asks before closing
  unsaved changes.
- A file is only open once. Opening it again, also through a link, shows its tab.
- If another program changes an open file, selecting its tab or returning to the
  window asks whether to load it from the disk. **No** keeps your text and marks
  it as unsaved.
- Saving does not first check whether the file changed on disk.

## Binary files

Pictures, programs and other files that are not text bring up a warning. **Open
anyway** shows them read-only. **View ▸ Warn before opening binary files**
brings the warning back if you switched it off.

## How the type is found

The type comes from the name. If the name says nothing, Inkwell uses the file's
`BEOS:TYPE` attribute, or the `#!` line of a script without an extension.
Capital and small letters in names are treated alike.
