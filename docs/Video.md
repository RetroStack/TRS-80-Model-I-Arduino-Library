# Video

The `Video` class provides comprehensive control over the TRS-80 Model I video RAM and display behavior. It handles text output, viewport clipping, cursor movement, scrolling, and character encoding (including support for systems with or without lowercase modifications). The class inherits from `Print`, making all `Print::print` and `Print::println` methods available.

## Table of Contents

- [Constructor](#constructor)
- [Configuration Methods](#configuration-methods)
  - [setLogger](#void-setloggerilogger-logger)
  - [getLogger](#ilogger-getlogger-const)
  - [setViewPort](#void-setviewportviewport-viewport)
  - [ViewPort](#viewport)
  - [setAutoScroll](#void-setautoscrollbool-autoscroll)
  - [setLowerCaseMod](#void-setlowercasemodbool-haslowercasemod)
  - [isAutoScroll](#bool-isautoscroll-const)
  - [hasLowerCaseMod](#bool-haslowercasemod-const)
  - [set32CharacterLayout](#void-set32characterlayoutbool-enabled)
  - [is32CharacterLayout](#bool-is32characterlayout-const)
- [Screen Clearing Methods](#screen-clearing-methods)
  - [cls](#bool-cls)
  - [cls (character)](#bool-clschar-character)
  - [cls (string)](#bool-clsconst-char-characters)
  - [cls (String object)](#bool-clsstring-characters)
  - [clsF](#bool-clsfconst-__flashstringhelper-characters)
  - [cls (string with length)](#bool-clsconst-char-characters-uint16_t-length)
  - [clsRaw](#bool-clsrawuint8_t-code)
- [Cursor Management](#cursor-management)
  - [getX](#uint8_t-getx-const)
  - [setX](#void-setxuint8_t-x)
  - [getY](#uint8_t-gety-const)
  - [setY](#void-setyuint8_t-y)
  - [setXY](#void-setxyuint8_t-x-uint8_t-y)
- [Viewport Information](#viewport-information)
  - [getStartX](#uint8_t-getstartx-const)
  - [getStartY](#uint8_t-getstarty-const)
  - [getEndX](#uint8_t-getendx-const)
  - [getEndY](#uint8_t-getendy-const)
  - [getWidth](#uint8_t-getwidth-const)
  - [getHeight](#uint8_t-getheight-const)
  - [getSize](#uint16_t-getsize-const)
- [Address Calculation](#address-calculation)
  - [getRowAddress](#uint16_t-getrowaddressuint8_t-y-const)
  - [getColumnAddress](#uint16_t-getcolumnaddressuint16_t-rowaddress-uint8_t-x-const)
  - [getAddress](#uint16_t-getaddressuint8_t-x-uint8_t-y-const)
  - [getAbsoluteX](#uint8_t-getabsolutexuint8_t-x-const)
  - [getAbsoluteY](#uint8_t-getabsoluteyuint8_t-y-const)
- [Text Output Methods](#text-output-methods)
  - [print (character with raw flag)](#bool-printconst-char-character-bool-raw)
  - [print (code in a uint8_t with raw flag)](#bool-printuint8_t-code-bool-raw)
  - [print (code in an int with raw flag)](#bool-printint-code-bool-raw)
  - [print (character as a number in a base)](#size_t-printchar-character-int-base)
  - [print (positioned string)](#bool-printuint8_t-x-uint8_t-y-const-char-str)
  - [print (positioned String object)](#bool-printuint8_t-x-uint8_t-y-string-str)
  - [printF (positioned FlashString)](#bool-printfuint8_t-x-uint8_t-y-const-__flashstringhelper-str)
  - [print (positioned string with length)](#bool-printuint8_t-x-uint8_t-y-const-char-str-uint16_t-length)
  - [writeRaw](#bool-writerawuint8_t-x-uint8_t-y-const-uint8_t-data-uint16_t-length)
  - [write methods](#write-methods)
- [Reading Methods](#reading-methods)
  - [read](#char-readuint8_t-x-uint8_t-y-uint16_t-length-bool-raw)
  - [read (into a buffer)](#uint16_t-readuint8_t-x-uint8_t-y-uint8_t-buffer-uint16_t-length-bool-raw)
- [Scrolling Methods](#scrolling-methods)
  - [scroll](#bool-scroll)
  - [scroll (rows)](#bool-scrolluint8_t-rows)
- [Capturing the Screen to SD Card](#capturing-the-screen-to-sd-card)
- [Character Conversion](#character-conversion)
  - [convertLocalCharacterToModel1](#char-convertlocalcharactertomodel1char-character-const)
  - [convertModel1CharacterToLocal](#char-convertmodel1charactertolocalchar-character-const)
- [Inherited Print Methods](#inherited-print-methods)
- [Behavior Details](#behavior-details)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## Constructor

```cpp
Video();
```

Creates a Video instance using the full 64x16 screen viewport. The cursor starts at position (0,0), auto-scroll is enabled, and lowercase modification and the 32-character layout are disabled by default. The constructor touches no hardware, so a `Video` can be a global object: `Video video;`, which is the object the samples on this page use. An object takes 17 bytes of SRAM, as the compiler counts them, and several can be used side by side, each with a viewport and a cursor of its own.

Everything that reads or writes the screen needs the bus: call `Model1.begin()` and `Model1.activateTestSignal()` first. While the bus is not mutable such a method is refused: it logs one error, leaves the screen and the cursor as they are and returns `false`, 0 or `nullptr`, as described with each method. The error names the method that was refused, as in `Video: cls(): bus is not mutable; call Model1.activateTestSignal() first`; the inherited `print()` and `println()` are refused as `write()`.

## Configuration Methods

### `void setLogger(ILogger &logger)`

Sets the logger used for errors and warnings.

**Parameters:**

- `logger`: Reference to an ILogger implementation

_This is often useful for debugging as it tells what went wrong._

Without a logger of its own, a Video logs to the logger of `Model1`, so `Model1.setLogger()` alone is enough to see its errors and warnings.

### `ILogger *getLogger() const`

Returns the logger in use: the one set with `setLogger()`, else the one of `Model1`.

**Returns:** The logger, or `nullptr` when neither has one

### `void setViewPort(ViewPort viewPort)`

Sets the active viewport for all video operations.

**Parameters:**

- `viewPort`: [`ViewPort`](#viewport) structure defining the active screen region

A viewport that reaches past the 64x16 screen is cut to it, and a width or height of 0 is raised to 1; each correction is a warning in the log. In the [32-character layout](#void-set32characterlayoutbool-enabled) the screen is 32x16 columns, and the viewport counts those. The cursor stays where it is when that is inside the new viewport. When it is not, it moves to the last column or row of the viewport, so nothing is ever printed outside of it. The call writes nothing to the screen and needs no bus.

### ViewPort

```cpp
struct ViewPort
{
  uint8_t x;
  uint8_t y;
  uint8_t width;
  uint8_t height;
};
```

A rectangle of the screen, declared in `Video.h`: `x` and `y` are the column and the row of its top left cell on the screen, `width` and `height` its size in columns and rows. The whole screen is `{0, 0, 64, 16}`, which is what a new `Video` has; in the 32-character layout it is `{0, 0, 32, 16}`.

```cpp
ViewPort window = {8, 4, 48, 8}; // 48 columns and 8 rows, from column 8 of row 4
video.setViewPort(window);
video.cls();                     // Clears those 8 rows of 48 cells and nothing else
video.printF(0, 0, F("TOP LEFT OF THE WINDOW"));
```

Inside a viewport every coordinate counts from its top left cell: the cursor, `setXY()`, the positioned `print()`, `read()` and `getAddress()`. Text wraps at its right edge and scrolls inside it; the rest of the screen is not touched.

### `void setAutoScroll(bool autoScroll)`

Selects what happens when the output runs past the last row of the viewport.

**Parameters:**

- `autoScroll`: true to scroll the viewport up by a row, false to carry on at the top row

_With auto-scroll off nothing is cleared: the output overwrites what the top rows hold, one cell at a time. Call `cls()` first for an empty viewport._

Switching auto-scroll off takes effect at once. When the last cell of the viewport has just been written, a scroll is owed for the next character; `setAutoScroll(false)` drops it and moves the cursor to the top row, where it would be had auto-scroll been off when that cell was written.

### `void setLowerCaseMod(bool hasLowerCaseMod)`

Enables or disables lowercase character support.

**Parameters:**

- `hasLowerCaseMod`: true if the system has lowercase modification, false for uppercase-only

_Without lowercase mod enabled, all lowercase characters will be converted to uppercase. See [Character Conversion](#character-conversion) for the codes this covers._

The setting is not checked against the hardware. On a Model I without the modification, `true` writes codes of which its video RAM does not keep bit 6, so lower-case letters show as other characters; this is reasoned from the circuit, not measured.

### `bool isAutoScroll() const`

Returns whether auto-scroll is on, as set with `setAutoScroll()`.

**Returns:** true when the viewport scrolls at its last row (the default), false when the output carries on at the top row

### `bool hasLowerCaseMod() const`

Returns whether lowercase support is on, as set with `setLowerCaseMod()`. It reports the setting; the hardware is not asked.

**Returns:** true when lowercase characters are written as they are, false (the default) when they are converted to uppercase

### `void set32CharacterLayout(bool enabled)`

Lays text out for the 32-character mode of the Model I.

**Parameters:**

- `enabled`: true for 32 columns, false for 64 columns (the default)

In its 32-character mode the Model I shows every other cell of video memory at double width: of the 64 cells of a row, the 32 at even addresses. That is how the machine is described; it has not been checked on a Model I for this library. A Video that prints into consecutive cells would have every second character hidden. With this layout on, a row has 32 columns and column `x` is the cell at offset `2 * x` of the row. Everything that takes or gives a column counts in those 32: the viewport, the cursor, the wrap at the right edge, tab stops, `cls()`, `clsRaw()`, `scroll()`, the positioned `print()`, `writeRaw()`, `read()`, `getAddress()` and `captureToSD()`. The cells in between, which the Model I does not show in that mode, are neither read nor written.

The layout does not switch the mode of the display. `Cassette::set32CharacterMode()` and `Cassette::set64CharacterMode()` do that, through the port that class owns, and this method leaves the port alone. Use the two together:

```cpp
cassette.set32CharacterMode();    // The Model I shows 32 wide characters per row
video.set32CharacterLayout(true); // and Video prints into the cells it shows
video.cls();
video.printF(0, 0, F("32 CHARACTERS PER ROW"));

cassette.set64CharacterMode();
video.set32CharacterLayout(false);
video.cls();
```

A change of layout puts the viewport back to the whole screen, 32x16 or 64x16, because a viewport counts the columns of the layout it was set in. The cursor stays where it is, or moves to the last column when it lies past it, and a scroll that was owed for the last cell is dropped. Set the viewport after choosing the layout. A call with the layout that is already in use changes nothing.

With the layout on while the display is in 64-character mode, text shows with a gap after every character. The cells in between keep what they held before the layout was switched on; a `cls()` in the 64-column layout clears them.

### `bool is32CharacterLayout() const`

Returns whether text is laid out for the 32-character mode, as set with `set32CharacterLayout()`. It reports the setting of this object; the mode of the display is `Cassette::is64CharacterMode()`.

**Returns:** true for 32 columns, false (the default) for 64 columns

## Screen Clearing Methods

### `bool cls()`

Clears the viewport by filling it with space characters, and moves the cursor to its top left cell.

Every `cls()` variant and `clsF()` returns `false`, after one error in the log, when the bus is not mutable, the character array is null or a `String` has no text. An empty string, or a `length` of 0, is a warning: nothing is written, the cursor stays and the result is `true`. The characters are converted like printed text, see [Character Conversion](#character-conversion); for codes that have to arrive unchanged use `clsRaw()`.

### `bool cls(char character)`

Fills the viewport with the specified character.

**Parameters:**

- `character`: Character to fill the viewport with

### `bool cls(const char* characters)`

Repeats the given string to fill the viewport. The string runs on from one row into the next: it does not start again at the beginning of a row.

**Parameters:**

- `characters`: String to repeat across the viewport

### `bool cls(String characters)`

Repeats the characters of an Arduino `String` to fill the viewport. It hands `characters.c_str()` to the C-string form. A `String` without text, as one that found no memory has, is refused with `false` and the error `Video: cls(): a String argument has no text, as when it found no memory`, a line about a failed allocation, which is skipped and counted while less than 800 bytes are free between the heap and the stack ([ILogger](ILogger.md#notes)).

**Parameters:**

- `characters`: String object to repeat across the viewport

### `bool clsF(const __FlashStringHelper* characters)`

Repeats a string held in flash to fill the viewport: `video.clsF(F("*-"))`. The characters are read from flash as they are written, so the string takes up neither SRAM nor heap.

**Parameters:**

- `characters`: FlashString (`F()` macro) to repeat across the viewport

### `bool cls(const char* characters, uint16_t length)`

Repeats the first `length` characters of an array to fill the viewport. The array needs no terminating zero.

**Parameters:**

- `characters`: Characters to repeat across the viewport
- `length`: Number of characters to use

### `bool clsRaw(uint8_t code)`

Fills the viewport with a character code that goes into video memory as it is, and moves the cursor to the top left cell. Unlike `cls()`, nothing is converted, so the graphics codes 0x80 to 0xBF can be used: `clsRaw(0xBF)` fills the viewport with solid blocks.

**Parameters:**

- `code`: Character code to fill the viewport with

**Returns:** `false`, after one error in the log, when the bus is not mutable

## Cursor Management

The cursor is where the next printed character goes. It is a column and a row inside the viewport, kept in the `Video` object; the cursor the Model I itself shows is not moved. The setters need no bus.

### `uint8_t getX() const`

Returns the current cursor column position (relative to viewport).

**Returns:** Current X coordinate (0-based)

### `void setX(uint8_t x)`

Sets the cursor column position. A column past the right edge of the viewport is set to its last column, with a warning in the log.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)

### `uint8_t getY() const`

Returns the current cursor row position (relative to viewport).

**Returns:** Current Y coordinate (0-based)

### `void setY(uint8_t y)`

Sets the cursor row position. A row past the bottom of the viewport is set to its last row, with a warning in the log.

**Parameters:**

- `y`: Row position (0-based, relative to viewport)

### `void setXY(uint8_t x, uint8_t y)`

Sets both cursor coordinates simultaneously. A coordinate past the viewport is set to its last column or row, with a warning in the log that names `setXY()`.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)

## Viewport Information

### `uint8_t getStartX() const`

Returns the absolute starting X coordinate of the viewport.

**Returns:** Absolute starting column, the `x` of the viewport

### `uint8_t getStartY() const`

Returns the absolute starting Y coordinate of the viewport.

**Returns:** Absolute starting row, the `y` of the viewport

### `uint8_t getEndX() const`

Returns the absolute X coordinate at which the viewport ends.

**Returns:** `x + width` of the viewport: the first column to the right of it, not its last column. For the whole screen that is 64.

### `uint8_t getEndY() const`

Returns the absolute Y coordinate at which the viewport ends.

**Returns:** `y + height` of the viewport: the first row below it, not its last row. For the whole screen that is 16.

### `uint8_t getWidth() const`

Returns the viewport width in characters.

**Returns:** Width in characters

### `uint8_t getHeight() const`

Returns the viewport height in characters.

**Returns:** Height in characters

### `uint16_t getSize() const`

Returns the total number of characters in the viewport.

**Returns:** Total character capacity (width x height)

## Address Calculation

`getRowAddress()`, `getColumnAddress()` and `getAddress()` calculate addresses in video memory (0x3C00-0x3FFF, 64 bytes per row) and read nothing. They do not check their arguments: a coordinate outside the viewport gives an address outside of it, and a row past the screen an address past video memory. `getAbsoluteX()` and `getAbsoluteY()` give screen coordinates and hold them to the last column and row of the screen; a position past the viewport that is still on the screen is given as it is.

### `uint16_t getRowAddress(uint8_t y) const`

Calculates the memory address for a specific row.

**Parameters:**

- `y`: Row position (0-based, relative to viewport)

**Returns:** Memory address of the first cell of that screen row, column 0 of the screen and not of the viewport

### `uint16_t getColumnAddress(uint16_t rowAddress, uint8_t x) const`

Calculates the memory address for a specific column within a row.

**Parameters:**

- `rowAddress`: Starting address of the row, as `getRowAddress()` returns it
- `x`: Column position (0-based, relative to viewport)

**Returns:** Memory address of the specific position. In the 32-character layout a column is two cells wide, so the address is that of every other cell.

### `uint16_t getAddress(uint8_t x, uint8_t y) const`

Calculates the memory address for specific coordinates. It is `getColumnAddress(getRowAddress(y), x)`.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)

**Returns:** Memory address of the position, for `Model1.readMemory()` and `Model1.writeMemory()`

### `uint8_t getAbsoluteX(uint8_t x) const`

Converts viewport-relative X coordinate to absolute screen coordinate.

**Parameters:**

- `x`: Relative X coordinate

**Returns:** Absolute X coordinate, in columns of the layout in use. A position past the right edge of the screen gives the last column: 63, or 31 in the 32-character layout

### `uint8_t getAbsoluteY(uint8_t y) const`

Converts viewport-relative Y coordinate to absolute screen coordinate.

**Parameters:**

- `y`: Relative Y coordinate

**Returns:** Absolute Y coordinate. A position below the screen gives the last row, 15

## Text Output Methods

### `bool print(const char character, bool raw)`

Prints a single character at the cursor, with optional raw output, and moves the cursor one cell on.

The `print()` variants of this class and `printF()` return `false`, after one error in the log, when the bus is not mutable, the string is null or a `String` has no text. Nothing is printed and the cursor stays where it was.

**Parameters:**

- `character`: Character to print
- `raw`: If true, the byte goes into video memory as it is, and that includes 0, `\t`, `\n` and `\r`; if false, the character is converted and those four act as control characters

The control characters of text that is not raw:

| Character | Effect                                                                                     |
| --------- | ------------------------------------------------------------------------------------------ |
| `\n`      | The cursor goes to column 0 of the next row; on the last row the viewport scrolls or wraps |
| `\t`      | Spaces up to the next tab stop, every 4 columns of the viewport, or to the end of the row  |
| `\r`, 0   | Ignored                                                                                    |

A tab writes its spaces as printed spaces, one after the other, and the first space that is refused ends the tab with `false`, logged under the method that printed the tab.

### `bool print(uint8_t code, bool raw)`

Prints a code held in a `uint8_t`, such as a graphics code from 0x80 to 0xBF, as `print(char, bool)` does: `video.print(code, true)` writes the code itself. It returns what that form returns.

The form exists because a `uint8_t` with `true` matches `print(char, bool)` and the number forms of `Print` equally well. Without it, avr-g++ takes `Print`'s, with `true` as base 1, which `Print` writes in decimal, so the screen shows `128` for the code 0x80. The compiler only warns that the call is ambiguous, and the Arduino IDE hides that warning at its default setting.

### `bool print(int code, bool raw)`

Prints the low byte of an `int` as `print(char, bool)` does, so that a literal or an expression such as `video.print(0x80, true)` or `video.print(code | 0x01, true)` writes the code and not its number in decimal, for the same reason. A `long` or an `unsigned int` with `true` still reaches the number forms of `Print`: pass it as `(uint8_t)` or `(char)`, or write the codes with [`writeRaw()`](#bool-writerawuint8_t-x-uint8_t-y-const-uint8_t-data-uint16_t-length).

### `size_t print(char character, int base)`

Prints the number of a character in a base, as `Print` does for an `int`: `video.print('A', HEX)` writes `41`, `video.print('A')` the character. That is the form avr-g++ takes without it as well; this one only keeps the call from being ambiguous beside `print(char, bool)`.

### `bool print(uint8_t x, uint8_t y, const char* str)`

Prints a string at the specified coordinates. The cursor is moved there first, as `setXY(x, y)` does it, a warning naming `print()` included, and ends behind the last character, so a `print()` without coordinates carries on where this one stopped.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `str`: String to print

**Returns:** `true` when every character was printed

### `bool print(uint8_t x, uint8_t y, String str)`

Prints an Arduino `String` at the specified coordinates. It hands `str.c_str()` to the C-string form. A `String` without text, as one that found no memory has, is refused with `false` and the error `Video: print(): a String argument has no text, as when it found no memory`, a line about a failed allocation, which is skipped and counted while less than 800 bytes are free between the heap and the stack ([ILogger](ILogger.md#notes)).

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `str`: String object to print

### `bool printF(uint8_t x, uint8_t y, const __FlashStringHelper* str)`

Prints a string held in flash at the specified coordinates: `video.printF(0, 0, F("READY"))`. The characters are read from flash one at a time as they are written, so the text takes up neither SRAM nor heap.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `str`: FlashString (`F()` macro) to print

### `bool print(uint8_t x, uint8_t y, const char* str, uint16_t length)`

Prints the first `length` characters of an array at the specified coordinates. The array needs no terminating zero, and the call does not stop at one: it reads `length` bytes, and a zero among them is skipped as `print()` skips it. Pass the length of the text, as `strlen()` gives it, not the size of a larger buffer. A `length` of 0 is a warning in the log: nothing is printed, the cursor stays and the result is `true`.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `str`: Characters to print
- `length`: Number of characters to print

### `bool writeRaw(uint8_t x, uint8_t y, const uint8_t* data, uint16_t length)`

Writes a block of character codes at the specified coordinates as they are. This is the raw form of the positioned `print()`: no code is converted and none acts as a control character, so graphics codes (0x80 to 0xBF), 0, `\t`, `\n` and `\r` all go into video memory.

**Parameters:**

- `x`: Column position (0-based, relative to viewport)
- `y`: Row position (0-based, relative to viewport)
- `data`: Character codes to write
- `length`: Number of codes to write

**Returns:** `false`, after one error in the log, when the bus is not mutable or `data` is null; nothing is written and the cursor stays where it was. A `length` of 0 is a warning in the log: nothing is written, the cursor stays and the result is `true`.

The block moves the cursor like printed text: it wraps at the right edge of the viewport and the cursor ends behind the last code. A block that ends in the last cell of the viewport leaves the viewport as it is; see [Behavior Details](#behavior-details).

```cpp
const uint8_t bar[4] = {0xBF, 0xBF, 0xBF, 0xBF};
video.writeRaw(10, 5, bar, 4); // Four solid blocks from column 10 of row 5
```

### Write Methods

```cpp
size_t write(uint8_t ch) override;
size_t write(const uint8_t *buffer, size_t size) override;
using Print::write;
size_t write(unsigned long n);
size_t write(long n);
size_t write(unsigned int n);
size_t write(int n);
```

Implements the Print interface for standard Arduino print functionality. The first two are what `Video` implements; the others are the forms `write()` has on `Serial`: `video.write("text")` writes the text at the cursor, `video.write(buffer, size)` takes a buffer of `char` as well, and `video.write('A')`, `video.write(65)` or `video.write(0)` writes one character, the low byte of a wider number. A number is written as digits by `print()`, never by `write()`.

All of them return the number of characters written, which is 0 when the bus is not mutable. Such a refusal logs one error, except for a line ending written by itself, as `println()` writes it, which the next sentences cover. The inherited `print()` and `println()` methods report the same count. A `print()` writes some values in several steps, and each step that is refused logs an error of its own: a negative number is its minus sign and then its digits, so `video.print(-5)` logs two, and a `float` is its whole part, the point and each decimal, so `video.print(3.14)` logs four. A `println()` of text that is written in one step and refused logs one error and not a second one for its line ending. A `println()` with nothing to print logs an error for its line ending, unless the last call of this `Video` that needed the bus, however long ago, was refused and the bus is still not mutable; one that follows a call that went through always does.

## Reading Methods

### `char* read(uint8_t x, uint8_t y, uint16_t length, bool raw)`

Reads characters from video RAM starting at the specified position, row after row to the end of the viewport, into a new string.

**Parameters:**

- `x`: Starting column (0-based, relative to viewport)
- `y`: Starting row (0-based, relative to viewport)
- `length`: Number of characters to read
- `raw`: If true, returns the codes as video memory holds them; if false, applies [`convertModel1CharacterToLocal()`](#char-convertmodel1charactertolocalchar-character-const), which gives a space or `#` for a graphics cell

**Returns:** Pointer to a buffer allocated with `malloc()` that ends in a zero, or `nullptr`, after one error in the log, when the bus is not mutable or the buffer cannot be allocated; the error about the buffer is logged only while 800 bytes are free between the heap and the stack, as the [ILogger notes](ILogger.md#notes) explain

The caller has to `free()` the buffer. The read stops at the last cell of the viewport: a `length` that reaches past it is cut, and a position outside the viewport gives an empty string and a warning, `Video: read(): x 70, y 2 is outside the viewport; nothing read`. A `length` of 0 is a warning and gives an empty string as well, even while the bus is not mutable; both have to be freed. In a raw read a cell that holds the code 0 looks like the end of the string, so go by the number of cells and not by `strlen()`.

```cpp
char *line = video.read(0, 0, video.getWidth(), false); // The top row of the viewport
if (line) {
  Serial.println(line);
  free(line);
}
```

### `uint16_t read(uint8_t x, uint8_t y, uint8_t *buffer, uint16_t length, bool raw)`

Reads characters as the form above does, into a buffer that the caller owns, such as an array on the stack or a global one. Nothing is allocated.

**Parameters:**

- `x`: Starting column (0-based, relative to viewport)
- `y`: Starting row (0-based, relative to viewport)
- `buffer`: Buffer of at least `length` bytes that receives the characters
- `length`: Number of characters to read
- `raw`: As for the form above

**Returns:** The number of cells read, fewer than `length` where the viewport ends first; 0 when nothing was read: when refused, after one error in the log, or after a warning for a `length` of 0 or a position outside the viewport

The read stops at the last cell of the viewport, as above, with the same warnings for a position outside it and for a `length` of 0; a `length` of 0 is a warning even while the bus is not mutable. A null `buffer` is refused with an error, `Video: read(): buffer is null`. No terminator is written: the cells after the number returned are left as they were.

```cpp
uint8_t row[64];
uint16_t count = video.read(0, 0, row, video.getWidth(), true); // The codes of the top row
for (uint16_t i = 0; i < count; i++) {
  Serial.print(row[i], HEX);
  Serial.print(' ');
}
```

## Scrolling Methods

### `bool scroll()`

Scrolls the viewport content up by one row, clearing the bottom row.

Both `scroll()` variants return `false`, after one error in the log, when the bus is not mutable.

### `bool scroll(uint8_t rows)`

Scrolls the viewport content up by the specified number of rows. The rows that come free at the bottom are filled with spaces, and the cursor moves up with the text, by `rows` or to the top row.

**Parameters:**

- `rows`: Number of rows to scroll. 0 is a warning and scrolls nothing. More rows than the viewport has are cut to its height, with a warning, which clears the viewport.

A scroll reads and writes every cell of the viewport: about 1000 memory reads and 1000 memory writes for the whole screen.

## Capturing the Screen to SD Card

```cpp
bool captureToSD(const char *filename, bool useLocalCharacterSet = true);
bool captureToSD(String filename, bool useLocalCharacterSet = true);
bool captureToSDF(const __FlashStringHelper *filename, bool useLocalCharacterSet = true);
```

**Needs `#include <SDCard.h>` in the sketch.** The include brings the SD library into the build, and the library compiles its SD code only into a sketch that has it. Without it the sketch does not link, and the error names `sketch_needs_include_SDCard_h_for_the_SD_card()` ([SDCard](SDCard.md#the-sd-library-in-a-build)).

Writes the current viewport to a file, one row per line. With
`useLocalCharacterSet` true the Model I character codes are translated to
ASCII with `convertModel1CharacterToLocal()`; pass `false` to write the bytes
of video memory as they were read. Both end every row with a line break (CR
LF); for an image of video memory and nothing else use
`Model1.dumpMemoryToSD(0x3C00, 1024, filename)`. A file that already exists
is kept: the capture is appended to it after an empty line. Returns `false`,
after one error in the log, if the file name is null or empty, the bus is not
mutable, the card cannot be mounted, the file cannot be opened or a write fails. The
bus is checked first, so a capture that is refused because the bus is not
mutable does not touch the card. A capture logs one info line when it is done.

`true` means that the SD library took every byte. The last block and the new
size of the file reach the card only when the file is closed at the end of the
call, and the SD library reports nothing from that step: a card that is pulled
or fails in those last milliseconds can leave the file without the capture
although the call returned `true`. Keep the card in until the call has
returned.

In the readable form a graphics cell is written as a space when it is empty,
the code 0x80, or 0xC0 on a Model I with the lower-case modification, and as
`#` otherwise, so that a drawing keeps its outline in the file. The raw form
holds the codes themselves.

The card is mounted through [`SDCard`](SDCard.md) when that is needed. When that
mount fails, the capture asks the card why with
[`SDCard.getStatus()`](SDCard.md#card-status), with a logger or without. A card
that answers is mounted by that question and the capture goes on, as after a
blank or an exFAT card, whose first block the SD library still holds. With no
card in the slot each of the two takes about two seconds, so the capture fails
after about four. The question also empties the block the SD library keeps:
where a card was pulled during a write and the card in the slot refuses that
block, no card mounts after it until reset ([Card Swaps](SDCard.md#card-swaps)),
so put the same card back first. The SD library opens 8.3 file
names only, and only in a folder that exists. A file it does not open is logged as
`Video: captureToSD(): cannot open screen_capture.txt for writing (8.3 names only, in a folder that exists)`.

The file name is taken as a C-string, as an Arduino `String` or, with
`captureToSDF()`, as a FlashString: `video.captureToSDF(F("screen.txt"))`. The
SD library needs the name in RAM, so the FlashString form copies it to the heap
for the length of the call; without the heap for it the call returns `false`
after an error that says so. A `String` without text, as one that found no
memory has, is refused with `false` and the error `Video: captureToSD(): a
String argument has no text, as when it found no memory`, a line about a failed allocation, which is skipped and counted while less than 800 bytes are free between the heap and the stack ([ILogger](ILogger.md#notes)).

```cpp
Model1.activateTestSignal();
video.captureToSD("screen.txt");        // Readable text, # for a graphics cell that is not empty
video.captureToSD("screen.bin", false); // Raw Model I bytes, a line break after each row
Model1.deactivateTestSignal();
```

## Character Conversion

Neither passes a graphics code on. `convertLocalCharacterToModel1()` works on the 7-bit character codes and clears bit 7, and `convertModel1CharacterToLocal()` gives a placeholder for a code from 0x80 on. Use `writeRaw()`, `clsRaw()` or a raw `print()` and `read()` for the graphics codes 0x80 to 0xBF.

### `char convertLocalCharacterToModel1(char character) const`

Converts an ASCII character to the code that is written to video memory. Without the lowercase modification (see `setLowerCaseMod()`) the codes 96 to 127 are moved down by 32: `a` to `z` become `A` to `Z`, and the other characters of that range land between 64 and 95 as well. With it, the code stays as it is.

**Parameters:**

- `character`: ASCII character to convert

**Returns:** TRS-80 encoded character

### `char convertModel1CharacterToLocal(char character) const`

Converts a code read from video memory to ASCII, for text that people read. Codes below 32 are moved up by 64, which makes them `@`, the upper-case letters and the characters up to `_`. A code from 0x80 on is a graphics cell, which ASCII cannot draw: its blocks are bits 0 to 5, and bit 6 draws nothing. An empty cell becomes a space and every other one `#`, so a drawing shows as a shape and not as letters. The empty cell is 0x80, and 0xC0 as well on a Model I with the lower-case modification, which keeps bit 6. The lowercase setting plays no part in this direction.

**Parameters:**

- `character`: TRS-80 character to convert

**Returns:** ASCII character

## Inherited Print Methods

`Video` is a `Print`, so every `print()` and `println()` of the Arduino core works on it and writes at the cursor: text, `F()` text, `String` objects, characters and numbers in any base. `Print` on the Mega has no `printf()`.

```cpp
video.print(F("FREE: "));
video.print(1024);
video.println(F(" BYTES"));
video.print(0x3C00, HEX);
```

_All of them go through `write()`, which converts every character with `convertLocalCharacterToModel1()`._

## Behavior Details

- If printing moves past the right edge, the cursor wraps to the next line.
- A newline on the last row scrolls the viewport up by a row with `autoScroll` on, and moves the cursor to the top row with it off.
- Writing the last cell of the viewport leaves the viewport as it is, so a viewport can be filled to its last cell. With `autoScroll` on, the row is scrolled when the next character or newline is printed; until then `getX()` and `getY()` give the start of the last row, where that character will go. `setY()`, `setXY()`, a positioned `print()`, `writeRaw()`, `cls()`, `clsRaw()`, `setViewPort()` and a change of layout with `set32CharacterLayout()` drop the scroll that is owed; so does `setAutoScroll(false)`, which moves the cursor to the top row. `setX()` moves the column and keeps it. `scroll()` makes it before its own. With `autoScroll` off, the cursor goes to the top left cell at once.
- All writes are relative to the viewport.
- In the 32-character layout a column is every other cell of video memory, and all of the above counts in columns.
- Lowercase conversion affects whether letters appear as uppercase.

## Notes

- Always call `Model1.activateTestSignal()` before using the methods that read or write the screen.
- A `ViewPort` that does not fit the screen, 64x16 or 32x16 in the 32-character layout, is cut to it by `setViewPort()`.
- `free()` what `read()` without a buffer returns.

## Example

```cpp
#include <Model1.h>
#include <Video.h>

Video video;

// Refreshes the Model I's RAM while the TEST* signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    // Timer 2 refresh: this sketch holds the bus for as long as it runs
    Model1.begin(2);

    // Without the bus every call of loop() would be refused: stop here. A
    // logger says why (Troubleshooting.md#attach-a-logger-first)
    if (!Model1.activateTestSignal())
    {
        while (true)
        {
        }
    }
}

void loop()
{
    video.cls();

    video.println(F("HELLO WORLD!"));
    video.print(F("SECOND LINE"));

    video.setXY(20, 12);
    video.print(F("SOMEWHERE IN THE MIDDLE"));

    video.scroll();
    video.print(F("SCROLLED UP."));

    delay(2000);
}
```

## See Also

- [Model1](Model1.md) - takes the bus that every screen access needs; `dumpMemoryToSD()` for an image of video memory
- [Cassette](Cassette.md) - switches the display between 32 and 64 characters and selects the character generator
- [SDCard](SDCard.md) - the card a capture is written to
- [ILogger](ILogger.md) - the loggers that `setLogger()` takes
- [Video examples](../examples/Model1/Video) and [ViewPort examples](../examples/Model1/ViewPort) - sketches for the screen and for viewports
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
