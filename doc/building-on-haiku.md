# Installing, building and running Inkwell on Haiku

Inkwell is a native Haiku application written in C++ with the Interface Kit.
It is built with Haiku's standard `makefile-engine`, so there is nothing to
configure: install a few packages, run `make`, run the program.

> **Status:** version 0.12.1 builds and starts on Haiku R1/beta6 (development
> revision, x86_64) in a virtual machine. The packages of 0.13.0, the first for
> 32-bit Haiku, were built on Linux and are not yet tried on Haiku. Other
> releases are untested. If the build stops with an error, please report it (the
> compiler output is what is needed); see [Troubleshooting](#troubleshooting).

## 1. Requirements

- Haiku **R1/beta4 or newer**, 64-bit (x86_64) or 32-bit (x86_gcc2). The code
  uses C++11, so on 32-bit Haiku it is built with Haiku's second compiler, for
  x86. To see which Haiku you have, run `getarch` in Terminal: `x86_64` is
  64-bit, `x86_gcc2` is 32-bit.
- About 50 MB of free disk space for the source and build output.
- An internet connection for installing packages and downloading the source.

### Install the build tools

Open **Terminal** and run:

    pkgman install haiku_devel haikuwebkit_devel makefile_engine cmd:g++ cmd:make

| Package | Why it is needed |
|---|---|
| `haiku_devel` | Haiku headers and libraries (`libbe`, `libtracker`, `liblocalestub`) |
| `haikuwebkit_devel` | Headers and libraries of the web view that draws the Markdown preview and the rich text editor |
| `makefile_engine` | The shared Makefile used by `Makefile` |
| `cmd:g++`, `cmd:make` | Compiler and build tool (already installed on most systems) |

On 32-bit Haiku, install the packages for the x86 compiler instead
(`haiku_x86_devel` brings `haiku_devel` along):

    pkgman install haiku_x86_devel haikuwebkit_x86_devel makefile_engine cmd:g++_x86 cmd:make

You can also install them from **HaikuDepot** (search for the package names).
Check the compiler with:

    g++ --version

To fetch the source with git, install it too: `pkgman install git`. (Or
download the repository as a zip from GitHub and unpack it.)

## 2. Get the source

    cd ~/Desktop            # or any folder you like
    git clone https://github.com/danielonet/Inkwell.git
    cd Inkwell

## 3. Build

    make

On 32-bit Haiku, run `setarch x86` first: it starts a shell in which `make`
uses the x86 compiler (`exit` leaves it).

The build takes under a minute. The result is the program `Inkwell` inside a
folder named like `objects.x86_64-cc13-release/` (`objects.x86-cc13-release/`
on 32-bit Haiku; the exact name depends on your compiler). The `.rdef` file is compiled into resources and the app's
signature (`application/x-vnd.Inkwell`) is registered by the makefile-engine.

Useful variants:

    make clean              # delete the build output
    make DEBUGGER=1         # build with debugging symbols (for gdb)

## 4. Run

From the source folder:

    ./objects.*/Inkwell

or double-click `Inkwell` in the `objects.*` folder in Tracker.

When run from the source folder, Inkwell finds the bundled English dictionary
in `Inkwell/dictionaries/` automatically (it looks next to the program and one
folder above it). If you move the program elsewhere, install the dictionary as
described below, otherwise spell checking has no language.

## 5. Install for everyday use

The easiest way is the package: download it from the project's Releases page in
the browser and open it. Take `inkwell-<version>-1-x86_64.hpkg` for 64-bit Haiku,
or `inkwell_x86-<version>-1-x86_gcc2.hpkg` for 32-bit Haiku. To make the package
yourself, run `sh tools/make-hpkg.sh` (see Packaging below).

HaikuPorts does not carry Inkwell yet, so to install a build by hand, use the
"non-packaged" area:

    mkdir -p ~/config/non-packaged/apps
    mkdir -p ~/config/non-packaged/data/Inkwell/dictionaries
    cp objects.*/Inkwell ~/config/non-packaged/apps/
    cp dictionaries/* ~/config/non-packaged/data/Inkwell/dictionaries/
    mkdir -p ~/config/non-packaged/data/Inkwell/preview
    cp preview/* ~/config/non-packaged/data/Inkwell/preview/
    mkdir -p ~/config/non-packaged/documentation/packages/inkwell/help
    cp -r help/en ~/config/non-packaged/documentation/packages/inkwell/help/

Optionally add it to the Deskbar's Applications menu:

    mkdir -p ~/config/settings/deskbar/menu/Applications
    ln -s ~/config/non-packaged/apps/Inkwell \
        ~/config/settings/deskbar/menu/Applications/Inkwell

To remove it again, delete those files and the settings listed in
[Where Inkwell keeps its files](#7-where-inkwell-keeps-its-files).

## 6. Using Inkwell

The **Alt** key is the Haiku command key by default (shown as ⌘ in this
project's README).

| Action | How |
|---|---|
| Save under another name | File ▸ Save as… (Alt+Shift+S); the tab then shows the new file |
| Toolbar | Every file but rich text has a bar under the menus, except in reading mode: undo, redo, find, find next, zoom in and out with the percent (click it for 100%), cut, copy, paste, and marks for tabs and spaces and for line breaks. View ▸ Toolbar hides it |
| Find and replace | Edit ▸ Find and replace… (Alt+F) opens a window beside the text with Next, Previous, Replace, Replace all (one undo step) and Match case; Alt+Shift+F and Alt+Shift+Option+F find the next and previous match |
| Word wrap, printing | View ▸ Word wrap switches wrapping off (a scroll bar then moves along long lines). File ▸ Print… (Alt+P) and Page setup… use the printers of Haiku's Printers preferences; for a PDF add *PDF Writer* with *Print To File* and make it the default. Rich text and big files are not printed |
| Zoom | View ▸ Zoom in, Zoom out, Normal size, or the toolbar: 50% to 400% for all tabs, also the line numbers and a Markdown preview |
| Tabs, spaces and line breaks | View ▸ Show tabs and spaces (→ ·) and Show line breaks (¶ ←) draw marks over the text without changing it |
| More File menu items | Open recent (the last 10 files), Save all (Alt+Option+S), Revert to saved, Close all tabs (Alt+Shift+W); the Window menu lists the tabs, with Next and Previous (Alt+Page Down, Alt+Page Up) |
| Create a new file | File ▸ New file… (Alt+N); choose the folder and the name, and the empty file opens in a tab |
| Make, rename or delete a folder, rename or delete a file | Right-click it in the sidebar, or use the File menu; deleting moves to the Trash |
| Open one or more files | File ▸ Open files… (Alt+O); Shift-click to select several |
| Open a folder | File ▸ Open folder… (Alt+Shift+O) |
| Show or hide the sidebar | View ▸ Sidebar (Alt+0) |
| Open a file from the sidebar | Double-click it in the sidebar; it opens in a tab |
| Open a file from Tracker | Double-click it if Inkwell is its preferred application, or right-click it, *Open with…*, Inkwell. After an update, start Inkwell once so that new file types appear there. Markdown and rich text files opened this way are shown in reading mode |
| Reading mode | Only the preview or the rich text page, read-only, in a centered column, without the sidebar, toolbars or status bar. The pencil at the top right of the page brings the bars and the editor back (a Markdown file shows its text beside the preview) and turns into an eye, which goes back to reading. View ▸ Reading mode (Alt+3) does the same for any Markdown or rich text tab. Each tab keeps its mode; opening a folder leaves it |
| Open the same file again | Its tab comes to the front; no second tab opens, also when you go through a link to it |
| Change an open file elsewhere | Selecting its tab, or returning to the window, asks whether to load it from the disk (Yes / No) |
| Line numbers, Go to line | Text files show line numbers (View ▸ Line numbers hides them). Edit ▸ Go to line… (Alt+G), the tab menu and the right-click menu of the text ask for a line and go there |
| Status bar | The bar at the bottom shows the type, size, lines, words, characters, encoding, line endings, indentation, tab width and the colors language of the file in front; View ▸ Status bar hides it |
| Syntax colors | Code, script and data files are colored to match the theme; View ▸ Syntax colors switches this off |
| Tidy up a file | Right-click its tab: Prettify (XML; JSON as 2 spaces, 4 spaces, tabs or minified), Align columns and Compact columns (CSV), Indent with tabs, Indent with spaces. Undo takes it back |
| Indentation mistakes | Red squiggles in YAML, Makefiles and Python; right-click one for the reason and *Fix indentation in this file* |
| Binary files | Inkwell warns that pictures, programs and other non-text files are not supported. *Open anyway* shows them read-only. *Never show this again* skips the warning; View ▸ Warn before opening binary files brings it back |
| Big files | Files over 1 MB open read-only in a viewer (`PagedView`) that reads 64 KB blocks as they are shown, keeps at most 4 MB of them and builds a line index in the background. Files of 20 MB or more first show a warning; *Open anyway* opens them. Try it with a generated file, e.g. `seq 1 400000 > /tmp/big.txt` (2.6 MB) or `seq 1 4000000 > /tmp/huge.txt` (30 MB) |
| Many tabs | The open files may use about 128 MB (estimated); then the tabs shown longest ago are unloaded (name grayed) and read again when selected. Tabs with unsaved changes, rich text tabs and the tab in front stay. Tabs that do not fit the window have arrows at both ends of the tab row; the mouse wheel over the tabs scrolls them, a right click on an arrow lists them |
| Hidden files | View ▸ Show hidden files lists names that start with a dot (off at first) |
| Tell files apart | Each sidebar entry and tab has an icon for its type, chosen by name; if the name says nothing, by the `BEOS:TYPE` attribute or a script's `#!` line. To try this, use Help ▸ Open sample files in a packaged install (the package sets the attribute), or copy `samples/` and run `sh beos-type/set-beos-types.sh` in the copy, or from another computer run `tools/copy-samples-to-vm.sh user@host` |
| Save / save as / close tab / quit | Alt+S / Alt+Shift+S / Alt+W / Alt+Q; a tab also closes with its × or a middle click |
| Markdown panes | Open a `.md` file; View ▸ Editor (Alt+1) and View ▸ Preview (Alt+2) show or hide each pane. A check mark shows what is visible; the last visible pane can't be hidden |
| Pictures from the web | View ▸ Load web images (off at first): lets the preview fetch `https` pictures. Their servers then learn your address and that you opened the file |
| Follow a link in the preview | Click it. Web and mail links open in your default app; links to other files open in a new tab |
| Rich text | Open an `.rtf` file and edit the formatted page. Alt-click follows a link (in reading mode, a click). See [Rich text](../README.md#rich-text) for what is not kept |
| Format rich text | Use the toolbar above the page (hover over a button for its name; **»** holds those that don't fit) or the Format menu: Bold Alt+B, Italic Alt+I, Underline Alt+U, Bigger Alt++, Smaller Alt+-, Align left / Center / Align right / Justify Alt+L / E / R / J |
| Undo, cut, copy, paste | Edit menu (in rich text also on the toolbar); Redo (Alt+Shift+Z) is for rich text |
| Theme | View ▸ Theme: System colors, Light, Dark, Sepia, Sepia dark, Dracula |
| Spelling | Misspelled words get a red squiggle. Right-click one for suggestions or *Add to dictionary*. Spelling menu: switch on/off, choose language |
| Help | Help ▸ User manual… and *Help for … files…* open the manual in the browser; *Open sample files* shows the samples; *Document information…* has a Copy button for bug reports |
| Welcome window | Shown at startup until you tick *Don't show this at startup*. Help ▸ About Inkwell… (or the File menu) opens it again, where you can untick the box |

Tabs with unsaved changes show a bullet (•) before the name; Inkwell asks
before closing them. The sidebar updates by itself when files change on disk.

### Adding another spelling language

Dictionaries are Hunspell pairs (`xx_YY.aff` and `xx_YY.dic`), for example from
the LibreOffice dictionaries project. Copy both files to

    ~/config/non-packaged/data/Inkwell/dictionaries/

and restart Inkwell; the language appears under Spelling ▸ Language.
Languages that depend on word compounding (German, Finnish, …) will report
valid words as errors, because compounding is not supported yet.

## 7. Where Inkwell keeps its files

| Path | Contents |
|---|---|
| `~/config/settings/Inkwell_settings` | Theme, view choices, spelling on/off and language |
| `~/config/settings/Inkwell_dictionary` | Your personal words (one per line, plain text) |
| `~/config/cache/Inkwell/` | The web view's cache |
| `~/config/non-packaged/data/Inkwell/dictionaries/` | Extra dictionaries you added |

## 8. Run the tests

The Markdown conversion, RTF reader/writer, spell checker, file type detection,
syntax colors and layout commands contain no Haiku code and have unit tests:

    make -C tests test

It should print "All markdown tests passed.", "All rtf tests passed.", "All
spell tests passed.", "All file type tests passed.", "All highlight tests
passed.", "All tidy tests passed." and "All manual tests passed.". The user-interface code has no automated
tests; try it by hand using the table in section 6.

The command also checks the [coding standards](coding-standards.md), which needs
`python3`, and should end with "Style check passed.".

To see how many lines of that code the tests run:

    make -C tests coverage

It should end with "Coverage check passed.", with each file at 90% or more.

## Troubleshooting

**`makefile-engine: No such file` or `findpaths: not found`**
Install the packages from section 1 (`makefile_engine`, `haiku_devel`).

**On 32-bit Haiku, errors about `-std=c++11` or the C++ code**
`make` used Haiku's first compiler, GCC 2. Install the x86 packages from
section 1, run `setarch x86`, then `make clean` and `make`.

**The package does not install**
Check that it is the one for your Haiku: `x86_64` in the name is for 64-bit
Haiku, `x86_gcc2` for 32-bit Haiku (`getarch` says which you have). If the
installer says that `haikuwebkit` or another package is missing, update Haiku
with SoftwareUpdater: the web view's current packages need a recent Haiku.

**`cannot find -llocalestub` or `-ltracker`**
`haiku_devel` is missing or incomplete; reinstall it:
`pkgman install haiku_devel`.

**Compile errors mentioning `InsertText`, `DeleteText`, `ExpandOrCollapse`,
`GetFontAndColor` or `PointAt`**
These are `BTextView` / `BOutlineListView` functions whose exact signatures
could not be checked when the code was written. Please send the full compiler
message; the fix is usually a one-line change.

**The window opens but the sidebar is empty**
Choose File ▸ Open folder… first (or hide the sidebar with Alt+0). Inkwell does not remember the last folder yet.

**No toolbar, sidebar or status bar, and the View menu items are grayed out**
The tab in front is in reading mode, as Markdown and rich text files opened from
Tracker are. Click the pencil at the top right of the page, or choose
View ▸ Reading mode (Alt+3). If there is no pencil, the copied `preview` folder
is older than the program: copy it again as described in section 5.

**The preview says the preview files were not found**
Run Inkwell from the source folder, or copy the `preview` folder as described in
section 5.

**No red squiggles / the Language menu says "No dictionaries found"**
The dictionary was not found. Run Inkwell from the source folder, or copy the
files as described in section 5. The search order is: the non-packaged data
folder above, `~/config/data/Inkwell/dictionaries`,
`/boot/system/data/Inkwell/dictionaries`, then the `dictionaries` folder next to
the program and one folder above it.

**The app has a generic icon**
Rebuild with `make clean` then `make`. If Tracker still shows the old icon, run
`mimeset -f` on the program.

**Starting a second copy just brings the first to the front**
That is intended: Inkwell is a single-launch application.

**Dark themes look half-dark**
Themes (Dark, Sepia dark, Dracula) recolor the editor, the preview and the
sidebar, but not the menus, tabs, scroll bars or window frames. Use *System colors* together with a dark
Appearance preference if you want everything dark.

## Packaging (maintainers)

`tools/make-hpkg.sh` builds Inkwell on Haiku and writes the package for that
Haiku, with the same files as the recipe below:
`packaging/inkwell-<version>-1-x86_64.hpkg` on 64-bit Haiku, and
`packaging/inkwell_x86-<version>-1-x86_gcc2.hpkg` on 32-bit Haiku, where it
switches to the x86 compiler by itself. Attach the packages to a GitHub release
(`gh release create v0.12.0 <files>`) so that users can download and open them
from the browser.

`tools/cross-hpkg.sh` builds both packages on Linux, in Haiku's cross-compiler
Docker images (`ghcr.io/haiku/cross-compiler`, R1/beta5). It needs git, Docker
and the network, and keeps what it downloads and builds in `build/cross/`: the
first run also builds Haiku's package tools for Linux. The web view's packages
come from HaikuPorts. `tools/cross-hpkg.sh x86` builds only the 32-bit one.

The GitHub workflow *Packages* runs it for every tag `v*` and attaches both
packages to the tag's release, which it makes as a draft if there is none. So a
release is: set the version in `Inkwell.rdef`, merge, push the tag, then write
the notes of the draft release and publish it. Run by hand from the Actions
tab, the workflow only keeps the packages as a download of the run.

`packaging/inkwell-0.13.0.recipe` is a draft HaikuPorts recipe. Tag a release,
put the SHA-256 of the release tarball in `CHECKSUM_SHA256`, copy the recipe to
`haiku-apps/inkwell/` in a fork of the HaikuPorts repository, test it with
`haikuporter`, and open a pull request. On 32-bit Haiku it builds `inkwell_x86`
with the x86 compiler. The recipe installs the program and the
dictionaries to `$appsDir` and `$dataDir/Inkwell/dictionaries`, the preview page to
`$dataDir/Inkwell/preview`, the sample files to `$dataDir/Inkwell/samples` and
the manual to `$docDir/help/en`.
