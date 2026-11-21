# Video Class

The `Video` class provides comprehensive control over the TRS-80 Model I video RAM and display behavior. It handles text output, viewport clipping, cursor movement, scrolling, and character encoding (including support for systems with or without lowercase modifications). The class inherits from `Print`, making all `Print::print` and `Print::println` methods available.

## Table of Contents

- [Overview](#overview)
- [Constructor](#constructor)
- [Configuration Methods](#configuration-methods)
  - [setLogger](#void-setloggerilogger-logger)
  - [getLogger](#ilogger-getlogger)
  - [setViewPort](#void-setviewportviewport-viewport)
  - [setAutoScroll](#void-setautoscrollbool-autoscroll)
  - [setLowerCaseMod](#void-setlowercasemodbool-haslowercasemod)
  - [isAutoScroll](#bool-isautoscroll)
  - [hasLowerCaseMod](#bool-haslowercasemod)
- [Screen Clearing Methods](#screen-clearing-methods)
  - [cls](#bool-cls)
  - [cls (character)](#bool-clschar-character)
  - [cls (string)](#bool-clschar-characters)
  - [cls (string with length)](#bool-clschar-characters-uint16_t-length)
  - [clsRaw](#bool-clsrawuint8_t-code)
- [Cursor Management](#cursor-management)
  - [getX](#uint8_t-getx)
  - [setX](#void-setxuint8_t-x)
  - [getY](#uint8_t-gety)
  - [setY](#void-setyuint8_t-y)
  - [setXY](#void-setxyuint8_t-x-uint8_t-y)
- [Viewport Information](#viewport-information)
  - [getStartX](#uint8_t-getstartx)
  - [getStartY](#uint8_t-getstarty)
  - [getEndX](#uint8_t-getendx)
  - [getEndY](#uint8_t-getendy)
  - [getWidth](#uint8_t-getwidth)
  - [getHeight](#uint8_t-getheight)
  - [getSize](#uint16_t-getsize)
- [Address Calculation](#address-calculation)
  - [getRowAddress](#uint16_t-getrowaddressuint8_t-y)
  - [getColumnAddress](#uint16_t-getcolumnaddressuint16_t-rowaddress-uint8_t-x)
  - [getAddress](#uint16_t-getaddressuint8_t-x-uint8_t-y)
  - [getAbsoluteX](#uint8_t-getabsolutexuint8_t-x)
  - [getAbsoluteY](#uint8_t-getabsoluteyuint8_t-y)
- [Text Output Methods](#text-output-methods)
  - [print (character with raw flag)](#bool-printconst-char-character-bool-raw)
  - [print (positioned string)](#bool-printuint8_t-x-uint8_t-y-const-char-str)
  - [print (positioned string with length)](#bool-printuint8_t-x-uint8_t-y-const-char-str-uint16_t-length)
  - [writeRaw](#bool-writerawuint8_t-x-uint8_t-y-const-uint8_t-data-uint16_t-length)
  - [write methods](#write-methods)
- [Reading Methods](#reading-methods)
  - [read](#char-readuint8_t-x-uint8_t-y-uint16_t-length-bool-raw)
- [Scrolling Methods](#scrolling-methods)
  - [scroll](#bool-scroll)
  - [scroll (rows)](#bool-scrolluint8_t-rows)
- [Character Conversion](#character-conversion)
  - [convertLocalCharacterToModel1](#char-convertlocalcharactertomodel1char-character)
  - [convertModel1CharacterToLocal](#char-convertmodel1charactertolocalchar-character)
- [Inherited Print Methods](#inherited-print-methods)
- [Behavior Details](#behavior-details)
- [Notes](#notes)
- [Example](#example)

## Overview

The `Video` class provides comprehensive control over the TRS-80 Model I video RAM and display behavior. It handles text output, viewport clipping, cursor movement, scrolling, and character encoding (including support for systems with or without lowercase modifications). The class inherits from `Print`, making all `Print::print` and `Print::println` methods available.

## Constructor

```cpp
Video()
```

Creates a Video instance using the full 64x16 screen viewport. The cursor starts at position (0,0), auto-scroll is enabled, and lowercase modification is disabled by default.

## Configuration Methods

### `void setLogger(ILogger &logger)`

Sets the logger used for errors and warnings.

**Parameters:**

- `logger`: Reference to an ILogger implementation

_This is often useful for debugging as it tells what went wrong._

Without a logger of its own, a Video logs to the logger of `Model1`, so `Model1.setLogger()` alone is enough to see its errors and warnings.

### `ILogger* getLogger()`

Returns the logger in use: the one set with `setLogger()`, else the one of `Model1`.

**Returns:** The logger, or `nullptr` when neither has one

### `void setViewPort(ViewPort viewPort)`

Sets the active viewport for all video operations.

**Parameters:**

- `viewPort`: ViewPort structure defining the active screen region

A viewport that reaches past the 64x16 screen is cut to it, and a width or height of 0 is raised to 1; each correction is a warning in the log. The cursor stays where it is when that is inside the new viewport. When it is not, it moves to the last column or row of the viewport, so nothing is ever printed outside of it.

### `void setAutoScroll(bool autoScroll)`

Selects what happens when the output runs past the last row of the viewport.

**Parameters:**

- `autoScroll`: true to scroll the viewport up by a row, false to carry on at the top row

_With auto-scroll off nothing is cleared: the output overwrites what the top rows hold, one cell at a time. Call `cls()` first for an empty viewport._

### `void setLowerCaseMod(bool hasLowerCaseMod)`

Enables or disables lowercase character support.

**Parameters:**

- `hasLowerCaseMod`: true if the system has lowercase modification, false for uppercase-only

_Without lowercase mod enabled, all lowercase characters will be converted to uppercase._

### `bool isAutoScroll()`

Returns whether auto-scroll is on, as set with `setAutoScroll()`.

**Returns:** true when the viewport scrolls at its last row (the default), false when the output carries on at the top row

### `bool hasLowerCaseMod()`

Returns whether lowercase support is on, as set with `setLowerCaseMod()`. It reports the setting; the hardware is not asked.

**Returns:** true when lowercase characters are written as they are, false (the default) when they are converted to uppercase

## Screen Clearing Methods

### `bool cls()`

Clears the viewport by filling it with space characters.

Every `cls()` variant returns `false`, after one error in the log, when the bus is not mutable or the character array is null.

### `bool cls(char character)`

Fills the viewport with the specified character.

**Parameters:**

- `character`: Character to fill the viewport with

### `bool cls(char* characters)`

Repeats the given string to fill the viewport.

**Parameters:**

- `characters`: String to repeat across the viewport

### `bool cls(char* characters, uint16_t length)`

Repeats the given string (with specified length) to fill the viewport.

**Parameters:**

- `characters`: String to repeat across the viewport
- `length`: Length of the string to use

### `bool clsRaw(uint8_t code)`

Fills the viewport with a character code that goes into video memory as it is, and moves the cursor to the top left cell. Unlike `cls()`, nothing is converted, so the graphics codes 0x80 to 0xBF can be used: `clsRaw(0xBF)` fills the viewport with solid blocks.

**Parameters:**

- `code`: Character code to fill the viewport with

**Returns:** `false`, after one error in the log, when the bus is not mutable

## Cursor Management

### `uint8_t getX()`

Returns the current cursor column position (relative to viewport).

**Returns:** Current X coordinate (0-based)

### `void setX(uint8_t x)`

Sets the cursor column position.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)

### `uint8_t getY()`

Returns the current cursor row position (relative to viewport).

**Returns:** Current Y coordinate (0-based)

### `void setY(uint8_t y)`

Sets the cursor row position.

**Parameters:**

- `y`: Row position (0-based, relative to viewport)

### `void setXY(uint8_t x, uint8_t y)`

Sets both cursor coordinates simultaneously.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)

## Viewport Information

### `uint8_t getStartX()`

Returns the absolute starting X coordinate of the viewport.

**Returns:** Absolute starting column

### `uint8_t getStartY()`

Returns the absolute starting Y coordinate of the viewport.

**Returns:** Absolute starting row

### `uint8_t getEndX()`

Returns the absolute ending X coordinate of the viewport.

**Returns:** Absolute ending column

### `uint8_t getEndY()`

Returns the absolute ending Y coordinate of the viewport.

**Returns:** Absolute ending row

### `uint8_t getWidth()`

Returns the viewport width in characters.

**Returns:** Width in characters

### `uint8_t getHeight()`

Returns the viewport height in characters.

**Returns:** Height in characters

### `uint16_t getSize()`

Returns the total number of characters in the viewport.

**Returns:** Total character capacity (width x height)

## Address Calculation

### `uint16_t getRowAddress(uint8_t y)`

Calculates the memory address for a specific row.

**Parameters:**

- `y`: Row position (0-based)

**Returns:** Memory address of the row start

### `uint16_t getColumnAddress(uint16_t rowAddress, uint8_t x)`

Calculates the memory address for a specific column within a row.

**Parameters:**

- `rowAddress`: Starting address of the row
- `x`: Column position (0-based)

**Returns:** Memory address of the specific position

### `uint16_t getAddress(uint8_t x, uint8_t y)`

Calculates the memory address for specific coordinates.

**Parameters:**

- `x`: Column position (0-based)
- `y`: Row position (0-based)

**Returns:** Memory address of the position

### `uint8_t getAbsoluteX(uint8_t x)`

Converts viewport-relative X coordinate to absolute screen coordinate.

**Parameters:**

- `x`: Relative X coordinate

**Returns:** Absolute X coordinate

### `uint8_t getAbsoluteY(uint8_t y)`

Converts viewport-relative Y coordinate to absolute screen coordinate.

**Parameters:**

- `y`: Relative Y coordinate

**Returns:** Absolute Y coordinate

## Text Output Methods

### `bool print(const char character, bool raw)`

Prints a single character with optional raw output.

The three `print()` variants of this class return `false`, after one error in the log, when the bus is not mutable or the string is null. Nothing is printed and the cursor stays where it was.

**Parameters:**

- `character`: Character to print
- `raw`: If true, the byte goes into video memory as it is, and that includes 0, `\t`, `\n` and `\r`; if false, the character is converted and those four act as control characters

### `bool print(uint8_t x, uint8_t y, const char* str)`

Prints a string at the specified coordinates.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `str`: String to print

### `bool print(uint8_t x, uint8_t y, const char* str, uint16_t length)`

Prints a string with specified length at the specified coordinates.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `str`: String to print
- `length`: Number of characters to print

### `bool writeRaw(uint8_t x, uint8_t y, const uint8_t* data, uint16_t length)`

Writes a block of character codes at the specified coordinates as they are. This is the raw form of the positioned `print()`: no code is converted and none acts as a control character, so graphics codes (0x80 to 0xBF), 0, `\t`, `\n` and `\r` all go into video memory.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `data`: Character codes to write
- `length`: Number of codes to write

**Returns:** `false`, after one error in the log, when the bus is not mutable or `data` is null; nothing is written and the cursor stays where it was. A length of 0 writes nothing and returns `true`.

The block moves the cursor like printed text: it wraps at the right edge of the viewport and the cursor ends behind the last code. A block that ends in the last cell of the viewport leaves the viewport as it is; see [Behavior Details](#behavior-details).

```cpp
const uint8_t bar[4] = {0xBF, 0xBF, 0xBF, 0xBF};
video.writeRaw(10, 5, bar, 4); // Four solid blocks from column 10 of row 5
```

### Write Methods

```cpp
size_t write(uint8_t ch) override
size_t write(const uint8_t *buffer, size_t size) override
```

Implements the Print interface for standard Arduino print functionality.

Both return the number of characters written, which is 0, after one error in the log, when the bus is not mutable. The inherited `print()` and `println()` methods report the same count.

## Reading Methods

### `char* read(uint8_t x, uint8_t y, uint16_t length, bool raw)`

Reads characters from video RAM starting at the specified position.

**Parameters:**

- `x`: Starting column (0-based, relative to viewport)
- `y`: Starting row (0-based, relative to viewport)
- `length`: Number of characters to read
- `raw`: If true, returns raw values; if false, applies character conversion

**Returns:** Pointer to allocated character buffer, or `nullptr`, after one error in the log, when the bus is not mutable or the buffer cannot be allocated

_Make sure to release the buffer when finished._

## Scrolling Methods

### `bool scroll()`

Scrolls the viewport content up by one row, clearing the bottom row.

Both `scroll()` variants return `false`, after one error in the log, when the bus is not mutable.

### `bool scroll(uint8_t rows)`

Scrolls the viewport content up by the specified number of rows.

**Parameters:**

- `rows`: Number of rows to scroll (default: 1)

## Character Conversion

### `char convertLocalCharacterToModel1(char character)`

Converts ASCII character to TRS-80 character encoding.

**Parameters:**

- `character`: ASCII character to convert

**Returns:** TRS-80 encoded character

### `char convertModel1CharacterToLocal(char character)`

Converts TRS-80 character encoding to ASCII.

**Parameters:**

- `character`: TRS-80 character to convert

**Returns:** ASCII character

## Inherited Print Methods

All standard Arduino Print methods are available:

```cpp
print(value)          // Various data types
println(value)        // With newline
printf(format, ...)   // Formatted output (if supported)
```

_By default, all Print methods use `convertLocalCharacterToModel1` automatically._

## Behavior Details

- If printing moves past the right edge, the cursor wraps to the next line.
- A newline on the last row scrolls the viewport up by a row with `autoScroll` on, and moves the cursor to the top row with it off.
- Writing the last cell of the viewport leaves the viewport as it is, so a viewport can be filled to its last cell. With `autoScroll` on, the row is scrolled when the next character or newline is printed; until then `getX()` and `getY()` give the start of the last row, where that character will go. `setY()`, `setXY()`, a positioned `print()`, `cls()` and `setViewPort()` drop the scroll that is owed; `setX()` moves the column and keeps it. `scroll()` makes it before its own. With `autoScroll` off, the cursor goes to the top left cell at once.
- All writes are relative to the viewport.
- Lowercase conversion affects whether letters appear as uppercase.

## Notes

- Always call `activateTestSignal()` on the `Model1` instance before using these methods.
- `ViewPort` coordinates and sizes must be within the 64x16 bounds.

## Example

```cpp
#include <Model1.h>
#include <Video.h>

Video video;

void setup() {
  Serial.begin(115200);

  Model1.begin();
  Model1.activateTestSignal();
}

void loop() {
    video.cls();

    video.println("Hello World!");
    video.print("Second line");

    video.setXY(20, 12);
    video.print("Somewhere in the middle");

    video.scroll();
    video.print("Scrolled up.");

    delay(2000);
}
```

## Capturing the Screen to SD Card

```cpp
bool captureToSD(const char *filename, bool useLocalCharacterSet = true);
```

Writes the current viewport to a file, one row per line. With
`useLocalCharacterSet` true the Model 1 character codes are translated to
ASCII; pass `false` to write the bytes of video memory as they were read. Both
end every row with a line break; for an image of video memory and nothing else
use `Model1.dumpMemoryToSD(0x3C00, 1024, filename)`. A file that already exists
is kept: the capture is appended to it after an empty line. Returns `false` if
the bus is not mutable, the card cannot be initialised, the file cannot be
opened or a write fails. The bus is checked first, so a capture that is refused
because the bus is not mutable logs one error and does not touch the card.

```cpp
Model1.activateTestSignal();
Video.captureToSD("screen.txt");        // Readable text
Video.captureToSD("screen.bin", false); // Raw Model 1 bytes
Model1.deactivateTestSignal();
```
