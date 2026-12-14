/*
 * Video.h - Class for accessing the TRS-80 Model 1 Video sub-system
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef VIDEO_H
#define VIDEO_H

#include <Arduino.h>
#include <Print.h>
#include "ILogger.h"
#include "Model1.h"

// A rectangle of the Model 1 screen, in columns and rows of characters
struct ViewPort
{
    uint8_t x;      // First column
    uint8_t y;      // First row
    uint8_t width;  // Number of columns
    uint8_t height; // Number of rows
};

class Video : public Print
{
private:
    ILogger *_logger;   // Logger instance for debugging output
    ViewPort _viewPort; // Viewport boundaries for video operations

    uint8_t _cursorPositionX; // Cursor column inside the viewport, 0 to width - 1
    uint8_t _cursorPositionY; // Cursor row inside the viewport, 0 to height - 1
    bool _autoScroll;         // Enable automatic scrolling when cursor reaches bottom
    bool _scrollPending;      // The last cell was written: the viewport scrolls before the next character
    bool _hasLowerCaseMod;    // True if lowercase modification is available
    bool _wideCharacters;     // True if text is laid out for the 32-character mode: 32 columns, on every other cell
    bool _refused;            // The last call that needed the bus was refused, and said so

    bool _checkMutability(const __FlashStringHelper *function);                       // Check that the bus can be driven, logging once for the function named in flash when it cannot
    bool _print(const char character, bool raw, const __FlashStringHelper *function); // Internal character printing with raw mode option, for the function named in flash; false if refused
    bool _placeCursor(uint8_t x, uint8_t y, const __FlashStringHelper *function);     // Check the bus, then put the cursor, clamped and logged as _setX() and _setY() do; false if refused, with the cursor left where it was
    bool _settlePendingScroll();                                                      // Scroll the row owed since the last cell was written; false if refused
    bool _leaveLastRow(bool scrollNow);                                               // Scroll, now or with the next character, or wrap to the top; false if refused
    uint16_t _cellsFrom(uint8_t x, uint8_t y) const;                                  // Cells the viewport holds from x, y to its last cell; 0, with the warning of read(), for a position outside it
    void _readCells(uint8_t x, uint8_t y, uint8_t *buffer, uint16_t count, bool raw); // Read count cells from x, y on, row by row, as codes or converted to the local character set; count has to be cut to _cellsFrom() and the bus checked
    bool _cls(const char *characters, uint16_t length, bool fromFlash);               // Clear screen with a character array, read from flash if asked; false if refused
    bool _fillRows(uint8_t firstRow, uint8_t code);                                   // Write a character code, as it is, to each cell from a row of the viewport to its end; false if refused
    void _homeCursor();                                                               // Put the cursor on the first cell of the viewport, with no scroll owed
    void _setX(uint8_t x, const __FlashStringHelper *function);                       // Set the cursor column, a column outside the viewport clamped and logged for the function named in flash
    void _setY(uint8_t y, const __FlashStringHelper *function);                       // Set the cursor row, a row outside the viewport clamped and logged for the function named in flash

public:
    Video(); // Constructor

    void setLogger(ILogger &logger);     // Set logger for debugging output
    ILogger *getLogger() const;          // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither
    void setViewPort(ViewPort viewPort); // Set viewport boundaries for video operations

    uint16_t getRowAddress(uint8_t y) const;                         // Get memory address of row y of the viewport: its first cell on the screen, column 0 of the screen, not of the viewport
    uint16_t getColumnAddress(uint16_t rowAddress, uint8_t x) const; // Get memory address for column within a row
    uint16_t getAddress(uint8_t x, uint8_t y) const;                 // Get memory address for coordinates

    uint8_t getX() const; // Get current cursor X position
    void setX(uint8_t x); // Set cursor X position

    uint8_t getY() const; // Get current cursor Y position
    void setY(uint8_t y); // Set cursor Y position

    void setXY(uint8_t x, uint8_t y); // Set cursor position

    uint8_t getStartX() const; // Get viewport start X coordinate
    uint8_t getEndX() const;   // Get the column right of the viewport: x + width, one past its last column

    uint8_t getStartY() const; // Get viewport start Y coordinate
    uint8_t getEndY() const;   // Get the row below the viewport: y + height, one past its last row

    uint8_t getWidth() const;  // Get viewport width
    uint8_t getHeight() const; // Get viewport height
    uint16_t getSize() const;  // Get total viewport size in characters

    uint8_t getAbsoluteX(uint8_t x) const; // Convert relative X to absolute screen coordinate; a position past the edge of the screen gives its last column
    uint8_t getAbsoluteY(uint8_t y) const; // Convert relative Y to absolute screen coordinate; a position past the edge of the screen gives its last row

    // A length of 0 is not refused by cls(), print() and writeRaw() with a length, nor by read(): each warns, does
    // nothing and returns true, or from read() an empty string that has to be freed or 0 cells read into a buffer,
    // before the bus is checked. A null pointer is refused before that, with false, or 0 from the read() into a
    // buffer.
    bool cls();                                        // Clear screen with spaces; false if refused
    bool cls(char character);                          // Clear screen with specified character; false if refused
    bool cls(const char *characters);                  // Clear screen with character array; false if refused
    bool cls(String characters);                       // Clear screen with the characters of an Arduino String object; false if refused
    bool clsF(const __FlashStringHelper *characters);  // Clear screen with the characters of a FlashString (F() macro), read from flash as they are written; false if refused
    bool cls(const char *characters, uint16_t length); // Clear screen with character array of specified length; false if refused
    bool clsRaw(uint8_t code);                         // Clear screen with a character code written as it is, graphics codes included; false if refused

    bool scroll();             // Scroll screen up by one row; false if refused
    bool scroll(uint8_t rows); // Scroll screen up by specified number of rows; false if refused

    char *read(uint8_t x, uint8_t y, uint16_t length, bool raw);                     // Read characters from screen at specified position and length into a new string that the caller must free(): raw=true gives the codes as they are in video memory, false converts them to the local character set; nullptr when refused or out of memory
    uint16_t read(uint8_t x, uint8_t y, uint8_t *buffer, uint16_t length, bool raw); // Read characters from screen at specified position into a buffer of the caller that holds length bytes, as the form above reads them, with no terminator; the number of cells read, 0 when refused

    size_t write(uint8_t ch) override;                         // Write single character (Print interface); 0 if refused
    size_t write(const uint8_t *buffer, size_t size) override; // Write buffer of characters (Print interface); 0 if refused

    // Keep write(const char *) and write(const char *, size_t) of Print beside the two above, which hide them.
    // The four forms for a number are the ones Serial has: with them write(0) is a byte, not a missing text.
    using Print::write;
    size_t write(unsigned long n) { return write((uint8_t)n); } // Write the low byte of an unsigned long as one character; 0 if refused
    size_t write(long n) { return write((uint8_t)n); }          // Write the low byte of a long as one character; 0 if refused
    size_t write(unsigned int n) { return write((uint8_t)n); }  // Write the low byte of an unsigned int as one character; 0 if refused
    size_t write(int n) { return write((uint8_t)n); }           // Write the low byte of an int, or a character, as one character; 0 if refused

    bool print(const char character, bool raw);                                // Print character: raw=true writes it as a code as it is, false converts it from the local character set and lets control characters move the cursor; false if refused
    bool print(uint8_t code, bool raw) { return print((char)code, raw); }      // Print a code held in a uint8_t as print(char, bool) does: print(code, true) writes the code, not its number
    bool print(int code, bool raw) { return print((char)code, raw); }          // Print the low byte of an int as print(char, bool) does: print(0x80, true) writes the code, not its number
    size_t print(char character, int base) { return Print::print((int)character, base); } // Print the number of a character in a base, as Print does: print('A', HEX) writes 41
    bool print(uint8_t x, uint8_t y, const char *str);                         // Print string at specified position; false if refused
    bool print(uint8_t x, uint8_t y, String str);                              // Print Arduino String object at specified position; false if refused
    bool printF(uint8_t x, uint8_t y, const __FlashStringHelper *str);         // Print FlashString (F() macro) at specified position, read from flash as it is written; false if refused
    bool print(uint8_t x, uint8_t y, const char *str, uint16_t length);        // Print the first length characters of an array at a position; it needs no terminating zero and does not stop at one; false if refused
    bool writeRaw(uint8_t x, uint8_t y, const uint8_t *data, uint16_t length); // Write character codes at specified position as they are, graphics and control codes included; false if refused

    void setAutoScroll(bool autoScroll);        // Enable or disable automatic scrolling
    void setLowerCaseMod(bool hasLowerCaseMod); // Set whether lowercase modification is available
    bool isAutoScroll() const;                  // Check if automatic scrolling is enabled
    bool hasLowerCaseMod() const;               // Check if lowercase modification is set as available

    void set32CharacterLayout(bool enabled); // Lay text out for the 32-character mode, in 32 columns on every other cell, or for 64 columns; a change puts the viewport back to the whole screen. The mode itself is switched with Cassette::set32CharacterMode()
    bool is32CharacterLayout() const;        // Check if text is laid out for the 32-character mode

    // Each needs #include <SDCard.h> in the sketch: without the SD library it does not link
    // true once the SD library took every byte; the last block and the file size reach the card in close(), which reports nothing
    bool captureToSD(const char *filename, bool useLocalCharacterSet = true);                 // Capture current viewport to SD card file, appended after an empty line to a file that exists; useLocalCharacterSet=false writes the codes as read(..., true) returns them
    bool captureToSD(String filename, bool useLocalCharacterSet = true);                      // Capture current viewport to SD card file named by an Arduino String object, as captureToSD() above
    bool captureToSDF(const __FlashStringHelper *filename, bool useLocalCharacterSet = true); // Capture current viewport to SD card file named by a FlashString (F() macro), as captureToSD() above

    char convertModel1CharacterToLocal(char character) const; // Convert TRS-80 character to local character: codes below 0x20 become '@' to '_', the empty graphics cells 0x80 and 0xC0 a space and every other code from 0x80 on '#'
    char convertLocalCharacterToModel1(char character) const; // Convert local character to TRS-80 character

    // Keep the print() and println() overloads of Print beside the ones declared here
    using Print::print;
    using Print::println;
};

#endif /* VIDEO_H */
