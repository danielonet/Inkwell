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
| Show or hide the status bar | View ▸ Status bar |

Inkwell does not remember the last folder after quitting.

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
  unsaved changes.
- A file is only open once. Opening it again, also through a link, shows its tab.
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

![Many tabs: arrows at the ends of the tab row, and gray names for tabs that are out of memory](images/many-tabs.png)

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
