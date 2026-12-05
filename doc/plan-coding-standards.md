# Plan: coding standards, test coverage and documentation

Status: proposal. Researched 2026-12-05.

## What is wanted

C++ best practices following the Haiku community's standards, applied to the
code; test coverage; a way of documenting the code; a coding standards document
referred to from `CLAUDE.md`; and this reflected in the help.

## Haiku's rules

From the [Haiku coding guidelines](https://www.haiku-os.org/development/coding-guidelines):

| Topic | Rule |
|---|---|
| Layout | Tabs, 4 wide; at most 100 columns; two blank lines between functions |
| Functions | Return type on its own line; opening brace on its own line |
| Names | `UpperCamel` types and functions; `lowerCamel` variables; `fMember`, `kConstant`, `sStatic`, `gGlobal`; `_PrivateMethod` |
| Headers | Guard `FILE_NAME_H`; own header included first, then POSIX, Haiku, other and local headers, alphabetical within a group |
| Comments | `//` for code; `/*! */` doxygen style for functions; explain, don't restate; no commented-out code |
| Types | `int32`, `uint32`, `status_t`; `BString` and `BObjectList` preferred |
| Style | C++ casts; compare explicitly (`pointer != NULL`); no assignment in conditions; no `else` after `return`; constants on the right |
| Locking | `AutoLock` |

The guidelines say nothing about exceptions or modern C++ features.

Tools: [haiku-format](https://github.com/owenca/haiku-format), a clang-format
for Haiku style, is packaged as `haiku_format`; the Haiku source tree has
`src/tools/checkstyle/`. The
[API documentation guide](https://cgit.haiku-os.org/haiku.git/tree/docs/user/apidoc.dox?raw=true)
covers doxygen use.

## Where Inkwell is today

Quick checks of `src/` (about 13,600 lines), not a full style review:

- No line over 100 columns (32 are over 80); no trailing white space.
- Naming and layout largely follow Haiku.
- No `/*!` function comments in the `.cpp` files.
- A few plain `int`s where `int32` is expected.
- The portable modules use `std::string` and `std::vector` instead of `BString`.
  This is deliberate, so they can be tested without Haiku, and should be written
  down as an exception.

### Test coverage

Measured with `gcov` on Linux, line coverage of the tested files:

| File | Lines covered |
|---|---|
| `Highlight.cpp` | 99% |
| `Tidy.cpp` | 99% |
| `FileType.cpp` | 97% |
| `MarkdownHtml.cpp` | 92% |
| `Rtf.cpp` | 92% |
| `Spell.cpp` | 90% |
| `RtfHtml.cpp` | 90% |

The user interface files, roughly half of the code, have no automated tests.
That is where the 0.6.0 spelling bug hid: it was found only by trying the app.

## Tools available on Haiku

Seen on R1/beta6 x86_64: `gcc` and `gcov` 13.3.0; packages `lcov`,
[doxygen](https://www.doxygen.nl/), `cppcheck`, `haiku_format` and `llvm`.

## Results of `cppcheck` and `haiku_format`

Run 2026-12-05.

### cppcheck

Version 2.13.0 on Linux, without the Haiku headers, so it sees little of the
interface code's types. The package for Haiku (2.21.1-1) does not start:
`libcli.so` is missing.

    cppcheck --enable=warning,style,performance,portability --std=c++11 \
        --language=c++ --suppress=missingIncludeSystem -I src \
        -D'B_PRIu32="u"' src tests/*.cpp

| Finding | Count | Outcome |
|---|---|---|
| Constructor with one argument not `explicit` | 11 | Fixed |
| Override not marked `override` | 5 | Fixed; only these were reported, others are likely unmarked |
| Loop variable hiding an outer one | 2 | Fixed |
| Could be `const` | 17 | Fixed |
| Condition always true or false | 4 | Left: false alarms (`EditorView.cpp`, UTF-8 reading in `Rtf.cpp`) |
| Performance hints | 3 | Fixed |

Without the `-D` option `SplashWindow.cpp` is not fully checked.

### haiku_format

Version 22.1.0, `--style=Haiku`, on a copy of the code: 40 of the 47 files in
`src/` and `tests/*.cpp` would change, about 1,300 lines removed and
1,000 added.

- Useful: joins lines that fit in 100 columns; adds braces to some `else`
  branches.
- Harmful: removes column alignment in enums and header declarations; packs
  tables such as the one in `FileType.cpp`; puts one space instead of a tab
  before trailing comments, which fails `tests/check_style.py` on `#endif`.

Not adopted. Making it a rule would need a tuned `.haiku-format` file, which
has not been tried.

## Recommendation

1. Write `doc/coding-standards.md`: Haiku's rules plus Inkwell's exceptions.
2. Add `make -C tests coverage`, and require that portable files stay above 90%.
3. Move logic out of views into portable, tested modules (for example the text
   replacement used by the layout commands).
4. Add a short hand-test checklist for the interface, run before each release.
5. Run the tests on every pull request with GitHub Actions on Linux.
6. Run `cppcheck` and `haiku_format` and look at the differences. Reformat file
   by file in separate commits, never mixed with fixes.
7. Document headers: what each class is for and who owns what. Add doxygen
   comments where behavior isn't obvious.
8. In the manual, add a short *Contributing* page linking to the standards.

## CLAUDE.md

Advice for this file is to keep it short and specific, give commands exactly,
and point to longer documents instead of copying them
([Anthropic](https://claude.com/blog/using-claude-md-files)). A draft:

```markdown
# Inkwell

Native Haiku text editor in C++11.

## Commands
- Tests (any computer): `make -C tests test`
- Build (on Haiku): `make`

## Layout
- `src/` sources; `tests/` unit tests; `doc/` guides and plans

## Rules
- Follow doc/coding-standards.md (Haiku coding guidelines).
- No Haiku headers in FileType, Highlight, MarkdownHtml, Rtf, RtfHtml, Spell
  and Tidy; they use std:: types and need unit tests.
- Add new sources to the root Makefile and tests/Makefile.
- Update README.md and doc/building-on-haiku.md when behavior changes.
- Check anything visible by running it on Haiku.
```

## Todo

- [x] `doc/coding-standards.md`, checked in part by `tests/check_style.py`
- [x] `CLAUDE.md`
- [x] Coverage target in `tests/Makefile` (`make -C tests coverage`, 90% per file)
- [x] GitHub Actions for tests (`.github/workflows/tests.yml`)
- [x] `cppcheck` and `haiku_format` review
- [x] Remaining `cppcheck` findings (`const`, performance hints)
- [x] Header documentation
- [ ] Hand-test checklist
