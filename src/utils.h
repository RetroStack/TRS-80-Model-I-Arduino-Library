/*
 * utils.h - File to manage utility functions used throughout the library
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef UTILS_H
#define UTILS_H

#include <Arduino.h>
#include "BusText.h"     // Everything that includes this file has the bus text helpers as well
#include "FlashBuffer.h" // Everything that includes this file has FlashBuffer as well
#include "UIHints.h"
#include "UITexts.h"

// Wait for exactly 1 CPU cycle (1x nop): 62.5 ns at 16 MHz
#define asmShortNoop() __asm__ __volatile__("nop")

// Wait for exactly 2 CPU cycles (2x nop): 125 ns at 16 MHz
#define asmNoop() __asm__ __volatile__("nop\nnop")

void asmWait(uint16_t wait);                                    // Wait 4 * wait + 16 CPU cycles of 62.5 ns (16 MHz ATmega), the call with a constant included; wait is 1 to 65535, and 0 returns at once
void asmWait(uint16_t outerLoopCount, uint16_t innerLoopCount); // Kept for sketches written for 1.3.2: asmWait(innerLoopCount) once for each outer pass, so about outerLoopCount * innerLoopCount * 4 cycles, approximate; 0 in either count waits nothing

uint16_t chunkLength(uint32_t offset, uint32_t total, uint16_t chunkSize);      // Length of the chunk at an offset, 0 when the range is exhausted
bool dumpProgressDue(uint32_t written, uint32_t length);                        // Whether a dump of length bytes logs its progress once written bytes are on the card: every 4096 bytes of a dump longer than that, not at its end
bool copyOverlapsAhead(uint16_t source, uint16_t destination, uint16_t length); // Whether a copy's destination starts inside its source range past the first byte, so that copying upwards would overwrite bytes it has not read; addresses wrap at 64 KB

// Which way a copy of a range runs, as copyDirection() says
enum class CopyDirection : uint8_t
{
    COPY_FORWARD,  // From the first byte up
    COPY_BACKWARD, // From the last byte down: the destination starts inside the source, past its first byte
    COPY_REFUSED   // Neither: the two ranges overlap at both ends, as only ranges longer than half the address space can
};

CopyDirection copyDirection(uint16_t source, uint16_t destination, uint16_t length); // Which way a copy of length bytes has to run so that it reads every source byte before it overwrites it; COPY_REFUSED when no direction does; addresses wrap at 64 KB

uint16_t textPartLength(const char *text, uint16_t maxLength);                  // Length of the leading part of a text that fits maxLength, ending before a ", " where one is in reach; 0 when there is nothing to take
uint8_t clampIndex(uint8_t index, uint8_t count);                               // The index, or the last one a range of count has when it lies past it; 0 for an empty range
bool nextCursorRow(uint8_t &y, uint8_t height);                                 // Move a row index one row down; false on the last of height rows, where it stays
bool advanceCursor(uint8_t &x, uint8_t &y, uint8_t width, uint8_t height);      // Move a cursor one cell on, row by row; false from the last cell, where it rests at the start of the last row
uint8_t tabSpaces(uint8_t column, uint8_t width);                               // Spaces a tab writes from a column of a row of width columns: up to the next tab stop, every 4 columns, or to the end of the row where that comes first; 0 from a column past the row
uint8_t videoColumns(bool wideCharacters);                                      // Columns of a row of the Model 1 screen: 64, or 32 when text is laid out for the 32-character mode
uint16_t videoColumnOffset(uint16_t column, bool wideCharacters);               // Offset of a column into the 64 cells of its row: the column, or twice the column when text is laid out for the 32-character mode
char videoCharacterToLocal(uint8_t code);                                       // ASCII character that stands for a code of Model 1 video memory in text for people to read: codes below 0x20 as '@' to '_', the empty graphics cells 0x80 and 0xC0 as a space, every other graphics code as '#'
uint32_t toneHalfPeriod(uint16_t frequency);                                    // Microseconds in half a period of a tone; 0 for a frequency of 0
uint32_t toneCycles(uint32_t durationMs, uint32_t halfPeriod);                  // Whole periods of a tone in a duration, at least one when there is a duration; 0 when there is nothing to play; a duration past 4294967 ms (71 minutes) counts as that
bool isExactMicrosecondDelay(uint32_t us);                                      // Whether delayMicroseconds() waits a time exactly: up to 16383 us on a 16 MHz ATmega
uint32_t noteDurationMs(int16_t bpm, float fraction);                           // Milliseconds of a note that is a fraction of a whole note of four beats; 0 when the tempo or the fraction is not positive
bool romChecksumIsEmpty(uint32_t checksum, uint16_t length);                    // Whether a ROM checksum is that of a slot of length bytes that reads the same byte, 0xFF or 0x00, at every address: no ROM, or one that does not answer
bool needsCarriageReturn(char c, bool &afterCarriageReturn);                    // Whether a carriage return has to be written in front of a character so that every line ends in CR LF; afterCarriageReturn carries the state from one character to the next

constexpr uint8_t ELAPSED_TIME_SIZE = 9; // Bytes formatElapsedTime() writes, the terminating zero included

void formatElapsedTime(uint32_t milliseconds, char *buffer);   // Write a time span as HH:MM:SS, always 8 characters and the terminating zero; the hours count past 24 and start again at 00 after 99

constexpr uint8_t FILE_SIZE_TEXT_SIZE = 6; // Bytes formatFileSize() writes at most, the terminating zero included

void formatFileSize(uint32_t size, char *buffer); // Write the size of a file as a file browser row shows it: whole bytes below 1024 as "600B", else whole kilobytes as "12K" below 1 MB and whole megabytes as "3M", each rounded down; nothing without a buffer
uint8_t logLineIndent(uint16_t columns, uint8_t prefixLength); // Columns the rows a log line wraps onto are indented by: the length of the prefix when that leaves the message half a row or more, else 2; 0 when a row has no room behind the prefix
uint16_t logRowLength(const char *text, uint16_t room);        // Length of the leading part of a text that one row with room columns takes: up to and including a line feed, or up to the last character that fits; characters a console does not show take no column
uint16_t logLineRows(const char *message, uint16_t columns, uint8_t prefixLength, uint8_t tabSize); // Rows of a console with that many columns that a log line takes, its message behind a prefix of that length: in rows of logRowLength() indented as logLineIndent() says, or, with a tab or without an indent, as the console wraps it

// How a channel of an LED is driven
enum LEDChannelDrive : uint8_t
{
    LED_CHANNEL_PWM, // By PWM, at its intensity
    LED_CHANNEL_OFF, // Switched off
    LED_CHANNEL_ON   // Switched on
};

LEDChannelDrive ledChannelDrive(int refreshTimer, int pinTimer, uint8_t intensity); // How an LED channel is driven at an intensity: by PWM, unless its pin is a PWM output of the timer (1 or 2) that memory refresh runs from; then it is switched, on from half intensity (128) up

class ILogger; // Defined in ILogger.h; loggerInUse() takes and returns pointers, so the name is enough

ILogger *loggerInUse(ILogger *own, ILogger *fallback); // The logger an object logs to: its own or, when it has none, the fallback; nullptr when there is neither

int freeMemory(); // Bytes of SRAM free between the heap and the stack at this moment; 0 or less when they have met, and always 0 where there is no AVR to measure; weak, so that a sketch's own definition takes its place

constexpr uint16_t ALLOC_FAILURE_LOG_STACK = 800; // Bytes free between the heap and the stack below which a line about a failed allocation is not logged: the deepest logging path of the library, about 670 bytes as compiled, and a margin

bool heapHasRoom(size_t bytes); // Whether the heap has a free block of bytes and 512 more, kept for the stack and what is drawn and logged next; false for a size that cannot be represented with them
bool heapBlockClearOfStack(const void *block, size_t bytes); // Whether a block of bytes that was just allocated ends 512 bytes or more below the stack, which what is drawn and logged next needs; a block in a hole low in the heap is clear however near the top of the heap is
bool hasAllocFailureLogStack(); // Whether ALLOC_FAILURE_LOG_STACK bytes are free between the heap and the stack now, for a line that a failed allocation leads to without being about it; counts and logs nothing

bool normalizePath(const char *path, char *out, size_t outSize);     // Collapse "." and ".." segments, a ".." above the top folder staying there; returns false for a null argument, an outSize below 2, or a result that does not fit
bool normalizeRootPath(const char *path, char *out, size_t outSize); // Normalize a folder to confine a browser to; false, and an empty result, when it is empty, has a ".." segment or does not fit
bool pathIsWithin(const char *path, const char *root);               // Component-wise containment test for two normalized paths; nothing is within an empty root
bool pathNamesFile(const char *path);                                // Whether the last part of a path may name a file: it has a dot in it and is neither "." nor ".."
void pathToUpperCase(char *path);                                    // Put the small letters of a path in capitals, as the card lists its short names; nothing for a null path

uint16_t saturatingSubtract(uint16_t a, uint16_t b);     // a - b, or 0 when b is larger
uint16_t centeredOffset(uint16_t outer, uint16_t inner); // Where something of size inner starts when centered in outer, 0 when it does not fit
uint16_t overlayTextY(uint16_t bandTop, uint16_t bandHeight, uint16_t textHeight); // Y of text centered in a band, the top of the band when the text is higher than it
bool rowsOverlap(uint16_t firstTop, uint16_t firstHeight, uint16_t secondTop, uint16_t secondHeight); // Whether two runs of rows of a panel share a row; a run of no rows shares none

bool stepIndex(uint8_t &index, uint8_t count, bool forward); // Move one item through a list, wrapping at either end; false, index untouched, when the list is empty

uint32_t pageCount(uint32_t total, uint16_t perPage);                    // Pages needed for total items, 0 when either is 0
uint32_t pageOfIndex(uint32_t index, uint16_t perPage);                  // Page (0-based) an item index falls on
uint32_t pageFirstIndex(uint32_t page, uint16_t perPage);                // Index of the first item on a page
uint16_t pageItemCount(uint32_t page, uint16_t perPage, uint32_t total); // Items on a page, 0 for a page past the end
uint32_t pageClamp(uint32_t page, uint32_t pages);                       // The page, or the last one when it lies past the end; 0 when there are no pages

typedef bool (*IndexEnabledFn)(uint8_t index, const void *context); // Whether a list item can be selected; only asked about items the list has

bool findEnabledIndex(uint8_t &index, uint8_t count, bool forward, IndexEnabledFn isEnabled, const void *context); // Settle on the item at index or, if it cannot be selected, the next one that can; false, index untouched, when there is none
bool stepEnabledIndex(uint8_t &index, uint8_t count, bool forward, IndexEnabledFn isEnabled, const void *context); // Move to the next item that can be selected, wrapping at either end; false, index untouched, when there is none

// The part of a list that one page shows
struct ListPage
{
    uint8_t firstIndex; // Index of the item in the first row
    uint8_t itemCount;  // Rows that hold an item; the rows after them are empty
    bool hasMore;       // Whether a further page follows
};

ListPage listPageOf(uint8_t index, uint8_t count, uint8_t perPage); // The page that holds an item of a list, at perPage rows to a page

// The part of a list that a row of cells shows
struct ListWindow
{
    uint8_t firstIndex; // Index of the item in the first cell
    uint8_t itemCount;  // Cells that hold an item
    bool hasBefore;     // Whether the list has items before the one in the first cell
    bool hasAfter;      // Whether the list has items after the one in the last cell
};

ListWindow listWindowOf(uint8_t start, uint8_t index, uint8_t count, uint8_t visible); // The window of visible cells that holds an item, moved from start only as far as that takes
ListWindow buttonWindowOf(uint8_t start, uint8_t index, uint8_t count, uint8_t visible, uint8_t lastSelectable); // That of listWindowOf() for a row of buttons; where no button after it can be selected, slid towards the end as far as the item stays in it, and without a mark for what lies beyond

constexpr uint8_t LIST_POSITION_SIZE = 8; // Bytes formatListPosition() writes at most, the terminating zero included

uint8_t formatListPosition(uint8_t index, uint8_t count, uint8_t perPage, char *buffer); // Write where item index stands in a list of count items as "n/N", n counted from 1, and return its length; a list that fits a page of perPage items has no position to show: an empty text and 0

// How a header line is shared by a title and the position of a list
struct HeaderSplit
{
    uint16_t titleWidth;    // Width of the part the title is centered in and cut to, from the left end of the line
    uint16_t positionWidth; // Width of the room kept for the position at the right end of the line; 0 when no position is shown
};

HeaderSplit headerSplit(uint16_t width, uint16_t titleLength, uint8_t titleCharWidth, uint8_t count, uint8_t perPage, uint8_t positionCharWidth); // Share a line of a width between a title and the position in a list of count items: room for the longest position, "N/N", at the right end, and the title where it stands without one when that stays a character clear of the room, else in what is left of it; the whole line for the title when the list fits a page of perPage items or the room does not fit the line

// What a header draws again after the list of its screen changed
enum HeaderRefresh : uint8_t
{
    HEADER_REFRESH_NONE,     // Nothing: it shows what it has to
    HEADER_REFRESH_POSITION, // The position, in the room it has
    HEADER_REFRESH_ALL       // All of it: the room for the position is another one, or the text beside it
};

HeaderRefresh headerRefreshOf(uint8_t shownIndex, uint8_t shownCount, uint8_t index, uint8_t count, uint8_t perPage, bool textChanged); // What a header that was drawn for item shownIndex of shownCount has to draw again now that the selection is item index of count, on a display whose page holds perPage items: all of it also when the text it shows beside the position is another one

// How a hex dump divides a content area
struct HexViewLayout
{
    uint8_t addressDigits; // Hex digits of the address column
    uint8_t bytesPerRow;   // Bytes shown in one row
    uint8_t rowsPerPage;   // Rows on one page
    uint8_t margin;        // Pixels left free at the left and the top of the area
    bool showAscii;        // Whether the character column is drawn
    bool statusRow;        // Whether the row behind the rows of a page is kept for a status line
};

constexpr uint8_t HEX_STATUS_ROWS = 8; // Rows an area has to hold for a hex dump to give the last of them to its status line
constexpr uint8_t HEX_ROW_BYTES = 16;  // Bytes a row of a hex dump holds at most, however wide the area

HexViewLayout hexViewLayout(uint16_t contentWidth, uint16_t contentHeight, uint8_t charWidth, uint8_t charHeight, uint32_t fileSize); // Rows and columns of a hex dump of a file that fit a content area whole, and whether its last row is the status line

// Where the message of a confirmation goes between its two labels
struct ConfirmLayout
{
    uint16_t messageX;     // Left edge of the region the message is centered in
    uint16_t messageWidth; // Width of that region, 0 when the labels leave none
};

ConfirmLayout confirmLayout(uint16_t panelWidth, uint16_t leftLabelWidth, uint16_t rightLabelWidth, uint8_t glyphWidth); // Region for the message between a "<Left" label at the left edge of a panel and a "Right>" label at its right edge

uint8_t rgb565Luminance(uint16_t color);     // Luminance (0-255) of an RGB565 color, in integer arithmetic
bool rgb565IsMonoForeground(uint16_t color); // Whether a color is light enough to be a lit pixel on a 1-bit panel
uint16_t rgb565TextColorOn(uint16_t background, bool monochrome); // Black or white, whichever reads on a background of this color

// What a console page that waits to be turned does next
enum PageWaitStep : uint8_t
{
    PAGE_WAIT_KEEP,  // Stay as it is
    PAGE_WAIT_PAUSE, // Hold the timeout, so that only a button turns the page
    PAGE_WAIT_TURN   // Turn the page
};

PageWaitStep pageWaitStep(bool usesTimeout, bool usesButtons, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, bool left, bool right, bool other); // Next step of a waiting page, from what its paging mode listens to, the time it has waited and the buttons pressed

// A run of pins that follow each other, and what they are used for.
// M1Shield.addDisplay() tests its pins by the rule of pinUseOf() in a table of
// its own, which holds the number of a text in place of its address, so that
// a sketch without a logger keeps none of the texts.
struct PinUse
{
    uint8_t first;   // First pin of the run
    uint8_t last;    // Last pin of the run
    const char *use; // What the pins are used for
};

const char *pinUseOf(int8_t pin, const PinUse *table, uint8_t count); // What a table of runs says a pin is used for; nullptr for a pin it does not list and for a negative pin, which is not connected

// The part of a footer that one of its labels is drawn in
struct LabelSlot
{
    uint16_t x;     // Left edge of the slot
    uint16_t width; // Width of the slot; the label is centered in it and cut to it
};

LabelSlot footerLabelSlot(const char *const *labels, uint8_t count, uint8_t index, uint16_t panelWidth, uint8_t charWidth); // Slot of one label in a row of count labels across a footer: the label centered at an equal distance from its neighbors, or an equal share of the width when the labels would run into each other or off the panel, and also when they would stand less than half a character apart and each fits its share

// The page a console lays its text out on, in pixels
struct ConsolePage
{
    uint16_t width;      // Width of the page
    uint16_t height;     // Height of the page
    uint16_t charWidth;  // Width of a character
    uint16_t lineHeight; // Height of a line
    uint8_t tabSize;     // Characters from one tab stop to the next
};

// Where a console places its next character
struct ConsoleCursor
{
    uint16_t x; // Left edge of the character, from the left edge of the page
    uint16_t y; // Top edge of its line, from the top edge of the page
    bool full;  // Whether the page has no room for that line
};

// What a character does on a console page
enum ConsoleCharStep : uint8_t
{
    CONSOLE_CHAR_SKIP, // Nothing: it is neither shown nor does it move the cursor
    CONSOLE_CHAR_MOVE, // It moves the cursor and shows nothing: a newline or a tab
    CONSOLE_CHAR_DRAW, // It is shown, and the cursor moves past it
    CONSOLE_CHAR_TURN  // It needs room the page does not have: it is not taken, the page has to be turned first
};

ConsoleCharStep consoleCharStep(ConsoleCursor &cursor, const ConsolePage &page, char c, uint16_t &x, uint16_t &y); // Take one character of console text: move the cursor as it asks and say what it does; x and y are where it is shown, set for CONSOLE_CHAR_DRAW alone

// What a console does about a page that is full
enum PageFullStep : uint8_t
{
    PAGE_FULL_KEEP, // Leave it on the screen
    PAGE_FULL_WAIT, // Show the prompt and wait for it to be turned
    PAGE_FULL_TURN  // Turn it now
};

PageFullStep pageFullStep(bool usesTimeout, bool usesButtons, bool needsRoom); // What happens to a full page, from what its paging mode listens to and whether a character is waiting for room on it
uint16_t consoleLineTop(uint16_t pageTop, uint16_t lineHeight, uint16_t row);   // Top row of the console line that holds a row of pixels, on a page whose lines of lineHeight start at pageTop: the top of the page for a row above it, and the row itself for lines of no height

bool areaTextPosition(uint16_t areaLeft, uint16_t areaTop, uint16_t areaWidth, uint16_t areaHeight, uint16_t &x, uint16_t &y); // Turn a position relative to an area of a panel into the position on the panel; false, position untouched, when it lies outside the area, as every position does in an area without a size

bool isListedEntryName(const char *name, bool isDirectory); // Whether a directory listing has a place for an entry: not for one whose name starts with a dot, ".." aside, and not for a file without a name. The SD library reports no name with a dot in front: it leaves out . and .., and a long name such as .Trashes comes as its 8.3 short name, TRASHE~1

void fitPathTail(const char *path, char *buffer, size_t size); // Fit a path into a buffer of that size, the terminator included: the path itself when it is short enough, else "..." and the end of the path, from the first folder boundary that fits where there is one
bool copyStringAt(const void *strings, uint8_t index, bool inFlash, bool keepEmpty, char *&copy); // Copy the string at an index of an array into a block of its own, which the caller frees; the array holds const char *, or const __FlashStringHelper * when inFlash is set. An entry without text, null or (unless keepEmpty is set) empty, gives a null copy. False, with a null copy, when there is no memory for the block. strings must be given: the caller checks it
void freeStringList(char **list, uint8_t count);                                                  // Free a list of count texts that its owner keeps, each from malloc() or null, and then the list itself, also from malloc(); a null list frees nothing
bool copyText(const char *text, bool inFlash, bool keepEmpty, char *&copy);                       // Copy a text in RAM, or in flash when inFlash is set, into a block of its own, which the caller frees. No text, and (unless keepEmpty is set) an empty one, gives a null copy. False, with a null copy, when there is no memory for the block

// The part of a text that is shown where it has to fit a width
struct TextFit
{
    uint16_t length; // Leading characters of the text that are shown
    uint8_t dots;    // Dots that follow them where the text is cut: 3, or 0
};

TextFit textFit(uint16_t textLength, uint16_t availableWidth, uint8_t charWidth); // What is shown of a text of textLength characters in a width, at charWidth pixels a character: all of it when it fits, else as many characters as leave room for "..." behind them, the dots alone where only three characters fit, and nothing where fewer do
uint16_t rowValueWidth(uint16_t room, uint16_t labelWidth, uint16_t valueWidth); // Width a value at the right of a row takes in the room it shares with a label at the left: all it needs where both fit, else what leaves the label its own width up to half the room

// A line of a text that is wrapped to a number of columns
struct WrappedLine
{
    uint16_t start;  // Index in the text of the first character the line shows
    uint16_t length; // Characters of the text the line shows
    uint8_t dots;    // Dots that follow them where the text goes on behind the last line allowed: 3, or 0
};

uint8_t wrappedLineCount(const char *text, uint16_t columns, uint8_t maxLines);              // Lines a text takes when it is wrapped to columns, never more than maxLines: it breaks at a line feed, also one behind a carriage return, and at spaces, and a word longer than a line is split; none for an empty text and where there is no column
WrappedLine wrappedLine(const char *text, uint16_t columns, uint8_t maxLines, uint8_t line); // One of those lines, counted from 0. The last line allowed ends in "..." when text is left behind it, and shows as much as leaves room for the dots; a line the text does not have shows nothing

// The characters each of two labels has in a row that they share
struct LabelPair
{
    uint16_t left;  // Characters the label at the left end has
    uint16_t right; // Characters the label at the right end has
};

LabelPair labelPairFit(uint16_t columns, uint16_t leftLength, uint16_t rightLength); // Share a row of columns between two labels: each has its length where both fit; else one of up to half the row keeps its length and the other has the rest, and two longer ones have half the row each

uint8_t hintTexts(UIHintSet hints, bool compact, char separator, char *buffer, uint8_t size); // Write the texts of a set of hints into a buffer of that size in the order of UIHint, with the separator between two of them and a terminator behind the last; compact leaves out the space behind the key. Returns how many were written: a hint whose full text the buffer has no room for is left out, and so is every hint after it

UIHintSet backHint(bool hasBack);                                                            // What every screen shows for the menu button: UI_HINT_BACK where it leads back, nothing where it does not
UIHintSet menuHints(bool hasBack, bool canMove, bool canActivate, UIHint activate);          // Hints of a list of items: back, UI_HINT_MOVE where another item can be selected, and the activate hint where the selected one can be activated
UIHintSet fileBrowserHints(bool isLoading, bool canRetry, bool hasBack, UIHintSet listing, bool canGoUp = false); // Hints of a file browser: none while the card is read, back and UI_HINT_RETRY while SELECT reads the card again, after a reason that reading can change or on an empty top folder, and otherwise those of its listing; UI_HINT_UP besides where no back screen is set and a folder above can be gone to
UIHintSet textViewerHints(bool hasBack, bool canPage, bool canScroll, bool rereads = false); // Hints of a text viewer: back, UI_HINT_PAGE where up and down have a page to turn to or to read again, UI_HINT_SCROLL where the page can move sideways, and UI_HINT_AUTO; where rereads, up and down read again a file that has no page: UI_HINT_REREAD in place of UI_HINT_PAGE, and no UI_HINT_SCROLL
UIHintSet binaryViewerHints(bool hasBack, bool canPage, bool canRetry = false);              // Hints of a hex viewer: back, where the buttons have a page to turn to or to read again UI_HINT_PAGE and UI_HINT_ENDS, and UI_HINT_RETRY where the select button reads the file again
UIHintSet pagingHints(bool usesTimeout, bool usesButtons, bool paused);                      // Hints of a console page that waits to be turned, from what its paging mode listens to: UI_HINT_PAUSE and UI_HINT_NEXT while a timeout runs, UI_HINT_NEXT while it is held, UI_HINT_ANY where only the buttons turn it
uint8_t headerTextSize(uint16_t width, uint16_t titleLength, uint8_t charWidth, uint8_t largestSize, uint8_t count, uint8_t perPage, uint8_t positionCharWidth); // Largest text size, from largestSize down, at which a title of titleLength characters, charWidth pixels wide at size 1, is whole in the part of a header line that headerSplit() gives it beside the position of a list; size 1 where it is whole at none

const __FlashStringHelper *uiText(UIText text);         // One of the texts of UITexts.h in flash, as the F() forms of the screens take it; the last one for a value that is none of them
UIText fileOpenText(bool isNamed, bool isCardMounted);  // What a viewer says of a file that did not open: UI_TEXT_NO_CARD where a file is named and no card is mounted, else UI_TEXT_NO_FILE
UIText cardStatusText(uint8_t status);                  // What a file screen says of a card that nothing had mounted, from what SDCard.getStatus() answered, as its value: UI_TEXT_COUNT where the question mounted it, UI_TEXT_CARD_ERROR for a card that does not work, UI_TEXT_NO_FAT for one without a FAT volume, else UI_TEXT_NO_CARD

const char *pathBaseName(const char *path); // The name behind the last slash of a path: the path itself when it has no slash, and an empty text for a path that ends in one or is null

constexpr uint8_t VIEWER_STATUS_SIZE = 64; // Bytes that hold the longest status line of a file viewer, the terminating zero included

uint8_t formatTextViewerStatus(char *buffer, uint8_t size, uint32_t page, uint32_t pages, uint16_t scrolled, bool autoPaging, bool more, bool compact);                       // Write the status line of a text viewer, "Page 3/12  Col 11  Auto" or compact "3/12 C11 A >", and return its length: the page of pages, the first column shown when the view is scrolled by that many, auto-paging, and compact alone a mark for lines that go on to the right. A part that does not fit the size, and all behind it, is left out
uint8_t formatHexViewerStatus(char *buffer, uint8_t size, uint32_t page, uint32_t pages, uint32_t first, uint16_t shown, uint32_t fileSize, uint8_t digits, bool compact); // Write the status line of a hex viewer, "Page 3/74  0150-01F7 of 3000" or compact "3/74 0150-01F7/3000", and return its length: the page of pages and, in upper-case hex of at least digits digits, the first and last of the shown bytes and the size of the file; "File is empty", the text of UI_TEXT_FILE_EMPTY, or "Empty" for a file without bytes. A part that does not fit the size, and all behind it, is left out
uint8_t viewerStatusSize(uint16_t width, uint16_t margin, uint8_t bufferSize); // The size to give a viewer's status helper for its line of size-1 text from a margin across a width: a character for each whole 6-pixel column behind the margin, the terminator, and no more than the buffer holds
uint16_t textWholeColumns(uint16_t width, uint8_t margin, uint8_t textSize); // Columns of text of a size whose glyph shows whole in a width behind a margin: the last one needs the five pixels of its glyph, not the sixth that parts it from the next; 0 without room for one, or for size 0

constexpr uint8_t HEX_ROW_SIZE = 80; // Bytes that hold the three texts of the longest row of a hex view, an address of 8 digits and HEX_ROW_BYTES bytes with their characters, each text with its terminator

// Lengths of the three texts formatHexRow() writes
struct HexRowLengths
{
    uint8_t address; // The address and ": "
    uint8_t bytes;   // The bytes, three characters each
    uint8_t chars;   // A space and the characters of the bytes; 0 without them
};

HexRowLengths formatHexRow(char *buffer, uint32_t address, uint8_t digits, const uint8_t *bytes, uint8_t count, uint8_t perRow, bool chars); // Write a row of a hex view into a buffer of HEX_ROW_SIZE bytes as three texts, one behind the other with a terminator each: the address in upper-case hex of at least digits digits, at most 8, and ": "; "HH " for each of count bytes and "-- " for each of the perRow places behind them, perRow at most HEX_ROW_BYTES; and with chars a space and a character for each place, the byte itself from 0x20 to 0x7E, '.' for any other and a space past the end. Nothing without a buffer, every length 0; null bytes count as none
inline bool isPrintableAscii(uint8_t c) { return c >= 0x20 && c <= 0x7E; } // Whether a byte is a printable ASCII character: 0x20, the space, to 0x7E, the tilde
uint16_t formatDumpRow(char *buffer, uint16_t address, const uint8_t *bytes, uint16_t count, uint16_t perLine, bool hex, bool ascii); // Write a row of a memory dump as Model1.printMemoryContents() prints it and return its length: the address in four upper-case hex digits and ": "; with hex, "HH " for each of count bytes and three spaces for each of the perLine places behind them; with hex and ascii both, " |"; with ascii, each byte itself from 0x20 to 0x7E and '.' for any other, a short row unpadded, and with both a closing '|'; nothing and 0 without a buffer, null bytes count as none and a count above perLine is cut to perLine. The buffer takes 4 * perLine + 10 bytes at the most
bool pageHasNext(uint32_t first, uint16_t perPage, uint32_t total); // Whether items lie behind the page of perPage items that starts at item first of total: false for a page that reaches the last item and for one that starts at or past it. Compared without the sum first + perPage, which wraps for a total near 4 GiB
uint16_t actionAlongStrongerAxis(uint16_t action, int8_t offsetX, int8_t offsetY); // An ActionTaken as a viewer takes it: a diagonal of the stick becomes the straight direction of the axis its offsets are further out on, and nothing where they are as far out on both, as a menu takes it; buttons and straight directions stay

constexpr uint8_t TEXT_PAGE_INDEX_SIZE = 32; // Page starts a TextPageIndex holds

// What is known of a text file that is shown a page at a time
struct TextPageIndex
{
    uint32_t offsets[TEXT_PAGE_INDEX_SIZE]; // Where in the file the pages 0, step, 2 * step, ... start; step is 1 << shift
    uint32_t lines;                         // Lines counted that end in a line feed, a carriage return or the two
    uint32_t lineStart;                     // Where the line behind them starts, which is where a count goes on
    uint32_t readEnd;                       // How far the file has been counted
    uint16_t linesPerPage;                  // Lines of a page
    uint8_t count;                          // Page starts held
    uint8_t shift;                          // The pages held are the multiples of 1 << shift
    bool afterCR;                           // Whether the last byte counted is a carriage return, whose line feed may come next
};

void textPageIndexReset(TextPageIndex &index, uint16_t linesPerPage);                                    // Forget the file: no line is counted, and only page 0 is known to start at 0
void textPageIndexSetLayout(TextPageIndex &index, uint16_t linesPerPage);                                // Set the lines of a page; when they change, the page starts are forgotten and the count is kept
bool textPageIndexContinues(const TextPageIndex &index, uint32_t fileSize);                              // Whether a file of that size can be the one counted, as it was or longer, so that the count goes on from lineStart; a shorter one is another file
void textPageIndexCount(TextPageIndex &index, uint32_t position, const uint8_t *bytes, uint16_t length); // Count the lines that end in a block that was read from a position, at a line feed, a carriage return or CR LF, and note the pages that start in it
uint32_t textPageIndexLines(const TextPageIndex &index);                                                 // Lines of the file as far as it has been counted, a last line without a line end included
void textPageIndexNote(TextPageIndex &index, uint32_t page, uint32_t offset);                            // Note where a page starts. It is kept when it is the next one the index has a place for; a full index gives up every second page start to make room
uint32_t textPageIndexFind(const TextPageIndex &index, uint32_t page, uint32_t &offset);                 // The nearest page at or before a page whose start is held, and where it starts

uint8_t percentOf(uint32_t part, uint32_t whole); // Percent that a part is of a whole, 0 to 100, where part * 100 would not fit 32 bits as well: 100 for a part that is not smaller than the whole, 0 of a whole of 0
uint16_t progressBarWidth(uint16_t width, uint8_t percent); // Pixels of a bar of a width that a percentage fills, rounded down, in 32-bit arithmetic: the whole width from 100 up

uint8_t pageWaitSeconds(uint32_t elapsedMs, uint16_t timeoutMs);                                                 // Seconds left of the timeout of a waiting page, as its prompt counts them: rounded up, and 1 from the last second on, also once the time is up
bool pageCountdownStep(bool usesTimeout, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, uint8_t &seconds); // Bring the count the prompt of a waiting page shows up to date: pageWaitSeconds() while a timeout runs, 0 where there is none or it is held. True when the count changed, so that the prompt has to be drawn again

constexpr uint8_t PAGE_PROMPT_SIZE = 34; // Characters of the longest paging prompt, "Next in 255s - [<] Pause [>] Next", and its terminator

bool pagePromptText(bool usesTimeout, bool usesButtons, bool paused, uint8_t seconds, uint16_t timeoutMs, uint16_t columns, char *buffer, uint8_t size); // Write the prompt of a waiting page into a buffer of PAGE_PROMPT_SIZE characters or more, in the longest form that fits the columns: "Next in 5s - [<] Pause [>] Next", "5s [<] Pause [>] Next" or "5s [<]Pause [>]Next" while the timeout runs, "Paused - " and the hint while it is held, the hint alone without a timeout. False, with the shortest form written, when none fits; a count that has lost a digit since the wait began fits only where it did with that digit

uint8_t countdownBarValue(uint32_t elapsedMs, uint32_t durationMs); // Progress value that shows how much of a countdown has run: 5 as it starts, 5 more for each twentieth of its time, and 100 from the last twentieth on

bool ringMakeRoom(uint16_t size, uint16_t &count);                               // Make room in a ring of size slots for an entry at its head: a full ring gives up its oldest entry, which lies there, and holds one fewer; true when it did, and the caller releases that entry
void ringStored(uint16_t size, uint16_t &head, uint16_t &count);                 // Count the entry that was stored at the head of a ring: the head moves on to the next slot, the first one behind the last
uint16_t ringSlot(uint16_t size, uint16_t head, uint16_t count, uint16_t index); // Slot of an entry of a ring by its age, 0 for the oldest: the count entries lie in the slots before the head

#endif /* UTILS_H */
