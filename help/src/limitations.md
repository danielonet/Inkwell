# Limitations and troubleshooting

## Not in Inkwell

- Search and replace, line numbers
- Choosing a file's language, encoding or tab width by hand
- Opening PDF files, pictures or archives other than as read-only bytes
- Remembering the last folder and the open tabs

## Troubleshooting

| Problem | Try |
|---|---|
| Inkwell is not under *Open with…* after an update | Start Inkwell once |
| Starting Inkwell again only brings the window to the front | That is intended: one copy runs at a time |
| No red squiggles | Check **Spelling ▸ Check spelling while typing** and that the file is prose |
| A file has the wrong colors | The type comes from the name; rename it, or set its `BEOS:TYPE` attribute if the name says nothing |
| The `beos-type` samples have no colors | Their `BEOS:TYPE` attribute is missing; use the installed samples (Help ▸ Open sample files), or run `beos-type/set-beos-types.sh` in your copy |
| A dark theme looks half dark | Themes do not color menus, tabs or window frames |
| Quitting takes several seconds | This can happen with a Markdown file open |

## Where Inkwell keeps its files

| Path | Contents |
|---|---|
| `~/config/settings/Inkwell_settings` | Theme and view choices, spelling |
| `~/config/settings/Inkwell_dictionary` | Your own words |
| `~/config/cache/Inkwell/` | The web view's cache |
