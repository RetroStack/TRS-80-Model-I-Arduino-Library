# BinaryFileViewer

`BinaryFileViewer` is a [ContentScreen](ContentScreen.md) that shows a file of the SD card as a hex dump, a page at a time: an address column, the bytes in hex and, where the display has room, the characters they stand for. UP and DOWN turn the page, LEFT and RIGHT go to the first and the last one. It keeps only the page it shows in memory. A sketch creates one with `new (std::nothrow) BinaryFileViewer(name)` and hands it to `M1Shield.setScreen()`, which owns it from then on; a [FileBrowser](FileBrowser.md) creates one for every file without a text extension. The viewer opens the file through [SDCard](SDCard.md), which mounts the card when needed, so the sketch calls no `SD.begin()`.

## Table of Contents

- [Constructor](#constructor)
- [Text Size](#text-size)
- [Pages and Offsets](#pages-and-offsets)
- [What the Screen Shows](#what-the-screen-shows)
  - [Layout per Display](#layout-per-display)
  - [Status Line](#status-line)
  - [Footer Hints](#footer-hints)
- [Input](#input)
- [Read Errors](#read-errors)
- [Overrides of the Viewer](#overrides-of-the-viewer)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
explicit BinaryFileViewer(const char *filename);
explicit BinaryFileViewer(String filename);
explicit BinaryFileViewer(const __FlashStringHelper *filename);
explicit BinaryFileViewer(decltype(nullptr));
~BinaryFileViewer();
```

`filename` is the path of the file on the card, in the 8.3 names the SD library knows: `/ROMS/LEVEL2.ROM`. The viewer keeps a copy of it. `nullptr` names no file, as a null C string does; the `decltype(nullptr)` form keeps that call from being ambiguous. The file is not touched before the screen opens.

A new viewer is titled with the name of the file without the folders that lead to it, `LEVEL2.ROM` for `/ROMS/LEVEL2.ROM`, and with a general title for a path that names no file. A title set later with `setTitle()` or `setTitleF()` replaces it and is kept. The dump is text in fixed colors, of size 1 unless `setTextSize()` sets another. The destructor frees the page.

## Text Size

```cpp
void setTextSize(uint8_t size);
uint8_t getTextSize() const;
```

- **`setTextSize()`** sets the size of the text of the dump: a character is 6 pixels wide and 8 high at size 1, and a whole multiple of that at every other size. The page is laid out for that character with the rules of [Layout per Display](#layout-per-display): fewer bytes in a row, a shorter address and fewer rows. On a 480 x 320 display a file of up to 64 KB has rows of 8 bytes with a 4-digit address and 14 rows on a page at size 2, and rows of 4 bytes and 9 rows at size 3. A size of 0 is taken as 1, as on a [TextFileViewer](TextFileViewer.md#text-size-and-colors), and a size above 31 as 31, the largest whose character `hexViewLayout()` takes; neither writes a log line. On an open viewer the file is read again, as `refreshFile()` reads it, and the page at the current offset is shown in the new layout. A viewer that is not open lays the page out when it opens.
- **`getTextSize()`** returns the size that is set, 1 on a new viewer.

The [status line](#status-line) keeps size 1, in a row as high as a row of the dump.

## Pages and Offsets

```cpp
bool nextPage();
bool previousPage();
bool goToPage(uint32_t page);
bool goToOffset(uint32_t offset);
bool goToLastPage();
bool refreshFile();
uint32_t getCurrentOffset() const;
uint32_t getFileSize() const;
const char *getFilename() const;
uint32_t getCurrentPage() const;
uint32_t getCurrentPageIndex() const;
uint32_t getTotalPages() const;
bool isFileOpen() const;
```

A page holds the rows the display has room for, and a turn moves by exactly the bytes of a page, so every byte of the file is on one page. [Layout per Display](#layout-per-display) has the numbers.

- **`nextPage()`** shows the bytes behind the page shown. It returns `false` when the page shown reaches the end of the file, also for a file within a page of the 4 GiB that FAT32 allows.
- **`previousPage()`** goes back by one page, or to the start of the file when less than a page lies before the view. It returns `false` at offset 0.
- **`goToPage()`** shows a page by its number, counted from 0. It returns `false` for a number the file has no page for.
- **`goToOffset()`** makes any byte of the file the first one shown; the pages that follow are counted on from there. It returns `false` for an offset at or past the end of the file.
- **`goToLastPage()`** shows the last page as `goToPage()` counts them. It returns `false` for an empty file.
- **`refreshFile()`** reads the file again: its size and the layout, as for the first page, and then the page at the current offset, or the last page when the file has become shorter than that offset. It returns `false` when the file cannot be read, and shows why in place of the dump. Call it on an open viewer to retry a file that never opened, or to show one that has grown or was replaced. SELECT calls it while an error or the note of an empty file is shown.
- **`getCurrentOffset()`** returns the offset of the first byte shown.
- **`getFileSize()`** returns the size of the file in bytes, as it was when the first page was read, or when `refreshFile()` or a page turn past the end of a shorter file read it again.
- **`getFilename()`** returns the path of the file as the viewer was given it, which the viewer keeps in a `String`. Where that copy found no memory it returns an empty text, not a null pointer.
- **`getCurrentPage()`** returns the number of the page the first byte shown lies on, counted from 1. `goToPage()` counts from 0.
- **`getCurrentPageIndex()`** returns the same page counted from 0, as `goToPage()` counts: `goToPage(getCurrentPageIndex() + 1)` shows the next page.
- **`getTotalPages()`** returns the number of pages, and 0 for an empty file.
- **`isFileOpen()`** tells whether the file could be opened the last time a page was read. The viewer holds no file open: it opens the file for every page and closes it again.

The size of the file and the layout are known once the first page was read, which is when the screen opens. Before that the size and the number of pages are 0, and the five navigation methods return `false`. They also return `false` when the page cannot be read; see [Read Errors](#read-errors). A file that changes its length while it is shown is not followed: `refreshFile()` reads its new size, and so does a page turn that reaches the end of a file that has become shorter, or past it, which then shows the last page, or the note that the file is empty. A screen that opens again, after a visit to another one, reads the size again as well, and shows the last page when the file no longer reaches the offset the viewer was at.

## What the Screen Shows

The header shows the title. While the screen opens and reads the first page, the content area says "Loading...", as the text viewer's does. Each row of the content area shows the offset of its first byte, a colon, the bytes as two hex digits each and, where it fits, the characters of the bytes:

```
00000000: 48 65 6C 6C 6F 2C 20 4D  Hello, M
00000008: 6F 64 65 6C 20 49 0D 0A  odel I..
00000010: 00 FF -- -- -- -- -- --  ..
```

- **Address** in yellow, **bytes** in cyan, **characters** in white, on black. Hex digits are upper case, in the rows and in the status line.
- **Characters.** The bytes `0x20` to `0x7E` are shown as their character, every other byte as a dot: the control bytes, DEL (`0x7F`) and the bytes above it, which the font would draw as symbols.
- **Past the end of the file** the last row shows `--` in place of a byte.

### Layout per Display

The layout follows from the width and height of the content area. A display with room for 8 bytes in a full row, which every display of 320 pixels or more is, shows full rows: an address of 8 digits, the characters, and 8 or 16 bytes. A row shows at most 16 bytes, however wide the display. A narrower one shows an address of as many digits as the size of the file needs, the 8, 4, 2 or 1 bytes that fit, and the characters only where they fit beside the bytes. A page has the rows that fit whole.

For a file of up to 64 KB:

| Display                    | Address digits | Bytes in a row | Rows on a page | Bytes on a page | Characters | Status line |
| -------------------------- | -------------- | -------------- | -------------- | --------------- | ---------- | ----------- |
| 128 x 64 (SSD1306, SH1106) | 4              | 4              | 6              | 24              | No         | No          |
| 160 x 128 (ST7735)         | 4              | 4              | 13             | 52              | Yes        | Yes         |
| 240 x 240                  | 4              | 8              | 20             | 160             | Yes        | Yes         |
| 320 x 170                  | 8              | 8              | 12             | 96              | Yes        | Yes         |
| 320 x 240                  | 8              | 8              | 19             | 152             | Yes        | Yes         |
| 480 x 320 (ST7796)         | 8              | 16             | 29             | 464             | Yes        | Yes         |
| 320 x 480 (HX8357)         | 8              | 8              | 49             | 392             | Yes        | Yes         |

A larger file needs an address of 6 digits on the narrow displays, and of 8 digits above 16 MB. The characters make room for it first, then the bytes:

| Display   | Up to 16 MB (6 digits)          | Larger (8 digits)               |
| --------- | ------------------------------- | ------------------------------- |
| 128 x 64  | 4 bytes, no characters          | 2 bytes, with characters        |
| 160 x 128 | 4 bytes, with characters        | 4 bytes, no characters          |
| 240 x 240 | 8 bytes, no characters          | 8 bytes, no characters          |

The numbers are computed with `hexViewLayout()` of `src/utils.h` for the content area of each display, at text size 1; another [text size](#text-size) lays the page out for its larger character.

The layout is set when the screen opens, for the primary display. With more displays attached, each draws the same rows and shows the part of them that fits it.

### Status Line

Where the content area has room for 8 rows or more, its last row is the status line and a page has the rows before it. A 128 x 64 display has 6 rows and keeps all of them for bytes: there the address column alone says where the page is.

The status line is gray and says which page of how many is shown, the offsets of the first and the last byte shown, and the size of the file. Offsets and size are in hex with the digits of the address column. A small display shows a shorter form, and a part that does not fit the row is left out whole. An empty file has no page and no status line: a note in the middle of the content area says that it is empty, and SELECT reads the file again.

### Footer Hints

The footer shows the control hints of [`UIHints.h`](../Code-Structure.md#ui-hints-uihintsh) for the file as it is at that moment:

| Hint        | Shown when                                                                                         |
| ----------- | -------------------------------------------------------------------------------------------------- |
| `[M] Back`  | A back screen is set with `setBackScreen()`                                                        |
| `[^v] Page` | The file has more than one page, the view does not start at offset 0, or an error is shown         |
| `[<>] Ends` | The same                                                                                           |
| `[S] Retry` | An error is shown in place of the dump, or the note that the file is empty                         |

A file of one page without a back screen shows no hint, and neither does the frame that says "Loading..." while the screen opens and reads the first page: no button is read then, as in a [FileBrowser](FileBrowser.md) that reads the card. A display narrower than 264 pixels shows the compact form, `[M]Back`, and a [small display](RenderTarget.md#small-displays) has no footer: there the hints of an error stand under its message, on two lines where one does not hold them, as `[M]Back [^v]Page` over `[<>]Ends [S]Retry` on 128x64 ([ContentScreen](ContentScreen.md#error-state)), and those of an empty file under its note, as `[M]Back [S]Retry`. That line follows a back screen set while the note shows. Labels set with `setButtonItems()` take the place of the hints; see [ContentScreen](ContentScreen.md).

## Input

| Input                      | What it does                                                                                                           |
| -------------------------- | ---------------------------------------------------------------------------------------------------------------------- |
| UP                         | Shows the page before the one shown                                                                                    |
| DOWN                       | Shows the page after the one shown                                                                                     |
| LEFT                       | Shows the first page, from offset 0                                                                                    |
| RIGHT                      | Shows the last page; on the last page it does nothing                                                                  |
| MENU                       | Goes to the back screen where one is set, and does nothing where none is                                               |
| SELECT, the joystick press | Reads the file again, as `refreshFile()` does, while an error or the note of an empty file is shown; otherwise nothing |

The directions are the direction buttons, and the joystick once the sketch has called `M1Shield.activateJoystick()`; a diagonal of the stick counts for the axis it is further out on, as in a menu, and for neither where it is as far out on both. They repeat while held; see [Input Timing](M1Shield.md#input-timing). Of several inputs at once MENU comes first, then UP, DOWN, LEFT, RIGHT and SELECT. The back screen is set with [`setBackScreen()`](ContentScreen.md#back-navigation), which a `FileBrowser` does for the viewers it opens.

## Read Errors

The viewer never refuses to open. A page that cannot be read leaves it open with a message in place of the dump, and at the offset it was at. The message says which of four things went wrong:

- no card could be mounted: an empty slot, "No SD card", a card that answers and gives up in its initialisation, "SD card not working", or a card without a FAT16 or FAT32 volume that the SD library reads, such as an exFAT or an unformatted card or one with a GUID partition map ([SD Cards](Compatibility.md#sd-cards)), "Card not FAT16/32"
- the card is mounted and the file cannot be opened
- the file was opened and the page could not be read; a page at or past the end of a file that has become shorter is no such failure, and shows the last page of the file as it is now
- there is no memory for the page: the heap has no room for it with 512 bytes to spare beside it, see [Notes](#notes)

Where nothing is mounted, as when the viewer opens without a card or after a card that could not be mounted, the viewer asks the card what it is with [`SDCard.getStatus()`](SDCard.md#card-status) before it opens the file, as a [FileBrowser](FileBrowser.md) does. That mounts a card that answers and holds a FAT volume, also a good card put in after one that could not be mounted, and names the other two cards. An empty slot costs its two seconds once, as a mount does; a card in the slot is initialised once more than by a mount alone. Where a mount is remembered and the card was pulled or swapped since, the open shows "No SD card" whatever the cause; nothing is mounted afterwards, so the next read names it. A viewer given no file asks nothing.

Each time a message takes the place of the dump, the viewer writes a warning with the message and a debug line with the path of the file, which its title names only by its last part. For "Out of memory" both are skipped while less than `ALLOC_FAILURE_LOG_STACK` (800) bytes are free between the heap and the stack (see [ILogger](ILogger.md#notes)). When the dump takes the place of the message again, an info line with the path says so.

While the message shows, the direction buttons read the card again: each turns the page as always, and where it has no page to turn to, at the first page for UP and LEFT, at the last for DOWN and RIGHT, or before the file ever opened, it reads the page the viewer is on. SELECT reads the file again as `refreshFile()` does, its size and the layout with it, and the page the viewer is on; the footer names it `[S] Retry`. The first read that succeeds brings the dump back.

## Overrides of the Viewer

`BinaryFileViewer` implements these methods of its base classes. `open()` and `actionTaken()` are public, as [Screen](Screen.md) declares them, and `M1Shield` calls them; `_drawContent()` and `_drawFooter()` are protected. A subclass that overrides one calls the `BinaryFileViewer` method as well.

```cpp
bool open() override;
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
void _drawContent() override;
void _drawFooter() override;
```

- **`open()`** (public) opens the screen, lays the page out for the file and the display as they are now, and reads the page at the current offset, which is 0 on a new viewer. It returns `true` also when the page cannot be read.
- **`actionTaken()`** (public) acts on the [input](#input). A subclass that gives SELECT another meaning handles it first and passes everything else on.
- **`_drawContent()`** fills the content area and draws the rows and the status line. Before the first page is read it shows "Loading..." in their place, and for an empty file a note that it is empty.
- **`_drawFooter()`** draws the [footer hints](#footer-hints).

## Notes

- **The file is opened for every page** and closed again. A card that was pulled or swapped is therefore noticed at the next turn.
- **Large files.** Offsets and sizes are 32 bits wide, as they are on the card.
- **Memory of the object.** A `BinaryFileViewer` is 74 bytes, as the compiler counts them for the Mega 2560.
- **Memory of the page.** The bytes of one page are on the heap from the first page on: the "Bytes on a page" of the [table](#layout-per-display), 152 on a 320 x 240 display and 464 on a 480 x 320 one. They are allocated only while the heap has room for them and 512 bytes more, which stay free for the stack: for drawing and for a log line.
- **Drawing takes no heap.** The three parts of a row are put together on the stack, in a buffer of 80 bytes, with `formatHexRow()` of `utils.h`, and drawn from there.
- **Time.** A turn reads one page from the card and draws it. No button is read meanwhile. Not measured on a card.

## Example

Shows a ROM image. After `setScreen()` the size of the file is known, and the sketch moves to the second half of it.

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <BinaryFileViewer.h>

Display_ST7789_320x240 displayProvider;

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }
    M1Shield.activateJoystick(); // The stick pages like the buttons

    // Created here, not as a global: M1Shield owns the screen from now on
    BinaryFileViewer *viewer = new (std::nothrow) BinaryFileViewer(F("/ROMS/LEVEL2.ROM"));

    if (M1Shield.setScreen(viewer)) { // Refuses a null pointer
        Serial.print(F("Bytes: "));
        Serial.println(viewer->getFileSize());
        Serial.print(F("Pages: "));
        Serial.println(viewer->getTotalPages());

        if (!viewer->goToOffset(viewer->getFileSize() / 2)) {
            Serial.println(F("The file is empty, or could not be read"));
        }
    } else {
        Serial.println(F("Viewer failed to open"));
    }
}

void loop() {
    M1Shield.loop();
}
```

## See Also

- [ContentScreen](ContentScreen.md) - the base class: header, footer, progress bar, notifications and the back screen
- [Screen](Screen.md) - the title, the logger, `open()` and `close()`
- [TextFileViewer](TextFileViewer.md) - the same file as text
- [FileBrowser](FileBrowser.md) - lists the card and opens the viewers, with the way back
- [SDCard](SDCard.md) - mounting the card and opening files
- [BinaryFileViewer examples](../examples/UI/BinaryFileViewer/README.md) - two sketches for the class
