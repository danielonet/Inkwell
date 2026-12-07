# Plain text

Text files open in the editor with word wrap and spell checking.

## Supported

Undo, redo, cut, copy and paste; find and replace; zoom; marks for tabs, spaces and
line breaks; spelling in `.txt`, `.text` and `.rst` files and in
text files without a telling name; the **Indent with tabs** and **Indent with
spaces** commands on the tab's right-click menu; line numbers and **Go to line**; the status bar with the counts
of lines, words and characters, the encoding and the line endings.

## The toolbar

![A source file with the toolbar](images/toolbar.png)

Every file except rich text has a toolbar under the menus. Rest the pointer on a
button for its name. From the left:

| Buttons | What they do |
|---|---|
| Undo, Redo | Take back a change, or bring it back |
| Find, Find next | Open the find window, and go to the next match |
| A+, A−, the percent | Make the text bigger or smaller; the percent button returns to 100% |
| Cut, Copy, Paste | As in the Edit menu |
| →· and ¶ | Show tabs and spaces, and show line breaks |
| The wrapped line | Word wrap on or off |
| The printer | Print |

Hide the bar with **View ▸ Toolbar**. Every button is also in a menu.

## Find and replace

**Edit ▸ Find and replace…** (Alt+F) opens a small window that stays beside the
text. It starts with the selected text, if it is on one line. **Next** and
**Previous** select the next match and wrap around at the end of the file, which the window
says. **Replace** changes the selected match and goes on to the next; **Replace all**
changes every match as one step that **Undo** takes back. **Match case** is off at first.
Alt+Shift+F and Alt+Shift+Option+F find the next and the previous match without the window.

![The find window beside a source file](images/find.png)

The search is for plain text, not patterns. Without **Match case** only the letters A to
Z are treated alike. It is not offered for rich text or big files.

## Zoom, tabs and line breaks

**View ▸ Zoom in**, **Zoom out** and **Normal size**, or the buttons, change the text
size in steps from 50% to 400%, in every tab, the line numbers and a Markdown preview
too. **View ▸ Show tabs and spaces** marks each tab with → and each space with ·;
**View ▸ Show line breaks** puts ¶ at the end of a line, and ← for a CR in a file with
Windows or old Mac line endings. The marks are only drawn; they are not in the text. The
choices are remembered.

## Not supported

Choosing another character encoding: files are read as UTF-8.

## Word wrap

Lines wrap at the window's edge at first. Switch **View ▸ Word wrap** (or its button) off and long
lines run on, with a scroll bar below the text to move along them. It applies to every tab and
is remembered.

## Printing

**File ▸ Print…** (Alt+P) prints the text of the tab in front: the characters, not the colors, in
a 10-point fixed font, wrapped to the page, with a margin of at least half an inch. A Markdown file
prints as its source. **File ▸ Page setup…** asks for the paper and margins.

Inkwell uses the printers set up in Haiku. If there is none, Haiku offers to add one. To make a
PDF, add a printer of type **PDF Writer** connected to **Print To File** in the Printers
preferences, make it the default and print to it: you are asked for the file's name. Rich text and
big files cannot be printed. Symbols that the PDF's font does not have, such as ▸, may be missing.
