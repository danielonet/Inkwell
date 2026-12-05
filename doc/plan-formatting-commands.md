# Plan: formatting and indentation commands

Status: the first version shipped in 0.6.0. Researched 2026-12-05.

## What is wanted

Help with formats where layout matters, such as JSON and YAML: a prettify
button, and perhaps tab indentation for scripts.

Decided since the first note: the icon toolbar is for rich text only. Other
types use the menu on a right click of their tab.

## Done in 0.6.0

| Wish | How |
|---|---|
| Prettify JSON | Tab menu: 2 spaces, 4 spaces, tabs or minified |
| Prettify XML | Tab menu, indented with tabs |
| Tab indentation for scripts | Tab menu: *Indent with tabs* and *Indent with spaces* |
| Broken YAML | Red squiggle under tab indentation, with a fix |
| Makefiles and Python | The same for space-indented recipe lines and mixed indentation |

## Found while researching: Prettify is too forgiving

The JSON check in 0.6.0 accepts some text that is not valid JSON, without a
warning, and leaves it as it is:

| Input | Problem |
|---|---|
| `[1,2,]` and `{"a":1,}` | Trailing comma |
| `[01]` | Leading zero |
| `[1.2.3]` | Not a number |

No content is lost, but a successful Prettify suggests the file is valid.
Numbers are now checked properly (after 0.6.0). Trailing commas should still be
reported in `.json` while staying allowed in `.jsonc` and `tsconfig.json`.

## What the research found

Common conventions for indentation:

| Files | Convention |
|---|---|
| Python | 4 spaces; tabs only to match existing code ([PEP 8](https://peps.python.org/pep-0008/)) |
| Shell | [shfmt](https://man.archlinux.org/man/shfmt.1.en) uses tabs by default; [Google's guide](https://google.github.io/styleguide/shellguide.html) asks for 2 spaces |
| YAML | Spaces only; [yamllint](https://yamllint.readthedocs.io/) checks that the width stays consistent |
| Makefile | Recipe lines must start with a tab |
| Haiku C++ | Tabs, shown 4 wide ([guidelines](https://www.haiku-os.org/development/coding-guidelines)) |

There is no single right answer for shell scripts, so Inkwell should offer both
and follow what a file already does.

## Next steps, in order of usefulness

1. Fix the JSON strictness above.
2. **Keep the indentation on Enter.**
3. **Tab and Shift+Tab indent and unindent selected lines.**
4. Show the file's indentation (tabs, or how many spaces) in the tab menu, and
   use it for new lines.
5. Read `.editorconfig`, which many projects use to state their indentation.
6. Show spaces and tabs on request.
7. YAML checks beyond tabs: uneven indentation and duplicate keys.
8. Prettify for more types. CSS is manageable. HTML is easy to damage. YAML must
   keep comments, anchors and block text, so only do it with a real parser.
   For shell scripts, consider running `shfmt` if installed; whether Haiku
   packages it was not checked.

## Todo

- [x] Strict JSON numbers, with tests
- [ ] Strict JSON commas, with tests
- [ ] Auto-indent
- [ ] Indent and unindent selection
- [ ] Detected indentation shown and used
- [ ] `.editorconfig`
- [ ] Try the Python indentation warning by hand on Haiku (unit tests only so far)
