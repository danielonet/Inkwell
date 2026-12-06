# Plan: missing file types, JavaScript and Node.js

Status: proposal. Researched 2026-12-05 against version 0.6.0.

## What is wanted

Find popular Haiku file types that are missing, and look at JavaScript and
Node.js support. See also
[plan-syntax-highlighting-and-file-icons.md](plan-syntax-highlighting-and-file-icons.md).

## Supported today

| Types | Colors | Prettify | Indentation warning | Other |
|---|---|---|---|---|
| Markdown | in the preview | | | Live preview, spelling |
| Rich text | | | | Formatted editing, spelling |
| Plain text | | | | Spelling |
| JSON | yes | yes | | |
| XML | yes | yes | | |
| YAML | yes | | yes | |
| Makefile | yes | | yes | |
| Python | yes | | yes | |
| C, C++, headers, Java, C#, Go, Rust, PHP, Ruby, Swift, Kotlin, Dart, Lua, Perl, R, Julia, Fortran, COBOL, Pascal, Ada, Haskell, Lisp, Prolog, SQL | yes | | | |
| JavaScript, TypeScript, HTML, CSS | yes | | | |
| Shell, PowerShell, batch, CMake, Dockerfile | yes | | | |
| INI, TOML, diff, `.rdef`, `.recipe` | yes | | | |
| CSV, TSV | a color for each column | | | Align and compact columns |
| PDF, pictures, archives, programs | | | | Warning; read-only if opened |

*Indent with tabs* and *Indent with spaces* are on the tab menu of text files,
except where they would break the format.

## Haiku types

The text types known to Haiku R1/beta6 (`/boot/system/data/mime_db/text`)
include `x-jamfile`, `x-makefile`, `x-source-code`, `x-patch`, `x-rez`,
`x-vnd.be.resourcedef`, `x-email`, `calendar` and `vcard`.

| Type | Names | Today | Priority | Notes |
|---|---|---|---|---|
| Jam | `Jamfile`, `Jambase`, `*.jam` | not recognized | high | [Haiku's build tool](https://www.haiku-os.org/docs/develop/build/jam.html) |
| Package information | `.PackageInfo` | not recognized | high | [Name and value pairs](https://www.haiku-os.org/docs/develop/packages/BuildingPackages.html) |
| Translation catalogs | `*.catkeys` | **treated as `.rdef`** | high | Tab separated text, not a resource file; needs its own type |
| yab | `*.yab` | not recognized | medium | BASIC for Haiku, packaged as `yab` |
| Rez | `*.r` | taken for the R language | low | Tell apart by content or leave as is |
| Assembly | `*.S`, `*.asm` | not recognized | medium | |
| Lex and yacc | `*.l`, `*.y` | not recognized | low | |
| Autotools | `configure.ac`, `*.m4`, `*.am` | not recognized | low | Common in ported software |
| awk, Tcl | `*.awk`, `*.tcl` | not recognized | low | |
| Translations | `*.po` | not recognized | low | |
| TeX | `*.tex`, `*.bib` | not recognized | low | |
| Calendar, contacts, mail | `*.ics`, `*.vcf`, mail files | not recognized | low | |

Also worth handling on Haiku:

- Many files have no extension but a type in the `BEOS:TYPE` attribute. Using it
  when the name says nothing would recognize more files.
- StyledEdit keeps text styles in file attributes. Inkwell reads only the file's
  contents; what saving does to those attributes needs checking.

Added after 0.6.0: all types in the table, each with an icon, colors and a file
in `samples/`. `.r` files are told apart by the attribute or their contents.
Mail files, which have no extension, are found by `BEOS:TYPE`.

## JavaScript and Node.js

Node.js has been available [since 2019](https://www.haiku-os.org/blog/return0e/2019-09-19_nodejs_now_available_in_haiku/).
On R1/beta6 the HaikuPorts repository offers `nodejs20`, `nodejs22`,
`nodejs24` and `npm`.

| Item | Today | To do |
|---|---|---|
| `.js`, `.mjs`, `.cjs`, `.jsx` | colored | |
| `.ts`, `.tsx` | colored | |
| `.mts`, `.cts` | not recognized | add as TypeScript |
| Scripts starting `#!/usr/bin/env node` | recognized | |
| `package.json` | JSON | warn about comments, which [Node.js rejects](https://builtin.com/articles/json-with-comments) |
| `tsconfig.json` | JSON, comments kept | allow comments and trailing commas on purpose |
| `.jsonl`, `.ndjson` | not recognized | color as JSON; never prettify |
| `.json5` | not recognized | color; prettify needs its own rules |
| `.npmrc` | not recognized | color as INI |
| `.nvmrc` | not recognized | plain text |
| `.env.local` and similar | not recognized | treat `.env.*` as INI |
| `.vue`, `.svelte` | not recognized | color as HTML with script and style |

Not checked yet: how well template literals, regular expressions and JSX are
colored. A sample file with these would show it.

Running scripts, completion and error checking would turn Inkwell into an IDE.
Haiku has [Genio](https://depot.haiku-os.org/__multipage/pkg/genio) for that;
keeping Inkwell a light editor is recommended.

## Todo

- [x] Own type for `.catkeys`
- [x] Jam and `.PackageInfo`
- [ ] `.mts`, `.cts`, `.npmrc`, `.env.*`, `.jsonl`
- [ ] JavaScript sample file and fixes for what it shows
- [x] `.yab`, assembly and the other Haiku types in the table above
- [ ] `.vue`, `.svelte`
- [x] Fall back to the `BEOS:TYPE` attribute
- [ ] Check styled text attributes when saving
