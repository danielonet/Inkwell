# Code and data files

## Syntax colors

Code, script and data files are colored to match the theme. Switch this with
**View ▸ Syntax colors**. It is a reading aid, not a parser, so unusual
constructs may be colored wrongly. Files over 512 KiB stay plain.

![A source file with syntax colors](images/syntax.png)

Every column of a CSV or TSV file has its own color (a rainbow of eight, then
again), and the separators are grey. The picture shows a file after **Align
columns**.

![A CSV file with a color for each column, aligned](images/csv-columns.png)

The file types page of each language lists what is colored. Inkwell knows C,
C++, Python, JavaScript, TypeScript, Java, C#, Go, Rust, Kotlin, Swift, Dart,
Lua, Perl, R, Julia, Fortran, COBOL, Pascal, Ada, Haskell, Lisp, Prolog, PHP,
Ruby, SQL and more; the `samples/code` folder has a small file for most of them
(Help ▸ Open sample files).

## Layout commands

Right-click a file's tab.

![The right-click menu of a tab](images/tab-menu.png)

- **Prettify** lays out JSON (2 spaces, 4 spaces, tabs or minified) and XML. If
  the file is not well formed, nothing changes and the line is named.
- **Align columns** and **Compact columns** (CSV, TSV) pad every value to the
  width of its column, with numbers flush right, and take the padding away
  again. Only spaces around values change. Quoted values may hold separators and
  line breaks.
- **Indent with tabs** and **Indent with spaces** convert the indentation at the
  start of lines. A choice that would break the file is greyed out.
- **Go to line…** asks for a line number and moves there.
- **Undo** takes a whole change back.

## Indentation warnings

A red squiggle marks a tab used for indentation in YAML, a Makefile recipe line
that starts with spaces, and mixed tabs and spaces in Python. Right-click it for
the reason and to fix the file.

![A YAML file with indentation mistakes underlined](images/indentation.png)

## Not supported

Completion, error checking, running programs and choosing a file's language by
hand.
