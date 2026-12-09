# Markdown

A Markdown file opens with the editor beside a live preview. Opened from
Tracker, it is shown in reading mode: the preview alone, read-only, without the
sidebar and the bars.

![A Markdown file with its preview](images/window.png)

| To | Do |
|---|---|
| Show or hide the editor | View ▸ Editor (Alt+1) |
| Show or hide the preview | View ▸ Preview (Alt+2) |
| Edit a file shown for reading | Click the pencil at the top right of the preview |
| Read without the editor and the bars | Click the eye at the top right of the preview, or View ▸ Reading mode (Alt+3) |
| Fetch pictures from the web | View ▸ Load web images |
| Follow a link | Click it in the preview |
| Copy a code block | Point at the block in the preview and click **Copy**, which appears in its corner |

## Supported

CommonMark with tables, task lists, strikethrough and bare web links; colored
code blocks; `mermaid` diagrams; simple HTML such as `<img>`, `<br>`, `<sub>`
and `<details>`.

## Not supported

Footnotes. Other HTML tags are shown as text, and styles and scripts are
removed. **Load web images** is off at first, because fetching a picture tells
its server your address.
