# Inkwell

Native Haiku text editor in C++11.

## Commands

- Tests and style check (any computer): `make -C tests test`
- Line coverage of the portable sources, at least 90% each: `make -C tests coverage`
- Build (on Haiku): `make`

## Layout

- `src/` sources; `tests/` unit tests; `preview/` pages shown in web views;
  `tools/` helper scripts
- `help/` the user manual's texts and pictures (`make -C help` builds it)
- `doc/` guides and plans

## Rules

- All C++ follows @doc/coding-standards.md. Read it before writing code.
- Document only classes and public methods, in one or two lines.
- `FileType`, `HelpTopics`, `Highlight`, `Manual`, `MarkdownHtml`, `Rtf`,
  `RtfHtml`, `Spell` and `Tidy` include no Haiku headers, and their changes need
  unit tests.
- Add new sources to the root `Makefile` and `tests/Makefile`.
- Update `README.md`, `doc/building-on-haiku.md` and `help/src/` when behavior
  changes.
- Check anything visible by running it on Haiku.
