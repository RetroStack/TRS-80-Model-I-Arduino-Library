# BinaryFileViewer

BinaryFileViewer is a ConsoleScreen extension that provides hex dump viewing of binary files from SD card. It displays files in the traditional hex editor format with address, hexadecimal bytes, and ASCII representation columns, similar to the ROM content viewer design.

## Key Features

- **Hex Dump Format**: Address, hex bytes, and ASCII columns
- **Memory Efficient**: Loads only the current page, not the entire file
- **Dynamic Layout**: Adapts to display size for optimal viewing
- **Color-coded Display**: Yellow addresses, cyan hex bytes, white ASCII
- **Large File Support**: Handles files of any size within SD card limits
- **Page Navigation**: Navigate through files with next/previous page controls

## Constructor

```cpp
BinaryFileViewer(const char* filename)
BinaryFileViewer(String filename)
BinaryFileViewer(const __FlashStringHelper* filename)
```

Creates a new BinaryFileViewer for the specified binary file. The file must exist on the SD card. The name is given as a C-string, as an Arduino `String` or as a FlashString (`new BinaryFileViewer(F("firmware.bin"))`), and the viewer keeps a copy of it.

**Default Configuration:**

- Titles the screen with the name of the file, without the folders that lead to it: `LEVEL2.ROM` for `/ROMS/LEVEL2.ROM`, and "Binary File Viewer" for a file without a name. A title set with `setTitle()` or `setTitleF()` replaces it and is kept
- Black console background with white text
- Footer shows the control hints for the file (see [Input Handling](#input-handling))
- Automatic display layout calculation

## Display Format

The hex dump format follows standard conventions:

```
00000000: 48 65 6C 6C 6F 20 57 6F 72 6C 64 21 0A -- -- --  Hello World!....
00000010: 54 68 69 73 20 69 73 20 61 20 62 69 6E 61 72 79  This is a binary
00000020: 20 66 69 6C 65 20 65 78 61 6D 70 6C 65 2E -- --   file example...
```

- **Address Column (Yellow)**: Hexadecimal file offset, 8 digits on panels 320 pixels wide or wider; on narrower panels the 4, 6 or 8 digits the size of the file needs
- **Hex Bytes (Cyan)**: Hexadecimal representation of file bytes
- **ASCII Column (White)**: Printable ASCII characters (0x20-0x7F), others as "."; left out on a panel too narrow to show it beside the bytes

## Navigation Methods

### Page Navigation

```cpp
bool nextPage()
bool previousPage()
bool goToPage(uint32_t page)
bool goToLastPage()
bool goToOffset(uint32_t offset)
```

Navigate through the file by pages or jump to specific locations. All methods return `true` if successful.

## Information Methods

```cpp
uint32_t getCurrentOffset() const    // Current file position
uint32_t getFileSize() const         // Total file size in bytes
bool isFileOpen() const              // File open status
uint32_t getCurrentPage() const      // Current page (1-based)
uint32_t getTotalPages() const       // Total pages in file
```

Get current status and file information.

## Title and Status Line

The header shows the title: the name of the file, unless the sketch set another.

Below the rows of a page, the last row of the content area is the status line: the page and the number of pages, the offsets of the first and the last byte shown, and the size of the file. The offsets and the size are in hex, with the digits of the address column:

```
Page 3/81  00000130-000001c7 of 00003000
```

Small displays use a compact form, `3/181 0088-00cb/3000`. A part that does not fit the row is left out whole. An empty file shows `Empty file`.

The status line takes the last row of a content area that holds 8 rows or more, and a page has the rows before it. A 128x64 display holds 6 rows and keeps all of them for bytes: it shows no status line, the header names the file, and the address column says where the page is.

## Input Handling

BinaryFileViewer responds to ConsoleScreen inputs:

- **UP**: Previous page
- **DOWN**: Next page
- **LEFT**: Go to first page (offset 0)
- **RIGHT**: Go to last page
- **MENU**: Go to the screen set with [`setBackScreen()`](ContentScreen.md#back-navigation). Does nothing when none is set
- **SELECT**: Does nothing

While an error is shown in place of the page, UP, DOWN and LEFT read the page again.

Unless the sketch sets its own labels, the footer shows the control hints for the file as it is at that moment: `[M] Back` when a back screen is set, and `[^v] Page` and `[<>] Ends` when the file has more than the page shown or an error is shown. A file of one page without a back screen shows no hint. On a display narrower than 264 pixels the hints are compact (`[M]Back`), and a small display has no footer.

## Automatic Layout Calculation

The viewer dynamically calculates the optimal display layout based on screen size:

### Lines Per Page

- The rows that fit the content area whole, below a top margin of 5 pixels (2 on panels narrower than 320 pixels), less the row of the status line where the area holds 8 rows or more
- A page turn moves by exactly the rows shown, so every byte of the file is on one page
- Adapts to different display sizes

### Bytes Per Line

- Calculates based on available content width, so that a row never runs past the edge of the panel
- 320 pixels and wider: `XXXXXXXX: XX XX XX ... ASCII` with 8, 16, 24 or 32 bytes per line
- Narrower: a shorter address and 8, 4, 2 or 1 bytes per line, as many as fit; the ASCII column only where it fits beside them

For a file of up to 64 KB:

| Panel   | Address digits | Bytes per line | Lines per page | ASCII column | Status line |
| ------- | -------------- | -------------- | -------------- | ------------ | ----------- |
| 128x64  | 4              | 4              | 6              | no           | no          |
| 128x160 | 4              | 4              | 17             | no           | yes         |
| 160x128 | 4              | 4              | 13             | yes          | yes         |
| 240x240 | 4              | 8              | 20             | yes          | yes         |
| 320x170 | 8              | 8              | 12             | yes          | yes         |
| 320x240 | 8              | 8              | 19             | yes          | yes         |
| 320x480 | 8              | 8              | 49             | yes          | yes         |
| 480x320 | 8              | 16             | 29             | yes          | yes         |

A larger file needs a 6-digit address (8 above 16 MB) on the narrow panels. The ASCII column makes room for it first: a 240-pixel panel then shows 8 bytes per line without it.

With more than one render target, the layout is that of the primary target; a smaller secondary target shows the part of the page that fits it.

## Memory Management

Designed for Arduino efficiency:

- **Page Buffering**: Only current page data stored in memory
- **Dynamic Allocation**: Buffer size calculated based on display
- **Automatic Cleanup**: Resources freed on destruction
- **Large File Support**: No file size limitations

## Error Handling

- Graceful handling of missing files
- File access error reporting
- Safe operation with corrupted files
- Memory allocation failure protection

## Example Usage

```cpp
// Create viewer for a binary file
BinaryFileViewer* binViewer = new BinaryFileViewer("firmware.bin");

// The viewer automatically configures itself
M1Shield.setScreen(binViewer);

// Navigation happens through standard input handling
// UP/DOWN for pages, LEFT/RIGHT for first/last page
```

## Implementation Notes

- Extends ConsoleScreen for text-based display
- Opens the file through `SDCard`, which mounts the card when needed; the file is opened for each page and closed again
- Follows ROM content viewer design patterns
- Color scheme optimized for readability
- Efficient file streaming for large files

## Use Cases

- **Firmware Analysis**: Examine binary firmware files
- **Data File Inspection**: View binary data files in hex format
- **ROM Dumps**: Analyze ROM dump files
- **Debugging**: Inspect binary output from programs
- **File Verification**: Check file contents and structure

## Related Classes

- **ConsoleScreen**: Base class providing text console functionality
- **TextFileViewer**: Sister class for viewing text files
- **SDCard**: Mounts the SD card and opens the file
- **Screen**: Root UI class for input/output management
