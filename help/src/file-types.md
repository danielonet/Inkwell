## other

**Supported:** Files of no known type open as text.

**Not supported:** Colors and Prettify. Binary files open read-only after a warning. This
and the other pages hold for files up to 1 MB: bigger files of any type open read-only, without
colors, in a viewer, and files of 20 MB or more only after a warning.

**Sample:** none comes with Inkwell.

## text

**Supported:** Writing with word wrap; spelling.

**Not supported:** Other encodings than UTF-8.

**Sample:** none comes with Inkwell.

## markdown

**Supported:** Live preview, tables, task lists, diagrams, spelling, reading mode. See [Markdown](markdown.html).

**Not supported:** Footnotes; most HTML.

**Sample:** `samples/documents/markdown-showcase.md`

## rtf

**Supported:** Editing the formatted page with a toolbar, spelling, reading mode. See [Rich text](rich-text.html).

**Not supported:** Creating tables, pictures or links; footnotes and comments are lost on saving.

**Sample:** `samples/documents/rich-document.rtf`

## pdf

**Not supported:** Reading PDF files. They can only be looked at as read-only bytes; use a PDF viewer such as BePDF.

**Sample:** none comes with Inkwell.

## picture

**Not supported:** Showing or editing pictures. They can only be looked at as read-only bytes; use ShowImage. Markdown previews show pictures.

**Sample:** `samples/documents/icon.png`

## archive

**Not supported:** Opening or unpacking archives and packages. Use Expander.

**Sample:** none comes with Inkwell.

## json

**Supported:** Colors; Prettify as 2 spaces, 4 spaces, tabs or minified. Comments are kept.

**Not supported:** Checking against a schema; sorting keys.

**Sample:** `samples/data/colors.json`

## xml

**Supported:** Colors; Prettify with one item per line.

**Not supported:** Checking against a DTD or schema.

**Sample:** `samples/data/colors.xml`

## yaml

**Supported:** Colors; a red squiggle under tabs used for indentation, with a fix.

**Not supported:** Prettify; full checking of the format.

**Sample:** `samples/data/colors.yml`

## ini

**Supported:** Colors for sections, names and values.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/data/colors.ini`

## toml

**Supported:** Colors for tables, names and values.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## csv

**Supported:** Every column has its own color, so a value can be followed down its column. The separator is the comma, semicolon or tab that the first line uses most. *Align columns* in the tab menu pads the values to the width of their column, and *Compact columns* takes the padding away again.

**Not supported:** A table view; sorting; indentation commands, because white space is data.

**Sample:** `samples/data/people.csv`

## diff

**Supported:** Colors for added, removed and header lines.

**Not supported:** Applying patches; indentation commands.

**Sample:** `samples/beos-type/beos-type-changes`

## rdef

**Supported:** Colors for resource definitions.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## shell

**Supported:** Colors for keywords, strings, variables and comments.

**Not supported:** Completion, error checking, running the script.

**Sample:** `samples/scripts/colors.sh`

## makefile

**Supported:** Colors; a red squiggle under recipe lines that start with spaces, with a fix.

**Not supported:** Running make; Indent with spaces, which would break recipes.

**Sample:** none comes with Inkwell.

## cmake

**Supported:** Colors for commands, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## dockerfile

**Supported:** Colors. Names beginning `Dockerfile.` count too.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## powershell

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## batch

**Supported:** Colors for commands and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## recipe

**Supported:** Colors for HaikuPorts recipes, as shell scripts.

**Not supported:** Checking or building the recipe.

**Sample:** none comes with Inkwell.

## c

**Supported:** Colors for keywords, strings, numbers, comments and the preprocessor.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## cpp

**Supported:** Colors for keywords, strings, numbers, comments and the preprocessor.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/colors.cpp`

## header

**Supported:** Colors for headers, as C++.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## python

**Supported:** Colors; a red squiggle where tabs and spaces are mixed, with a fix.

**Not supported:** Completion, error checking, running the script.

**Sample:** `samples/code/colors.py`

## javascript

**Supported:** Colors for keywords, strings, numbers and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## typescript

