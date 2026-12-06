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
| Size | The text's size in bytes, KB or MB (the file's size, for rich text) |
| Lines, words, characters | Characters count letters, digits, spaces and punctuation, not line breaks |
| Encoding | ASCII, UTF-8, UTF-8 with a byte order mark, or not valid UTF-8 |
| Line endings | LF, CRLF, CR or mixed; nothing if the text has no line break |
| Indentation | Tabs, or spaces (with the usual step), or mixed |
| Tab width | The width of a tab in characters |
| Colors | The language the syntax colors follow, or *Colors off* |

Hide or show the bar with **View ▸ Status bar**. For rich text only the type and
size are shown. The bar in the picture on the [code and data page](code-and-data.html)
shows a CSV file. A tab is always 4 characters wide.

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
