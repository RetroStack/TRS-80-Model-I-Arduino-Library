# ComprehensiveBinaryFileViewer Example

A menu of three files. Each opens in `HexDumpViewer`, a class of the sketch that adds a jump through the file and reports where it is.

## What You'll Learn

- How to open a viewer from a menu and give it the way back with `setBackScreen()`
- How to derive a class from `BinaryFileViewer` and add a control to it
- How to move through a file with `goToPage()`
- How to read a file again with `refreshFile()`
- How to read the place in the file with `getCurrentPage()`, `getTotalPages()`, `getCurrentOffset()` and `getFileSize()`
- What a viewer does with a file it cannot open

## What It Does

- The menu "Binary Files" lists `FIRMWARE.BIN`, `LEVEL2.ROM` and `NOFILE.BIN`. The last one is marked "absent" and is not meant to be on the card: its viewer shows "Cannot open file".
- A file opens in a `HexDumpViewer` titled with its name.
- SELECT in the viewer jumps a quarter of the file ahead, and from the last quarter back to the first page. While an error is shown, it reads the file again with `refreshFile()` instead, so a file that could not be opened shows once the card holds it.
- The footer names the buttons that do something: on a file of one page or an empty one only `[M] Back`, and while an error is shown `[S] Retry` in place of `[S] Jump`.
- The progress bar shows how far into the file the page is. Every move is also printed to Serial as page, offset and file size, the offset and the size in hex as on the panel, and an empty file as such.
- MENU in the viewer creates a new menu.

## Controls

The call that activates the joystick is commented out in the sketch. The menu shows its hints in the footer; the viewer sets them as footer labels, so a small display, which has no footer, does not show them. The viewer changes its labels with its state: a file of one page or an empty one has `[M] Back` alone, and an error shows `[S] Retry` in place of `[S] Jump`.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Menu | `[^v] Move` | UP, DOWN | Select the previous or next file |
| Menu | `[S] Open` | SELECT, LEFT, RIGHT | Open the selected file |
| Menu | | MENU | Nothing: the menu is the first screen |
| Viewer | `[^v] Page` | UP, DOWN | Previous or next page |
| Viewer | `[<>] Ends` | LEFT, RIGHT | First or last page |
| Viewer | `[S] Jump` | SELECT | A quarter of the file ahead |
| Viewer | `[S] Retry` | SELECT | While an error shows: read the file again |
| Viewer | `[M] Back` | MENU | Back to the menu |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveBinaryFileViewer.ino`
- An SD card (FAT16 or FAT32, see [SD Cards](../../../../docs/Compatibility.md#sd-cards)) with files named `FIRMWARE.BIN` and `LEVEL2.ROM` in its root folder; any content will do
- The card this sketch expects is in the repository: copy the files it keeps in [`extras/workbench/cards/files/`](../../../../extras/workbench/README.md#the-cards), with their folders, to the root folder of the card. On a Mac, run `dot_clean -m` on the card before you eject it, as [SD Card Problems](../../../../docs/Troubleshooting.md#sd-card-problems) shows.
- Serial Monitor at 115200 baud for the reports

## The Code

The menu shows `[S] Open` in place of `[S] Select` because it says so:

```cpp
_setActivateHint(UI_HINT_OPEN);
```

The viewer takes SELECT for itself and leaves every other input to the library:

```cpp
const uint32_t pages = getTotalPages();
const uint32_t target = getCurrentPageIndex() + (pages + 3) / 4;
goToPage((target < pages) ? target : 0);
```

## See Also

- [SimpleBinaryFileViewer](../SimpleBinaryFileViewer/README.md): one viewer without a menu
- [BinaryFileViewer examples](../README.md)
- [BinaryFileViewer reference](../../../../docs/BinaryFileViewer.md)
- [MenuScreen examples](../../MenuScreen/README.md)
