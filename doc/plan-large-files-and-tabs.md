# Plan: large files and many tabs

Status: partly built (2026-12-06). Researched 2026-12-05.

Built: the paged read-only viewer for files over 1 MB (`PagedView`, on `PagedText`), the
warning for files of 20 MB and more, unloading of old tabs past a memory budget, and
scrolling tabs. Not built: measuring, the plain editor mode for 1–20 MB, loading in a thread,
the real memory use, the fixed tab limit.

## What is wanted

1. Small files simply load.
2. Very big files are not loaded whole: they open in pages, more is read while
   scrolling, and parts far from view are dropped from memory and read again on
   scrolling back.
3. With many tabs and high memory use, tabs are removed from memory and reloaded
   when clicked.
4. A limit on open tabs, with a warning asking to close some.

## Where Inkwell is today

- `EditorView::Load()` reads the whole file into a buffer and copies it into a
  `BTextView`.
- Colored files also keep two bytes of color bookkeeping per byte of text.
- Each Markdown tab (preview) and each rich text tab has its own web view,
  probably the largest cost per tab. Not measured.
- Colors and indentation checks stop above 512 KiB, spell checking above 2 MiB.
- Measured on Haiku R1/beta6 in a virtual machine: a 10,000 line C++ file
  (about 112 KB) opens in about 3.4–4.1 s without colors and 4.0–9.4 s with
  them. So `BTextView` is already slow far below what counts as "big".
- Tabs that don't fit the window width can't be reached.

## What the research found

- Haiku reports memory with `get_system_info()`: `max_pages`, `used_pages` and
  `cached_pages`, in units of `B_PAGE_SIZE`
  ([Kernel Kit](https://www.haiku-os.org/legacy-docs/bebook/TheKernelKit_SystemInfo.html),
  [OS.h](https://github.com/haiku/haiku/blob/master/headers/os/kernel/OS.h)).
  A program's own use is the sum of `ram_size` over its areas
  ([forum](https://discuss.haiku-os.org/t/can-a-process-query-its-resident-memory-size/9785)).
- `mmap()` and `madvise()` are available (`sys/mman.h`).
- No public low-memory notification for applications was found in the Haiku OS
  headers, so Inkwell would have to check now and then. Worth asking on the
  Haiku forum.
- Editors that open huge files map or read only what is shown, index line starts
  in the background and keep edits apart from the original file: the *piece
  table* used by [vis](https://github.com/8l/vis) and
  [VS Code](https://code.visualstudio.com/blogs/2018/03/23/text-buffer-reimplementation).
- `BTextView` holds all of its text itself. It can't be given a window onto a
  file without confusing scrolling, selection, undo and saving, so real paging
  needs a view of our own.

## Recommendation

### Step 0: measure

Time and memory for 100 KB, 1 MB, 10 MB and 100 MB files, with word wrap on and
off, and memory per tab of each kind. The limits below are guesses until then.

### Three sizes of file

| Size (to be tuned) | Behavior |
|---|---|
| Up to 1 MB | As today |
| 1–20 MB | Plain editor: word wrap, colors, spelling and preview off; a note says why |
| Above 20 MB | Read-only paged viewer |

Before loading, check the size against free memory and ask if it looks too big.
Read in a separate thread, so the window stays responsive and loading can be
cancelled.

### Paged viewer

- A `BView` that draws only the visible lines.
- A line index built in the background: the offset of every, say, 1000th line.
- Reading with `BFile::ReadAt()` in blocks (for example 64 KB), keeping the most
  recently used blocks up to a fixed budget. This is easier to control than
  `mmap()` and behaves predictably if the file shrinks.
- 64-bit offsets throughout.
- Find, copy and go to line, working block by block.
- If the file changes on disk, say so and rebuild the index.

Editing huge files (a piece table over the original) is a later, much larger
step. Do it only if the viewer turns out not to be enough.

### Many tabs

- Remember for each tab when it was last shown.
- When Inkwell exceeds its memory budget, unload the least recently used tabs:
  first hidden web previews, then whole unchanged documents.
- **Never unload a tab with unsaved changes.**
- Keep path, cursor, scroll position and pane layout, and restore them on click.
- On reload, notice a file that changed or disappeared. Undo history is lost,
  so don't unload a tab that was just edited and saved.
- Mark unloaded tabs subtly.

### Limit

Prefer a memory budget to a fixed number, because twenty small text files cost
little and a few web views cost a lot. Show the warning when nothing more can be
unloaded and the budget is reached, naming the largest tabs. A high fixed limit
(for example 50) is a simple safety net.

A way to reach tabs that don't fit (a tab list menu or scrolling tabs) is needed
before many tabs are practical.

## Todo

- [ ] Measure (step 0). The budget (128 MB) and the preview cost (8 MB) in `TabBudget` are
  guesses
- [x] Tab list for tabs that don't fit: arrows, mouse wheel, right click on an arrow
- [ ] Size check and plain mode for large files. Instead of the plain editor for 1–20 MB, files
  over 1 MB open in the viewer, read-only
- [ ] Loading in a thread, with cancel. The viewer indexes in steps of 2 MB every 20 ms on the
  window's thread
- [ ] Memory use and budget from the system (`get_system_info()`). The budget now counts estimates
- [x] Unload and reload unchanged tabs (not rich text, not tabs with changes, not the tab shown;
  undo history is lost; cursor line and scroll position are kept; name grayed)
- [ ] Warning at the limit: one alert when nothing more can be unloaded; it does not name the
  largest tabs yet, and there is no fixed limit
- [x] Line index and block cache, with unit tests (`PagedText`, `TabBudget`)
- [x] Paged read-only viewer: scroll bar, wheel, keys, go to line, copy lines. Missing: find,
  horizontal scrolling, word wrap
- [x] Warning for files of 20 MB and more, with *Open anyway*
