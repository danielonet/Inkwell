# Limitations and troubleshooting

## Not in Inkwell

- Search with patterns (regular expressions), or in all files of a folder
- Printing rich text or big files, and printing the Markdown preview or colors
- Choosing a file's language, encoding or tab width by hand
- Opening PDF files, pictures or archives other than as read-only bytes
- Remembering the last folder and the open tabs
- Editing, colors or searching in files over 1 MB (they open in a read-only viewer)

## Troubleshooting

| Problem | Try |
|---|---|
| Inkwell is not under *Open with…* after an update | Start Inkwell once |
| Starting Inkwell again only brings the window to the front | That is intended: one copy runs at a time |
| No red squiggles | Check **Spelling ▸ Check spelling while typing** and that the file is prose |
| A file has the wrong colors | The type comes from the name; rename it (**File ▸ Rename file…**), or set its `BEOS:TYPE` attribute if the name says nothing |
| The `beos-type` samples have no colors | Their `BEOS:TYPE` attribute is missing; use the installed samples (Help ▸ Open sample files), or run `beos-type/set-beos-types.sh` in your copy |
| A dark theme looks half dark | Themes do not color menus, tabs or window frames |
| Find says *Not found* for a word that is there | **Match case** is on, or the word has other letters than A–Z that differ in size; a search is for plain text, not patterns |
| Print says there is no printer | Add one in the Printers preferences, such as *PDF Writer* with *Print To File*, and make it the default |
| The toolbar is gone | It is hidden for rich text, which has its own, with **View ▸ Toolbar** off, and in reading mode |
| No sidebar, toolbar or status bar, and the file cannot be changed | The tab is in reading mode, as Markdown and rich text files opened from Tracker are; click the pencil at the top right of the page, or **View ▸ Reading mode** (Alt+3) |
| A tab's name is gray | The file was taken out of memory to save space; selecting the tab reads it again |
| Not all tabs are visible | Use the arrows at the ends of the tab row, the mouse wheel over the tabs, or right-click an arrow for a list |
| A big file is read-only and has no colors | Files over 1 MB open in a viewer that reads only what is on screen; see *Big files* in [Files and folders](files-and-folders.html) |
| Rename says the name is taken, or the file has unsaved changes | Inkwell does not replace other files, and a file is renamed only when saved; choose another name, or save first |
| A deleted file is gone from the sidebar | It is in the Trash; use **Put Back** there |
| Quitting takes several seconds | This can happen with a Markdown file open |

## Where Inkwell keeps its files

| Path | Contents |
|---|---|
| `~/config/settings/Inkwell_settings` | Theme and view choices, spelling |
| `~/config/settings/Inkwell_dictionary` | Your own words |
| `~/config/cache/Inkwell/` | The web view's cache |
