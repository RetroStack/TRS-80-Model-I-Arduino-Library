# TextFileViewer

TextFileViewer is a ContentScreen extension that provides efficient viewing of text files from SD card with paging, horizontal scrolling, and auto-update capabilities. It's optimized for Arduino memory constraints by loading only the current page content.

## Key Features

- **Memory Efficient**: Loads only the current page, not the entire file
- **Paging Support**: Navigate through files with next/previous page controls
- **Horizontal Scrolling**: View wide text lines using left/right scrolling
- **Auto-Paging**: Automatically advance to new content for log files
- **Real-time Updates**: Refreshes file content for growing files
- **Configurable Display**: Customizable text color, background, and size

## Constructor

```cpp
TextFileViewer(const char* filename)
TextFileViewer(String filename)
TextFileViewer(const __FlashStringHelper* filename)
```

Creates a new TextFileViewer for the specified file. The file must exist on the SD card. The name is given as a C-string, as an Arduino `String` or as a FlashString (`new TextFileViewer(F("readme.txt"))`), and the viewer keeps a copy of it.

**Default Configuration:**

- Titles the screen with the name of the file, without the folders that lead to it: `BOOT.LOG` for `/LOGS/BOOT.LOG`, and "Text File Viewer" for a file without a name. A title set with `setTitle()` or `setTitleF()` replaces it and is kept
- Footer shows the control hints for the file and the page (see [Input Handling](#input-handling))
- White text on black background
- Text size 1
- Auto-paging disabled

**Button Customization:**

```cpp
// To customize button labels, clear and set new ones:
viewer->clearButtonItems();
const char* customButtons[] = {"Back", "Toggle", "Info"};
viewer->setButtonItems(customButtons, 3);
```

## Configuration Methods

### Display Appearance

```cpp
void setTextColor(uint16_t color)
void setBackgroundColor(uint16_t color)
void setTextSize(uint8_t size)
```

Customize the visual appearance. Text size affects both line height and character width for scrolling calculations.

`setBackgroundColor()` sets the color the content area is filled with; the text is drawn on it. The header, footer and progress bar keep the colors of the UI. Both colors are raw RGB565 values, which the viewer converts for each display when it draws. A change made while the viewer is open is redrawn at once.

### Auto-Paging

```cpp
void setAutoPaging(bool enabled)
bool isAutoPagingEnabled() const
```

Enable auto-paging for log files that grow over time. When enabled, the viewer automatically advances to show new content. It looks at the size of the file once a second. A file that has grown is taken for the same file with text added at its end: only what it has gained is read, from the start of its last line, and the lines counted before stand. A file that has become shorter is counted from its start.

## Navigation Methods

### Page Navigation

```cpp
bool nextPage()
bool previousPage()
bool goToPage(uint32_t page)
bool goToLastPage()
```

Navigate between pages. All methods return `true` if successful, `false` if the operation couldn't be performed. A page that was loaded is redrawn with its status line, which counts the pages; the header keeps its title. Nothing is redrawn when there is no such page, for example `nextPage()` on the last one.

### Horizontal Scrolling

```cpp
void scrollLeft()
void scrollRight()
void resetHorizontalScroll()
```

Scroll horizontally to view long lines. Character width is calculated based on text size. The page is read from the card again for the columns that scrolled into view, and its content is redrawn; nothing happens at either end of the scroll range. A scroll whose page cannot be read shows the error and leaves the view at the column it was at.

## Information Methods

```cpp
uint32_t getCurrentPage() const      // 1-based for display
uint32_t getTotalPages() const
bool isFileLoaded() const
bool refreshFile()                   // Refresh file information
```

Get current status and refresh file content for real-time viewing. `refreshFile()` reads the whole file again, counts its lines and redraws the page it was on, or the last page if the file has become shorter. Call it when a file was replaced by another one while the viewer was open: the viewer cannot tell that from the size alone.

## Title and Status Line

The header shows the title: the name of the file, unless the sketch set another. Neither the path nor the page is part of it.

The last row of the content area is the status line. Each display gets as much of it as it has columns for, built on the stack while the display is drawn; a refresh takes nothing from the heap.

- `Page 3/12`: the page shown and the number of pages
- `Col 11`: the first column shown, when the view is scrolled sideways
- `Auto`: auto-paging is on

Small displays use a compact form, `3/12 C11 A`. A part that does not fit the row is left out whole, never cut inside a number.

Lines that are longer than the view are marked in the color of the status line:

- `<` in the left margin of every row whose line has text to the left of the view. The margin has room for it on every display, so no column of text is used.
- `>` over the last whole column of every row whose line goes on to the right, on displays that are not small. The character under it comes into view with the next scroll step. A small display has 20 to 26 columns and gives none of them up: its status line ends in ` >` while a line of the page goes on.

## Input Handling

TextFileViewer responds to standard ContentScreen inputs:

- **UP/DOWN**: Previous/Next page. While an error is shown in place of a page, they read the page again
- **LEFT/RIGHT**: Horizontal scrolling, 5 columns at a time, where a line of the page is longer than the view
- **SELECT Button**: Toggle auto-paging
- **MENU Button**: Go to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation). Does nothing when none is set

Unless the sketch sets its own labels, the footer shows the control hints for the file and the page as they are at that moment:

| Hint          | Shown when                                                              |
| ------------- | ----------------------------------------------------------------------- |
| `[M] Back`    | A back screen is set                                                    |
| `[^v] Page`   | The file has more than one page, or an error is shown in place of a page |
| `[<>] Scroll` | A line of the page is longer than the view, or the view has been scrolled |
| `[S] Auto`    | Always                                                                  |

On a display narrower than 264 pixels the hints are compact (`[M]Back`), and a small display has no footer.

## Memory Management

The class is designed for Arduino efficiency:

- Only current page content is stored in memory, and of each line only the columns one row of the display shows: a page takes lines x (columns + 2) bytes whatever the file contains (1100 bytes on a 320x240 display at text size 1)
- A line can be scrolled up to its 512th character; a longer line is cut there and ends in `...`
- A page is found without reading the file from its start, see [Paging Cost](#paging-cost)
- Dynamic page calculation based on display size
- Automatic cleanup of resources

## Paging Cost

Opening a file reads it once, in blocks of 64 bytes, to count its lines. On the way the viewer notes where pages start, in an index of 32 entries that is part of the viewer object: 144 bytes, whatever the length of the file. While the file has up to 32 pages, every page start is in the index. A longer file keeps every 2nd, 4th, 8th page start and so on, so that 17 to 32 of them are held at any length.

A page turn seeks to the nearest page start the index holds at or before the page, and reads on from there. That is less than a 16th of the file in the worst case. For a log of 200 KB in 3125 lines on a 320x240 display (157 pages, every 8th page start held):

| Step                          | Bytes read | Before the index |
| ----------------------------- | ---------- | ---------------- |
| Open                          | 198 KB     | 198 KB           |
| Jump to the last page         | 5.4 KB     | 197 KB           |
| One page back                 | 5.0 KB     | 197 KB           |
| Auto-paging: 5 lines appended | 6.0 KB     | 394 KB           |

- **Text size**: `setTextSize()` changes the lines of a page, and with them where pages start. The index is emptied and filled again as pages are read; the first jump far into the file reads up to there once.
- **Progress bar**: reading more than 16 KB in one go shows on the progress bar: the count of a file of that size, or a long way to a page. A shorter read leaves the bar alone.
- **Scrolling sideways** reads the page again from where it starts, which the viewer keeps for the page it shows.

## Error Handling

- Returns `false` for invalid operations (e.g., next page when on last page)
- Graceful handling of missing or corrupted files
- A read error, a card that was removed or a page that does not fit in memory replaces the content with an error message; the viewer keeps running, and the next page turn or scroll that succeeds brings the text back
- Safe operation with zero-length files

## Example Usage

```cpp
// Create viewer for a log file
TextFileViewer* logViewer = new TextFileViewer("debug.log");

// Configure for log monitoring
logViewer->setAutoPaging(true);
logViewer->setTextColor(M1Shield.convertColor(0x07E0)); // Green
logViewer->setTitleF(F("Debug Log"));

// Display the screen
M1Shield.setScreen(logViewer);
```

## Implementation Notes

- Extends ContentScreen for consistent UI behavior
- Uses M1Shield.getSD() for SD card access
- Calculates pages dynamically based on display dimensions
- Optimized for real-time log file monitoring
- Supports files of any size within SD card limits

## Related Classes

- **ContentScreen**: Base class providing layout framework
- **M1Shield**: Hardware abstraction for SD card access
- **Screen**: Root UI class for input/output management
