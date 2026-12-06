# Code and data files

## Syntax colors

Code, script and data files are colored to match the theme. Switch this with
**View ▸ Syntax colors**. It is a reading aid, not a parser, so unusual
constructs may be colored wrongly. Files over 512 KiB stay plain.

![A source file with syntax colors](images/syntax.png)

## Layout commands

Right-click a file's tab.

![The right-click menu of a tab](images/tab-menu.png)

- **Prettify** lays out JSON (2 spaces, 4 spaces, tabs or minified) and XML. If
  the file is not well formed, nothing changes and the line is named.
- **Indent with tabs** and **Indent with spaces** convert the indentation at the
  start of lines. A choice that would break the file is greyed out.
- **Undo** takes a whole change back.

## Indentation warnings

A red squiggle marks a tab used for indentation in YAML, a Makefile recipe line
that starts with spaces, and mixed tabs and spaces in Python. Right-click it for
the reason and to fix the file.

![A YAML file with indentation mistakes underlined](images/indentation.png)

## Not supported

Completion, error checking, running programs and choosing a file's language by
hand.
