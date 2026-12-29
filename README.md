<div align="center">

<img src="artwork/inkwell-128.png" alt="Inkwell icon" width="128" height="128">

# Inkwell

**A native Haiku text editor for Markdown, RTF and plain text**

[![Platform: Haiku](https://img.shields.io/badge/platform-Haiku-336699)](https://www.haiku-os.org/)
[![Arch: x86_64 and x86](https://img.shields.io/badge/arch-x86__64%20%7C%20x86-555555)](doc/building-on-haiku.md#1-requirements)
[![Language: C++11](https://img.shields.io/badge/C%2B%2B-11-00599C?logo=cplusplus&logoColor=white)](src/)
[![UI: Interface Kit](https://img.shields.io/badge/UI-Interface%20Kit-F2B705)](https://www.haiku-os.org/docs/api/group__interface.html)
<br>
[![Version: 0.13.0](https://img.shields.io/badge/version-0.13.0-blue)](Inkwell.rdef)
[![Status: early](https://img.shields.io/badge/status-early-orange)](#roadmap)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)
[![PRs welcome](https://img.shields.io/badge/PRs-welcome-brightgreen)](https://github.com/danielonet/Inkwell/pulls)

[Features](#features) ·
[Quick start](#quick-start) ·
[Shortcuts](#keyboard-shortcuts) ·
[Dictionaries](#dictionaries) ·
[Roadmap](#roadmap) ·
[Full guide](doc/building-on-haiku.md)

</div>

---

> **Status:** early. Inkwell builds and starts on Haiku R1/beta6 (development
> revision, x86_64) in a virtual machine. Other releases are untested, as is the
> package for 32-bit Haiku, and much of the interface still needs testing by hand.

## Features

| | |
|---|---|
| 📂 **Files and folders** | Open one file or several, or a whole folder. The sidebar loads folders lazily, follows changes on disk and shows an icon for each kind of file, as the tabs do. Hidden (dot) files appear with View ▸ Show hidden files. Make new files and folders, and rename or delete them (to the Trash), from the File menu or with a right click in the sidebar. |
| 🗂️ **Tabs** | Every file opens in a tab, closed with its × or a middle click. Unsaved changes are marked and prompted for. A file is only open once: opening it again, also through a link, shows its tab. If another program changes it, Inkwell asks whether to load it again. Resting the pointer on a tab shows the file's full path. |
| 🖍️ **Syntax colors** | Code, scripts and data files such as C++, Python, shell, JSON, YAML and XML are colored to match the theme. |
| 🧹 **Tidy up** | Right-click a tab to prettify JSON or XML, to align the columns of a CSV file, or to indent with tabs or spaces. Indentation that breaks YAML, Makefiles or Python is underlined in red. |
| 📝 **Markdown** | Live preview with tables, quotes, task lists, syntax-colored code, Mermaid diagrams and simple HTML. Web and mail links open in the preferred app, relative links open in a new tab. A Copy button on each code block puts its text on the clipboard. |
| 📖 **Reading mode** | Markdown and rich text files opened from Tracker show only the document, read-only, without the sidebar, toolbars or status bar. The pencil at the top right of the page brings the editor back, and the eye that replaces it goes back to reading; View ▸ Reading mode (⌘3) does the same. |
| 🔢 **Line numbers** | Shown beside text files, one number for each line even when it wraps; hide them with View ▸ Line numbers. **Edit ▸ Go to line…** (Alt+G, also in the tab menu and the right-click menu of the text) jumps to a line. |
| 📊 **Status bar** | Type, size, lines, words, characters, encoding, line endings, indentation, tab width and the language of the colors, for the file in front. Hide it with View ▸ Status bar. |
| 🪟 **Flexible panes** | Switch the sidebar, editor and preview on or off from the View menu. |
| 🧰 **Toolbar, find and zoom** | Every file but rich text has a toolbar: undo, redo, find, zoom with its percent, cut, copy, paste, word wrap, print (to PDF with Haiku's PDF Writer printer) and marks for tabs, spaces and line breaks. Find and replace, Save all, Revert to saved, Open recent and a Window menu fill the menus. |
| 🔤 **Rich text** | Edit `.rtf` files as a formatted page, with a toolbar for fonts, colors, alignment and lists. Tabs, tables and pictures are shown and kept. |
| 🐘 **Big files and many tabs** | Files over 1 MB open read-only in a viewer that reads only the lines on screen (line numbers, Go to line and copy work); from 20 MB a warning says they are not supported, and *Open anyway* still opens them. Past a memory budget, the tabs shown longest ago leave memory and are read again when selected; tabs that do not fit are reached with arrows, the mouse wheel or a list. |
| 🚧 **Binary files** | Pictures, programs and other non-text files bring up a warning; opened anyway, they are read-only. |
| ✅ **Spell checking** | Red squiggles, suggestions on right-click and a personal dictionary. |
| 🎨 **Themes** | System colors, Light, Dark, Sepia, Sepia dark and Dracula. |
| ❓ **Help** | An illustrated, searchable manual with a page for each file type, opened in your browser from the Help menu; links for bugs and requests; a Document information window to paste into a report. |
| 👋 **Welcome window** | Version and credits at startup. Tick *Don't show this at startup* to skip it; Help ▸ About Inkwell brings it back. |

## Quick start

**Install a package.** In Iceweasel (or any browser) on Haiku, open the
[Releases](https://github.com/danielonet/Inkwell/releases) page of this project and download
`inkwell-<version>-1-x86_64.hpkg` for 64-bit Haiku, or
`inkwell_x86-<version>-1-x86_gcc2.hpkg` for 32-bit Haiku (`getarch` in Terminal says
`x86_64` or `x86_gcc2`). Open the downloaded file; Haiku's package installer
asks to install it, and Inkwell then appears in the Deskbar's Applications menu.

**Or build it.** On Haiku, in Terminal:

```sh
pkgman install haiku_devel haikuwebkit_devel makefile_engine cmd:g++ cmd:make git
git clone https://github.com/danielonet/Inkwell.git
cd Inkwell
make
./objects.*/Inkwell
```

On 32-bit Haiku, install `haiku_x86_devel haikuwebkit_x86_devel cmd:g++_x86` in
place of `haiku_devel haikuwebkit_devel cmd:g++`, and run `setarch x86` before
`make`.

You can also name files to open: `./objects.*/Inkwell notes.md todo.txt`

To try the features by hand, open the files in [samples/](samples/), sorted into
`documents`, `code`, `scripts`, `data`, `haiku`, `mail-and-contacts` and
`beos-type`. A packaged install has them in `~/config/data/Inkwell/samples/`;
Help ▸ Open sample files shows them. Copy them elsewhere before editing, because
packaged files are read-only. The package gives the `beos-type-*` samples their
file type attribute; in a plain copy of the folder, run
`sh beos-type/set-beos-types.sh` for that.

From another computer, one command copies the samples to a Haiku machine over
ssh and sets those attributes:

```sh
tools/copy-samples-to-vm.sh user@host
```

It copies to `Inkwell-samples` on the Haiku desktop, or to a folder named as a
second argument. If the folder exists, it stops unless you add `--replace`
first.

Installation, usage and troubleshooting are covered in
[doc/building-on-haiku.md](doc/building-on-haiku.md).

## Keyboard shortcuts

⌘ is Haiku's command key, **Alt** by default.

| Action | Shortcut |
|---|---|
| New file / new folder | ⌘N / ⌘⇧N |
| Open files | ⌘O |
| Open folder | ⌘⇧O |
| Save / save as / close tab / quit | ⌘S / ⌘⇧S / ⌘W / ⌘Q |
| Undo / cut / copy / paste / select all | ⌘Z / ⌘X / ⌘C / ⌘V / ⌘A |
| Redo | ⌘⇧Z |
| Find and replace / find next / find previous | ⌘F / ⌘⇧F / ⌘⇧⌥F |
| Save all / close all tabs | ⌘⌥S / ⌘⇧W |
| Print | ⌘P |
| Next / previous tab | ⌘Page Down / ⌘Page Up |
| Show or hide the sidebar | ⌘0 |
| Markdown: show or hide the editor / preview | ⌘1 / ⌘2 |
| Markdown and rich text: reading mode on or off | ⌘3 |
| RTF: bold / italic / underline | ⌘B / ⌘I / ⌘U |
| RTF: bigger / smaller | ⌘+ / ⌘- |
| RTF: align left / center / right / justify | ⌘L / ⌘E / ⌘R / ⌘J |

## Details

### Markdown preview

The preview is drawn by Haiku's WebKit. It follows CommonMark with tables, task
lists and strikethrough; fenced `mermaid` blocks become diagrams. Simple HTML
works, such as `<img>`, `<br>`, `<sub>`, `<details>` and `align="center"`; other
tags are shown as text, and styles and scripts are removed. Footnotes are not
supported.

Pictures are loaded from disk. **View ▸ Load web images** also fetches pictures
over `https`, such as badges. It is off at first, because fetching a picture
tells its server your address and that you opened the file.

### Reading mode

A Markdown or `.rtf` file opened from Tracker (double-click, or drop it on
Inkwell's icon) is shown for reading: just the preview or the page, read-only,
in a centered column, with no sidebar, toolbar or status bar. Text can still be
selected and copied, and links followed with a click.

Click the pencil at the top right of the page to edit: the bars come back, and
a Markdown file shows its text beside the preview. The pencil turns into an
eye; click it to read again. **View ▸ Reading mode** (⌘3) switches any Markdown
or rich text tab, also one opened from the File menu or the command line,
which open for editing. Each tab keeps its own mode, and the window shows the
bars of the tab in front. Opening a folder leaves reading mode, to show the
sidebar.

### Syntax colors

Source code, scripts and data files are colored according to their type: C and
C++, Python, JavaScript, TypeScript, Java, C#, Go, Rust, PHP, Ruby, Swift,
Kotlin, Dart, Lua, Perl, R, Julia, Fortran, COBOL, Pascal, Ada, Haskell, Lisp,
Prolog, SQL, HTML, CSS, shell, PowerShell, batch files, Makefiles,
CMake, Dockerfiles, JSON, XML, YAML, TOML, INI, CSV (a color for each column)
and diffs. Of Haiku's own and
related formats: `.rdef`, recipes, Jamfiles, `.PackageInfo`, `.catkeys`, yab,
Rez, assembly, lex and yacc, Autotools, awk, Tcl, `.po`, TeX, calendar, contact
and mail files. It is a reading aid, not a parser, so unusual constructs may be
colored wrongly. Files over 512 KiB stay plain. Switch it with
**View ▸ Syntax colors**.

The type comes from the name. If the name says nothing, Inkwell uses the file's
`BEOS:TYPE` attribute, or the `#!` line of a script without an extension. A `.r`
file counts as Rez rather than R if its attribute or its contents say so.

### Layout and indentation

Right-click the tab of a text file:

- **Prettify** for JSON offers the common layouts: 2 spaces (as JavaScript and
  npm write it), 4 spaces (as Python's `json.tool` does), tabs, or minified on
  one line. For XML it puts one item per line, indented with tabs. If the file
  is not well formed, nothing changes and the line of the mistake is named.
- **Align columns** and **Compact columns** for CSV and TSV pad every value to
  the width of its column, numbers flush right, and take the padding away again.
- **Indent with tabs** and **Indent with spaces** convert the indentation at the
  start of lines. YAML does not allow tabs, and Makefile recipes need them, so
  the choice that would break the file is greyed out. CSV, diffs, catalogs,
  calendar, contact and mail files offer neither: there the indentation is part
  of the contents.
- **Fix indentation** repairs what is underlined in YAML, Makefiles and Python.

A red squiggle marks a tab used for indentation in YAML, a Makefile recipe line
that starts with spaces, and mixed tabs and spaces in Python. Right-click it for
the explanation. **Undo** takes a whole change back. The rich text toolbar
appears only for `.rtf` files, which have no layout commands on their tab.

### Rich text

An `.rtf` file opens as a formatted page that you edit directly (drawn by
WebKit). Paragraph alignment, indents, spacing and tab stops, fonts, sizes,
colors and highlighting, strikethrough, superscript and subscript, capitals,
links (⌘-click follows one, or a click in reading mode), tables with borders and shading, and PNG and JPEG
pictures are shown and saved. Headers, footers and document information are
not shown but are written back.

The toolbar above the page has save, undo and redo, cut, copy and paste, font
and size, bold, italic, underline, strikethrough, superscript and subscript,
clear formatting, text color and highlight, alignment, bulleted and numbered
lists, and indent. In a narrow window the most used buttons stay and the rest
are behind **»** at the right end. Most of the formatting is also in the Format
menu. Lists are saved as visible bullets or numbers with a hanging indent; Enter
starts the next item and Enter on an empty item ends the list.

Inkwell cannot create tables, pictures or links. Saving
rewrites the file, so style sheets, footnotes, comments, tracked changes, list
definitions (bullets and numbers become plain text), merged or nested cells,
columns and drawings are lost. A missing font is shown in a similar one and
keeps its name. There are no page breaks as you type, and pasting inserts
plain text.

### Spell checking

Prose files (`.txt`, `.md`, `.rtf`, ...) are checked; source code is not. ALL
CAPS and MixedCase words, numbers, URLs and Markdown code are skipped. Use the
Spelling menu to switch checking on or off and to pick the language. Words added
with *Add to dictionary* are saved in
`~/config/settings/Inkwell_dictionary`.

### Themes

Choose one under View ▸ Theme. Themes apply to the editor, the preview and the
sidebar, not to the menus, tabs or window frames. Your choice is saved in
`~/config/settings/Inkwell_settings`.

## User manual

**Help ▸ User manual…** opens it; **Help ▸ Help for … files…** opens the page
for the file in front. `make` builds it into `help/en/` (`make -C help` builds
only the manual). The texts are in `help/src/`; the file type pages also get
their names, icons and abilities from the code, and the tests fail if a type
has no text, a link leads nowhere or a picture has no description.

## Dictionaries

English (en_US) is bundled. Dictionaries are standard Hunspell pairs
(`xx_YY.aff` + `xx_YY.dic`). To add a language, put both files in
`~/config/non-packaged/data/Inkwell/dictionaries/` and restart Inkwell; it then
shows up under Spelling ▸ Language. Compounding and two-level affixes are not
supported, so languages that rely on them (German, Finnish, ...) will flag valid
words.

The bundled `dictionaries/en_US.*` is from
[SCOWL](http://wordlist.sourceforge.net); its permissive license (including
Ispell and WordNet notices) is in
[dictionaries/en_US.LICENSE](dictionaries/en_US.LICENSE).

## Development

### Tests

The Markdown conversion, the RTF reader/writer, the spell checker, file type
detection, syntax colors, the layout commands and the manual generator have no Haiku dependencies and can be tested
anywhere. The first command also checks the [coding standards](doc/coding-standards.md)
and needs Python 3. The second measures how much of that code the tests run, with
`gcov`. GitHub Actions runs both on every pull request.

```sh
make -C tests test
make -C tests coverage
```

### Project layout

| Path | Contents |
|---|---|
| `src/` | C++ sources (Interface Kit, Locale Kit); `FileType.*`, `Highlight.*`, `HelpTopics.*`, `Manual.*`, `MarkdownHtml.*`, `Rtf*`, `Spell.*`, `TextFacts.*` and `Tidy.*` are pure C++ |
| `preview/` | The web pages: Markdown preview (with bundled mermaid and highlight.js) and rich text editor |
| `third_party/` | md4c, the Markdown parser |
| `tests/` | Unit tests for the pure C++ parts |
| `doc/` | Installation, build and usage guide |
| `dictionaries/` | Bundled en_US Hunspell dictionary and its license |
| `help/` | The user manual: texts in `src/`, pictures in `images/` |
| `samples/` | Files for checking the app by hand |
| `tools/` | The manual generator, the package builders, and helper scripts such as copying the samples to a Haiku machine |
| `artwork/` | Painted icon PNGs, the welcome picture `splash.jpg`, and `make_icon.py`, which generates the vector (HVIF) app icon |
| `packaging/` | Draft HaikuPorts recipe; `tools/make-hpkg.sh` and `tools/cross-hpkg.sh` write the installable `.hpkg` files here |
| `locales/` | Translation catalogs (`.catkeys`), added later |
| `Inkwell.rdef` | App signature (`application/x-vnd.Inkwell`), version, file types |
| `Makefile` | Uses Haiku's makefile-engine |

### Publishing an installable package

On Haiku, run `sh tools/make-hpkg.sh`; it builds Inkwell and writes the package
for that Haiku: `packaging/inkwell-<version>-1-x86_64.hpkg` on 64-bit Haiku,
`packaging/inkwell_x86-<version>-1-x86_gcc2.hpkg` on 32-bit Haiku. On Linux,
`sh tools/cross-hpkg.sh` builds both in Haiku's cross-compiler Docker images.

Pushing a tag such as `v0.13.0` runs the *Packages* workflow, which builds both
packages the same way and attaches them to the tag's release, made as a draft
if there is none yet. Write its notes and publish it; the files can then be
downloaded from the Releases page. See
[Packaging](doc/building-on-haiku.md#packaging-maintainers).

### Publishing to HaikuDepot

Tag a release (`v0.12.0`), put the tarball's SHA-256 in the recipe, copy it to
`haiku-apps/inkwell/` in a fork of `haikuports/haikuports`, test with
`haikuporter`, then open a pull request.

## Roadmap

- Markdown: footnotes
- Big files: find, word wrap and colors in the viewer, a measured memory budget
- Editor: choosing a file's language by hand
- RTF: table, picture and link commands; footnotes and list styles
- Themes: menus, tabs and window frames

## License

[MIT](LICENSE). Bundled: [md4c](third_party/md4c/LICENSE.md) (MIT),
[Mermaid](preview/mermaid.LICENSE) (MIT),
[highlight.js](preview/highlight.LICENSE) (BSD-3-Clause) and the dictionary
above.
