# Comprehensive Binary File Viewer Example

This example puts a `BinaryFileViewer` behind a menu of files. Each file opens as a hex dump that knows its way back to the menu, jumps through the file and reports where it is.

## What It Does

- Shows a menu of three file names and opens the selected one as a hex dump
- Returns from the dump to the menu with the MENU button
- Jumps to the first page, the last page, and a quarter of the file ahead
- Shows the place in the file on the progress bar and prints it on Serial
- Offers one file that is not on the card, to show what the viewer does then

## What You'll Learn

- How to open a `BinaryFileViewer` from a `MenuScreen` and come back with `setBackScreen()`
- How to extend `BinaryFileViewer` with a button of your own
- How to move through a file with `goToPage()` and `goToOffset()`
- How to read the place in the file with `getCurrentPage()`, `getTotalPages()`, `getCurrentOffset()` and `getFileSize()`
- What the dump looks like on panels of different sizes
- What the viewer shows without a card or without the file, and how to get out of that

## Hardware Requirements

- Arduino Mega 2560
- M1Shield with a compatible display (select your display provider at the top of the sketch)
- An SD card formatted as FAT16 or FAT32 in the card slot of the shield
- Serial Monitor at 115200 baud for the position reports (optional)

## Files on the SD Card

Put two files of your own into the root folder of the card and give them these names:

- `FIRMWARE.BIN`: any file; it is the file the SimpleBinaryFileViewer example shows
- `LEVEL2.ROM`: any second file, for instance a ROM image

Do not create `NOFILE.BIN`. The menu offers it to show the viewer without a file.

The SD library opens 8.3 names only: up to 8 characters, a dot and up to 3 more. To offer other files, change the names in `BinaryFileMenu.cpp` and keep them in that form.

## Controls

### File Menu

- **UP / DOWN**: Move to another file
- **LEFT / RIGHT / SELECT**: Open the file
- **MENU**: Nothing; the menu is the first screen

### Hex Dump

- **UP / DOWN**: Previous / next page
- **LEFT / RIGHT**: First / last page
- **SELECT**: A quarter of the file ahead; from the last quarter, back to the first page
- **MENU**: Back to the file menu

The footer of the file menu names its buttons as `[^v] Move` and `[S] Open`, that of the hex dump as `[M] Back`, `[^v] Page`, `[<>] Ends` and `[S] Jump`. With `M1Shield.activateJoystick()` uncommented in the sketch, the joystick moves like the direction buttons and its button does what SELECT does.

## What the Panel Shows

The viewer fits the dump to the panel when a file is opened. Each row has the offset of its first byte, the bytes in hex and, where there is room, the same bytes as characters, with a dot for every byte outside 0x20 to 0x7F. A row that reaches past the end of the file shows `--` for the bytes that are not there.

For a file of up to 64 KB:

| Panel   | Address digits | Bytes per row | Rows per page | Bytes per page | Characters | Footer |
| ------- | -------------- | ------------- | ------------- | -------------- | ---------- | ------ |
| 128x64  | 4              | 4             | 6             | 24             | no         | no     |
| 240x240 | 4              | 8             | 21            | 168            | yes        | yes    |
| 320x240 | 8              | 8             | 20            | 160            | yes        | yes    |

A 12 KB ROM image of 12288 bytes therefore has 512 pages on a 128x64 panel, 74 on a 240x240 panel and 77 on a 320x240 panel.

A larger file needs 6 address digits on the two narrower panels. A 240x240 panel then leaves the characters out to keep 8 bytes in a row.

On a colour panel the address is yellow, the bytes are cyan and the characters white. The 128x64 panels have no footer, so the button names are not shown there; the buttons work all the same. The progress bar is at the bottom edge of every panel.

With a second display attached, the layout is that of the first one. This example does not set one up; see the RenderTargets examples for that.

## Errors and How to Leave Them

The viewer opens even when it cannot show the file. In place of the dump it shows one of these:

- **No SD card**: No card answered when the file was to be opened.
- **Cannot open file**: The card answered, but the file is not on it. This is what `NOFILE.BIN` shows. A name that is not an 8.3 name ends here as well.
- **Error loading file data**: The file was opened, but the page could not be read or there was no memory left for it.

The message stays until the page can be read. To leave it:

- **MENU** always leads back to the file menu. Put the card in or pick another file, and open it again. This is the only way out when the file never opened.
- **SELECT** reads the same page again. That works when the file was shown before the error came up, for instance after the card was taken out during viewing and put back.
- **UP / DOWN** read the card again as well, for the page they turn to.

A file is opened and closed again for every page, so a card that is taken out is noticed with the next page.

## Sample Output

On a 320x240 panel with a `LEVEL2.ROM` of 12288 bytes: opened, DOWN, SELECT, RIGHT, then back to the menu and `NOFILE.BIN` opened.

```
=== Comprehensive Binary File Viewer Example ===
UP/DOWN picks a file, RIGHT or SELECT opens it.
In the viewer: UP/DOWN page, LEFT/RIGHT first and last page,
SELECT jumps a quarter of the file ahead, MENU returns to the files.
LEVEL2.ROM: page 1 of 77, from offset 0x0, file size 12288
LEVEL2.ROM: page 2 of 77, from offset 0xA0, file size 12288
LEVEL2.ROM: page 22 of 77, from offset 0xD20, file size 12288
LEVEL2.ROM: page 77 of 77, from offset 0x2F80, file size 12288
NOFILE.BIN: not opened
```

A line is printed for every button press in the viewer, also for one that changes nothing, such as UP on the first page.

## Code Structure

- **ComprehensiveBinaryFileViewer.ino**: Selects the display, starts the shield and shows the file menu
- **BinaryFileMenu**: A `MenuScreen` with one row per file. It creates the viewer for the selected row and tells it with `setBackScreen()` how to build the menu again. A function is given and not a pointer to the menu, because the menu is deleted when the viewer takes over.
- **HexDumpViewer**: A `BinaryFileViewer` with the file name as title, its own footer, the jump on SELECT and the position report. Paging, the layout and the error messages are those of `BinaryFileViewer`.

## Limits

`BinaryFileViewer` shows any file as bytes and knows no file formats. It has no search, and no settings for colours, text size or bytes per row. A jump goes to a page or to an offset that the sketch works out; there is no way to enter an address on the shield.

## Related Examples and Pages

- **SimpleBinaryFileViewer**: One file, no menu
- **ComprehensiveFileBrowser**: Browses the folders of the card; `FileBrowser` opens a file that is not text in a `BinaryFileViewer` by itself
- [BinaryFileViewer](../../../../docs/BinaryFileViewer.md), [MenuScreen](../../../../docs/MenuScreen.md) and [ContentScreen](../../../../docs/ContentScreen.md) reference pages
