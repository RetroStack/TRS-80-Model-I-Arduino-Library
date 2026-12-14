# TextFileViewer

`TextFileViewer` is a [ContentScreen](ContentScreen.md) that shows a text file of the SD card a page at a time. UP and DOWN turn the page, LEFT and RIGHT bring the rest of long lines into view, and the viewer can follow a file that grows, such as a log. It keeps only the page it shows in memory. A sketch creates one with `new (std::nothrow) TextFileViewer(name)` and hands it to `M1Shield.setScreen()`, which owns it from then on; a [FileBrowser](FileBrowser.md) creates one for every file with a text extension. The viewer opens the file through [SDCard](SDCard.md), which mounts the card when needed, so the sketch calls no `SD.begin()`.

## Table of Contents

- [Constructor](#constructor)
- [Text Size and Colors](#text-size-and-colors)
- [Pages](#pages)
- [Scrolling Sideways](#scrolling-sideways)
- [Following a File](#following-a-file)
- [What the Screen Shows](#what-the-screen-shows)
  - [Status Line](#status-line)
  - [Marks for Longer Lines](#marks-for-longer-lines)
  - [Footer Hints](#footer-hints)
- [Input](#input)
- [Read Errors](#read-errors)
- [Overrides of the Viewer](#overrides-of-the-viewer)
- [Notes](#notes)
  - [The Page Index](#the-page-index)
  - [Memory](#memory)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
explicit TextFileViewer(const char *filename);
explicit TextFileViewer(String filename);
explicit TextFileViewer(const __FlashStringHelper *filename);
explicit TextFileViewer(decltype(nullptr));
~TextFileViewer();
```

`filename` is the path of the file on the card, in the 8.3 names the SD library knows: `/LOGS/BOOT.LOG`. The viewer keeps a copy of it. `nullptr` names no file, as a null C string does; the `decltype(nullptr)` form keeps that call from being ambiguous. The file is not touched before the screen opens.

A new viewer has:

- **A title.** The name of the file without the folders that lead to it, `BOOT.LOG` for `/LOGS/BOOT.LOG`, and a general title for a path that names no file. A title set later with `setTitle()` or `setTitleF()` replaces it and is kept.
- **Text of size 1**, white on black.
- **Auto-paging off.**

The destructor frees the page.

## Text Size and Colors

```cpp
void setTextSize(uint8_t size);
void setTextColor(uint16_t color);
void setBackgroundColor(uint16_t color);

uint8_t getTextSize() const;
uint16_t getTextColor() const;
uint16_t getBackgroundColor() const;
```

- **`setTextSize()`** sets the size of the text: a character is 6 pixels wide and 8 high at size 1, and a whole multiple of that at every other size. A size of 0 is taken as 1, as on a [ConsoleScreen](ConsoleScreen.md), without a log line. On an open viewer the pages are laid out again and the page with the number the viewer was on is shown, or the last one; it holds other lines than before. A page holds at least one line. The [status line](#status-line) keeps size 1, also under a line too tall for a row of its own height.
- **`setTextColor()`** sets the color of the text. The default is `0xFFFF`.
- **`setBackgroundColor()`** sets the color the content area is filled with. The default is `0x0000`.
- **`getTextSize()`**, **`getTextColor()`** and **`getBackgroundColor()`** return what is set; the colors are the raw RGB565 values.

Both colors are raw RGB565 values. The viewer converts them for each display when it draws, so pass them as they are, not through `M1Shield.convertColor()`. A change on an open viewer is drawn at once. The header, the footer, the status line and the marks keep the colors of the UI. A 1-bit panel such as the SSD1306 lights a pixel for a color or leaves it dark: where the text color comes out as the background does, which with a background such as `0x4208` is the case for white text, the viewer draws the text in black or white, whichever reads on the background. So does the gray of the status line and the marks. Every other combination, and every color panel, keeps the colors as they are set.

## Pages

```cpp
bool nextPage();
bool previousPage();
bool goToPage(uint32_t page);
bool goToLastPage();
uint32_t getCurrentPage() const;
uint32_t getCurrentPageIndex() const;
uint32_t getTotalPages() const;
uint32_t getTotalLines() const;
uint32_t getFileSize() const;
const char *getFilename() const;
bool isFileLoaded() const;
```

A page is the lines that fit the content area above the status line. Lines are not wrapped: a line that is longer than the display ends at its right edge, and [scrolling](#scrolling-sideways) shows the rest. At text size 1:

| Display                    | Lines on a page | Columns shown whole |
| -------------------------- | --------------- | ------------------- |
| 128 x 64 (SSD1306, SH1106) | 5               | 20                  |
| 160 x 128 (ST7735)         | 13              | 25                  |
| 240 x 240                  | 20              | 39                  |
| 320 x 170                  | 13              | 52                  |
| 320 x 240                  | 20              | 52                  |
| 480 x 320 (ST7796)         | 30              | 79                  |
| 320 x 480 (HX8357)         | 50              | 52                  |

The numbers are computed from the layout constants in `src/UITheme.h` and `src/TextFileViewer.cpp`.

- **`nextPage()`** and **`previousPage()`** turn one page. They return `false` on the last and on the first page, and nothing is drawn then.
- **`goToPage()`** shows a page by its number, counted from 0. It returns `false` for a number the file has no page for.
- **`goToLastPage()`** shows the last page. It returns `false` for a file without lines.
- **`getCurrentPage()`** returns the number of the page shown, counted from 1. `goToPage()` counts from 0, so `goToPage(getCurrentPage())` is the page after the one shown.
- **`getCurrentPageIndex()`** returns the page shown counted from 0, as `goToPage()` counts: `goToPage(getCurrentPageIndex())` shows it again.
- **`getTotalPages()`** returns the number of pages, and 0 before the file was counted.
- **`getTotalLines()`** returns the lines of the file as the viewer counts them, one for each line end and one for text behind the last, at the last count that reached the end of the file. It is 0 before the screen is open and after it was closed.
- **`getFileSize()`** returns the size of the file in bytes at that count: the size a sketch that follows a log shows beside the pages. It is 0 before the first count and keeps its value when the screen is closed. A count that failed changes neither.
- **`getFilename()`** returns the path of the file as the viewer was given it, which the viewer keeps in a `String`. Where that copy found no memory it returns an empty text, not a null pointer.
- **`isFileLoaded()`** tells whether the file was counted and has a line. It is `false` before the screen is open, after it was closed, for an empty file, and for a file that could not be read when the viewer opened.

A turn shows the new page from its first column. Each of the four turning methods also returns `false` when the page cannot be read; see [Read Errors](#read-errors). Before the screen is open there are no pages, and they return `false`.

## Scrolling Sideways

```cpp
bool scrollLeft();
bool scrollRight();
bool resetHorizontalScroll();
```

`scrollRight()` moves the view 5 columns to the right, as long as the longest line of the page reaches beyond it. `scrollLeft()` moves it 5 columns back, and `resetHorizontalScroll()` to the first column. At either end of the range nothing happens, and `scrollLeft()` and `scrollRight()` return `false`; they return `true` when the view moved. `resetHorizontalScroll()` returns `true` when the view is at the first column afterwards, also when it was there already, which reads nothing. The page holds only the columns in view, so every step reads the page from the card again, and a step whose page cannot be read leaves the view where it was and returns `false`; see [Read Errors](#read-errors).

A line ends at a line feed, at a carriage return, which is how the text files of a TRS-80 end their lines, or at the two as CR LF; the line end itself is not shown. A tab moves the rest of the line on to the next tab stop, every 4 columns as on the console, and another control byte, DEL among them, shows as a dot. Bytes of 0 are left out. A byte from `0x80` up, such as a graphics character of a TRS-80 file, is drawn as whatever symbol the font of the display has for its code; the [hex viewer](BinaryFileViewer.md#what-the-screen-shows) shows a dot for it. A line is kept up to its 512th column, a tab counting the columns it fills. A longer line is cut there, and its last three columns show dots; a line of exactly 512 columns is whole, also when it ends in CR LF.

## Following a File

```cpp
void setAutoPagingEnabled(bool enabled);
void setAutoPaging(bool enabled);
bool isAutoPagingEnabled() const;
bool refreshFile();
```

- **`setAutoPagingEnabled()`** switches auto-paging on or off; `setAutoPaging()` is the same call under its older name. While it is on, the viewer looks at the size of the file once a second. When the size has changed, it counts the file and shows its last page from the first column. A file that is as long as before or longer is taken for the same file with text added at its end: only what it has gained is read. A shorter one is counted from its start. Switching it on with this method does not turn the page by itself; the first change of the file does. SELECT on the screen does, see below. A count that fails, or a last page that cannot be read or held, shows why in place of the page and is made again at each check, without drawing or logging the reason again, until it succeeds.
- **`isAutoPagingEnabled()`** tells whether it is on.
- **`refreshFile()`** counts the whole file again from its start and shows the page the viewer was on, or the last page when the file has become shorter. It returns `false` when the file cannot be read. Call it on an open viewer when a file was replaced by another one: the viewer cannot tell that from the size alone.

On the screen SELECT, or the press of the joystick, switches auto-paging, and a notification says which way: "Auto-paging on" or "Auto-paging off". Switched on that way, the viewer goes to the last page at once, with what the file has gained since it was counted, so that the end of a long log is one press away. A file that never loaded is not read for it: UP and DOWN read it again.

## What the Screen Shows

The header shows the title. The content area shows the lines of the page in the text color on the background color, and in its last row the status line. A file without lines shows "File is empty" in place of the text, as a message, with the warning and the debug line that [Read Errors](#read-errors) describes.

### Status Line

The status line is the last row of the content area, in gray text of size 1 whatever the size of the text is. It says:

- the page shown and the number of pages
- the first column in view, while the view is scrolled sideways
- that auto-paging is on, while it is

A small display shows a shorter form of each part. A part that does not fit the row is left out whole, never cut inside a number.

The row of the status line is as high as a line of the text. Where a line does not fit above a row of that height, as at text size 4 on a 128 x 64 display or size 8 on a 320 x 170 one, the status line takes a row of 8 pixels under the line. Where not even that fits, the line has the whole content area and there is no status line. A line taller than the content area cannot be shown.

### Marks for Longer Lines

Rows whose line does not end where the view ends are marked, in the color of the status line:

- **`<` in the left margin** of every row whose line has text to the left of the view. The margin has room for it on every display, so it takes no column of the text.
- **`>` over the last whole column** of every row whose line goes on to the right, on displays that are not small. The character under it comes into view with the next step to the right. A line whose last character falls in the column a display shows only in part goes on to the right as well: that character is one step away.
- **A [small display](RenderTarget.md#small-displays)** gives up no column. Its status line ends in a `>` while a line of the page goes on to the right.

### Footer Hints

The footer shows the control hints of [`UIHints.h`](../Code-Structure.md#ui-hints-uihintsh) for the file and the page as they are at that moment:

| Hint          | Shown when                                                                                                                               |
| ------------- | ---------------------------------------------------------------------------------------------------------------------------------------- |
| `[M] Back`    | A back screen is set with `setBackScreen()`                                                                                              |
| `[^v] Page`   | The file has more than one page, or an error is shown in place of a page                                                                 |
| `[^v] Retry`  | In place of `[^v] Page`, while an error or the note that the file is empty is shown and the file has no page: UP and DOWN count it again |
| `[<>] Scroll` | A line of the page is longer than the view, or the view is scrolled; not with `[^v] Retry`                                               |
| `[S] Auto`    | Always, but while the screen opens and counts the file                                                                                   |

While the screen opens and counts the file, with "Loading..." in place of the page, the footer shows no hint: no button is read then, as in a [FileBrowser](FileBrowser.md) that reads the card. A display narrower than 264 pixels shows the compact form, `[M]Back`, and a small display has no footer: there the hints of an error stand under its message, on two lines where one does not hold them, as `[M]Back [^v]Retry` over `[S]Auto` on 128x64 ([ContentScreen](ContentScreen.md#error-state)). Labels set with `setButtonItems()` take the place of the hints; see [ContentScreen](ContentScreen.md).

## Input

| Input                      | What it does                                                             |
| -------------------------- | ------------------------------------------------------------------------ |
| UP                         | Shows the page before the one shown                                      |
| DOWN                       | Shows the page after the one shown                                       |
| LEFT                       | Moves the view 5 columns to the left                                     |
| RIGHT                      | Moves the view 5 columns to the right                                    |
| SELECT, the joystick press | Switches auto-paging on or off                                           |
| MENU                       | Goes to the back screen where one is set, and does nothing where none is |

The directions are the direction buttons, and the joystick once the sketch has called `M1Shield.activateJoystick()`; a diagonal of the stick counts for the axis it is further out on, as in a menu, and for neither where it is as far out on both. They repeat while held; see [Input Timing](M1Shield.md#input-timing). Of several inputs at once MENU comes first, then UP, DOWN, LEFT, RIGHT and SELECT. The back screen is set with [`setBackScreen()`](ContentScreen.md#back-navigation), which a `FileBrowser` does for the viewers it opens.

## Read Errors

The viewer never refuses to open. A file that cannot be read leaves it open with a message in place of the text.

- **What the card is.** Where nothing is mounted, as when the viewer opens without a card or after a card that could not be mounted, the viewer asks the card what it is with [`SDCard.getStatus()`](SDCard.md#card-status) before it opens the file, as a [FileBrowser](FileBrowser.md) does. That mounts a card that answers and holds a FAT volume, also a good card put in after one that could not be mounted. The message then tells an empty slot, "No SD card", from a card that answers and gives up in its initialisation, "SD card not working", and from one without a FAT16 or FAT32 volume that the SD library reads, such as an exFAT or an unformatted card or one with a GUID partition map ([SD Cards](Compatibility.md#sd-cards)), "Card not FAT16/32". An empty slot costs its two seconds once, as a mount does; a card in the slot is initialised once more than by a mount alone. Where a mount is remembered and the card was pulled or swapped since, the open shows "No SD card" whatever the cause; nothing is mounted afterwards, so the next read names it. A viewer given no file asks nothing.
- **A file that cannot be counted.** If the card cannot be mounted, the file cannot be opened, or a read fails while the lines are counted as the screen opens, the message shows and the file has no pages. UP and DOWN count the file again, as `refreshFile()` does, and the footer names them `[^v] Retry`; a file that was empty is counted again the same way. SELECT stays the switch of auto-paging.
- **A page that cannot be read.** The message takes the place of the page, and after a turn or a scroll the viewer stays on the page and at the column it was on. UP and DOWN turn the page as always, which reads the card again; on the first page UP reads that page again, and on the last page DOWN does. The first read that succeeds brings the text back.
- **A page that needs too much memory** is treated as one that cannot be read. That is a page of more than 4096 bytes, see [Memory](#memory), or one the heap has no room for with 512 bytes to spare beside it.
- **While a file is followed,** a check that cannot open the file shows why in place of the page, once: "No SD card" or "Cannot open file". The checks are made only while a mount of the card is remembered, so a card that is gone is not asked for again every second, which takes the SD library two seconds each time with an empty slot; UP and DOWN read the card again and bring the page back. A file that is missing while the card is there is looked for at every check without mounting the card again, and once it is back its last page shows. While a last page that cannot be read or held is shown, a card that is pulled or a file that is gone is still said in its place.
- **Logging.** Each time a message takes the place of the text, the viewer writes a warning with the message and a debug line with the path of the file, which its title names only by its last part. For "Out of memory" both are skipped while less than `ALLOC_FAILURE_LOG_STACK` (800) bytes are free between the heap and the stack (see [ILogger](ILogger.md#notes)). When the text takes the place of the message again, an info line with the path says so. While a file is followed, a check that finds the reason that is shown already writes neither.

## Overrides of the Viewer

`TextFileViewer` implements these methods of its base classes. `open()`, `close()`, `loop()` and `actionTaken()` are public, as [Screen](Screen.md) declares them, and `M1Shield` calls them; `_drawContent()` and `_drawFooter()` are protected. A subclass that overrides one calls the `TextFileViewer` method as well.

```cpp
bool open() override;
void close() override;
void loop() override;
Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
void _drawContent() override;
void _drawFooter() override;
```

- **`open()`** (public) opens the screen, counts the lines of the file and shows the first page from its first column, also in a viewer that was on a later page or scrolled sideways before it was closed. It returns `true` also when the file cannot be read; the viewer then stands on the first page as well, which UP and DOWN read once the card answers.
- **`close()`** (public) frees the page and forgets the count and the page it was on: `getTotalPages()` is 0 and `getCurrentPage()` 1 until the next `open()` counts again.
- **`loop()`** (public) runs the loop of `ContentScreen` and, with auto-paging on and a mount of the card remembered, the check of the file a second after the last one ended.
- **`actionTaken()`** (public) acts on the [input](#input).
- **`_drawContent()`** fills the content area with the background color and draws the page, the marks and the status line. A subclass that adds something to the page calls it first and draws on top.
- **`_drawFooter()`** draws the [footer hints](#footer-hints).

## Notes

- **Opening takes time.** The file is read once from start to end, 64 bytes at a time, to count its lines. Reading more than 16384 bytes in one go shows on the progress bar. No button is read meanwhile. The time was not measured on a card.
- **The file is opened for every read** and closed again: for the count, for every page and for every check of a file that is followed. A card that was pulled or swapped is therefore noticed at the next read. A check opens the file without the one-byte proof of [`SDCard.open()`](SDCard.md#card-swaps), which would mount the card again for a missing or empty file every second, and reads one byte of a file that has bytes: a file in the top folder of a FAT16 card is found, with its size, in the block of that folder the SD library holds, also once the card is gone. An empty file is not proved. Only a check that cannot open the file, or cannot read its byte, goes through `SDCard.open()`.
- **One page at a time.** Nothing of the file is kept but the page shown and the [page index](#the-page-index).
- **Several displays.** A page holds the columns of the widest display that is attached, and each display shows the rows and columns it has room for.

### The Page Index

To turn to a page without reading the file from its start, the viewer notes where pages start while it counts the lines. The index holds 32 page starts and is part of the viewer object: 145 bytes whatever the length of the file, as the compiler counts `TextPageIndex` of `src/utils.h` for the Mega 2560.

- While the file has up to 32 pages, every page start is in the index.
- A longer file keeps every 2nd page start, then every 4th, every 8th and so on, so that 17 to 32 of them are held at any length.
- A turn seeks to the nearest page start the index holds at or before the page, and reads on from there. With every 8th page start held that is 7 pages at most, plus the page itself.
- `setTextSize()` changes where pages start. The index is emptied and fills again as pages are read; the count of the lines stays.

A log of 3125 lines is 157 pages on a 320 x 240 display. Every 8th page start is held, so a jump to the last page reads the 4 pages before it and the page itself, not the 156 pages before it. The figures follow from the rule above; they were not measured.

### Memory

- **The viewer object** is 247 bytes, as the compiler counts them for the Mega 2560, 145 of them the page index.
- **The page** is on the heap. Of each line it holds the columns one row shows, a terminator and one more byte: lines x (columns + 2) bytes, whatever the file holds. At text size 1 that is 115 bytes on a 128 x 64 display, 364 on 160 x 128, 820 on 240 x 240, 715 on 320 x 170, 1100 on 320 x 240, 2430 on 480 x 320 and 2750 on 320 x 480. A larger text size needs less.
- **The cap** is 4096 bytes for a page, half the SRAM of the Mega 2560. No display of the library reaches it.
- **The headroom.** The page is allocated only while the heap has room for it and 512 bytes more, which stay free for the stack: for drawing the page and for a log line, which is formatted in a buffer of up to 255 bytes. Without that room the page is refused as out of memory, before it could end just below the stack.
- **Drawing a page** takes nothing from the heap: the status line is put together on the stack.

## Example

Shows a log file in green and follows it as it grows. `goToLastPage()` is called after `setScreen()`, because the file is counted when the screen opens.

```cpp
#include <new>
#include <Display_ST7789_320x240.h>
#include <M1Shield.h>
#include <TextFileViewer.h>

Display_ST7789_320x240 displayProvider;

void setup() {
    Serial.begin(115200);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("Display failed to initialize"));
    }
    M1Shield.activateJoystick(); // The stick pages and scrolls like the buttons

    // Created here, not as a global: M1Shield owns the screen from now on
    TextFileViewer *viewer = new (std::nothrow) TextFileViewer(F("/LOGS/BOOT.LOG"));
    if (viewer != nullptr) {
        viewer->setTextColor(0x07E0);       // Green, as a raw RGB565 value
        viewer->setAutoPagingEnabled(true); // Follow the file
    }

    if (M1Shield.setScreen(viewer)) { // Refuses a null pointer
        if (!viewer->goToLastPage()) {
            Serial.println(F("The file has no lines, or could not be read"));
        }
    } else {
        Serial.println(F("Viewer failed to open"));
    }
}

void loop() {
    M1Shield.loop(); // Reads the buttons and runs the check of the file
}
```

## See Also

- [ContentScreen](ContentScreen.md) - the base class: header, footer, progress bar, notifications and the back screen
- [Screen](Screen.md) - the title, the logger, `open()` and `close()`
- [BinaryFileViewer](BinaryFileViewer.md) - the same file as a hex dump
- [FileBrowser](FileBrowser.md) - lists the card and opens the viewers, with the way back
- [SDCard](SDCard.md) - mounting the card and opening files
- [TextFileViewer examples](../examples/UI/TextFileViewer/README.md) - two sketches for the class
