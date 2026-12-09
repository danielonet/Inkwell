# Single files and folders

## Single files

**File ▸ New file…** (Alt+N) asks for a folder and a name, makes an empty file and
opens it in a tab. The panel starts in the folder selected in the sidebar or, without
a selection, in the folder of the current tab. The type of the file follows its name,
so name it `notes.md` for Markdown or `main.py` for Python. If the file already
exists, it is opened and left as it is. The new file shows up in the sidebar.

**File ▸ Save as…** (Alt+Shift+S) writes the text of the current tab, with its unsaved
changes, to a file you name, and shows that file in the tab. The old file stays as it was
on the disk. If the new file is open in another tab, close that tab first. It is not
offered for read-only files, which includes big files.

**File ▸ Save all** (Alt+Option+S) saves every tab with unsaved changes. **File ▸ Revert to
saved** loads the tab's file from the disk again and drops unsaved changes, after asking.

**File ▸ Open recent** lists the last 10 files you opened, newest first; **Clear list** empties
it. Files that are gone are left out.

**File ▸ Rename file…** renames the file of the current tab. A file with unsaved
changes must be saved first. Its tab is opened again under the new name, which also
changes how it is shown if the ending changed. Inkwell never replaces another file:
a name that is taken is refused.

**File ▸ Delete file…** moves the file of the current tab to the Trash, after asking,
and closes the tab. Nothing is deleted for good: use **Put Back** in the Trash to
restore it.

**File ▸ Open files…** opens one file or several, each in its own tab. Files can
also be opened from Tracker with **Open with…**, or named on the command line.
Markdown and rich text files opened from Tracker are shown in reading mode,
without the sidebar and the bars; see [Markdown](markdown.html) and
[Rich text](rich-text.html). **File ▸ Open folder…** leaves reading mode.

## Folders

**File ▸ Open folder…** shows a folder as a tree in the sidebar. Double-click a
file to open it. Folders are read when you expand them, and the tree follows
changes on disk.

![A folder in the sidebar, with an icon for each kind of file](images/folder.png)

| To | Do |
|---|---|
| Show or hide the sidebar | View ▸ Sidebar (Alt+0) |
| Show hidden (dot) files | View ▸ Show hidden files |
| Show or hide the status bar | View ▸ Status bar |

Inkwell does not remember the last folder after quitting.

### Making, renaming and deleting folders

Right-click a file or folder in the sidebar for **New file…**, **New folder…**,
**Rename…** and **Delete…**. New files and folders go in the folder you clicked, or
next to the file you clicked. A right click on empty space works on the folder at the
top, which itself cannot be renamed or deleted here.

![The sidebar's right-click menu](images/sidebar-menu.png)

The **File** menu has the same for folders, which act on the folder selected in the
sidebar: **New folder…** (Alt+Shift+N), **Rename folder…** and **Delete folder…**.
Deleting a folder moves it, with everything in it, to the Trash. The tabs of the files
inside are closed, and unsaved changes in them are lost, which the question says.
Renaming a folder leaves open tabs as they are.

## Line numbers and Go to line

Text files show line numbers on the left. A line that wraps is numbered once.
Hide them with **View ▸ Line numbers**. Rich text has none.

To jump to a line, choose **Edit ▸ Go to line…** (Alt+G), or the same command in
the tab's right-click menu or in the menu you get by right-clicking the text.
Type a number; a number past the end goes to the last line.

## The status bar

The bar at the bottom of the window tells about the file in front:

| Part | Means |
|---|---|
| Type | The kind of file, as chosen by its name, `BEOS:TYPE` attribute or `#!` line |
| Size | The text's size in bytes, KB or MB (the file's size, for rich text and big files) |
| Lines, words, characters | Characters count letters, digits, spaces and punctuation, not line breaks |
| Encoding | ASCII, UTF-8, UTF-8 with a byte order mark, or not valid UTF-8 |
| Line endings | LF, CRLF, CR or mixed; nothing if the text has no line break |
| Indentation | Tabs, or spaces (with the usual step), or mixed |
| Tab width | The width of a tab in characters |
| Colors | The language the syntax colors follow, or *Colors off* |

Hide or show the bar with **View ▸ Status bar**. For rich text only the type and
size are shown; for a big file also the lines and *Large file, read-only*. The bar in the picture on the [code and data page](code-and-data.html)
shows a CSV file. A tab is always 4 characters wide.

## Tabs

- Close a tab with its ×, a middle click, or Alt+W. Inkwell asks before closing
  unsaved changes. **File ▸ Close all tabs** (Alt+Shift+W) closes them all; saying
  Cancel to a question stops it.
- The **Window** menu lists the open files, with **Next tab** and **Previous tab**
  (Alt+Page Down, Alt+Page Up).
- A file is only open once. Opening it again, also through a link, shows its tab.
- Rest the pointer on a tab for two seconds to see the file's full path in a bubble.
- If another program changes an open file, selecting its tab or returning to the
  window asks whether to load it from the disk. **No** keeps your text and marks
  it as unsaved.
- Saving does not first check whether the file changed on disk.
- When the tabs do not fit the window, an arrow appears at each end of the tab
  row. Click one, or turn the mouse wheel over the tabs, to move them; a right
  click on an arrow lists every tab by name. Selecting a tab scrolls it into view.
- Inkwell keeps the text of all open files in memory, up to a budget of about
  128 MB (counting colors and each Markdown preview). Past it, the tabs shown
  longest ago are taken out of memory. Their names turn gray, and they are read
  again from the disk when you select them, at the same line. Undo history of a
  tab that was taken out is lost. A tab with unsaved changes, and the tab in
  front, are never taken out; if nothing else can go, Inkwell says so once.
  Rich text tabs stay in memory.

![Many tabs: arrows at the ends of the tab row](images/many-tabs.png)

## Big files

| Size | What happens |
|---|---|
| Up to 1 MB | The file opens in the editor, as always |
| Over 1 MB | It opens read-only in a viewer that reads only the lines on screen, so that opening is quick and memory stays small |
| 20 MB or more | A warning says such files are not supported. **Open anyway** opens it in the same viewer |

The viewer shows the lines without word wrap; a long line is cut. Scroll with
the scroll bar, the wheel, the arrow, Page Up, Page Down, Home and End keys.
Line numbers, **Go to line** (Alt+G) and the theme work as in the editor. Click a
line, or drag over several, and Alt+C copies them. The status bar counts lines as
Inkwell reads through the file (*Lines: 120,000+*) and stops adding the plus
when it has the whole file. There are no colors, spelling, preview or editing in
the viewer. If the file's size changes on the disk, Inkwell reads through it again.

![A 6 MB file in the viewer, at line 45000](images/big-file.png)

## Binary files

Pictures, programs and other files that are not text bring up a warning. **Open
anyway** shows them read-only. **View ▸ Warn before opening binary files**
brings the warning back if you switched it off.

## How the type is found

The type comes from the name. If the name says nothing, Inkwell uses the file's
`BEOS:TYPE` attribute, or the `#!` line of a script without an extension.
Capital and small letters in names are treated alike.
