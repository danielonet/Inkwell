# Plan: help menu and user manual

Status: built as recommended. Researched and built 2026-12-05. Differences from
the proposal:

- The generator is C++ (`tools/make_help.cpp`, `src/Manual.cpp`), so that it
  takes the facts from the code itself instead of reading it as text.
- The type texts are sections of one file, `help/src/file-types.md`.
- About is in both the File and the Help menu. The manual is in English only.
- `help/en/` is built by `make` and not kept in git.

## What is wanted

- A **Help** menu with a user manual, generated from the code, the documents in
  `doc/` and the README, explaining how to use the app.
- Folder mode and single-file mode explained.
- For each document type: what Inkwell supports and what it does not.
- A menu item that opens the page for the type of the current document.
- A main index of all document types and features, searchable.
- Pictures and icons that make the pages easy to navigate.
- Links to the GitHub repository and its issues page, for bugs and requests.
- **About** showing the version, memory used, open tabs, theme and current file
  type.
- Anything else useful in a Help menu.

Two ways of showing it were considered: a second, read-only Inkwell window with
the help index in the sidebar, or HTML pages in the web browser.

## What the research found

- The [Haiku Human Interface Guidelines](https://www.haiku-os.org/docs/HIG/index.xml)
  (dated 2006) describe a Help menu with *Open manual…* and a link to the
  program's website. On the manual: "The manual should never be shown in a
  BAlert, prefer opening an HTML or read-only text file (using the preferred
  application set by the user), or showing a non-editable text view from which
  the text can be copied."
- On the About window the same guidelines ask for title, version, authors and
  copyright, and say: "Do not include information about the computer itself,
  such as the amount of RAM or processor speed; it doesn't belong here."
- Haiku's own [User Guide](https://www.haiku-os.org/docs/userguide/en/contents.html)
  is a set of HTML pages installed locally, one per topic and one per
  application, under `/boot/system/documentation/userguide/<language>/`, with a
  shared stylesheet and images.
- Packages put their documents in
  `/boot/system/documentation/packages/<name>/`; several ship HTML there (seen
  on R1/beta6: jam, nano, openssl3).
- A page opened from disk (`file://`) can't normally `fetch()` another file, so
  a search index in a JSON file would fail. The usual fix, used by
  [MkDocs](https://github.com/mkdocs/mkdocs/pull/1805), is to write the index as
  a script that sets a variable and load it with `<script src>`.

## Recommendation

**Static HTML pages opened in the user's browser** (WebPositive by default).
This matches Haiku's guide and guidelines, and works while Inkwell is busy or
showing another file.

The read-only second window is not recommended: Inkwell is a single-launch
application, so it would need a new window type, and the sidebar lists files,
not help topics.

## The Help menu

| Item | Does |
|---|---|
| User manual… | Opens the index page |
| Help for JSON files… | Opens the page for the current type; the name follows the tab, greyed out with no tab |
| Keyboard shortcuts… | Opens that page |
| Open sample files | Shows the installed samples in the sidebar |
| — | |
| Report a bug… | Opens the new issue page on GitHub |
| Request a feature… | The same, for requests |
| What's new… | Opens the releases page |
| Inkwell on GitHub… | Opens the repository |
| — | |
| Document information… | See below |
| About Inkwell… | The welcome window, with the version |

Addresses: `https://github.com/danielonet/Inkwell`, `/issues`, `/issues/new`
and `/releases`.

### About and document information

Keep **About** as the guidelines ask: name, version, developer, copyright,
license. Put the rest in a separate **Document information…** window: file path,
type, size, lines, read-only or not, number of open tabs, theme, memory used by
Inkwell, and the Inkwell and Haiku versions. A *Copy* button makes it easy to
paste into a bug report. Nothing is sent anywhere by itself.

Memory used by a program can be found by adding up `ram_size` over its areas
(`get_next_area_info`). Memory held by the web views' helper threads belongs to
the same team and is included.

## The manual

### Pages

- Index: search box, feature list, grid of file types with their icons
- Getting started
- Single files and folders: opening files, opening a folder, the sidebar,
  hidden files, tabs
- Markdown, rich text, plain text
- Code and data files: colors, layout commands, indentation warnings
- Spelling, themes, keyboard shortcuts
- One page per file type: **supported**, **not supported**, and a sample
- Limitations and troubleshooting
- Reporting a problem

The support table in [plan-file-types.md](plan-file-types.md) is the starting
point for the type pages.

### Generating it

- Text is written by hand in Markdown under `help/src/`. Explanations can't be
  reliably produced from source code.
- Facts that live in the code are generated: the list of types, extensions and
  icon colors from `src/FileType.cpp`, and which types have colors, layout
  commands and indentation checks.
- A script builds `help/en/*.html` and `help/en/search-index.js`.
- A test fails when a file type has no page, so the manual can't silently fall
  behind.

### Pictures

Screenshots taken on Haiku (one per feature), the file type icons redrawn as SVG
from the same labels and colors as the app, and the app icon in the header.
Every picture needs alternative text. Keep the total small, as it ships in the
package.

### Installing and opening

- Install to `documentation/packages/inkwell/help/` in the package.
- Find it with `BPathFinder` (documentation directory), then fall back to the
  source folder, as is done for the dictionaries.
- Open it with `be_roster->Launch()` on the file, which uses the user's browser.
- One page per type means no `#anchor` is needed in the address.

## Todo

- [x] Check in WebPositive that local pages, images and the search script work
- [x] Help menu with the GitHub items (small, useful on its own)
- [x] Document information window
- [x] Generator script, page template and stylesheet
- [x] Write the general pages
- [x] Generate the type pages and add the missing-page test
- [x] *Help for this file type*
- [x] Search
- [x] Screenshots
- [x] Add the help folder to the package and `packaging/*.recipe`

## Not done

- Translations of the manual
- A check of the pages in a browser other than WebPositive
