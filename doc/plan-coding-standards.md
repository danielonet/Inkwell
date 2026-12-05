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
- [ ] Coverage target in `tests/Makefile`
- [ ] GitHub Actions for tests
- [ ] `cppcheck` and `haiku_format` review
- [x] Header documentation
- [ ] Hand-test checklist
