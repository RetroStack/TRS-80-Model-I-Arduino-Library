# BinaryFileViewer Examples

Two sketches for the `BinaryFileViewer` class: one viewer on one file, and a menu of files with a viewer class of its own.

## What You'll Learn

- How to show a file as a hex dump and move through it
- How to read where the viewer is in the file
- How to add a control of your own to the viewer

## What It Does

| Sketch | What it does |
| --- | --- |
| [SimpleBinaryFileViewer](SimpleBinaryFileViewer/README.md) | One viewer on the file `firmware.bin`. |
| [ComprehensiveBinaryFileViewer](ComprehensiveBinaryFileViewer/README.md) | A menu of three files that open in a viewer of the sketch's own, which jumps through the file and reports its place on the progress bar and on Serial. |

`BinaryFileViewer` is a `ContentScreen` that shows any file from the SD card as a hex dump, one page at a time. A row holds the offset of its first byte, the bytes in hex and, where the display has room for it, the same bytes as characters. Only the current page is kept in memory.

- The header shows the name of the file, unless the sketch sets another title.
- Where the content has eight rows or more, the last one is a status line such as `Page 3/74  0150-01F7 of 3000`: the page, the offsets of the first and last byte shown and the size of the file, in hex.
- A file that cannot be shown does not close the viewer. It shows "No SD card", "SD card not working", "Card not FAT16/32", "Cannot open file", "Cannot read file" or "Out of memory" in place of the dump. The direction buttons and SELECT read the card again, and a sketch can read the file again with `refreshFile()`.
- A file name has to fit the 8.3 form of the SD library: up to eight characters, a dot and up to three more.

## Controls

These are the controls of every `BinaryFileViewer`. The footer shows the hints for those that do something at that moment. A small display, 128x64 or 160x128, has no footer: there the hints show only under a message, such as an error or an empty file.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Page` | UP, DOWN | Previous or next page |
| `[<>] Ends` | LEFT, RIGHT | First or last page |
| `[S] Retry` | SELECT, joystick press | Read the file again while an error or "File is empty" is shown |
| `[M] Back` | MENU | Go to the back screen. The hint is shown only where one was set with `setBackScreen()` |

UP and DOWN repeat while they are held. The joystick works like the direction buttons once the sketch has called `M1Shield.activateJoystick()`.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- An SD card (FAT16 or FAT32, see [SD Cards](../../../docs/Compatibility.md#sd-cards)) in the slot of the shield; each sketch page says what it has to hold

## See Also

- [BinaryFileViewer reference](../../../docs/BinaryFileViewer.md)
- [FileBrowser examples](../FileBrowser/README.md): choose the file on the card instead of naming it in the sketch
- [TextFileViewer examples](../TextFileViewer/README.md): the same for text
- [UI examples](../README.md)
