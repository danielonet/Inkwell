# Plan: syntax highlighting and file type icons

Make source code, data files and scripts easier to read with theme colors, and
make the sidebar tree show what kind of file each entry is, as an IDE does.

Status: **file type detection and the icons in the sidebar and tabs are done;
highlighting is not started.**

## Where Inkwell is today

- The plain text editor (`BTextView`, in `src/EditorView.cpp`) draws every file
  in one color. It has `SetStylable(false)`.
- The Markdown preview already colors fenced code blocks with the bundled
  highlight.js. The editor pane does not.
- Themes (`src/Theme.h`) hold colors for text, background, links, quotes,
  spelling and the sidebar. They have no colors for code.
- The sidebar (`src/SidebarView.cpp`) shows an icon next to each name. It lists
  files whose names start with a dot only if asked.

## Approach

**Highlighting.** Write a small, table-driven highlighter in portable C++ (no
Haiku headers, like `Spell` and `MarkdownHtml`), so that it is unit tested on any
computer. It takes text and a language and returns colored ranges, which the
editor applies to the `BTextView`.

| Option | For | Against |
|---|---|---|
| **Own highlighter (proposed)** | No new dependency, testable anywhere, keeps the current editor and spell checking | Each language is our work; coloring is simpler than in a large IDE |
| Scintilla and Lexilla | Many mature lexers, plus line numbers and folding | Replaces the text view; spell checking, themes and menus need rework |
| highlight.js in a web view | Already bundled, many languages | The editor would become a web page, as rich text is; slow for large files |

**Icons.** Draw our own small icons in code: a colored badge with a short label
or symbol for each type, and a page for plain and unknown files. They stay sharp
at any font size, read on light and dark themes and avoid the licenses and
trademarks of language logos.

## Supported types

Priority: **1** first release, **2** next, **3** later.

### Data and configuration formats

| Pri | Type | Files | Icon label |
|---|---|---|---|
| 1 | JSON | `.json` `.jsonc` | `{}` |
| 1 | XML | `.xml` `.xsd` `.xsl` `.svg` `.plist` | `<>` |
| 1 | YAML | `.yaml` `.yml` | `YML` |
| 1 | INI and properties | `.ini` `.cfg` `.conf` `.properties` `.env` | gear |
| 1 | TOML | `.toml` | `TML` |
| 2 | CSV and TSV | `.csv` `.tsv` | grid |
| 2 | Diff and patch | `.diff` `.patch` | `±` |
| 3 | Haiku resources and catalogs | `.rdef` `.catkeys` | `RD` |

### Shell and scripts

| Pri | Type | Files | Icon label |
|---|---|---|---|
| 1 | Bash and POSIX shell | `.sh` `.bash` `.zsh`, `.profile`, `#!` line | `$_` |
| 1 | Makefile | `Makefile` `.mk` | `MK` |
| 2 | CMake | `CMakeLists.txt` `.cmake` | `CM` |
| 2 | Dockerfile | `Dockerfile` | `DK` |
| 2 | PowerShell | `.ps1` `.psm1` | `PS` |
| 3 | Windows batch | `.bat` `.cmd` | `BAT` |
| 3 | HaikuPorts recipe | `.recipe` | `HP` |

### Programming and web languages

| Pri | Language | Files | Icon label |
|---|---|---|---|
| 1 | C and C++ | `.c` `.h` `.cpp` `.cc` `.hpp` | `C`, `C++`, `H` |
| 1 | Python | `.py` `.pyw` | `PY` |
| 1 | JavaScript | `.js` `.mjs` `.cjs` `.jsx` | `JS` |
| 1 | TypeScript | `.ts` `.tsx` | `TS` |
| 1 | Java | `.java` | `JV` |
| 1 | HTML | `.html` `.htm` | `<h>` |
| 1 | CSS | `.css` `.scss` `.less` | `#` |
| 2 | C# | `.cs` | `C#` |
| 2 | Go | `.go` | `GO` |
| 2 | Rust | `.rs` | `RS` |
| 2 | PHP | `.php` | `PHP` |
| 2 | Ruby | `.rb` | `RB` |
| 2 | SQL | `.sql` | database |
| 3 | Kotlin | `.kt` `.kts` | `KT` |
| 3 | Swift | `.swift` | `SW` |
| 3 | Lua | `.lua` | `LUA` |
| 3 | Perl | `.pl` `.pm` | `PL` |
| 3 | R | `.r` | `R` |

