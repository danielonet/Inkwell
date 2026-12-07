# Coding standards

Inkwell follows the
[Haiku coding guidelines](https://www.haiku-os.org/development/coding-guidelines).
This page lists the rules that matter most here, and where Inkwell differs.
It covers the C++ in `src/`, `tests/` and `tools/`, not `preview/` or `third_party/`.

`make -C tests test` checks part of this (`tests/check_style.py`, and
`-Wold-style-cast` for the portable sources). The rest is checked in review.

## Layout

- Indent with tabs, shown 4 wide. Lines are at most 100 columns.
- Two blank lines between functions, after the license comment and around the
  contents of an include guard. No trailing white space.
- In a function definition the return type, the name and the opening brace each
  start a line. Other braces open on the same line.
- A body of one line has no braces; a longer one has them.
- A wrapped line is indented by at least one tab and starts with the operator.
- Constructor initializers go one per line, under a `:` on its own line.
- In a class, private methods and fields each get their own `private:`.

## Names

| What | Form |
|---|---|
| Types and functions | `UpperCamel` |
| Variables | `lowerCamel` |
| Members, constants, statics, globals | `fName`, `kName`, `sName`, `gName` |
| Private methods | `_Name` |
| Message codes and enum values | `MSG_NAME`, `FILE_NAME`, as in the Be API |

Use whole words in US English. Single letters are only for loop indices
(`i`, `j`, `k`), the current character (`c`), coordinates (`x`, `y`) and the two
sides of a comparison (`a`, `b`).

## Headers

- The guard is the file name: `FILE_NAME_H`.
- A source file includes its own header first. Then come these groups, in this
  order, each sorted and separated by a blank line: C and POSIX, C++ standard
  library, Haiku, third party, Inkwell.

## Code

- C++11. `NULL`, not `nullptr`.
- C++ casts only.
- Compare explicitly: `pointer != NULL`, `(flags & kBit) != 0`. Constants go on
  the right.
- No assignment inside `if` or `while`. No `else` after `return`.
- Keep file-local things `static` or in an anonymous namespace.
- In Haiku code use `int32`, `uint32`, `status_t`, `off_t` and `BString`.
- Check every result that can lose user data: reading, writing, resizing.
- A file is never emptied before its new contents are known to fit.
- No dead or commented-out code.

## Where Inkwell differs from Haiku

| Rule | Inkwell | Why |
|---|---|---|
| Haiku types and `BString` | `FileType`, `HelpTopics`, `Highlight`, `Manual`, `MarkdownHtml`, `PagedText`, `Rtf`, `RtfHtml`, `Spell`, `TabBudget`, `TextFacts`, `TextSearch` and `Tidy` use `std::string`, `std::vector`, `int`, `size_t` and `uint32_t`, and include no Haiku headers | They are tested on any computer |
| `AutoLocker` | `BAutolock` | `AutoLocker` is a private header |
| `BObjectList` | `std::vector` and other standard containers are fine | Shared with the portable code |
| Methods defined outside the class | A class private to one `.cpp` file may define them inside | They are read together |

## Comments and documentation

Comments explain why. Don't restate the code.

Documentation comments are kept to a minimum:

- Every class and struct declared at the top level of a header gets one short
  `/*! ... */` comment: what it is for.
- A public method, or a public function of a header's namespace, gets one only
  if its name and signature leave something out: ownership, failure, side
  effects or the format of a string.
- Nothing else gets documentation comments: no private or protected members, no
  fields, no definitions in `.cpp` files, no `\param` or `\return` lists.
- Aim for one or two lines.

```cpp
/*! One open file, with a preview beside it for Markdown. */
class EditorView : public BView {
public:
	/*! False, with the line, if the file is not well formed. */
	bool	Prettify(tidy::Layout layout, size_t& errorLine);

	bool	IsReadOnly() const;
```

## Before a change is done

- `make -C tests test` passes. New logic goes in a portable module with tests.
- `make -C tests coverage` passes: the tests run at least 90% of the lines of
  each portable source. GitHub Actions runs both on every pull request.
- On Haiku, `make` shows no new warnings.
- Anything visible has been tried in the running application.
- Style cleanups and changes in behavior go in separate commits.
