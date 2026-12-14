/*
 * utils.cpp - Utility functions and helpers
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "utils.h"
#include "ILogger.h"
#include "M1MemoryMap.h"
#include "Screen.h" // ActionTaken; as this file is not gated, Screen.h stays without Adafruit_GFX.h
#include "UITheme.h"

// Convert the lowest `bits` bits of a value to a binary string, the highest
// of them first
static char *toBinary(uint16_t value, uint8_t bits, char *buffer)
{
    if (!buffer)
    {
        return nullptr; // Cannot convert to null buffer
    }

    buffer[bits] = '\0'; // Null-terminate the string
    for (uint8_t i = bits; i > 0; i--)
    {
        buffer[i - 1] = (value & 1) ? '1' : '0';
        value >>= 1;
    }
    return buffer;
}

// Convert an 8-bit unsigned integer to a binary string
char *uint8ToBinary(uint8_t value, char *buffer)
{
    return toBinary(value, 8, buffer);
}

// Convert a 16-bit unsigned integer to a binary string
char *uint16ToBinary(uint16_t value, char *buffer)
{
    return toBinary(value, 16, buffer);
}

// The upper-case hex digit of a value below 16. A digit computed, not looked
// up: a table of the 16 would lie in RAM
static char hexDigit(uint8_t nibble)
{
    return (char)((nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10));
}

// Convert the lowest `digits` hex digits of a value to a string in upper
// case, as Serial.print(value, HEX) writes them, the highest of them first
static char *toHex(uint16_t value, uint8_t digits, char *buffer)
{
    if (!buffer)
    {
        return nullptr; // Cannot convert to null buffer
    }

    buffer[digits] = '\0'; // Null-terminate the string
    for (uint8_t i = digits; i > 0; i--)
    {
        uint8_t nibble = (uint8_t)(value & 0x0F);
        buffer[i - 1] = (char)((nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10));
        value >>= 4;
    }
    return buffer;
}

// Convert an 8-bit unsigned integer to two hex digits
char *uint8ToHex(uint8_t value, char *buffer)
{
    return toHex(value, 2, buffer);
}

// Convert a 16-bit unsigned integer to four hex digits
char *uint16ToHex(uint16_t value, char *buffer)
{
    return toHex(value, 4, buffer);
}

// Convert a boolean value to a pin status character
char pinStatus(bool value)
{
    return value ? 'o' : 'i';
}

// The character of a bus whose direction register reads value: 'o' when it
// is allOutputs, every pin an output, 'i' when it is 0, every pin an input,
// and '?' for a mix
static char directionStatus(uint16_t value, uint16_t allOutputs)
{
    if (value == allOutputs)
    {
        return 'o';
    }
    if (value == 0)
    {
        return 'i';
    }
    return '?';
}

// Convert the direction of an 8-bit bus to a character
// 'o' when all 8 pins are outputs, 'i' when all are inputs, '?' for a mix
char busStatus(uint8_t value)
{
    return directionStatus(value, 0xffu);
}

// Convert the direction of a 16-bit bus to a character
// 'o' when all 16 pins are outputs, 'i' when all are inputs, '?' for a mix
char busStatus16(uint16_t value)
{
    return directionStatus(value, 0xffffu);
}

#ifdef __AVR__
extern char __heap_start; // First byte the heap can use; set by the linker
extern char *__brkval;    // End of the heap; null until the first allocation
#endif

// Bytes free between the end of the heap and the stack at this moment, as the
// library itself reads them: its guard of the lines about a failed allocation
// calls this, never freeMemory(), which a sketch may define for itself. A host
// has no AVR heap; there the tests play the gap. Inlined into each caller: as
// a function of its own beside canLogAllocFailure() and
// hasAllocFailureLogStack(), its call cost a LoggerScreen sketch 220 bytes of
// register spills in the code it was called from.
static inline __attribute__((always_inline)) int heapStackGap()
{
#ifdef __AVR__
    char top; // The newest variable on the stack
    const char *heapEnd = __brkval ? __brkval : &__heap_start;
    return (int)((uint16_t)&top - (uint16_t)heapEnd);
#else
    return fakeHeapStackGap();
#endif
}

// canLogAllocFailure() and hasAllocFailureLogStack() are defined each in a
// section of its own on the ATmega, as the F() forms of ILogger.cpp are: a
// sketch without a logger calls neither, but a large one, which the compiler
// splits into parts, emits them all the same, and the link drops only a
// section that nothing uses. The host compilers take no such attribute.
#if defined(__AVR__)
#define M1_LOG_SECTION(name) __attribute__((section(".text.M1.utils." #name)))
#else
#define M1_LOG_SECTION(name)
#endif

// Lines about a failed allocation that were not logged since the last one that was
static uint16_t skippedAllocFailureLines = 0;

// Whether a line about a failed allocation can be logged now
//
// Such a line comes when the heap has met the stack, or nearly: avr-libc
// refuses a block only where it would end within 128 bytes of the stack
// pointer. The frames of a log line, a buffer of 255 bytes among them, would
// then reach down into the newest blocks of the heap and their headers. A
// line is logged only while ALLOC_FAILURE_LOG_STACK bytes lie between the
// two. One that is not is counted, and the next one that has room is preceded
// by a line with the count, so that running out of memory still leaves a
// trace. Without a logger nothing is logged and nothing is counted. A caller
// that tests ILogger::isSet() in front of it, inlined there, drops the line
// and its text from a sketch without a logger; a call to this function
// alone, which is not always inlined, keeps them.
M1_LOG_SECTION(canLogAllocFailure) bool canLogAllocFailure(ILogger *logger)
{
    if (!ILogger::isSet(logger))
    {
        return false;
    }

    if (heapStackGap() < (int)ALLOC_FAILURE_LOG_STACK)
    {
        if (skippedAllocFailureLines < 0xFFFFu)
        {
            skippedAllocFailureLines++;
        }
        return false;
    }

    if (skippedAllocFailureLines != 0)
    {
        logger->errF(F("utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: %u"), (unsigned)skippedAllocFailureLines);
        skippedAllocFailureLines = 0;
    }
    return true;
}

// Precise nanosecond delay using inline assembly for 16MHz ATMega
// 1 cycle = 62.5 ns, each loop iteration = 4 cycles except final (3 cycles)
// Loop cycles = (wait - 1)*4 + 3 = 4*wait - 1, for every wait from 1 to 65535
// The countdown is 16 bits wide: its low byte in r16, its high byte in place
// in the register the argument arrives in. r16 is a call-saved register, and
// saving and restoring it is part of the delay the callers are tuned to.
// As avr-gcc 7.3 builds it with -Os and LTO, a call with a constant costs 17
// cycles around the loop (load 2, call 5, push 2, mov 1, pop 2, ret 5), so
// Total cycles = 4*wait + 16
// Examples:
//   wait=1: 20 cycles, 1.25 us
//   wait=3: 28 cycles, 1.75 us
//   wait=4: 32 cycles, 2 us
//   wait=16: 80 cycles, 5 us
void asmWait(uint16_t wait)
{
    if (wait == 0)
        return;
#ifdef __AVR__
    __asm__ volatile(
        " mov r16,%A0\n"  // low byte of the countdown
        "1: subi r16,1\n" // decrement the low byte
        " sbci %B0,0\n"   // and the high byte with its borrow; zero only when both are
        " brne 1b\n"      // 2 cycles if branching, 1 if not
        : "+d"(wait)      // the high byte is counted down in the argument
        :
        : "r16" // clobbered regs here
    );
#else
    (void)wait; // Host builds have no cycle-accurate delay to emulate
#endif
}

// Kept for sketches written for 1.3.2, whose nested loop took about 4 cycles
// for each pass of the inner count. This calls asmWait(innerLoopCount) once
// for each pass of the outer count, so the call and the loop around it come
// on top of every outer pass and the time is approximate. A count of 0 waits
// nothing, where the loop of 1.3.2 counted it as 65536.
void asmWait(uint16_t outerLoopCount, uint16_t innerLoopCount)
{
    for (uint16_t pass = 0; pass < outerLoopCount; pass++)
    {
        asmWait(innerLoopCount);
    }
}

// Length of the chunk starting at `offset` within a `total`-byte range.
// Returns 0 once the range is exhausted. `offset` is 32-bit so that a caller
// stepping it by `chunkSize` cannot wrap at 65536 and restart the range, and
// `total` is 32-bit so that it can name all 65536 bytes of the address space.
uint16_t chunkLength(uint32_t offset, uint32_t total, uint16_t chunkSize)
{
    if (chunkSize == 0 || offset >= total)
    {
        return 0;
    }

    uint32_t remaining = total - offset;
    return (remaining < chunkSize) ? (uint16_t)remaining : chunkSize;
}

// Whether a dump logs its progress once `written` of its `length` bytes are
// on the card. Every line costs a logger a write, a file or a redraw while
// TEST* holds the Model I, so a dump says it every 4096 bytes, and only a
// dump longer than that: 15 lines for 64 KB, none for a ROM. The end is told
// by the line of the finished dump.
constexpr uint32_t DUMP_PROGRESS_STEP = 4096;

bool dumpProgressDue(uint32_t written, uint32_t length)
{
    return length > DUMP_PROGRESS_STEP && written > 0 && written < length && written % DUMP_PROGRESS_STEP == 0;
}

// Whether the destination of a copy starts inside its source range, past the
// first byte. A copy that runs upwards then overwrites source bytes before it
// has read them and has to run downwards instead. The distance is taken in 16
// bits, as the Model 1 address space wraps: a sum of address and length would
// wrap as well and miss a range that runs past 0xFFFF.
bool copyOverlapsAhead(uint16_t source, uint16_t destination, uint16_t length)
{
    uint16_t distance = (uint16_t)(destination - source);
    return distance != 0 && distance < length;
}

// Which way a copy has to run so that it reads every source byte before it
// overwrites it: downwards when the destination starts inside the source past
// its first byte, else upwards. Where the source also starts inside the
// destination, the ranges overlap at both ends, which takes more than half the
// address space, and neither direction keeps the source intact.
CopyDirection copyDirection(uint16_t source, uint16_t destination, uint16_t length)
{
    if (!copyOverlapsAhead(source, destination, length))
        return CopyDirection::COPY_FORWARD;

    if (copyOverlapsAhead(destination, source, length))
        return CopyDirection::COPY_REFUSED;

    return CopyDirection::COPY_BACKWARD;
}

// Length of the leading part of `text` that fits `maxLength` characters. A
// text that is longer is cut before the last ", " in reach, so a list of
// fields breaks between two of them, and at `maxLength` when there is none.
// Returns 0 when there is nothing to take, which ends a caller's walk.
uint16_t textPartLength(const char *text, uint16_t maxLength)
{
    if (!text || maxLength == 0)
    {
        return 0;
    }

    size_t length = strlen(text);
    if (length <= maxLength)
    {
        return (uint16_t)length;
    }

    for (uint16_t cut = maxLength; cut > 0; cut--)
    {
        if (text[cut] == ',' && text[cut + 1] == ' ')
        {
            return cut;
        }
    }

    return maxLength;
}

// The index, or the last one a range of `count` has when the index lies past
// it. An empty range has no last index: the answer is 0 then, where count - 1
// wraps to 255.
uint8_t clampIndex(uint8_t index, uint8_t count)
{
    if (count == 0)
    {
        return 0;
    }

    return (index < count) ? index : (uint8_t)(count - 1);
}

// Moves a row index one row down in an area of `height` rows. The last row has
// no row below it: the index stays there and the answer is false, which leaves
// it to the caller to scroll or to start again at the top. An index that lay
// past the area comes back to the last row as well.
bool nextCursorRow(uint8_t &y, uint8_t height)
{
    if (height != 0 && y < (uint8_t)(height - 1))
    {
        y++;
        return true;
    }

    y = clampIndex(y, height);
    return false;
}

// Moves a cursor to the cell after it in an area of `width` by `height` cells:
// the next column, or the start of the next row from the end of a row. From
// the last cell there is none: the cursor rests at the start of the last row
// and the answer is false. The result is a cell of the area whatever the
// cursor was.
bool advanceCursor(uint8_t &x, uint8_t &y, uint8_t width, uint8_t height)
{
    if (width != 0 && x < (uint8_t)(width - 1))
    {
        x++;
        y = clampIndex(y, height);
        return true;
    }

    x = 0;
    return nextCursorRow(y, height);
}

// Spaces a tab writes from a column of a row of `width` columns: up to the
// next tab stop, which are every 4 columns, or up to the end of the row where
// that comes first, so that a tab never reaches into the next row. A column
// at or past the end of the row has nothing to fill.
uint8_t tabSpaces(uint8_t column, uint8_t width)
{
    if (column >= width)
    {
        return 0;
    }

    const uint8_t toStop = (uint8_t)(4 - (column % 4));
    const uint8_t toEnd = (uint8_t)(width - column);
    return (toStop < toEnd) ? toStop : toEnd;
}

// Columns of a row of the Model 1 screen. A row is 64 cells of video memory.
// In its 32-character mode the Model 1 shows every other one of them at
// double width, so text that is laid out for that mode has 32 columns.
uint8_t videoColumns(bool wideCharacters)
{
    return wideCharacters ? M1_VIDEO_COLS / 2 : M1_VIDEO_COLS;
}

// Offset of a column into the cells of its row: the column itself, or twice
// the column when text is laid out for the 32-character mode, which shows the
// cells at even offsets. A column past the row is not held back; the offset
// wraps at 16 bits, as the address does that it is added to.
uint16_t videoColumnOffset(uint16_t column, bool wideCharacters)
{
    return wideCharacters ? (uint16_t)(column * 2u) : column;
}

// ASCII character that stands for a code of Model 1 video memory in text for
// people to read. The codes below 0x20 are the second copy of '@' to '_' and
// come out as those. A code from 0x80 on is a graphics cell, which ASCII
// cannot draw. Its blocks are bits 0 to 5; bit 6 draws nothing, and only the
// lower-case modification keeps it. An empty cell, 0x80 or 0xC0, is a space
// and every other one is '#', so that a drawing reads as a shape and not as
// letters.
char videoCharacterToLocal(uint8_t code)
{
    if (code >= 0x80)
    {
        return ((code & 0x3F) == 0) ? ' ' : '#';
    }
    if (code < 0x20)
    {
        return (char)(code + 0x40);
    }

    return (char)code;
}

// Microseconds in half a period of a tone of `frequency` Hz, rounded down.
// 0 Hz has no period; the answer is 0.
uint32_t toneHalfPeriod(uint16_t frequency)
{
    if (frequency == 0)
    {
        return 0;
    }

    return (uint32_t)500000 / frequency;
}

// Whole periods of a tone that fit `durationMs`, given half a period in
// microseconds. A tone that is shorter than one period is one period long, so
// that it can be heard at all. The microseconds are counted in 32 bits, which
// hold those of 4294967 ms, 71 minutes: a longer duration counts as that. A
// period whose microseconds do not fit 32 bits is longer than any duration
// and is the one period.
uint32_t toneCycles(uint32_t durationMs, uint32_t halfPeriod)
{
    const uint32_t longestMs = (uint32_t)0xFFFFFFFF / 1000;

    if (durationMs == 0 || halfPeriod == 0)
    {
        return 0;
    }

    if (halfPeriod > (uint32_t)0x7FFFFFFF)
    {
        return 1;
    }

    if (durationMs > longestMs)
    {
        durationMs = longestMs;
    }

    uint32_t cycles = (uint32_t)(durationMs * (uint32_t)1000) / (uint32_t)(halfPeriod * 2);
    return (cycles == 0) ? 1 : cycles;
}

// Whether delayMicroseconds() waits `us` microseconds exactly. On a 16 MHz
// ATmega it multiplies its 16-bit argument by four, which wraps above 16383:
// 25000 us, half a period of 20 Hz, comes out as about 8600.
bool isExactMicrosecondDelay(uint32_t us)
{
    return us <= 16383;
}

// Milliseconds of a note that lasts `fraction` of a whole note of four beats
// at `bpm` beats per minute, rounded down. A tempo or a fraction that is not
// positive, or not a number, gives 0 where the division and the conversion
// from float are undefined, and a result past 32 bits gives the largest value.
uint32_t noteDurationMs(int16_t bpm, float fraction)
{
    if (bpm <= 0)
    {
        return 0;
    }

    float duration = (240000.0f / (float)bpm) * fraction;
    if (!(duration > 0.0f))
    {
        return 0;
    }
    if (duration >= 4294967296.0f)
    {
        return 0xFFFFFFFF;
    }

    return (uint32_t)duration;
}

// A slot without a ROM reads the same byte at every address: 0xFF where the
// data bus floats, 0x00 where it is pulled low. Its checksum is then the
// length of the slot times that byte, cut to 16 bits like every checksum.
bool romChecksumIsEmpty(uint32_t checksum, uint16_t length)
{
    uint32_t allOnes = ((uint32_t)length * 0xFF) & 0xFFFF;
    return checksum == 0x0000 || checksum == allOnes;
}

// Whether a carriage return has to be written in front of a character so that
// every line ends in CR LF: true for a line feed that does not follow a
// carriage return. `afterCarriageReturn` carries that from one character to
// the next and starts out false.
bool needsCarriageReturn(char c, bool &afterCarriageReturn)
{
    const bool needed = c == '\n' && !afterCarriageReturn;
    afterCarriageReturn = c == '\r';
    return needed;
}

// Write a time span of `milliseconds` into `buffer` as HH:MM:SS. That is
// always 8 characters and the terminating zero, ELAPSED_TIME_SIZE bytes, so
// that the times of a log stand in one column. The hours count on past 24 and
// start again at 00 after 99: a millisecond counter of 32 bits runs for 1193
// hours.
void formatElapsedTime(uint32_t milliseconds, char *buffer)
{
    if (!buffer)
    {
        return;
    }

    const uint32_t seconds = milliseconds / 1000;
    const uint32_t minutes = seconds / 60;
    const uint8_t fields[3] = {(uint8_t)((minutes / 60) % 100), (uint8_t)(minutes % 60), (uint8_t)(seconds % 60)};

    for (uint8_t i = 0; i < 3; i++)
    {
        *buffer++ = (char)('0' + fields[i] / 10);
        *buffer++ = (char)('0' + fields[i] % 10);
        *buffer++ = (i < 2) ? ':' : '\0';
    }
}

// The size of a file in the unit a row of a file browser shows it in, behind
// the whole number of that unit: B below 1024 bytes, K below 1024 kilobytes,
// M from there on. The number has at most four digits, 4095M for the largest
// size, so the text fits FILE_SIZE_TEXT_SIZE bytes.
void formatFileSize(uint32_t size, char *buffer)
{
    if (!buffer)
    {
        return;
    }

    char unit = 'B';
    if (size >= 1048576ul)
    {
        size /= 1048576ul;
        unit = 'M';
    }
    else if (size >= 1024ul)
    {
        size /= 1024ul;
        unit = 'K';
    }

    char digits[4];
    uint8_t count = 0;
    do
    {
        digits[count++] = (char)('0' + size % 10u);
        size /= 10u;
    } while (size != 0);

    while (count > 0)
    {
        *buffer++ = digits[--count];
    }
    *buffer++ = unit;
    *buffer = '\0';
}

// Columns that the rows a log line wraps onto are indented by. `columns` is
// the number of characters a row takes and `prefixLength` the length of what
// stands in front of the message, timestamp and level. The rows start under
// the message when that leaves the message half a row or more. Otherwise they
// are indented by 2 columns, which still tells them from the start of a line.
// 0 when a row has no room behind the prefix: such a line is not laid out.
uint8_t logLineIndent(uint16_t columns, uint8_t prefixLength)
{
    if (columns <= prefixLength)
    {
        return 0;
    }

    return ((uint16_t)(prefixLength * 2) <= columns) ? prefixLength : 2;
}

// Length of the leading part of `text` that one row with `room` columns takes.
// The part ends behind a line feed, which is counted in and takes no column,
// or in front of the first character that the row has no column for.
// Characters a console does not show take no column either. A row takes one
// character at least, so that a text always comes to its end.
uint16_t logRowLength(const char *text, uint16_t room)
{
    if (!text)
    {
        return 0;
    }

    uint16_t length = 0;
    uint16_t used = 0;
    while (text[length] != '\0')
    {
        const char c = text[length];
        if (isPrintableAscii((uint8_t)c))
        {
            if (used >= room && used > 0)
            {
                break;
            }
            used++;
        }

        length++;
        if (c == '\n')
        {
            break;
        }
    }

    return length;
}

// Rows of a console with `columns` columns that a log line takes, laid out as
// LoggerScreen prints it from the first column of a row: the prefix, then the
// message in rows of logRowLength(), each row after the first indented as
// logLineIndent() says, and a row that a line feed ended followed by another
// one. A message with a tab, and one without an indent, is wrapped by the
// console, whose tab stops are tabSize columns apart: it is laid out here the
// same way, at one column a character. A line takes one row at least.
uint16_t logLineRows(const char *message, uint16_t columns, uint8_t prefixLength, uint8_t tabSize)
{
    const char *text = (message != nullptr) ? message : "";
    const uint8_t indent = (strchr(text, '\t') == nullptr) ? logLineIndent(columns, prefixLength) : 0;

    if (indent == 0)
    {
        const ConsolePage page = {columns, 0xFFFF, 1, 1, tabSize};
        ConsoleCursor cursor = {0, 0, false};
        uint16_t x = 0, y = 0;
        for (uint8_t i = 0; i < prefixLength; i++)
        {
            consoleCharStep(cursor, page, ' ', x, y);
        }
        for (const char *c = text; *c != '\0'; c++)
        {
            consoleCharStep(cursor, page, *c, x, y);
        }
        consoleCharStep(cursor, page, '\n', x, y);
        return (cursor.y > 0) ? cursor.y : 1;
    }

    uint16_t rows = 1;
    uint16_t room = (uint16_t)(columns - prefixLength);
    while (true)
    {
        const uint16_t taken = logRowLength(text, room);
        const bool lineFeed = taken > 0 && text[taken - 1] == '\n';
        text += taken;
        if (*text == '\0' && !lineFeed)
        {
            return rows;
        }
        rows++;
        room = (uint16_t)(columns - indent);
    }
}

// How a channel of an LED is driven at `intensity`. `pinTimer` is the number
// of the timer its pin is a PWM output of, and `refreshTimer` the timer that
// memory refresh runs from: 1 or 2, anything else when there is none. PWM on a
// pin writes the compare register and the mode of its timer, and those set the
// period of the refresh. A channel on the refresh timer is switched instead,
// on from half intensity up, so that zero and full intensity stay what they
// are with PWM. Every other channel keeps PWM.
LEDChannelDrive ledChannelDrive(int refreshTimer, int pinTimer, uint8_t intensity)
{
    if ((refreshTimer != 1 && refreshTimer != 2) || pinTimer != refreshTimer)
    {
        return LED_CHANNEL_PWM;
    }

    return (intensity >= 128) ? LED_CHANNEL_ON : LED_CHANNEL_OFF;
}

// The logger an object logs to. A logger that was set on the object itself
// wins. Without one the object uses `fallback`, the logger of the class it
// reaches the hardware through, so that one logger set there covers every
// object on top of it.
ILogger *loggerInUse(ILogger *own, ILogger *fallback)
{
    return own ? own : fallback;
}

// Bytes of SRAM free between the heap and the stack at this moment. The heap
// grows up from behind the variables and the stack down from the end of SRAM;
// what lies between them is what either can still take. Blocks that were freed
// inside the heap are not counted. The stack is taken at this call, so the
// answer is smaller when asked from deep inside nested calls. A host build has
// no AVR heap to measure and answers 0.
//
// Weak: a sketch that defines an int freeMemory() of its own, as many do and
// the MemoryFree library does, links, and its definition is the one called.
// Nothing in the library calls this one.
__attribute__((weak)) int freeMemory()
{
#ifdef __AVR__
    return heapStackGap();
#else
    return 0;
#endif
}

// What the heap keeps free beside a block that holds a page or a listing.
// avr-libc refuses a block only where it would end within __malloc_margin, 128
// bytes, of the stack pointer at the time of the call, and what runs next needs
// more of the stack: a redraw puts its status lines together there and calls
// into the driver, a log line is formatted in a buffer of up to 255 bytes, and
// opening a file creates a viewer and the path of the file. With the margin,
// 640 bytes stay below the frame that probed. A line logged through an
// SDCardLogger adds the open, write and close of the SD library below its
// buffer, roughly 650 to 700 bytes in all by the frames of the code, not
// measured: the figure is to be settled by the bench check "The stack of a line
// logged through an SDCardLogger" (extras/bench/README.md).
constexpr size_t HEAP_HEADROOM_BYTES = 512;

// Whether the heap has a free block of bytes and the headroom beside it: the
// block is allocated in one piece and freed again at once. A size that wraps
// with the headroom added would ask for a few bytes and be granted.
bool heapHasRoom(size_t bytes)
{
    if (bytes > (size_t)-1 - HEAP_HEADROOM_BYTES)
    {
        return false;
    }

#ifndef __AVR__
    // A host has no AVR heap; there the tests play one that is short of room
    if (bytes + HEAP_HEADROOM_BYTES > fakeHeapRoomLimit())
    {
        return false;
    }
#endif

    void *probe = malloc(bytes + HEAP_HEADROOM_BYTES);
    if (probe == nullptr)
    {
        return false;
    }
    free(probe);
    return true;
}

// Whether a block that was just allocated ends HEAP_HEADROOM_BYTES or more
// below the stack. A block nearer to it would be overwritten by the frames of
// what runs next, its header among them, and a later free() of it would then
// corrupt the heap. Where the block lies counts, not where the heap ends: a
// block in a hole that an earlier block left low in the heap is clear,
// however near the stack the top of the heap is. A host has no AVR heap;
// there the tests play the gap.
bool heapBlockClearOfStack(const void *block, size_t bytes)
{
#ifdef __AVR__
    char top; // The newest variable on the stack
    const uintptr_t end = (uintptr_t)block + bytes;
    const uintptr_t stack = (uintptr_t)&top;
    return stack > end && stack - end >= HEAP_HEADROOM_BYTES;
#else
    (void)block;
    (void)bytes;
    return fakeHeapStackGap() >= (int)HEAP_HEADROOM_BYTES;
#endif
}

// Whether a line that a failed allocation leads to has the stack for its
// frames now: the debug line, and the warning of an error state and the info
// line of a notification that say "Out of memory". Such a line is not about
// the allocation, so one that is skipped is not counted; a count would leave
// an error line behind, which a logger that drops debug lines shows all the
// same.
M1_LOG_SECTION(hasAllocFailureLogStack) bool hasAllocFailureLogStack()
{
    return heapStackGap() >= (int)ALLOC_FAILURE_LOG_STACK;
}

#undef M1_LOG_SECTION

// Collapse "." and ".." segments and squeeze repeated separators. The result
// always starts with "/" and never ends with one (except for root itself). A
// ".." that would climb above root is clamped there rather than escaping;
// with refuseParent a ".." fails the walk instead, wherever it stands.
// Segments that do not fit are counted instead of written, because a later
// ".." may remove them: only a result that does not fit is refused.
static bool normalizeSegments(const char *path, char *out, size_t outSize, bool refuseParent)
{
    if (!path || !out || outSize < 2)
    {
        return false;
    }

    size_t len = 0;
    size_t unwritten = 0; // Segments behind the written ones that did not fit
    out[0] = '\0';

    const char *p = path;
    while (*p)
    {
        while (*p == '/')
        {
            p++;
        }
        if (!*p)
        {
            break;
        }

        const char *segment = p;
        while (*p && *p != '/')
        {
            p++;
        }
        size_t segmentLength = (size_t)(p - segment);

        if (segmentLength == 1 && segment[0] == '.')
        {
            continue;
        }

        if (segmentLength == 2 && segment[0] == '.' && segment[1] == '.')
        {
            if (refuseParent)
            {
                return false;
            }
            if (unwritten > 0)
            {
                unwritten--;
                continue;
            }

            while (len > 0 && out[len - 1] != '/')
            {
                len--;
            }
            if (len > 0)
            {
                len--; // Drop the separator that preceded the removed segment
            }
            out[len] = '\0';
            continue;
        }

        // Nothing is written behind a segment that did not fit
        if (unwritten > 0 || len + segmentLength + 2 > outSize)
        {
            unwritten++;
            continue;
        }

        out[len++] = '/';
        for (size_t i = 0; i < segmentLength; i++)
        {
            out[len++] = segment[i];
        }
        out[len] = '\0';
    }

    if (unwritten > 0)
    {
        return false;
    }

    if (len == 0)
    {
        out[0] = '/';
        out[1] = '\0';
    }

    return true;
}

// Collapse "." and ".." segments and squeeze repeated separators
bool normalizePath(const char *path, char *out, size_t outSize)
{
    return normalizeSegments(path, out, outSize, false);
}

// Normalize the folder a browser is to be confined to. Stricter than
// normalizePath(), because the result has to be exactly the folder that was
// asked for: a ".." segment is refused rather than resolved, since it makes
// the path name another folder than the text in front of it, and so is an
// empty path, which is what a string that could not be allocated looks like.
// A refusal, a result that does not fit included, leaves `out` empty, and
// pathIsWithin() finds nothing within an empty root. Nothing here falls back
// to "/": that would confine the browser to the whole card.
bool normalizeRootPath(const char *path, char *out, size_t outSize)
{
    if (!out || outSize == 0)
    {
        return false;
    }
    out[0] = '\0';

    if (!path || path[0] == '\0')
    {
        return false;
    }

    if (!normalizeSegments(path, out, outSize, true))
    {
        out[0] = '\0'; // Drop the part that did fit, or that stood before a ".."
        return false;
    }

    return true;
}

// Containment test comparing whole path components, so "/logs" does not
// contain "/logsecret". Both arguments must already be normalized. An empty
// root contains nothing: it stands for a root that could not be represented.
bool pathIsWithin(const char *path, const char *root)
{
    if (!path || !root || root[0] == '\0')
    {
        return false;
    }

    if (root[0] == '/' && root[1] == '\0')
    {
        return path[0] == '/'; // Root contains every absolute path
    }

    size_t rootLength = 0;
    while (root[rootLength])
    {
        rootLength++;
    }
    while (rootLength > 1 && root[rootLength - 1] == '/')
    {
        rootLength--;
    }

    for (size_t i = 0; i < rootLength; i++)
    {
        if (path[i] != root[i])
        {
            return false;
        }
    }

    // The match must land on a component boundary, not mid-name.
    return path[rootLength] == '\0' || path[rootLength] == '/';
}

// Whether the last part of a path may name a file: it has a dot in it. A
// folder can have a dot in its name as well, which only the card can tell.
// The last part "." is the folder itself and ".." the one above it, neither
// a file name.
bool pathNamesFile(const char *path)
{
    const char *name = pathBaseName(path); // An empty text for a null path
    if (name[0] == '.' && (name[1] == '\0' || (name[1] == '.' && name[2] == '\0')))
    {
        return false;
    }
    return strchr(name, '.') != nullptr;
}

// Put the small letters of a path in capitals. The SD library lists the short
// names of the card in capitals and finds a name whatever its case, so a path
// in capitals is compared with what the card lists byte for byte. Bytes
// beyond ASCII stay as they are.
void pathToUpperCase(char *path)
{
    for (char *c = path; c != nullptr && *c != '\0'; c++)
    {
        if (*c >= 'a' && *c <= 'z')
        {
            *c = (char)(*c - 'a' + 'A');
        }
    }
}

// Difference of two 16-bit quantities that stops at 0. An int is 16 bits on
// the ATmega, so a plain `a - b` on uint16_t operands stays unsigned there and
// wraps to about 65,000 when b is larger. The subtraction below only runs when
// it cannot go negative, so the result does not depend on the width of int.
uint16_t saturatingSubtract(uint16_t a, uint16_t b)
{
    return (a > b) ? (uint16_t)(a - b) : 0;
}

// Where to start something `inner` wide (or high) so that it sits centered in
// `outer`. A spare odd pixel goes to the far side. Returns 0 when it does not
// fit, which keeps the start inside the container.
uint16_t centeredOffset(uint16_t outer, uint16_t inner)
{
    return (uint16_t)(saturatingSubtract(outer, inner) / 2u);
}

// Y coordinate of text `textHeight` high that sits centered in a band from
// `bandTop` down, with a spare odd pixel below it. Text higher than the band
// starts at the top of the band: the difference of the two heights is never
// formed, so it cannot wrap to a line tens of thousands of pixels away.
uint16_t overlayTextY(uint16_t bandTop, uint16_t bandHeight, uint16_t textHeight)
{
    return (uint16_t)(bandTop + centeredOffset(bandHeight, textHeight));
}

// Whether two runs of rows share a row: each starts above the end of the
// other. The ends are formed in 32 bits, so a run that passes 16 bits does
// not come back to the top of the panel; a run of no rows shares none.
bool rowsOverlap(uint16_t firstTop, uint16_t firstHeight, uint16_t secondTop, uint16_t secondHeight)
{
    return firstHeight != 0 && secondHeight != 0 &&
           firstTop < (uint32_t)secondTop + secondHeight && secondTop < (uint32_t)firstTop + firstHeight;
}

// Move `index` one item forward or backward through a list of `count` items,
// wrapping at either end. Returns false and leaves `index` alone when the list
// is empty, so "nothing to select" cannot be mistaken for item 0. An index at
// or past `count` counts as the position just after the last item: forward
// wraps to the first item, backward lands on the last.
bool stepIndex(uint8_t &index, uint8_t count, bool forward)
{
    if (count == 0)
    {
        return false;
    }

    uint8_t last = (uint8_t)(count - 1u);
    if (forward)
    {
        index = (index >= last) ? 0 : (uint8_t)(index + 1u);
    }
    else
    {
        index = (index == 0 || index > last) ? last : (uint8_t)(index - 1u);
    }

    return true;
}

// Number of pages needed to show `total` items at `perPage` items per page.
// No items need no pages, and nothing per page shows none. A division plus a
// remainder test, because rounding up with `(total + perPage - 1) / perPage`
// wraps for totals near the top of 32 bits.
uint32_t pageCount(uint32_t total, uint16_t perPage)
{
    if (perPage == 0)
    {
        return 0;
    }

    return total / perPage + ((total % perPage != 0) ? 1u : 0u);
}

// Page (0-based) that item `index` falls on; page 0 when nothing fits on a page
uint32_t pageOfIndex(uint32_t index, uint16_t perPage)
{
    return (perPage == 0) ? 0 : index / perPage;
}

// Index of the first item on `page`, as a 32-bit product so that it is not cut
// to the width of the operands. For a page below pageCount() the result is
// below the total, so it always fits.
uint32_t pageFirstIndex(uint32_t page, uint16_t perPage)
{
    return page * perPage;
}

// Number of items on `page` when `total` items are shown `perPage` to a page:
// a full page, or what is left on the last one. A page at or past pageCount()
// holds nothing. That is asked first, because `page * perPage` only fits 32
// bits for a page that exists, and because the end of a page past the end
// lies before its start: subtracting the two would wrap to billions.
uint16_t pageItemCount(uint32_t page, uint16_t perPage, uint32_t total)
{
    if (page >= pageCount(total, perPage))
    {
        return 0;
    }

    uint32_t remaining = total - pageFirstIndex(page, perPage);
    return (remaining < perPage) ? (uint16_t)remaining : perPage;
}

// `page` if it is one of `pages` pages, otherwise the last of them. With no
// pages there is no last one, and the answer is page 0: the position that is
// valid again as soon as there is something to show.
uint32_t pageClamp(uint32_t page, uint32_t pages)
{
    if (page < pages)
    {
        return page;
    }

    return (pages == 0) ? 0 : pages - 1;
}

// Settle `index` on an item that can be selected: the item itself or, if it
// cannot be, the nearest one after it (`forward`) or before it that can,
// wrapping at either end. An index at or past `count` starts from the last
// item. Returns false and leaves `index` alone when the list is empty or none
// of its items can be selected, so that "nothing to select" is not mistaken
// for an item. `isEnabled` is only asked about indices below `count`.
bool findEnabledIndex(uint8_t &index, uint8_t count, bool forward, IndexEnabledFn isEnabled, const void *context)
{
    if (count == 0)
    {
        return false;
    }

    uint8_t candidate = clampIndex(index, count);
    for (uint8_t tried = 0; tried < count; tried++)
    {
        if (isEnabled(candidate, context))
        {
            index = candidate;
            return true;
        }
        stepIndex(candidate, count, forward);
    }

    return false;
}

// Move `index` one step forward or backward to the next item that can be
// selected, skipping those that cannot and wrapping at either end. When the
// item at `index` is the only one that can be selected it stays, and the
// result is true. An index at or past `count` counts as the position just
// after the last item, as it does for stepIndex(). Returns false and leaves
// `index` alone when nothing can be selected.
bool stepEnabledIndex(uint8_t &index, uint8_t count, bool forward, IndexEnabledFn isEnabled, const void *context)
{
    uint8_t candidate = index;
    if (!stepIndex(candidate, count, forward) || !findEnabledIndex(candidate, count, forward, isEnabled, context))
    {
        return false;
    }

    index = candidate;
    return true;
}

// The page of a list of `count` items that holds item `index`, on a panel
// that shows `perPage` rows. Panels of different heights each ask with their
// own rows, so each one shows the item. The rows of the page that hold an
// item are the first `itemCount`: on the last page the rows after them are
// empty and stand for no item, which is why a caller must not keep counting
// item indices past them. An index at or past `count` gives the last page,
// and an empty list a page without items.
ListPage listPageOf(uint8_t index, uint8_t count, uint8_t perPage)
{
    uint32_t pages = pageCount(count, perPage);
    uint32_t page = pageClamp(pageOfIndex(index, perPage), pages);

    ListPage shown;
    shown.firstIndex = (uint8_t)pageFirstIndex(page, perPage);
    shown.itemCount = (uint8_t)pageItemCount(page, perPage, count);
    shown.hasMore = page + 1u < pages;
    return shown;
}

// The items a row of `visible` cells shows of a list of `count`, as a window
// that holds item `index` and has moved from `start` only as far as that
// takes: an item before the window becomes its first, an item after it its
// last. The window never passes the end of the list, so a start left behind
// by a list that shrank comes back, and a list that fits the row is shown
// from its first item. A row of fewer cells than the row `start` was kept for
// gets a window of its own around the item. An index at or past `count`
// stands for the last item; an empty list or a row without cells shows
// nothing. The window also says at which of its ends the list goes on.
ListWindow listWindowOf(uint8_t start, uint8_t index, uint8_t count, uint8_t visible)
{
    ListWindow shown = {0, (count < visible) ? count : visible, false, false};
    if (count <= visible || visible == 0)
    {
        return shown;
    }

    uint8_t lastStart = (uint8_t)(count - visible);
    if (index >= count)
    {
        index = (uint8_t)(count - 1u);
    }

    if (index < start)
    {
        start = index;
    }
    else if ((uint8_t)(index - start) >= visible)
    {
        start = (uint8_t)(index - (uint8_t)(visible - 1u));
    }

    shown.firstIndex = (start > lastStart) ? lastStart : start;
    shown.hasBefore = shown.firstIndex > 0;
    shown.hasAfter = shown.firstIndex < lastStart;
    return shown;
}

// The window of a row of buttons, whose last button that can be selected is
// lastSelectable. Where every button after the window of listWindowOf() is
// one that cannot be selected, the selection never takes the window there,
// so it is slid towards the end as far as the selected button stays in it:
// the buttons at the end show, and a window of one cell, which cannot slide,
// leaves out the mark for buttons that the selection never reaches.
ListWindow buttonWindowOf(uint8_t start, uint8_t index, uint8_t count, uint8_t visible, uint8_t lastSelectable)
{
    ListWindow shown = listWindowOf(start, index, count, visible);
    if (!shown.hasAfter || (lastSelectable < count && lastSelectable >= shown.firstIndex + shown.itemCount))
    {
        return shown;
    }

    const uint8_t selected = (index < count) ? index : (uint8_t)(count - 1u);
    const uint8_t lastStart = (uint8_t)(count - shown.itemCount);
    const uint8_t first = (selected < lastStart) ? selected : lastStart;
    if (first > shown.firstIndex)
    {
        shown.firstIndex = first;
    }
    shown.hasBefore = shown.firstIndex > 0;
    shown.hasAfter = false;
    return shown;
}

// Write a number of up to three digits without its terminating zero and
// return how many digits it has
static uint8_t writeDecimal(uint8_t value, char *out)
{
    uint8_t length = 0;

    if (value >= 100)
    {
        out[length++] = (char)('0' + value / 100u);
    }
    if (value >= 10)
    {
        out[length++] = (char)('0' + (value / 10u) % 10u);
    }
    out[length++] = (char)('0' + value % 10u);
    return length;
}

// Whether a list has a position to show: it has when one page does not hold
// it whole. A list that the page holds needs none, and an empty list has none.
static bool hasListPosition(uint8_t count, uint8_t perPage)
{
    return count > perPage;
}

// Write where the selection stands in a list as "n/N": item n of N, counted
// from 1 and by index, so that an item without text or one that cannot be
// selected counts as the list has it. An index the list does not have stands
// for the last item. The text takes up to LIST_POSITION_SIZE bytes; its
// length is returned. A list that fits one page has no position: the text is
// empty and the length 0.
uint8_t formatListPosition(uint8_t index, uint8_t count, uint8_t perPage, char *buffer)
{
    if (buffer == nullptr)
    {
        return 0;
    }

    uint8_t length = 0;
    if (hasListPosition(count, perPage))
    {
        length = writeDecimal((index < count) ? (uint8_t)(index + 1u) : count, buffer);
        buffer[length++] = '/';
        length = (uint8_t)(length + writeDecimal(count, buffer + length));
    }

    buffer[length] = '\0';
    return length;
}

// Share a header line of `width` pixels between a title and the position in
// a list of `count` items. The position gets room at the right end of the
// line for the longest text the list has, "N/N", so that neither it nor the
// title moves while the selection does. The title is centered in the whole
// line, where it stands in a header without a position, as long as that
// leaves one character of the position free between the two. A longer title
// is centered in, and cut to, what is left of the room and that gap. The line
// is the title's alone when the list fits one page, and when the room does
// not fit the line.
HeaderSplit headerSplit(uint16_t width, uint16_t titleLength, uint8_t titleCharWidth, uint8_t count, uint8_t perPage, uint8_t positionCharWidth)
{
    HeaderSplit split = {width, 0};
    if (!hasListPosition(count, perPage))
    {
        return split;
    }

    // "N/N" is at most 7 characters of at most 255 pixels
    uint8_t digits = (count >= 100) ? 3 : ((count >= 10) ? 2 : 1);
    uint16_t room = (uint16_t)((2u * digits + 1u) * positionCharWidth);
    if (room == 0 || room > width)
    {
        return split;
    }

    split.positionWidth = room;

    // The width of a title of up to 255 characters fits 16 bits. A longer one
    // is too long for any line, whatever the low bits of its width say.
    uint16_t left = saturatingSubtract((uint16_t)(width - room), positionCharWidth);
    if (titleLength <= 255)
    {
        uint16_t titleWidth = (uint16_t)(titleLength * titleCharWidth);
        if (titleWidth <= width && (uint16_t)(centeredOffset(width, titleWidth) + titleWidth) <= left)
        {
            return split;
        }
    }

    split.titleWidth = left;
    return split;
}

// What a header has to draw again when the content of its screen is
// refreshed. It was drawn for item `shownIndex` of a list of `shownCount`;
// the selection is now item `index` of `count`, and a page holds `perPage`
// items on the display in question. Nothing is drawn while the text to show
// is the one shown, which it also is on a display whose page held the list
// before and holds it now. A selection that moved in a list of the same
// length needs the position alone, because the room for it is as wide as it
// was. A list of another length may need other room, or none: the whole
// header is drawn. So it is with `textChanged`, when the text beside the
// position is another one, whatever the list was and is: text and position
// are laid out together.
HeaderRefresh headerRefreshOf(uint8_t shownIndex, uint8_t shownCount, uint8_t index, uint8_t count, uint8_t perPage, bool textChanged)
{
    if (textChanged)
    {
        return HEADER_REFRESH_ALL;
    }

    const bool isShown = hasListPosition(count, perPage);

    if (shownCount != count)
    {
        return (isShown || hasListPosition(shownCount, perPage)) ? HEADER_REFRESH_ALL : HEADER_REFRESH_NONE;
    }

    return (isShown && shownIndex != index) ? HEADER_REFRESH_POSITION : HEADER_REFRESH_NONE;
}

// Characters in one row of a hex dump: the address and ": ", then "hh " for
// each byte and, with the character column, a space and a character per byte
static uint16_t hexViewColumns(uint8_t addressDigits, uint8_t bytesPerRow, bool showAscii)
{
    uint16_t columns = (uint16_t)(addressDigits + 2u + 3u * bytesPerRow);
    return showAscii ? (uint16_t)(columns + 1u + bytesPerRow) : columns;
}

// How a hex dump of a file of `fileSize` bytes divides a content area, drawn
// in characters of the given cell. Paging and drawing both go by the result,
// so a page turn advances by exactly the bytes a page shows.
//
// Where it fits, a row is full size: 5 pixels of margin, an 8-digit address,
// the character column, and 8 or HEX_ROW_BYTES (16) bytes, which is what
// formatHexRow() writes of a row however wide the area. On a narrower area the
// margin is 2 pixels, the address has the 4, 6 or 8 digits the file needs,
// and a row holds the 8, 4, 2 or 1 bytes that fit, with the character column
// if that fits beside them. A page holds the rows that fit below the margin
// whole. An area with room for HEX_STATUS_ROWS rows gives the last of them
// to a status line; a lower one keeps every row for bytes. An area too small
// for one row of one byte still gets that, so that a page is never empty.
HexViewLayout hexViewLayout(uint16_t contentWidth, uint16_t contentHeight, uint8_t charWidth, uint8_t charHeight, uint32_t fileSize)
{
    HexViewLayout layout;

    layout.margin = 5;
    layout.addressDigits = 8;
    layout.showAscii = true;

    // The characters of a row beside its bytes and those of each byte, as
    // hexViewColumns() counts the row that formatHexRow() writes
    const uint16_t beside = hexViewColumns(layout.addressDigits, 0, layout.showAscii);
    const uint16_t perByte = (uint16_t)(hexViewColumns(layout.addressDigits, 1, layout.showAscii) - beside);
    uint16_t columns = (charWidth > 0) ? (uint16_t)(saturatingSubtract(contentWidth, layout.margin) / charWidth) : 0;
    uint16_t bytes = (uint16_t)(saturatingSubtract(columns, beside) / perByte);

    if (bytes >= 8)
    {
        layout.bytesPerRow = (uint8_t)((bytes >= HEX_ROW_BYTES) ? HEX_ROW_BYTES : (bytes - bytes % 8u));
    }
    else
    {
        layout.margin = 2;
        layout.addressDigits = (uint8_t)((fileSize > 0x1000000ul) ? 8 : ((fileSize > 0x10000ul) ? 6 : 4));
        columns = (charWidth > 0) ? (uint16_t)(saturatingSubtract(contentWidth, layout.margin) / charWidth) : 0;

        layout.bytesPerRow = 8;
        while (layout.bytesPerRow > 1 && hexViewColumns(layout.addressDigits, layout.bytesPerRow, false) > columns)
        {
            layout.bytesPerRow = (uint8_t)(layout.bytesPerRow / 2u);
        }
        layout.showAscii = hexViewColumns(layout.addressDigits, layout.bytesPerRow, true) <= columns;
    }

    // At most 255 rows, so that a page of the widest rows is counted in 16 bits
    uint16_t rows = (charHeight > 0) ? (uint16_t)(saturatingSubtract(contentHeight, layout.margin) / charHeight) : 0;
    layout.statusRow = rows >= HEX_STATUS_ROWS;
    if (layout.statusRow)
    {
        rows--;
    }
    layout.rowsPerPage = (uint8_t)((rows == 0) ? 1 : ((rows > 255) ? 255 : rows));

    return layout;
}

// What is left of `width` beside one label of a confirmation. 4 pixels go to
// the margin between the message and the label or, without a label, the edge
// of the panel. A label takes its text, the "<" or ">" beside it and 2 pixels
// on either side of the two. Each step stops at 0, so a label wider than the
// panel leaves nothing instead of wrapping.
static uint16_t widthBesideLabel(uint16_t width, uint16_t labelWidth, uint8_t glyphWidth)
{
    width = saturatingSubtract(width, 4);
    if (labelWidth == 0)
    {
        return width;
    }

    return saturatingSubtract(saturatingSubtract(width, labelWidth), (uint16_t)(glyphWidth + 4u));
}

// The region the message of a confirmation is centered in: between a label
// drawn from 2 pixels inside the left edge of a panel and one drawn up to 2
// pixels inside the right edge, 6 pixels clear of each. The label widths are
// those of their text without the marker, 0 for a label that is not shown,
// and `glyphWidth` is the width of the marker. Labels that leave no room give
// a region of no width that still starts on the panel.
ConfirmLayout confirmLayout(uint16_t panelWidth, uint16_t leftLabelWidth, uint16_t rightLabelWidth, uint8_t glyphWidth)
{
    uint16_t besideLeft = widthBesideLabel(panelWidth, leftLabelWidth, glyphWidth);

    ConfirmLayout layout;
    layout.messageX = (uint16_t)(panelWidth - besideLeft); // Never more than the panel has
    layout.messageWidth = widthBesideLabel(besideLeft, rightLabelWidth, glyphWidth);
    return layout;
}

// Luminance of an RGB565 color on a 0-255 scale. Each channel is widened to
// 8 bits and weighted with the ITU-R BT.709 factors (0.2126, 0.7152, 0.0722),
// held as ten-thousandths so that no floating point is needed.
uint8_t rgb565Luminance(uint16_t color)
{
    uint8_t r = (uint8_t)((uint16_t)(((color >> 11) & 0x1Fu) * 255u) / 31u);
    uint8_t g = (uint8_t)((uint16_t)(((color >> 5) & 0x3Fu) * 255u) / 63u);
    uint8_t b = (uint8_t)((uint16_t)((color & 0x1Fu) * 255u) / 31u);

    // At most 255 * 10000, which needs 32 bits
    uint32_t weighted = (uint32_t)2126 * r + (uint32_t)7152 * g + (uint32_t)722 * b;
    return (uint8_t)(weighted / 10000u);
}

// Whether a 1-bit panel lights the pixel for this color. The threshold is low
// on purpose: a UI is light text on a dark background, and a saturated color
// such as pure red (luminance 54) has to stay visible. Half scale would suit a
// photograph and turns red text black.
bool rgb565IsMonoForeground(uint16_t color)
{
    return rgb565Luminance(color) >= 32;
}

// Black or white text for a background: black from half luminance up, white
// below it. A 1-bit panel has no half: it lights every background from the
// threshold of rgb565IsMonoForeground() up, however dim it is in color, so
// there the text is black on exactly those and white on the rest.
uint16_t rgb565TextColorOn(uint16_t background, bool monochrome)
{
    bool light = monochrome ? rgb565IsMonoForeground(background) : (rgb565Luminance(background) >= 128);
    return light ? 0x0000 : 0xFFFF;
}

// The next step of a console page that waits to be turned. A paging mode
// listens to a timeout, to the buttons, or to both. RIGHT turns the page in
// every mode. LEFT holds a timeout, and a held timeout no longer turns the
// page; where there is no timeout, LEFT is a button like any other. `other`
// stands for every button but those two and only counts where the mode
// listens to the buttons. A mode that listens to nothing has no reason to
// wait, so a page left waiting when the mode changed is turned.
PageWaitStep pageWaitStep(bool usesTimeout, bool usesButtons, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, bool left, bool right, bool other)
{
    if (!usesTimeout && !usesButtons)
    {
        return PAGE_WAIT_TURN;
    }

    if (right || (usesButtons && other))
    {
        return PAGE_WAIT_TURN;
    }

    if (left)
    {
        if (!usesTimeout)
        {
            return PAGE_WAIT_TURN;
        }
        return paused ? PAGE_WAIT_KEEP : PAGE_WAIT_PAUSE;
    }

    if (usesTimeout && !paused && elapsedMs >= timeoutMs)
    {
        return PAGE_WAIT_TURN;
    }

    return PAGE_WAIT_KEEP;
}

// What a pin is used for, from a table of runs of pins. The first run that
// holds the pin answers. A negative pin stands for a line that is not
// connected, so it is never in use.
const char *pinUseOf(int8_t pin, const PinUse *table, uint8_t count)
{
    if (pin < 0)
    {
        return nullptr;
    }

    const uint8_t number = (uint8_t)pin;

    for (uint8_t i = 0; i < count; i++)
    {
        if (number >= table[i].first && number <= table[i].last)
        {
            return table[i].use;
        }
    }

    return nullptr;
}

// Pixels a label covers in characters `charWidth` wide; 0 for no label. A
// width that 16 bits cannot hold is the largest they can: wider than any panel
// either way, where a product that wrapped would look narrow.
static uint16_t labelWidth(const char *label, uint8_t charWidth)
{
    if (label == nullptr || charWidth == 0)
    {
        return 0;
    }

    size_t length = strlen(label);
    if (length > (size_t)(0xFFFFu / charWidth))
    {
        return 0xFFFFu;
    }
    return (uint16_t)(length * charWidth);
}

// Where one label of a row of `count` goes in a footer `panelWidth` wide. The
// labels are centered at equal distances, panelWidth / (count + 1) apart, and
// the slot of a label is then the pixels it covers. That only holds while no
// label reaches past an edge of the panel or into the label before it. When
// one would, the panel is divided into `count` equal slots instead, one per
// label in the order of the row, and a label wider than its slot is to be cut
// to it. Labels that would stand less than half a character after the label
// before them take equal slots as well, but only where every label fits its
// slot whole, so that no label is cut for the sake of the gap. A label that
// is null or empty takes part in none of these tests and keeps its place in
// the row. Every sum and difference is formed only where it stays within 0
// and `panelWidth`, so nothing depends on the width of int.
LabelSlot footerLabelSlot(const char *const *labels, uint8_t count, uint8_t index, uint16_t panelWidth, uint8_t charWidth)
{
    LabelSlot slot = {0, 0};

    if (labels == nullptr || index >= count)
    {
        return slot;
    }

    // The center of label i is distance * (i + 1), which lies on the panel
    const uint16_t distance = (uint16_t)(panelWidth / (uint16_t)(count + 1u));
    uint16_t previousEnd = 0;
    uint16_t widest = 0;
    bool tight = false;
    bool spread = true;

    for (uint8_t i = 0; i < count && spread; i++)
    {
        const uint16_t width = labelWidth(labels[i], charWidth);
        const uint16_t center = (uint16_t)(distance * (uint16_t)(i + 1u));
        const uint16_t half = (uint16_t)(width / 2u);

        if (i == index)
        {
            slot.x = (uint16_t)(center - ((half < center) ? half : center));
            slot.width = width;
        }
        if (width == 0)
        {
            continue;
        }

        // Past the left edge, into the label before it, or past the right edge
        if (half > center ||
            (uint16_t)(center - half) < previousEnd ||
            (uint16_t)(width - half) > (uint16_t)(panelWidth - center))
        {
            spread = false;
        }
        else
        {
            // Within half a character of the label before it; a label that
            // is not empty ends right of 0, so previousEnd is 0 before the first
            if (previousEnd != 0 && (uint16_t)((uint16_t)(center - half) - previousEnd) < (uint16_t)(charWidth / 2u))
            {
                tight = true;
            }
            previousEnd = (uint16_t)(center + (uint16_t)(width - half));
            if (width > widest)
            {
                widest = width;
            }
        }
    }

    // Labels that nearly touch take equal slots where each fits its own. A
    // row that stayed spread was looked at whole, so widest is its widest.
    if (spread && tight && widest <= (uint16_t)(panelWidth / count))
    {
        spread = false;
    }

    if (!spread)
    {
        slot.width = (uint16_t)(panelWidth / count);
        slot.x = (uint16_t)(slot.width * index);
    }

    return slot;
}

// Whether a page has room for a line that starts at a row: its bottom edge
// does not lie below that of the page, and a line that ends at the bottom edge
// itself fits. The test is formed without a sum, so nothing depends on the
// width of int.
static bool consoleLineFits(uint16_t y, const ConsolePage &page)
{
    return page.lineHeight <= page.height && y <= (uint16_t)(page.height - page.lineHeight);
}

// Move a console cursor to the start of the next line. The cursor is full
// when the page has no room for that line. A line top past 65535 stays there,
// so no line comes back to the top of the page by wrapping.
static void consoleNewLine(ConsoleCursor &cursor, const ConsolePage &page)
{
    cursor.x = 0;
    cursor.y = (cursor.y > (uint16_t)(0xFFFFu - page.lineHeight)) ? 0xFFFFu : (uint16_t)(cursor.y + page.lineHeight);
    cursor.full = !consoleLineFits(cursor.y, page);
}

// One character of console text. A newline moves the cursor to the start of
// the next line. A tab moves it to the next tab stop, or to the next line when
// that stop is not on this one. A printable character is shown at the cursor
// and moves it one character on; one that does not fit on its line any more
// goes to the next line first, except for the first character of a line, which
// always stays on it, so that every line takes a character however narrow the
// page is. Every other character does nothing.
//
// A full cursor stands on a line the page has no room for. A character that
// would be shown there or would move the cursor is not taken: the caller turns
// the page, which resets the cursor, and hands the character in again. That
// also holds for the printable character whose move to the next line filled
// the page, and for one that is higher than the line it stands on, which was
// given room at the height of the lines before it, and no longer fits there:
// it fills the page as well. On a fresh page every character is taken.
ConsoleCharStep consoleCharStep(ConsoleCursor &cursor, const ConsolePage &page, char c, uint16_t &x, uint16_t &y)
{
    const bool printable = isPrintableAscii((uint8_t)c);

    if (!printable && c != '\n' && c != '\t')
    {
        return CONSOLE_CHAR_SKIP;
    }

    if (cursor.full)
    {
        return CONSOLE_CHAR_TURN;
    }

    if (c == '\n')
    {
        consoleNewLine(cursor, page);
        return CONSOLE_CHAR_MOVE;
    }

    if (c == '\t')
    {
        // Characters of no width and tab stops no characters apart count as 1
        const uint16_t charWidth = (page.charWidth > 0) ? page.charWidth : 1;
        const uint8_t tabSize = (page.tabSize > 0) ? page.tabSize : 1;

        const uint16_t column = (uint16_t)(cursor.x / charWidth);
        const uint32_t stop = ((uint32_t)(column / tabSize) + 1u) * tabSize;
        const uint32_t stopX = stop * charWidth;

        if (stopX < page.width)
        {
            cursor.x = (uint16_t)stopX;
        }
        else
        {
            consoleNewLine(cursor, page);
        }
        return CONSOLE_CHAR_MOVE;
    }

    // Its right edge would lie past that of the page
    if (cursor.x > 0 && (page.charWidth > page.width || cursor.x > (uint16_t)(page.width - page.charWidth)))
    {
        consoleNewLine(cursor, page);
        if (cursor.full)
        {
            return CONSOLE_CHAR_TURN;
        }
    }

    // Its bottom edge would lie below that of the page, below the first line
    if (cursor.y > 0 && !consoleLineFits(cursor.y, page))
    {
        cursor.full = true;
        return CONSOLE_CHAR_TURN;
    }

    x = cursor.x;
    y = cursor.y;
    cursor.x = (uint16_t)(cursor.x + page.charWidth);
    return CONSOLE_CHAR_DRAW;
}

// What a console does about a full page. The page stays on the screen for as
// long as nothing needs room on it, so that its last line can be read. When a
// character does, a paging mode that listens to a timeout or to the buttons
// shows its prompt and waits; one that listens to nothing has nobody to wait
// for and turns the page.
PageFullStep pageFullStep(bool usesTimeout, bool usesButtons, bool needsRoom)
{
    if (!needsRoom)
    {
        return PAGE_FULL_KEEP;
    }

    return (usesTimeout || usesButtons) ? PAGE_FULL_WAIT : PAGE_FULL_TURN;
}

// The top of the line of console text that holds a row of pixels. The lines
// follow each other from the top of the page, lineHeight rows each, so the
// row is rounded down to that grid. The difference is formed only for a row
// below the top of the page, so it does not wrap.
uint16_t consoleLineTop(uint16_t pageTop, uint16_t lineHeight, uint16_t row)
{
    if (row <= pageTop)
    {
        return pageTop;
    }
    if (lineHeight == 0)
    {
        return row;
    }

    const uint16_t offset = (uint16_t)(row - pageTop);
    return (uint16_t)(pageTop + (uint16_t)(offset - offset % lineHeight));
}

// Where a position relative to an area lies on the panel. The position is
// compared with the size of the area before the corner of the area is added:
// a sum that does not fit 16 bits would wrap around and pass for a position
// inside the area or left of it. An area without a size holds no position.
bool areaTextPosition(uint16_t areaLeft, uint16_t areaTop, uint16_t areaWidth, uint16_t areaHeight, uint16_t &x, uint16_t &y)
{
    if (x >= areaWidth || y >= areaHeight)
    {
        return false;
    }

    x = (uint16_t)(areaLeft + x);
    y = (uint16_t)(areaTop + y);
    return true;
}

// What a directory listing has a place for, before anything is filtered out.
// A name that starts with a dot is hidden, for files and folders alike; ".."
// alone is the folder above and is not. The SD library reports no such name:
// it leaves out . and .., and a long name that starts with a dot comes as its
// 8.3 short name, which does not. A file is opened by its name, so one
// without a name is left out. A folder without one stays an entry: whoever
// lists it can then say that the listing has a gap.
bool isListedEntryName(const char *name, bool isDirectory)
{
    if (name == nullptr || name[0] == '\0')
    {
        return isDirectory;
    }

    if (name[0] == '.')
    {
        return name[1] == '.' && name[2] == '\0';
    }

    return true;
}

// Fit a path into a buffer of a size that includes the terminator
//
// A path that is too long loses its start, which three dots stand for: the end
// says where one is. What is kept starts at a slash, so that no folder shows
// in part, unless not even the last folder fits behind the dots; then the end
// of its name is kept. A slash that ends the path leads to no folder and is
// no place to start. Where the dots leave no room for a character, the end of
// the path is all there is.
void fitPathTail(const char *path, char *buffer, size_t size)
{
    if (buffer == nullptr || size == 0)
    {
        return;
    }

    if (path == nullptr)
    {
        path = "";
    }

    const size_t room = size - 1;
    const size_t length = strlen(path);

    if (length <= room)
    {
        memcpy(buffer, path, length + 1);
        return;
    }

    // The path is longer than the room, so neither difference goes below zero
    const size_t dots = (room > 3) ? 3 : 0;
    const size_t kept = room - dots;
    const char *tail = path + (length - kept);

    if (dots > 0)
    {
        const char *slash = strchr(tail, '/');
        if (slash != nullptr && slash[1] != '\0')
        {
            tail = slash;
        }
    }

    memset(buffer, '.', dots);
    strcpy(buffer + dots, tail);
}

// A copy of one of the strings of an array, for an owner that keeps it. The
// string is read where it lies, in RAM or in flash, straight into a block of
// its own size from malloc(), so a flash string needs no copy in RAM to be
// handed over. The owner frees the block. An entry without text takes no
// block and gives a null copy: a null entry, and an empty string unless
// keepEmpty is set. The result is false, with a null copy, only when there is
// text to copy and no memory for it.
bool copyStringAt(const void *strings, uint8_t index, bool inFlash, bool keepEmpty, char *&copy)
{
    const char *text = inFlash ? (const char *)((const __FlashStringHelper *const *)strings)[index]
                               : ((const char *const *)strings)[index];

    return copyText(text, inFlash, keepEmpty, copy);
}

// The release of a list of texts an owner keeps, as a menu keeps its items
// and a footer its labels: every text in it, a block from malloc() or null
// for a slot without text, and then the list, a block from malloc() as well.
// The owner resets its own pointer and count.
void freeStringList(char **list, uint8_t count)
{
    if (list != nullptr)
    {
        for (char **entry = list; count > 0; count--)
        {
            free(*entry++);
        }
    }
    free(list);
}

// A copy of a text, for an owner that keeps it: the title of a screen, the
// text of a notification, an entry of an array through copyStringAt(). The
// text is read where it lies, in RAM or in flash, straight into a block of its
// own size from malloc(), which the owner frees. No text takes no block and
// gives a null copy, and so does an empty text unless keepEmpty is set. The
// result is false, with a null copy, only when there is text to copy and no
// memory for it: the owner can then keep what it had.
bool copyText(const char *text, bool inFlash, bool keepEmpty, char *&copy)
{
    copy = nullptr;

    if (text == nullptr)
    {
        return true;
    }

    size_t length = inFlash ? strlen_P(text) : strlen(text);
    if (length == 0 && !keepEmpty)
    {
        return true;
    }

    copy = (char *)malloc(length + 1);
    if (copy == nullptr)
    {
        return false;
    }

    if (inFlash)
    {
        strcpy_P(copy, text);
    }
    else
    {
        strcpy(copy, text);
    }

    return true;
}

// What is shown of a text that has to fit a width. A text that fits is shown
// whole. One that does not is cut and ends in "...", which takes three of the
// characters the width has room for. Where it has room for exactly three, the
// dots stand alone; where it has room for fewer, nothing is shown. The text
// is compared in characters with what the width holds, which is exact for
// every length: its width in pixels can pass 16 bits.
TextFit textFit(uint16_t textLength, uint16_t availableWidth, uint8_t charWidth)
{
    if (charWidth == 0 || textLength <= availableWidth / charWidth)
    {
        return {textLength, 0};
    }

    // Not reached with a character width of 0: every text fits then
    uint16_t maxChars = availableWidth / charWidth;
    if (maxChars < 3)
    {
        return {0, 0};
    }

    return {(uint16_t)(maxChars - 3), 3};
}

// Width a value at the right of a row takes in the room it shares with a
// label at the left. Where the two do not fit side by side, the label keeps
// its own width up to half the room, so that a long value cannot push it out,
// and the value takes the rest up to its own width.
uint16_t rowValueWidth(uint16_t room, uint16_t labelWidth, uint16_t valueWidth)
{
    if ((uint32_t)labelWidth + valueWidth <= room)
    {
        return valueWidth;
    }

    const uint16_t half = (uint16_t)(room / 2);
    const uint16_t rest = (uint16_t)(room - ((labelWidth < half) ? labelWidth : half));
    return (valueWidth < rest) ? valueWidth : rest;
}

// Whether a text has a line end of CR LF at an index: the display draws no
// column for the carriage return, which belongs to the line feed
static bool isCrLf(const char *text, uint16_t index)
{
    return text[index] == '\r' && text[(uint16_t)(index + 1u)] == '\n';
}

// Take one line off a text that is wrapped to `columns`, 1 or more. The line
// starts at `start`, shows `length` characters, and the index the next line
// starts at is returned. A line feed ends the line, and so does a CR LF. A
// line that is full ends at its last space with text in front of it, and the
// spaces of that break belong to neither line; without one, the word is
// split at the last column. A line end behind such a break ends the same
// line. A carriage return without a line feed is a character like any other.
static uint16_t wrapStep(const char *text, uint16_t start, uint16_t columns, uint16_t &length)
{
    uint16_t textEnd = 0;     // Characters of the line up to the last one that is not a space
    uint16_t breakLength = 0; // What textEnd was at the last space behind text, 0 when there is none
    uint16_t breakNext = 0;   // The index behind that space

    for (uint16_t taken = 0;; taken++)
    {
        const uint16_t index = (uint16_t)(start + taken);
        const char c = text[index];

        if (c == '\0')
        {
            length = taken;
            return index;
        }

        if (c == '\n')
        {
            length = taken;
            return (uint16_t)(index + 1u);
        }

        if (isCrLf(text, index))
        {
            length = taken;
            return (uint16_t)(index + 2u);
        }

        if (taken == columns)
        {
            // The line is full and `c` is the first character without room on it
            if (c != ' ')
            {
                if (breakLength == 0)
                {
                    length = columns;
                    return index;
                }

                length = breakLength;
                return breakNext;
            }

            uint16_t next = index;
            while (text[next] == ' ')
            {
                next++;
            }

            length = textEnd;
            if (isCrLf(text, next))
            {
                return (uint16_t)(next + 2u);
            }
            return (text[next] == '\n') ? (uint16_t)(next + 1u) : next;
        }

        if (c != ' ')
        {
            textEnd = (uint16_t)(taken + 1u);
        }
        else if (textEnd != 0)
        {
            breakLength = textEnd;
            breakNext = (uint16_t)(index + 1u);
        }
    }
}

// Lines a text takes when it is wrapped to `columns`, counted up to
// `maxLines`. A line feed that ends the text starts no line. An empty text
// has no line, and without a column there is none to show it on.
uint8_t wrappedLineCount(const char *text, uint16_t columns, uint8_t maxLines)
{
    if (text == nullptr || columns == 0)
    {
        return 0;
    }

    uint8_t count = 0;
    uint16_t next = 0;
    uint16_t length = 0;

    while (count < maxLines && text[next] != '\0')
    {
        next = wrapStep(text, next, columns, length);
        count++;
    }

    return count;
}

// Line `line`, counted from 0, of a text that is wrapped to `columns` and
// shown on up to `maxLines` lines. The text is read from its start, so nothing
// is kept between two calls. When text is left behind the last line allowed,
// that line is cut as textFit() cuts a text: it shows what leaves room for
// three dots, up to its line end and without spaces at its end. A line of
// fewer than three columns has no room for dots and stays as it is wrapped. A
// line that the text does not have, or that is not allowed, shows nothing.
WrappedLine wrappedLine(const char *text, uint16_t columns, uint8_t maxLines, uint8_t line)
{
    WrappedLine result = {0, 0, 0};

    if (text == nullptr || columns == 0 || line >= maxLines)
    {
        return result;
    }

    uint16_t next = 0;
    for (uint8_t i = 0;; i++)
    {
        result.start = next;
        if (text[next] == '\0')
        {
            result.length = 0;
            return result;
        }

        next = wrapStep(text, next, columns, result.length);
        if (i == line)
        {
            break;
        }
    }

    if (line == (uint8_t)(maxLines - 1u) && text[next] != '\0' && columns >= 3)
    {
        const uint16_t room = (uint16_t)(columns - 3u);
        uint16_t length = 0;

        while (length < room)
        {
            const char c = text[(uint16_t)(result.start + length)];
            if (c == '\0' || c == '\n' || isCrLf(text, (uint16_t)(result.start + length)))
            {
                break;
            }
            length++;
        }

        while (length > 0 && text[(uint16_t)(result.start + length - 1u)] == ' ')
        {
            length--;
        }

        result.length = length;
        result.dots = 3;
    }

    return result;
}

// Share a row of `columns` between a label at its left end and one at its
// right end. Labels that fit together keep their length. Otherwise a label of
// up to half the row keeps its length and the other one has what is left; two
// longer ones have half the row each, the right one the odd column. The
// lengths are never added up: a sum past 65535 would wrap and seem to fit.
LabelPair labelPairFit(uint16_t columns, uint16_t leftLength, uint16_t rightLength)
{
    if (leftLength <= columns && rightLength <= (uint16_t)(columns - leftLength))
    {
        return {leftLength, rightLength};
    }

    const uint16_t half = (uint16_t)(columns / 2u);

    if (leftLength <= half)
    {
        return {leftLength, (uint16_t)(columns - leftLength)};
    }

    if (rightLength <= half)
    {
        return {(uint16_t)(columns - rightLength), rightLength};
    }

    return {half, (uint16_t)(columns - half)};
}

// Write the texts of a set of hints into a buffer of `size` characters, in
// the order of UIHint. `separator` stands between two of them and a
// terminator behind the last: with a space they make one line, and with a
// terminator each is a text of its own, one behind the other. In the compact
// form a hint has no space behind its key. Room is asked for the full text of
// a hint either way; the first one that has none ends the row, so that no
// hint is cut and none is shown out of its order. Returns how many were
// written.
uint8_t hintTexts(UIHintSet hints, bool compact, char separator, char *buffer, uint8_t size)
{
    if (buffer == nullptr || size == 0)
    {
        return 0;
    }

    uint8_t count = 0;
    uint8_t used = 0; // Characters written, the terminator behind the last hint aside
    const char *text = UI_HINT_TEXTS;

    buffer[0] = '\0';

    for (uint8_t hint = 0; hint < UI_HINT_COUNT; hint++)
    {
        const uint8_t length = (uint8_t)strlen_P(text);

        if (hints & uiHintBit((UIHint)hint))
        {
            // The separator before it, the hint and its terminator
            const uint8_t lead = (count > 0) ? 1 : 0;
            if ((uint16_t)((uint16_t)used + lead + length + 1u) > size)
            {
                break;
            }

            if (lead != 0)
            {
                buffer[used++] = separator;
            }

            char *written = buffer + used;
            strcpy_P(written, text);

            char *space = compact ? strchr(written, ' ') : nullptr;
            if (space != nullptr)
            {
                memmove(space, space + 1, strlen(space)); // The terminator moves up with the verb
            }

            used = (uint8_t)(used + strlen(written));
            count++;
        }

        text += length + 1u;
    }

    return count;
}

// What a screen shows for the menu button. It leads back where a back screen
// is set, and is not advertised where it leads nowhere.
UIHintSet backHint(bool hasBack)
{
    return hasBack ? uiHintBit(UI_HINT_BACK) : (UIHintSet)0;
}

// The hints of a list of items. Up and down have somewhere to go when another
// item can be selected, and the select button has something to activate when
// the selected one is enabled: `activate` is the hint that says what it does
// with it.
UIHintSet menuHints(bool hasBack, bool canMove, bool canActivate, UIHint activate)
{
    UIHintSet hints = backHint(hasBack);

    if (canMove)
    {
        hints = (UIHintSet)(hints | uiHintBit(UI_HINT_MOVE));
    }
    if (canActivate)
    {
        hints = (UIHintSet)(hints | uiHintBit(activate));
    }

    return hints;
}

// The hints of a file browser. While the card is read no button is polled.
// While the browser shows a reason that reading the card again can change
// (no card, a card it cannot use, a folder or a root the card lacks, no
// memory for the listing), and on an empty top folder, the select button
// reads the card again and no entry can be opened. Otherwise the hints are
// those of the listing, which holds the back hint already. Without a back
// screen the menu button goes to the folder above, where there is one.
UIHintSet fileBrowserHints(bool isLoading, bool canRetry, bool hasBack, UIHintSet listing, bool canGoUp)
{
    if (isLoading)
    {
        return 0;
    }

    const UIHintSet up = (!hasBack && canGoUp) ? uiHintBit(UI_HINT_UP) : 0;
    if (canRetry)
    {
        return (UIHintSet)(backHint(hasBack) | up | uiHintBit(UI_HINT_RETRY));
    }

    return (UIHintSet)(listing | up);
}

// The hints of a text viewer. The select button switches auto-paging in every
// state. Up and down are named where they have a page to turn to or, with an
// error shown, to read again; left and right where the page can move sideways.
// For a file that has no page, which up and down read again, they are named
// as that, and nothing is there to scroll.
UIHintSet textViewerHints(bool hasBack, bool canPage, bool canScroll, bool rereads)
{
    UIHintSet hints = (UIHintSet)(backHint(hasBack) | uiHintBit(UI_HINT_AUTO));

    if (rereads)
    {
        return (UIHintSet)(hints | uiHintBit(UI_HINT_REREAD));
    }
    if (canPage)
    {
        hints = (UIHintSet)(hints | uiHintBit(UI_HINT_PAGE));
    }
    if (canScroll)
    {
        hints = (UIHintSet)(hints | uiHintBit(UI_HINT_SCROLL));
    }

    return hints;
}

// The hints of a hex viewer. Its four direction buttons act in the same
// states: where there is a page other than the one shown, up and down turn to
// the one before or after it and left and right go to the first or the last;
// with an error shown, they read again. Both hints are named there, and
// neither on a file of one page that is shown. The select button is named
// where it reads the file again.
UIHintSet binaryViewerHints(bool hasBack, bool canPage, bool canRetry)
{
    UIHintSet hints = backHint(hasBack);

    if (canPage)
    {
        hints = (UIHintSet)(hints | uiHintBit(UI_HINT_PAGE) | uiHintBit(UI_HINT_ENDS));
    }
    if (canRetry)
    {
        hints = (UIHintSet)(hints | uiHintBit(UI_HINT_RETRY));
    }

    return hints;
}

// The hints of a console page that waits to be turned, from what its paging
// mode listens to, as pageWaitStep() acts on the buttons. While a timeout
// runs, LEFT holds it and RIGHT turns the page; once it is held, LEFT does
// nothing more. Where only the buttons turn the page, any of them does. A
// mode that listens to nothing has no page waiting.
UIHintSet pagingHints(bool usesTimeout, bool usesButtons, bool paused)
{
    if (usesTimeout)
    {
        return paused ? uiHintBit(UI_HINT_NEXT) : (UIHintSet)(uiHintBit(UI_HINT_PAUSE) | uiHintBit(UI_HINT_NEXT));
    }

    return usesButtons ? uiHintBit(UI_HINT_ANY) : (UIHintSet)0;
}

// Largest text size, from `largestSize` down, at which a title of
// `titleLength` characters is drawn whole in a header line of `width` pixels.
// A character is `charWidth` pixels wide at size 1. At each size the title
// has the part of the line that headerSplit() gives it beside the position in
// a list of `count` items, which keeps its own size. A title that is whole at
// no size has size 1, where the least of it is cut. A size at which a
// character is wider than 255 pixels is passed over.
uint8_t headerTextSize(uint16_t width, uint16_t titleLength, uint8_t charWidth, uint8_t largestSize, uint8_t count, uint8_t perPage, uint8_t positionCharWidth)
{
    if (charWidth == 0)
    {
        return (largestSize > 0) ? largestSize : 1;
    }

    for (uint8_t size = largestSize; size > 1; size--)
    {
        const uint16_t cell = (uint16_t)((uint16_t)charWidth * size);
        if (cell > 255)
        {
            continue;
        }

        // Compared in characters: the width of a long title does not fit 16 bits
        const HeaderSplit split = headerSplit(width, titleLength, (uint8_t)cell, count, perPage, positionCharWidth);
        if (titleLength <= (uint16_t)(split.titleWidth / cell))
        {
            return size;
        }
    }

    return 1;
}

// One of the texts of UITexts.h, where it stands in flash. They lie one behind
// the other, so the ones before it are passed over. A value that is none of
// them gives the last one.
const __FlashStringHelper *uiText(UIText text)
{
    const char *entry = UI_TEXTS;

    for (uint8_t i = 0; i < text && i < UI_TEXT_COUNT - 1; i++)
    {
        entry += strlen_P(entry) + 1u;
    }

    return (const __FlashStringHelper *)entry;
}

// What a viewer says of a file that did not open. Without a card that could
// be mounted that is what stands in the way. On a mounted card the file is
// missing, and a viewer that names no file has none to open whatever the
// card: no card is asked for it.
UIText fileOpenText(bool isNamed, bool isCardMounted)
{
    return (isNamed && !isCardMounted) ? UI_TEXT_NO_CARD : UI_TEXT_NO_FILE;
}

// What a file screen says of a card that nothing had mounted, from what
// SDCard.getStatus() answered: nothing where the question mounted the card,
// else what stands in the way. The status comes as its value, so that utils
// needs no SD library: 0 is SD_CARD_STATUS_OK, 2 SD_CARD_STATUS_CARD_ERROR
// and 3 SD_CARD_STATUS_NO_FAT_VOLUME, which SDCard.cpp pins; an empty slot,
// and a value that is none of them, is no card.
UIText cardStatusText(uint8_t status)
{
    if (status == 0)
    {
        return UI_TEXT_COUNT;
    }
    if (status == 2)
    {
        return UI_TEXT_CARD_ERROR;
    }
    return (status == 3) ? UI_TEXT_NO_FAT : UI_TEXT_NO_CARD;
}

// The name of the file a path leads to: what stands behind its last slash.
// A path without a slash is a name already. A path that ends in a slash names
// a folder and has no file name, and neither has a null path: both give an
// empty text.
const char *pathBaseName(const char *path)
{
    if (path == nullptr)
    {
        return "";
    }

    const char *slash = strrchr(path, '/');
    return (slash != nullptr) ? slash + 1 : path;
}

// Words of the status lines, kept in flash
static const char STATUS_PAGE[] PROGMEM = "Page ";
static const char STATUS_COLUMN[] PROGMEM = "  Col ";
static const char STATUS_COLUMN_COMPACT[] PROGMEM = " C";
static const char STATUS_AUTO[] PROGMEM = "  Auto";
static const char STATUS_AUTO_COMPACT[] PROGMEM = " A";
static const char STATUS_MORE_COMPACT[] PROGMEM = " >";
static const char STATUS_GAP[] PROGMEM = "  ";
static const char STATUS_OF[] PROGMEM = " of ";
static const char STATUS_EMPTY_COMPACT[] PROGMEM = "Empty";

// A status line that is put together in a buffer of `size` bytes. What does
// not fit is left out with everything behind it.
struct StatusText
{
    char *buffer;
    uint8_t size;
    uint8_t length;
    bool full;
};

// Whether the text has room for `count` more characters and its terminator;
// a text that has not is full from then on
static bool statusHasRoom(StatusText &text, size_t count)
{
    if (text.full || count >= (size_t)(text.size - text.length))
    {
        text.full = true;
    }
    return !text.full;
}

// Add a character to a status text that has room for it
static void statusAddChar(StatusText &text, char c)
{
    if (statusHasRoom(text, 1))
    {
        text.buffer[text.length++] = c;
        text.buffer[text.length] = '\0';
    }
}

// Add a word that is kept in flash
static void statusAddWord(StatusText &text, const char *word)
{
    const size_t length = strlen_P(word);
    if (statusHasRoom(text, length))
    {
        strcpy_P(text.buffer + text.length, word);
        text.length = (uint8_t)(text.length + length);
    }
}

// Add a number in base 10 or 16, with zeros in front up to `minDigits`
static void statusAddNumber(StatusText &text, uint32_t value, uint8_t base, uint8_t minDigits)
{
    char digits[10]; // 32 bits are 10 decimal digits at most
    uint8_t count = 0;

    do
    {
        digits[count++] = hexDigit((uint8_t)(value % base));
        value /= base;
    } while ((value != 0 || count < minDigits) && count < sizeof(digits));

    if (statusHasRoom(text, count))
    {
        while (count > 0)
        {
            text.buffer[text.length++] = digits[--count];
        }
        text.buffer[text.length] = '\0';
    }
}

// End a group of parts that started at `start`: when one of them did not fit,
// none of them stays, so that a line never ends inside "3/12" or a range
static void statusEndGroup(StatusText &text, uint8_t start)
{
    if (text.full)
    {
        text.length = start;
        text.buffer[start] = '\0';
    }
}

// Add "Page n/N", or "n/N" in the compact form
static void statusAddPage(StatusText &text, uint32_t page, uint32_t pages, bool compact)
{
    if (!compact)
    {
        statusAddWord(text, STATUS_PAGE);
    }
    statusAddNumber(text, page, 10, 1);
    statusAddChar(text, '/');
    statusAddNumber(text, pages, 10, 1);
    statusEndGroup(text, 0);
}

// Write the status line of a text viewer and return its length. It says
// which page of how many is shown, the first column shown when the view is
// scrolled sideways by `scrolled` columns, counted from 1, and whether the
// viewer pages by itself: "Page 3/12  Col 11  Auto". The compact form for
// narrow displays is "3/12 C11 A", and ends in " >" when a line of the page
// goes on to the right of the display, which a wider display marks on the
// line itself.
uint8_t formatTextViewerStatus(char *buffer, uint8_t size, uint32_t page, uint32_t pages, uint16_t scrolled, bool autoPaging, bool more, bool compact)
{
    if (buffer == nullptr || size == 0)
    {
        return 0;
    }

    buffer[0] = '\0';
    StatusText text = {buffer, size, 0, false};
    statusAddPage(text, page, pages, compact);

    if (scrolled > 0)
    {
        const uint8_t start = text.length;
        statusAddWord(text, compact ? STATUS_COLUMN_COMPACT : STATUS_COLUMN);
        statusAddNumber(text, (uint32_t)scrolled + 1u, 10, 1);
        statusEndGroup(text, start);
    }
    if (autoPaging)
    {
        statusAddWord(text, compact ? STATUS_AUTO_COMPACT : STATUS_AUTO);
    }
    if (more && compact)
    {
        statusAddWord(text, STATUS_MORE_COMPACT);
    }

    return text.length;
}

// Write the status line of a hex viewer and return its length. It says which
// page of how many is shown and which bytes of the file those are: the
// offsets of the first and the last of the `shown` bytes and the size of the
// file, in hex as the address column has them, with `digits` digits or more:
// "Page 3/74  0150-01F7 of 3000". The compact form for narrow displays is
// "3/74 0150-01F7/3000". A file without bytes has no page to count.
uint8_t formatHexViewerStatus(char *buffer, uint8_t size, uint32_t page, uint32_t pages, uint32_t first, uint16_t shown, uint32_t fileSize, uint8_t digits, bool compact)
{
    if (buffer == nullptr || size == 0)
    {
        return 0;
    }

    buffer[0] = '\0';
    StatusText text = {buffer, size, 0, false};

    if (fileSize == 0)
    {
        // The words of the note the viewer draws in place of the page
        statusAddWord(text, compact ? STATUS_EMPTY_COMPACT : (const char *)uiText(UI_TEXT_FILE_EMPTY));
        return text.length;
    }

    statusAddPage(text, page, pages, compact);

    if (shown > 0)
    {
        uint8_t start = text.length;
        if (compact)
        {
            statusAddChar(text, ' ');
        }
        else
        {
            statusAddWord(text, STATUS_GAP);
        }
        statusAddNumber(text, first, 16, digits);
        statusAddChar(text, '-');
        statusAddNumber(text, first + (uint32_t)(shown - 1u), 16, digits);
        statusEndGroup(text, start);

        start = text.length;
        if (compact)
        {
            statusAddChar(text, '/');
        }
        else
        {
            statusAddWord(text, STATUS_OF);
        }
        statusAddNumber(text, fileSize, 16, digits);
        statusEndGroup(text, start);
    }

    return text.length;
}

// The size the status helpers of the viewers are given: a character for each
// whole 6-pixel column behind the margin, and the terminator. A column that
// the width holds only in part is not counted, even where its 5-pixel glyph
// would show whole.
uint8_t viewerStatusSize(uint16_t width, uint16_t margin, uint8_t bufferSize)
{
    const uint16_t room = (uint16_t)(saturatingSubtract(width, margin) / UI_CHAR_WIDTH + 1u);
    return (room < bufferSize) ? (uint8_t)room : bufferSize;
}

// Columns of text whose glyph shows whole in a width behind a margin. A
// cell is 6 pixels at size 1, its glyph the first 5 of them: the last column
// needs no sixth pixel to show whole, so a size more of the width counts.
uint16_t textWholeColumns(uint16_t width, uint8_t margin, uint8_t textSize)
{
    if (textSize == 0)
    {
        return 0;
    }
    return (uint16_t)((saturatingSubtract(width, margin) + textSize) / uiCharWidth(textSize));
}

// Write a row of a hex view as three texts, one behind the other in a buffer
// of HEX_ROW_SIZE bytes, each with its terminator, so that each can be drawn
// in its color without a String on the heap. The digits of the address are at
// most 8 and the places of a row at most HEX_ROW_BYTES, which is what the
// buffer holds and what hexViewLayout() gives a row at the most. The
// characters are those of the bytes from 0x20 to 0x7E; a control byte, DEL
// and a byte above it, which the font draws as some symbol, show as '.'.
// Without a buffer nothing is written and every length is 0; without bytes
// every place is past the end.
static_assert(HEX_ROW_SIZE >= (8 + 2 + 1) + (3 * HEX_ROW_BYTES + 1) + (1 + HEX_ROW_BYTES + 1),
              "HEX_ROW_SIZE holds the address, the bytes and the characters of a row of HEX_ROW_BYTES bytes");
HexRowLengths formatHexRow(char *buffer, uint32_t address, uint8_t digits, const uint8_t *bytes, uint8_t count, uint8_t perRow, bool chars)
{
    HexRowLengths lengths = {0, 0, 0};

    if (buffer == nullptr)
    {
        return lengths;
    }
    if (bytes == nullptr)
    {
        count = 0;
    }
    if (digits > 8)
    {
        digits = 8;
    }
    if (perRow > HEX_ROW_BYTES)
    {
        perRow = HEX_ROW_BYTES;
    }
    if (count > perRow)
    {
        count = perRow;
    }

    // The address, as wide as its value needs and at least digits wide
    uint8_t width = 1;
    while (width < 8 && (address >> (4u * width)) != 0)
    {
        width++;
    }
    if (width < digits)
    {
        width = digits;
    }
    char *out = buffer;
    for (uint8_t digit = width; digit > 0; digit--)
    {
        *out++ = hexDigit((uint8_t)((address >> (4u * (digit - 1u))) & 0x0Fu));
    }
    *out++ = ':';
    *out++ = ' ';
    lengths.address = (uint8_t)(out - buffer);
    *out++ = '\0';

    char *text = out;
    for (uint8_t place = 0; place < perRow; place++)
    {
        *out++ = (place < count) ? hexDigit(bytes[place] >> 4) : '-';
        *out++ = (place < count) ? hexDigit(bytes[place] & 0x0Fu) : '-';
        *out++ = ' ';
    }
    lengths.bytes = (uint8_t)(out - text);
    *out++ = '\0';

    text = out;
    if (chars)
    {
        *out++ = ' ';
        for (uint8_t place = 0; place < perRow; place++)
        {
            const uint8_t value = (place < count) ? bytes[place] : (uint8_t)' ';
            *out++ = isPrintableAscii(value) ? (char)value : '.';
        }
    }
    lengths.chars = (uint8_t)(out - text);
    *out = '\0';

    return lengths;
}

// Write a row of a memory dump as Model1.printMemoryContents() prints it, one
// text with its terminator: "3C00: " with the address in four upper-case hex
// digits; with hex, "HH " for each of the count bytes and three spaces for each
// of the perLine places behind them, so that the bars of a short last row stand
// where the rows above have them; with hex and ascii both, " |"; with ascii, a
// character for each byte, the byte itself from 0x20 to 0x7E and '.' for any
// other, a short row unpadded; and with both a closing '|'. Without a buffer
// nothing is written and the length is 0; without bytes the row has none. A
// count above perLine is cut to perLine, so that the row stays within the
// 4 * perLine + 10 bytes the declaration promises.
uint16_t formatDumpRow(char *buffer, uint16_t address, const uint8_t *bytes, uint16_t count, uint16_t perLine, bool hex, bool ascii)
{
    if (buffer == nullptr)
    {
        return 0;
    }
    if (bytes == nullptr)
    {
        count = 0;
    }
    if (count > perLine)
    {
        count = perLine;
    }

    char *out = buffer;
    for (int8_t shift = 12; shift >= 0; shift -= 4)
    {
        *out++ = hexDigit((uint8_t)((address >> shift) & 0x0Fu));
    }
    *out++ = ':';
    *out++ = ' ';

    if (hex)
    {
        for (uint16_t place = 0; place < perLine; place++)
        {
            *out++ = (place < count) ? hexDigit(bytes[place] >> 4) : ' ';
            *out++ = (place < count) ? hexDigit(bytes[place] & 0x0Fu) : ' ';
            *out++ = ' ';
        }
    }
    if (hex && ascii)
    {
        *out++ = ' ';
        *out++ = '|';
    }
    if (ascii)
    {
        for (uint16_t place = 0; place < count; place++)
        {
            *out++ = isPrintableAscii(bytes[place]) ? (char)bytes[place] : '.';
        }
        if (hex)
        {
            *out++ = '|';
        }
    }
    *out = '\0';
    return (uint16_t)(out - buffer);
}

// Whether a page follows the page of perPage items that starts at item first.
// The items left from first on are compared with the page, not the sum of
// first and perPage with the total: a file may be as long as 4 GiB less a
// byte, and for a page that starts within perPage of that the sum wraps to a
// small number, which would have a page follow the last one.
bool pageHasNext(uint32_t first, uint16_t perPage, uint32_t total)
{
    return first < total && total - first > perPage;
}

// An input as a viewer takes it. UP_ANY and DOWN_ANY hold the diagonals of
// the stick as well as LEFT_ANY and RIGHT_ANY do, and a viewer tests up and
// down first, so a stick pushed sideways that drifts past the threshold of
// the other axis would turn the page. The diagonal is taken for the axis its
// offsets are further out on, as ContentScreen::_itemActionOf() does for a
// menu, and for neither where they are as far out on both.
uint16_t actionAlongStrongerAxis(uint16_t action, int8_t offsetX, int8_t offsetY)
{
    const uint16_t diagonals = JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT;
    const uint16_t diagonal = action & diagonals;
    if (diagonal == 0)
    {
        return action;
    }

    // Widened first: -128 has no positive twin in 8 bits
    const int16_t across = (int16_t)((offsetX < 0) ? -(int16_t)offsetX : offsetX);
    const int16_t along = (int16_t)((offsetY < 0) ? -(int16_t)offsetY : offsetY);
    uint16_t straight = 0;
    if (across > along)
    {
        straight = (diagonal & (JOYSTICK_UP_LEFT | JOYSTICK_DOWN_LEFT)) ? JOYSTICK_LEFT : JOYSTICK_RIGHT;
    }
    else if (along > across)
    {
        straight = (diagonal & (JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT)) ? JOYSTICK_UP : JOYSTICK_DOWN;
    }

    return (uint16_t)((action & (uint16_t)~diagonals) | straight);
}

// Forget what is known of a file. Page 0 starts at its first byte, which is
// the one page start an index always holds.
void textPageIndexReset(TextPageIndex &index, uint16_t linesPerPage)
{
    index.lines = 0;
    index.lineStart = 0;
    index.readEnd = 0;
    index.linesPerPage = linesPerPage;
    index.offsets[0] = 0;
    index.count = 1;
    index.shift = 0;
    index.afterCR = false;
}

// Set the lines of a page. Where a page starts depends on them, so the page
// starts of another layout are forgotten. The lines of the file do not: the
// count is kept, and page starts are noted again as pages are read.
void textPageIndexSetLayout(TextPageIndex &index, uint16_t linesPerPage)
{
    if (index.linesPerPage != linesPerPage)
    {
        index.linesPerPage = linesPerPage;
        index.offsets[0] = 0;
        index.count = 1;
        index.shift = 0;
    }
}

// Whether the count of a file can go on. A file that is as long as it was
// counted, or longer, is taken for the same file with text added at its end,
// which is how a log grows. The lines counted stand then, and the count goes
// on at the start of the last line: a line that had no line feed yet is read
// again and not counted twice. A file that is shorter is another file.
bool textPageIndexContinues(const TextPageIndex &index, uint32_t fileSize)
{
    return fileSize >= index.readEnd;
}

// Count the lines that end in a block of a file. The blocks are given in the
// order of the file, the first of a count from `lineStart`. A line feed ends
// a line, and so does a carriage return, which is how the text files of a
// TRS-80 end theirs; the byte behind it starts the next one, and where that is
// the first line of a page, the page start is noted. A line feed right behind
// a carriage return, also in the next block, belongs to the same line end: the
// next line, and a page start noted at it, start behind that line feed.
void textPageIndexCount(TextPageIndex &index, uint32_t position, const uint8_t *bytes, uint16_t length)
{
    for (uint16_t i = 0; i < length; i++)
    {
        const uint8_t byte = bytes[i];
        const uint32_t next = position + i + 1u;

        if (byte == '\n' && index.afterCR)
        {
            if (index.offsets[index.count - 1u] == next - 1u)
            {
                index.offsets[index.count - 1u] = next;
            }
            index.lineStart = next;
        }
        else if (byte == '\n' || byte == '\r')
        {
            index.lines++;
            index.lineStart = next;
            if (index.linesPerPage != 0 && index.lines % index.linesPerPage == 0)
            {
                textPageIndexNote(index, index.lines / index.linesPerPage, index.lineStart);
            }
        }
        index.afterCR = (byte == '\r');
    }

    index.readEnd = position + length;
}

// Lines of a file as far as it has been counted. Bytes behind the last line
// end are a line as well.
uint32_t textPageIndexLines(const TextPageIndex &index)
{
    return (index.readEnd > index.lineStart) ? index.lines + 1u : index.lines;
}

// Note where a page starts. The index holds the pages 0, step, 2 * step and
// so on without a gap, so the one page it takes is the one behind the last it
// holds; any other is passed over, and found again from the page before it.
// When the index is full it gives up every second page start and goes on at
// twice the step: its size stays the same for a file of any length, and the
// way from a page start it holds to any page is less than one step.
void textPageIndexNote(TextPageIndex &index, uint32_t page, uint32_t offset)
{
    if (page == 0 || page != ((uint32_t)index.count << index.shift))
    {
        return;
    }

    if (index.count == TEXT_PAGE_INDEX_SIZE)
    {
        for (uint8_t i = 1; i < TEXT_PAGE_INDEX_SIZE / 2; i++)
        {
            index.offsets[i] = index.offsets[2 * i];
        }
        index.count = TEXT_PAGE_INDEX_SIZE / 2;
        index.shift++;
    }

    index.offsets[index.count++] = offset;
}

// The nearest page at or before `page` whose start the index holds, and in
// `offset` where it starts. That is page 0 at the start of the file when
// nothing nearer is known.
uint32_t textPageIndexFind(const TextPageIndex &index, uint32_t page, uint32_t &offset)
{
    if (index.count == 0)
    {
        offset = 0;
        return 0;
    }

    uint32_t slot = page >> index.shift;
    if (slot >= index.count)
    {
        slot = (uint32_t)(index.count - 1u);
    }

    offset = index.offsets[slot];
    return slot << index.shift;
}

// Percent that `part` is of `whole`. Up to 42949672 the part is multiplied
// first, which is exact. A larger part is divided by a hundredth of the
// whole, because its product with 100 is past 32 bits; that hundredth is
// rounded down, so the result is held below 100 until the part is the whole.
uint8_t percentOf(uint32_t part, uint32_t whole)
{
    if (whole == 0)
    {
        return 0;
    }
    if (part >= whole)
    {
        return 100;
    }
    if (part <= 0xFFFFFFFFul / 100u)
    {
        return (uint8_t)((part * 100u) / whole);
    }

    const uint32_t percent = part / (whole / 100u);
    return (uint8_t)((percent > 99) ? 99 : percent);
}

// The part of a bar that a percentage fills. The product of the width and the
// percentage passes 16 bits on a bar wider than 655 pixels, so it is formed in
// 32 bits; the result is never wider than the bar.
uint16_t progressBarWidth(uint16_t width, uint8_t percent)
{
    if (percent >= 100)
    {
        return width;
    }

    return (uint16_t)((uint32_t)width * percent / 100u);
}

// The seconds left of the timeout of a console page that waits to be turned,
// as its prompt counts them. What is left is rounded up to whole seconds, so
// a wait of 5 seconds shows 5 for its first second and 1 for its last. It
// never shows 0: a prompt that is drawn when its time is up, before the page
// is turned, still says 1. The longest timeout, 65535 ms, starts at 66.
uint8_t pageWaitSeconds(uint32_t elapsedMs, uint16_t timeoutMs)
{
    if (elapsedMs >= timeoutMs)
    {
        return 1;
    }

    // The wait is shorter than the timeout here, so it has 16 bits as well
    const uint16_t left = (uint16_t)(timeoutMs - (uint16_t)elapsedMs);
    const uint8_t whole = (uint8_t)(left / 1000u);

    return (left % 1000u != 0) ? (uint8_t)(whole + 1u) : whole;
}

// Bring the count that the prompt of a waiting page shows up to date. While
// a timeout runs that is pageWaitSeconds(). A prompt without a timeout, or
// with one that LEFT has held, shows no count, which is 0 here. Returns
// whether the count changed: the prompt is drawn again for that and for
// nothing else the clock does, so once a second while it counts and not at
// all while it is held.
bool pageCountdownStep(bool usesTimeout, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, uint8_t &seconds)
{
    const uint8_t shown = (usesTimeout && !paused) ? pageWaitSeconds(elapsedMs, timeoutMs) : 0;
    if (shown == seconds)
    {
        return false;
    }

    seconds = shown;
    return true;
}

// What stands before the hints in the paging prompt, in flash
static const char PAGE_PROMPT_NEXT_IN[] PROGMEM = "Next in ";
static const char PAGE_PROMPT_PAUSED[] PROGMEM = "Paused - ";

// Write the prompt of a console page that waits to be turned into a buffer
// of PAGE_PROMPT_SIZE characters or more. The hints are those of
// pagingHints(). While a timeout runs, the count of its seconds stands
// before them, and the prompt has three forms, of which the longest that
// fits `columns` is written:
//
//   "Next in 5s - [<] Pause [>] Next"   the whole message
//   "5s [<] Pause [>] Next"             the count and the hints in full
//   "5s [<]Pause [>]Next"               the count and the hints, compact
//
// A held timeout shows "Paused - " and its hint, a mode without a timeout
// its hint alone, each in full or compact. Returns false when no form fits:
// the shortest one is in the buffer then, and the caller may have a smaller
// text to show it in. A count that has lost a digit since the wait began
// is given the room it needed with that digit, so that a prompt does not
// change its form while it counts down.
bool pagePromptText(bool usesTimeout, bool usesButtons, bool paused, uint8_t seconds, uint16_t timeoutMs, uint16_t columns, char *buffer, uint8_t size)
{
    if (buffer == nullptr || size < PAGE_PROMPT_SIZE)
    {
        if (buffer != nullptr && size > 0)
        {
            buffer[0] = '\0';
        }
        return false;
    }

    const UIHintSet hints = pagingHints(usesTimeout, usesButtons, paused);
    const bool counts = usesTimeout && !paused;
    const uint8_t lostDigit = (counts && seconds < 10 && pageWaitSeconds(0, timeoutMs) >= 10) ? 1 : 0;

    for (uint8_t form = 0; form < 3; form++)
    {
        char *end = buffer;

        if (counts)
        {
            if (form == 0)
            {
                strcpy_P(end, PAGE_PROMPT_NEXT_IN);
                end += strlen(end);
            }

            end += writeDecimal(seconds, end);
            *end++ = 's';

            if (form == 0)
            {
                *end++ = ' ';
                *end++ = '-';
            }
            *end++ = ' ';
        }
        else if (usesTimeout)
        {
            strcpy_P(end, PAGE_PROMPT_PAUSED);
            end += strlen(end);
        }

        *end = '\0';
        hintTexts(hints, form == 2, ' ', end, (uint8_t)(size - (uint8_t)(end - buffer)));

        if ((uint16_t)(strlen(buffer) + lostDigit) <= columns)
        {
            return true;
        }
    }

    return false;
}

// The progress value that shows how much of a countdown has run, in twenty
// steps: 5 as it starts, so that the bar is seen at once, 5 more for each
// twentieth of its time, and 100 for the last twentieth and from there on.
// A bar is drawn again for each step and no more often, however long the
// countdown is. One too short to have steps is full at once. Nothing is
// multiplied before it is divided, so no duration overflows.
uint8_t countdownBarValue(uint32_t elapsedMs, uint32_t durationMs)
{
    const uint32_t step = durationMs / 20u;
    if (step == 0)
    {
        return 100;
    }

    const uint32_t steps = elapsedMs / step;
    if (steps >= 19u)
    {
        return 100;
    }

    return (uint8_t)(((uint8_t)steps + 1u) * 5u);
}

// A ring of `size` slots holds `count` entries in the slots before its head,
// the slot the next entry goes to; the slot before the first is the last one.
// An entry is added in three steps: room is made, the entry is stored at the
// head, and the store is counted. The caller does the second step and skips
// the third when it fails, which leaves the ring as the first step left it.

// Make room for an entry at the head of a ring. A ring that is full gives up
// its oldest entry, the one that lies at the head, and holds one entry fewer
// from here on, whether or not another one is stored. Returns whether it did:
// the caller then releases what that slot holds.
bool ringMakeRoom(uint16_t size, uint16_t &count)
{
    if (size == 0 || count < size)
    {
        return false;
    }

    count = (uint16_t)(size - 1u);
    return true;
}

// Count the entry that was stored at the head of a ring: the head moves on
// to the next slot, and the ring holds one entry more. Called after
// ringMakeRoom(), so the ring has room for it.
void ringStored(uint16_t size, uint16_t &head, uint16_t &count)
{
    if (size == 0)
    {
        return;
    }

    head = (head >= (uint16_t)(size - 1u)) ? 0 : (uint16_t)(head + 1u);
    if (count < size)
    {
        count++;
    }
}

// Slot of an entry of a ring by its age: 0 for the oldest of its `count`
// entries, which lies `count` slots before the head. An index past the
// entries wraps around the ring like any other.
uint16_t ringSlot(uint16_t size, uint16_t head, uint16_t count, uint16_t index)
{
    if (size == 0)
    {
        return 0;
    }

    // Each step stays below 65536: a sum that could pass it is taken as a
    // distance from the end of the ring instead
    head %= size;
    const uint16_t back = (uint16_t)(count % size);
    const uint16_t first = (head >= back) ? (uint16_t)(head - back) : (uint16_t)(size - (uint16_t)(back - head));
    const uint16_t step = (uint16_t)(index % size);
    const uint16_t toEnd = (uint16_t)(size - first);
    return (step < toEnd) ? (uint16_t)(first + step) : (uint16_t)(step - toEnd);
}
