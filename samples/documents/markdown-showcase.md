# Heading level 1: Inkwell Markdown showcase

Use this file to check the preview by hand. Show both panes with View ▸ Editor
(Alt+1) and View ▸ Preview (Alt+2). The last section lists what Inkwell does
**not** render yet, so you know which output is expected.

## Heading level 2: Headings

### Heading level 3

#### Heading level 4

##### Heading level 5

###### Heading level 6

## Closed heading style ##

### Heading with **bold**, *italic*, `code` and a [link](https://www.haiku-os.org)

## Text styles

Plain, *italic*, _also italic_, **bold**, __also bold__, ***bold italic***
and `inline code`. A snake_case_name stays as it is. Escaped characters:
\*not italic\*, \# not a heading, \[not a link\].

These two source lines
form one paragraph.

Unicode: café, naïve, Zürich, שלום, Ελληνικά, → ✓ — “quotes” …

## Links

- Web: [Haiku project](https://www.haiku-os.org)
- Automatic: <https://github.com/danielonet/Inkwell>
- Mail: <someone@example.com>
- Another file (opens in a new tab): [the linked note](linked-note.md)
- An RTF file: [formatting.rtf](formatting.rtf)
- A missing file (should show an error): [nowhere](no-such-file.md)

## Lists

- First bullet
- Second bullet with **bold** text
  - Nested once
    - Nested twice
      - Nested three times
- Back at the top

* Asterisk bullet
+ Plus bullet

1. First step
2. Second step
   1. Sub-step
   2. Another sub-step
3. Third step

## Quotes

> A quote with *italic*, `code` and a [link](https://www.haiku-os.org).
> A second quoted line.
>
> > Nested once.
> >
> > > Nested twice.
> > > > Nested three times.
>
> Back to the first level.

## Tables

### Simple table

| Name   | Type     | Size |
|--------|----------|------|
| Inkwell | editor  | small |
| Haiku   | system  | large |

### Column alignment

| Left | Center | Right |
|:-----|:------:|------:|
| a    | b      | c     |
| longer value | mid | 12345 |

### Formatting inside cells

| Style | Example |
|---|---|
| Bold | **strong** |
| Italic | *leaning* |
| Code | `make -C tests test` |
| Link | [Haiku](https://www.haiku-os.org) |
| Pipe | a \| b |
| Empty cell | |

### Wide table with wrapping (resize the preview pane)

| Feature | Description | Notes |
|---|---|---|
| Sidebar | Shows linked files and folders, loads folders lazily and follows changes made on disk by other programs. | Toggle with Alt+0 |
| Spell checking | Draws red squiggles under unknown words and offers suggestions when you right-click one of them. | Prose files only |
| Themes | Recolors the editor, the preview and the sidebar but leaves menus, tabs and window frames alone. | View ▸ Theme |

### Many columns

| Jan | Feb | Mar | Apr | May | Jun | Jul | Aug | Sep | Oct | Nov | Dec |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |

### Table without outer pipes

Key | Value
--- | ---
one | 1
two | 2

## Code blocks

```cpp
int
main()
{
	// Misspeled words in code are not underlined.
	return 0;
}
```

~~~sh
pkgman install haiku_devel makefile_engine
make && ./objects.*/Inkwell
~~~

````
A longer fence can contain ``` three backticks.
````

## Mermaid diagrams

Each block below should appear as a drawn diagram.

### Flowchart

```mermaid
flowchart TD
    A[Open file] --> B{Markdown?}
    B -- yes --> C[Editor and preview]
    B -- no --> D[Editor only]
    C --> E[(Save)]
    D --> E
```

### Sequence diagram

```mermaid
sequenceDiagram
    participant U as User
    participant I as Inkwell
    participant D as Disk
    U->>I: Alt+S
    I->>D: write file
    D-->>I: ok
    I-->>U: clear the unsaved mark
```

### Class diagram

```mermaid
classDiagram
    class BWindow
    class MainWindow
    class EditorView
    BWindow <|-- MainWindow
    MainWindow o-- EditorView
```

### State diagram

```mermaid
stateDiagram-v2
    [*] --> Clean
    Clean --> Modified: type
    Modified --> Clean: save
    Clean --> [*]: close
```

### Gantt chart

```mermaid
gantt
    title Release
    dateFormat YYYY-MM-DD
    section 0.3.0
    Build   :done, 2026-12-01, 2d
    Test    :active, 2026-12-03, 3d
```

### Pie chart

```mermaid
pie title Files in a notes folder
    "Markdown" : 60
    "RTF" : 15
    "Plain text" : 25
```

## Horizontal rules

---

***

___

## Spell checking

This sentense has a mispeled wrod. Right-click one for suggestions.

## More syntax

Underlined heading
==================

- [ ] An open task has an empty box
- [x] A done task has a ticked box

~~This text is struck through.~~

A picture from the same folder: ![the Inkwell icon](icon.png)

A [reference link][haiku] works too, and so does a bare address:
https://www.haiku-os.org

- A list item whose text
  continues on the next line stays in the list.

[haiku]: https://www.haiku-os.org

## Simple HTML

Basic formatting tags work: <b>bold</b>, H<sub>2</sub>O, <kbd>Alt</kbd> and a<br>line break.

<p align="center"><img src="icon.png" alt="the Inkwell icon" width="48"><br>A centered picture and caption.</p>

## Web pictures

This badge is on the web. It only appears with View ▸ Load web images:

![a badge](https://img.shields.io/badge/web-picture-blue)

## Not supported

Expected: other HTML is shown as typed, for safety, and footnotes are not
handled.

<button>A button tag</button> stays visible.

Footnotes[^1] are not handled.
