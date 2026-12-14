# TextFileViewer Examples

Two sketches for the `TextFileViewer` class: one viewer on one file, and a menu of files with a viewer class of its own.

## What You'll Learn

- How to show a text file and move through it
- How to follow a file that grows, such as a log
- How to open a viewer from a menu and lead back to the menu

## What It Does

| Sketch | What it does |
| --- | --- |
| [SimpleTextFileViewer](SimpleTextFileViewer/README.md) | One viewer on the file `readme.txt`. |
| [ComprehensiveTextFileViewer](ComprehensiveTextFileViewer/README.md) | A menu of four files; the log among them opens in a viewer of the sketch's own that follows the file and adds a position bar. |

`TextFileViewer` is a `ContentScreen` that shows a text file from the SD card, one page at a time. It keeps only the current page in memory. Lines are not wrapped: a line that is longer than the display is cut, and the view can be moved sideways. A `<` or `>` at the edge marks lines that go on beyond it.

- The header shows the name of the file, unless the sketch sets another title.
- The last row of the content is a status line such as `Page 3/12  Col 11  Auto`: the page, the first column shown when the view is moved, and whether auto-paging is on.
- With auto-paging the viewer looks at the file once a second and shows its last page when the file has grown. That is meant for a log that is being written.
- A file that cannot be read does not close the viewer. It shows "No SD card", "SD card not working", "Card not FAT16/32", "Cannot open file", "Cannot read file" or "Out of memory" in place of the text.
- A file name has to fit the 8.3 form of the SD library: up to eight characters, a dot and up to three more.

## Controls

These are the controls of every `TextFileViewer`. The footer shows the hints for those that do something at that moment. A small display, 128x64 or 160x128, has no footer: there the hints show only under a message, such as an error.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Page` | UP, DOWN | Previous or next page |
| `[^v] Retry` | UP, DOWN | Count the file again while it has no page: after an error, or for an empty file |
| `[<>] Scroll` | LEFT, RIGHT | Move the view five characters to the left or right |
| `[S] Auto` | SELECT, joystick press | Switch auto-paging on or off |
| `[M] Back` | MENU | Go to the back screen. The hint is shown only where one was set with `setBackScreen()` |

The direction buttons repeat while they are held. The joystick pages and scrolls like them once the sketch has called `M1Shield.activateJoystick()`.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- An SD card (FAT16 or FAT32, see [SD Cards](../../../docs/Compatibility.md#sd-cards)) in the slot of the shield; each sketch page says what it has to hold

## See Also

- [TextFileViewer reference](../../../docs/TextFileViewer.md)
- [FileBrowser examples](../FileBrowser/README.md): choose the file on the card instead of naming it in the sketch
- [BinaryFileViewer examples](../BinaryFileViewer/README.md): the same for files that are not text
- [UI examples](../README.md)