### Icons only

Markdown, rich text and plain text keep their current editors and get icons.
So do pictures (`.png` `.jpg` `.gif`), archives (`.zip` `.hpkg` `.tar.gz`), PDF,
folders (closed and open) and a generic icon for everything else.

## Colors

Each theme gets one color per kind of token:

| Token | Used for |
|---|---|
| Comment | Comments |
| Keyword | `if`, `return`, `class`, shell built-ins |
| Type | Type and class names |
| String | Strings, character literals, here-documents |
| Number | Numbers, `true`, `false`, `null` |
| Function | Function and command names |
| Variable | Shell and PHP variables |
| Directive | `#include`, decorators, XML declarations |
| Tag | XML and HTML tags, INI and TOML section names |
| Key | JSON, YAML and TOML keys, XML attributes |
| Added / removed | Diff lines |

Themes: Light, Dark, Sepia, Sepia dark and Dracula. *System colors* uses the
Light or Dark set, depending on the background. Every color must have a contrast
of at least 4.5:1 against its background.

## Todo

### Phase 0: check the approach
- [x] Confirm the own highlighter, or choose Scintilla instead
- [ ] Prototype on Haiku: colored ranges in the `BTextView`, with typing,
      pasting (plain text only), undo and spelling squiggles still working
- [x] Measure the time to color a 10,000 line file

### Phase 1: foundation
- [x] `FileType.{h,cpp}`: find the type from the name, extension and `#!` line;
      used by both highlighting and icons
- [x] `Highlight.{h,cpp}`: lexer for comments, strings, numbers and keyword
      lists, carrying state across lines
- [x] Token colors in the themes
- [x] Apply colors in the editor (the whole file is read, only the text in
      view is restyled)
- [x] Turn coloring off for very large files
- [ ] View menu: *Syntax colors* on or off, and a *Language* choice per tab
- [x] Unit tests for type detection, the lexer and color contrast

### Phase 2: data formats
- [x] JSON
- [x] XML
- [x] YAML
- [x] INI and properties
- [x] TOML
- [x] CSV and TSV
- [x] Diff and patch

### Phase 3: shell and build scripts
- [x] Bash and POSIX shell (quotes, variables, here-documents)
- [x] Makefile
- [x] CMake
- [x] Dockerfile
- [x] PowerShell
- [x] Windows batch
- [x] HaikuPorts recipe

### Phase 4: languages
- [x] C and C++
- [x] Python
- [x] JavaScript and TypeScript
- [x] Java
- [x] HTML and CSS, including embedded script and style
- [x] C#, Go, Rust, PHP, Ruby, SQL
- [x] Kotlin, Swift, Lua, Perl, R
- [ ] Haiku resources and catalogs

### Added: layout and indentation
- [x] Tab menu: prettify JSON (four layouts) and XML, indent with tabs or spaces
- [x] Red squiggles under indentation that breaks YAML, Makefiles and Python

### Phase 5: icons in the tree
- [x] `FileIcons.{h,cpp}`: draw an icon for each type, sized to the list font
- [x] Closed and open folder icons
- [x] Show icons in the sidebar rows and set the row height to fit
- [x] Check every icon on light, dark and selected rows
- [x] The same icon on tabs (optional)
- [x] Decide whether the sidebar should offer to show dot files (it does:
      View ▸ Show hidden files, off at first)

### Phase 6: finish
- [ ] A sample file for each priority 1 type in `samples/`
- [ ] Match the code colors of the Markdown preview to the editor's
- [x] Update `README.md` and `doc/building-on-haiku.md`
- [ ] Test by hand on Haiku in every theme

## Suggested releases

1. **Icons** (phases 1 type detection, and 5): visible at once and low risk.
2. **First highlighting** (rest of phase 1, and all priority 1 types).
3. **More types** (priority 2, then 3).

## Done when

- A priority 1 file opens with colors that fit the current theme, and changing
  the theme recolors it.
- Typing in a 10,000 line file shows no noticeable delay.
- Saving never changes a file because of coloring.
- Every entry in the sidebar has an icon, and unknown types get the generic one.

## Open questions

- Should spell checking cover comments and strings in source files? Today source
  code is not checked at all.
- Are line numbers wanted? They are not part of this plan.
- Our own icons, or Haiku's system file type icons where good ones exist?