**Supported:** Colors for keywords, types, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## java

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/Greeting.java`

## html

**Supported:** Colors for tags, attributes, styles and scripts.

**Not supported:** A preview of the page.

**Sample:** none comes with Inkwell.

## css

**Supported:** Colors for selectors, properties, values and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## csharp

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.cs`

## go

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.go`

## rust

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.rs`

## php

**Supported:** Colors for keywords, variables, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## ruby

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## sql

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Connecting to a database or running queries.

**Sample:** none comes with Inkwell.

## kotlin

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.kt`

## swift

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.swift`

## lua

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.lua`

## perl

**Supported:** Colors for keywords, variables, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** none comes with Inkwell.

## r

**Supported:** Colors for keywords, strings and comments. A `.r` file counts as Rez instead if its attribute or contents say so.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.R`

## dart

**Supported:** Colors for keywords, types, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.dart`

## julia

**Supported:** Colors for keywords, types, macros, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.jl`

## fortran

**Supported:** Colors for keywords, types, strings and comments, in any case.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.f90`

## cobol

**Supported:** Colors for keywords, picture clauses, strings and `*>` comments, in any case. Fixed form comments with `*` in column 7 are not colored.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.cob`

## pascal

**Supported:** Colors for keywords, types, strings and comments in braces, `(* *)` and after `//`.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.pas`

## ada

**Supported:** Colors for keywords, types, strings and `--` comments, in any case.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.adb`

## haskell

**Supported:** Colors for keywords, types, strings, and line and block comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.hs`

## lisp

**Supported:** Colors for keywords, strings and comments; also Scheme and Emacs Lisp.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.lisp`

## prolog

**Supported:** Colors for keywords, predicates, strings and comments.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/code/greeting.pro`

## jam

**Supported:** Colors for Jamfiles.

**Not supported:** Running jam.

**Sample:** `samples/haiku/Jamfile`

## packageinfo

**Supported:** Colors for `.PackageInfo` files.

**Not supported:** Checking or building packages.

**Sample:** `samples/haiku/example.PackageInfo`

## catkeys

**Supported:** Colors that tell the tab separated columns apart.

**Not supported:** Indentation commands, because tabs are data; building catalogs.

**Sample:** `samples/haiku/translations.catkeys`

## yab

**Supported:** Colors for keywords, strings and comments.

**Not supported:** Running programs. The `#!` line is not colored as a comment.

**Sample:** `samples/haiku/hello.yab`

## rez

**Supported:** Colors for Rez resource sources.

**Not supported:** Compiling resources.

**Sample:** `samples/haiku/resources.r`

## assembly

**Supported:** Colors for instructions, labels and comments.

**Not supported:** Assembling.

**Sample:** `samples/code/boot.S`

## lex-yacc

**Supported:** Colors for lex and yacc grammars.

**Not supported:** Generating parsers.

**Sample:** `samples/code/parser.y`

## m4

**Supported:** Colors for Autotools input and m4 macros.

**Not supported:** Running Autotools.

**Sample:** `samples/scripts/configure.ac`

## awk

**Supported:** Colors for awk programs.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/scripts/count-words.awk`

## tcl

**Supported:** Colors for Tcl and Tk scripts.

**Not supported:** Completion, error checking, running the file, Prettify.

**Sample:** `samples/scripts/window.tcl`

## po

**Supported:** Colors for gettext translations.

**Not supported:** Compiling translations.

**Sample:** `samples/data/de.po`

## tex

**Supported:** Colors for commands, math and comments.

**Not supported:** Typesetting or a preview.

**Sample:** `samples/documents/letter.tex`

## calendar

**Supported:** Colors for names and values.

**Not supported:** A calendar view; indentation commands.

**Sample:** `samples/mail-and-contacts/meeting.ics`

## vcard

**Supported:** Colors for names and values.

**Not supported:** An address book view; indentation commands.

**Sample:** `samples/mail-and-contacts/contact.vcf`

## email

**Supported:** Colors for headers and quoted lines. Saved mail is found by its `BEOS:TYPE` attribute.

**Not supported:** Sending mail, decoding attachments; indentation commands.

**Sample:** `samples/mail-and-contacts/message.eml`
