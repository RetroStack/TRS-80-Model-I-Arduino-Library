/*
 * Video.cpp - Class for accessing video memory and display operations
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "Video.h"
// captureToSD() is built only into a sketch that brings the SD library in,
// by including SDCard.h or another header that includes SD.h; without it
// the function is a stub that leaves a link error. The test comes before
// every include of SD.h: avr-gcc 7.3 skips an #include of a header that an
// earlier __has_include did not find (GCC bug 80753), and arduino-cli would
// then not add the library to the build. CONTRIBUTING.md has the rule.
#if __has_include(<SD.h>)
#include <SD.h>
#include "SDCard.h"
#endif
#include "Model1.h"
#include "utils.h"

constexpr uint8_t SPACE_CHARACTER = 0x20;

// Log that a function was given a null pointer for an argument; both names are held in flash
static void logNullArgument(ILogger *logger, const __FlashStringHelper *function, const __FlashStringHelper *argument)
{
    ILogger::logErrF(logger, F("Video: %S(): %S is null"), function, argument);
}

// Log that a function was given a length of 0 and has nothing to do
static void logZeroLength(ILogger *logger, const __FlashStringHelper *function)
{
    ILogger::logWarnF(logger, F("Video: %S(): length is 0; nothing to do"), function);
}

// The names of the coordinates x and y in the warnings of nearestInRange(), held in flash once
static const char X_NAME[] PROGMEM = "x";
static const char Y_NAME[] PROGMEM = "y";

// The value inside a range that is nearest to one outside of it, which is logged
static uint8_t nearestInRange(ILogger *logger, const __FlashStringHelper *function, const __FlashStringHelper *name, uint8_t value, uint8_t low, uint8_t high)
{
    const uint8_t nearest = (value < low) ? low : high;
    ILogger::logWarnF(logger, F("Video: %S(): %S %u is not %u to %u; set to %u"), function, name, value, low, high, nearest);
    return nearest;
}

// Constructor
Video::Video() : _logger(nullptr),
                 _cursorPositionX(0),
                 _cursorPositionY(0),
                 _autoScroll(true),
                 _scrollPending(false),
                 _hasLowerCaseMod(false),
                 _wideCharacters(false),
                 _refused(false)
{
    _viewPort.x = 0;
    _viewPort.y = 0;
    _viewPort.width = M1_VIDEO_COLS;
    _viewPort.height = M1_VIDEO_ROWS;
}

// Set the logger for debugging output
void Video::setLogger(ILogger &logger)
{
    _logger = &logger;
}

// Get the logger in use
ILogger *Video::getLogger() const
{
    return loggerInUse(_logger, Model1.getLogger());
}

// Check that the bus can be driven. `function` is the name, held in flash, of
// the function that is refused when it cannot.
bool Video::_checkMutability(const __FlashStringHelper *function)
{
    _refused = !Model1.isMutable();
    if (!_refused)
        return true;

    Model1Class::_logBusRefusal(getLogger(), F("Video"), function);
    return false;
}

// Set the active video viewport
void Video::setViewPort(ViewPort viewPort)
{
    ILogger *logger = getLogger();
    const uint8_t columns = videoColumns(_wideCharacters);

    // Validate and auto-correct viewport
    const __FlashStringHelper *function = F("setViewPort");
    if (viewPort.x >= columns)
    {
        viewPort.x = nearestInRange(logger, function, (const __FlashStringHelper *)X_NAME, viewPort.x, 0, columns - 1);
    }
    if (viewPort.y >= M1_VIDEO_ROWS)
    {
        viewPort.y = nearestInRange(logger, function, (const __FlashStringHelper *)Y_NAME, viewPort.y, 0, M1_VIDEO_ROWS - 1);
    }
    // A viewport holds at least one cell, for the cursor to be on, and ends where the screen does
    if (viewPort.width == 0 || viewPort.x + viewPort.width > columns)
    {
        viewPort.width = nearestInRange(logger, function, F("width"), viewPort.width, 1, columns - viewPort.x);
    }
    if (viewPort.height == 0 || viewPort.y + viewPort.height > M1_VIDEO_ROWS)
    {
        viewPort.height = nearestInRange(logger, function, F("height"), viewPort.height, 1, M1_VIDEO_ROWS - viewPort.y);
    }

    _viewPort = viewPort;

    // The cursor stays inside the viewport. A scroll owed to the old one is dropped.
    _cursorPositionX = clampIndex(_cursorPositionX, _viewPort.width);
    _cursorPositionY = clampIndex(_cursorPositionY, _viewPort.height);
    _scrollPending = false;
}

// Get memory address for the start of a video row
uint16_t Video::getRowAddress(uint8_t y) const
{
    return M1_VIDEO_START + ((_viewPort.y + y) * M1_VIDEO_COLS);
}

// Get memory address for a specific column in a row
uint16_t Video::getColumnAddress(uint16_t rowAddress, uint8_t x) const
{
    return rowAddress + videoColumnOffset(_viewPort.x + x, _wideCharacters);
}

// Get memory address for specific x,y coordinates
uint16_t Video::getAddress(uint8_t x, uint8_t y) const
{
    uint16_t rowAddress = getRowAddress(y);
    return getColumnAddress(rowAddress, x);
}

// Get current cursor X position
uint8_t Video::getX() const
{
    return _cursorPositionX;
}

// Set cursor X position with bounds checking
void Video::setX(uint8_t x)
{
    _setX(x, F("setX"));
}

// Set the cursor column. A column outside the viewport is clamped, and logged
// under the name of the function the sketch called.
void Video::_setX(uint8_t x, const __FlashStringHelper *function)
{
    if (x >= _viewPort.width)
    {
        _cursorPositionX = nearestInRange(getLogger(), function, (const __FlashStringHelper *)X_NAME, x, 0, _viewPort.width - 1);
    }
    else
    {
        _cursorPositionX = x;
    }
}

// Get current cursor Y position
uint8_t Video::getY() const
{
    return _cursorPositionY;
}

// Set cursor Y position with bounds checking
void Video::setY(uint8_t y)
{
    _setY(y, F("setY"));
}

// Set the cursor row. A row outside the viewport is clamped, and logged under
// the name of the function the sketch called.
void Video::_setY(uint8_t y, const __FlashStringHelper *function)
{
    // The cursor is put on a row: no scroll is owed for it
    _scrollPending = false;

    if (y >= _viewPort.height)
    {
        _cursorPositionY = nearestInRange(getLogger(), function, (const __FlashStringHelper *)Y_NAME, y, 0, _viewPort.height - 1);
    }
    else
    {
        _cursorPositionY = y;
    }
}

// Set cursor X and Y positions
void Video::setXY(uint8_t x, uint8_t y)
{
    const __FlashStringHelper *function = F("setXY");
    _setX(x, function);
    _setY(y, function);
}

// Get viewport start X coordinate
uint8_t Video::getStartX() const
{
    return _viewPort.x;
}

// Get viewport end X coordinate
uint8_t Video::getEndX() const
{
    return _viewPort.x + _viewPort.width;
}

// Get viewport start Y coordinate
uint8_t Video::getStartY() const
{
    return _viewPort.y;
}

// Get viewport end Y coordinate
uint8_t Video::getEndY() const
{
    return _viewPort.y + _viewPort.height;
}

// Get viewport width
uint8_t Video::getWidth() const
{
    return _viewPort.width;
}

// Get viewport height
uint8_t Video::getHeight() const
{
    return _viewPort.height;
}

// Get total size of viewport (width * height)
uint16_t Video::getSize() const
{
    return _viewPort.width * _viewPort.height;
}

// Convert relative X coordinate to absolute screen coordinate
uint8_t Video::getAbsoluteX(uint8_t x) const
{
    const uint16_t xCoord = (uint16_t)_viewPort.x + x;
    const uint8_t columns = videoColumns(_wideCharacters);
    return xCoord < columns ? (uint8_t)xCoord : (uint8_t)(columns - 1);
}

// Convert relative Y coordinate to absolute screen coordinate
uint8_t Video::getAbsoluteY(uint8_t y) const
{
    const uint16_t yCoord = (uint16_t)_viewPort.y + y;
    return yCoord < M1_VIDEO_ROWS ? (uint8_t)yCoord : (uint8_t)(M1_VIDEO_ROWS - 1);
}

// Clear screen with space characters
bool Video::cls()
{
    return cls(SPACE_CHARACTER);
}

// Clear screen with specified character
bool Video::cls(char character)
{
    return cls(&character, 1);
}

// Clear screen with character array
bool Video::cls(const char *characters)
{
    return _cls(characters, characters ? strlen(characters) : 0, false);
}

// Clear screen with the characters of an Arduino String object; one without
// text, as when it found no memory, is refused with a line that says so
bool Video::cls(String characters)
{
    ILogger *logger = getLogger();
    if (ILogger::isSet(logger) && characters.c_str() == nullptr)
    {
        Model1Class::_logNoStringText(logger, F("Video"), F("cls"));
        return false;
    }
    return cls(characters.c_str());
}

// Clear screen with the characters of a FlashString
bool Video::clsF(const __FlashStringHelper *characters)
{
    const char *source = (const char *)characters;
    return _cls(source, source ? strlen_P(source) : 0, true);
}

// Clear screen with character array of specified length
bool Video::cls(const char *characters, uint16_t length)
{
    return _cls(characters, length, false);
}

// Clear screen with a character array that is read from RAM or, if asked, from flash
bool Video::_cls(const char *characters, uint16_t length, bool fromFlash)
{
    const __FlashStringHelper *function = fromFlash ? F("clsF") : F("cls");

    if (!characters)
    {
        logNullArgument(getLogger(), function, F("characters"));
        return false;
    }
    if (length == 0)
    {
        logZeroLength(getLogger(), function);
        return true; // Nothing to fill with; no action taken
    }

    // Verification of access, once for the whole viewport
    if (!_checkMutability(function))
        return false;

    int i = 0;
    for (uint16_t y = 0; y < _viewPort.height; y++)
    {
        int rowAddress = getRowAddress(y);
        for (uint16_t x = 0; x < _viewPort.width; x++)
        {
            const char *source = characters + (i % length);
            char character = fromFlash ? (char)pgm_read_byte(source) : *source;
            if (!Model1.writeMemory(getColumnAddress(rowAddress, x), convertLocalCharacterToModel1(character)))
                return false;
            i++;
        }
    }
    _homeCursor();
    return true;
}

// Clear screen with a character code that is written as it is
bool Video::clsRaw(uint8_t code)
{
    // Verification of access, once for the whole viewport
    if (!_checkMutability(F("clsRaw")))
        return false;

    if (!_fillRows(0, code))
        return false;
    _homeCursor();
    return true;
}

// Write a character code, as it is, to each cell from a row of the viewport to its end
bool Video::_fillRows(uint8_t firstRow, uint8_t code)
{
    for (uint8_t y = firstRow; y < _viewPort.height; y++)
    {
        uint16_t rowAddress = getRowAddress(y);
        for (uint8_t x = 0; x < _viewPort.width; x++)
        {
            if (!Model1.writeMemory(getColumnAddress(rowAddress, x), code))
                return false;
        }
    }
    return true;
}

// Put the cursor on the first cell of the viewport, with no scroll owed
void Video::_homeCursor()
{
    _cursorPositionX = 0;
    _cursorPositionY = 0;
    _scrollPending = false;
}

// Scroll screen up by one row
bool Video::scroll()
{
    return scroll(1);
}

// Scroll screen up by specified number of rows
bool Video::scroll(uint8_t rows)
{
    if (rows == 0)
    {
        ILogger::logWarnF(getLogger(), F("Video: scroll(): rows is 0; nothing to do"));
        return true;
    }

    const __FlashStringHelper *function = F("scroll");

    // Verification of access, once for the whole viewport
    if (!_checkMutability(function))
        return false;

    // The row owed since the last cell was written comes first
    if (!_settlePendingScroll())
        return false;

    // If there are more rows than available, just cap it at the maximum number of rows
    if (rows > _viewPort.height)
    {
        rows = nearestInRange(getLogger(), function, F("rows"), rows, 1, _viewPort.height);
    }

    // Only copy if not the whole memory gets replaced with spaces anyways
    if (rows < _viewPort.height)
    {
        for (uint16_t y = rows; y < _viewPort.height; y++)
        {
            // Column by column: in the 32-character layout a column is every other cell
            uint16_t src = getRowAddress(y);
            uint16_t dst = getRowAddress(y - rows);
            for (uint8_t x = 0; x < _viewPort.width; x++)
            {
                if (!Model1.writeMemory(getColumnAddress(dst, x), Model1.readMemory(getColumnAddress(src, x))))
                    return false;
            }
        }
    }

    // Fill the bottom rows with spaces
    if (!_fillRows(_viewPort.height - rows, SPACE_CHARACTER))
        return false;

    // Move the current cursor position up by the number of scrolled rows
    if (_cursorPositionY >= rows)
    {
        _cursorPositionY -= rows;
    }
    else
    {
        _cursorPositionY = 0;
    }
    return true;
}

// Scroll the row that is owed since the last cell of the viewport was written
bool Video::_settlePendingScroll()
{
    if (!_scrollPending)
        return true;

    _scrollPending = false;
    if (!scroll(1))
    {
        _scrollPending = true;
        return false;
    }

    // The cursor waited below the last row, which is the last row now
    _cursorPositionY = _viewPort.height - 1;
    return true;
}

// Carry on after the last row, where the cursor rests at its start
bool Video::_leaveLastRow(bool scrollNow)
{
    if (!_autoScroll)
    {
        _cursorPositionY = 0; // Wrap to the top; what is on the screen stays
        return true;
    }

    // The viewport scrolls when a character needs the room
    _scrollPending = true;
    return scrollNow ? _settlePendingScroll() : true;
}

// The name of both read() forms in their log lines, held in flash once
static const char READ_NAME[] PROGMEM = "read";

// The name of the buffer argument of read() and write(), held in flash once
static const char BUFFER_NAME[] PROGMEM = "buffer";

// The cells the viewport holds from x, y to its last cell; 0, with the
// warning of read(), for a position outside it
uint16_t Video::_cellsFrom(uint8_t x, uint8_t y) const
{
    uint16_t available = 0;
    if (x < _viewPort.width && y < _viewPort.height)
    {
        available = (uint16_t)(_viewPort.height - y) * _viewPort.width - x;
    }
    if (available == 0)
    {
        ILogger::logWarnF(getLogger(), F("Video: read(): x %u, y %u is outside the viewport; nothing read"), x, y);
    }
    return available;
}

// Read count cells from x, y on, row by row. Inlined into each read(), so that
// each keeps its own copy of the cycle of Model1.readMemory().
__attribute__((always_inline)) inline void Video::_readCells(uint8_t x, uint8_t y, uint8_t *buffer, uint16_t count, bool raw)
{
    for (uint16_t i = 0; i < count; i++)
    {
        uint16_t addr = getColumnAddress(getRowAddress(y), x);
        uint8_t character = Model1.readMemory(addr);

        if (raw)
        {
            buffer[i] = character;
        }
        else
        {
            buffer[i] = convertModel1CharacterToLocal(character);
        }

        // The count was cut to the viewport, so the last row ends the read
        // and y never moves past it while there is a cell left to read
        x++;
        if (x >= _viewPort.width)
        {
            x = 0;
            y++;
        }
    }
}

// Read a block of characters from the screen
char *Video::read(uint8_t x, uint8_t y, uint16_t length, bool raw)
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)READ_NAME;

    // A length of 0 is not refused: it gives the empty string, which reads
    // nothing, without the bus. Otherwise access is verified, once for the
    // whole block.
    if (length == 0)
    {
        logZeroLength(getLogger(), function);
    }
    else if (!_checkMutability(function))
    {
        return nullptr;
    }

    // The read stops at the end of the viewport, so the length is cut to what
    // the viewport holds from here on. Uncut, length + 1 wraps to 0 at 65535,
    // and avr-libc answers malloc(0) with a block rather than a null pointer.
    // A length of 0 asks nothing of the viewport, so it is not warned about.
    if (length > 0)
    {
        const uint16_t available = _cellsFrom(x, y);
        if (length > available)
        {
            length = available;
        }
    }

    uint8_t *buffer = (uint8_t *)malloc((length + 1) * sizeof(uint8_t));
    if (!buffer)
    {
        if (ILogger::isSet(getLogger()) && canLogAllocFailure(getLogger()))
        {
            ILogger::logErrF(getLogger(), F("Video: read(): cannot allocate %u bytes"), (uint16_t)(length + 1));
        }
        return nullptr;
    }

    // The length was cut to what the viewport holds from here on, so the read
    // below fills all of it and the terminator is all that is left to set
    buffer[length] = 0;

    _readCells(x, y, buffer, length, raw);

    return (char *)buffer;
}

// Read a block of characters from the screen into a buffer of the caller
uint16_t Video::read(uint8_t x, uint8_t y, uint8_t *buffer, uint16_t length, bool raw)
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)READ_NAME;

    if (!buffer)
    {
        logNullArgument(getLogger(), function, (const __FlashStringHelper *)BUFFER_NAME);
        return 0;
    }

    // A length of 0 is not refused: it reads nothing, without the bus
    if (length == 0)
    {
        logZeroLength(getLogger(), function);
        return 0;
    }

    // Verification of access, once for the whole block
    if (!_checkMutability(function))
        return 0;

    // The read stops at the end of the viewport, so the length is cut to what
    // the viewport holds from here on
    const uint16_t available = _cellsFrom(x, y);
    if (available == 0)
    {
        return 0;
    }
    if (length > available)
    {
        length = available;
    }

    _readCells(x, y, buffer, length, raw);

    return length;
}

// The name of both write() forms in their log lines, held in flash once
static const char WRITE_NAME[] PROGMEM = "write";

// Write a single character to the screen
size_t Video::write(uint8_t ch)
{
    return _print((char)ch, false, (const __FlashStringHelper *)WRITE_NAME) ? 1 : 0;
}

// Write a block of characters to the screen
size_t Video::write(const uint8_t *buffer, size_t size)
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)WRITE_NAME;

    if (!buffer)
    {
        logNullArgument(getLogger(), function, (const __FlashStringHelper *)BUFFER_NAME);
        return 0;
    }
    if (size == 0)
    {
        return 0; // Nothing to write, as when an empty string is printed: no error and no warning
    }

    // A line ending by itself is how println() ends what it has just printed.
    // When that text was refused, and said so, the line ending is refused
    // without saying it a second time. So is every line ending while the last
    // call of this Video that needed the bus, however long ago, was refused
    // and the bus is still not mutable: a println() on its own as well. One
    // after a call that went through is refused with an error of its own.
    if (size == 2 && buffer[0] == '\r' && buffer[1] == '\n' && _refused && !Model1.isMutable())
        return 0;

    // Verification of access, once for the whole buffer
    if (!_checkMutability(function))
        return 0;

    size_t result = 0;
    for (uint16_t i = 0; i < size; i++)
    {
        if (write(buffer[i]) == 0)
            break;
        result++;
    }
    return result;
}

// The name of the print() forms in their log lines, held in flash once
static const char PRINT_NAME[] PROGMEM = "print";

// The name of the text argument of print() and printF(), held in flash once
static const char STR_NAME[] PROGMEM = "str";

// Print a single character to the screen
bool Video::print(const char character, bool raw)
{
    return _print(character, raw, (const __FlashStringHelper *)PRINT_NAME);
}

// Print a single character at the cursor: as it is if raw, else with the
// control characters acting on the cursor. `function` is the name, held in
// flash, of the function that prints it.
bool Video::_print(const char character, bool raw, const __FlashStringHelper *function)
{
    // Verification of access, before the cursor moves
    if (!_checkMutability(function))
        return false;

    // Raw output puts every byte into video memory. Otherwise the control
    // characters act on the cursor.
    if (!raw)
    {
        if (character == '\0' || character == '\r')
        {
            return true; // Do nothing
        }
        if (character == '\t')
        {
            // Spaces up to the next tab stop, or to the end of the row where that comes first
            uint8_t len = tabSpaces(_cursorPositionX, _viewPort.width);
            for (uint8_t i = 0; i < len; i++)
            {
                if (!_print(' ', false, function))
                    return false;
            }
            return true;
        }
    }

    // A scroll is owed since the last cell was written: this character needs the room now
    if (!_settlePendingScroll())
        return false;

    if (!raw && character == '\n')
    {
        _cursorPositionX = 0;
        if (nextCursorRow(_cursorPositionY, _viewPort.height))
            return true;
        return _leaveLastRow(true);
    }

    uint16_t address = getAddress(_cursorPositionX, _cursorPositionY);
    uint8_t data = character;
    if (!raw)
    {
        data = convertLocalCharacterToModel1(character);
    }
    if (!Model1.writeMemory(address, data))
        return false;

    // After the last cell the viewport is full, and stays as it is until the
    // next character arrives
    if (advanceCursor(_cursorPositionX, _cursorPositionY, _viewPort.width, _viewPort.height))
        return true;
    return _leaveLastRow(false);
}

// Put the cursor for the output of a call at a position. The bus is checked
// first, so that a refused call leaves the cursor where it was. `function` is
// the name, held in flash, of the call.
bool Video::_placeCursor(uint8_t x, uint8_t y, const __FlashStringHelper *function)
{
    if (!_checkMutability(function))
        return false;

    _setX(x, function);
    _setY(y, function);
    return true;
}

// Print a string to the screen at a position
bool Video::print(uint8_t x, uint8_t y, const char *str)
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)PRINT_NAME;

    if (!str)
    {
        logNullArgument(getLogger(), function, (const __FlashStringHelper *)STR_NAME);
        return false;
    }
    uint16_t length = strlen(str);

    if (!_placeCursor(x, y, function))
        return false;

    return write((const uint8_t *)str, length) == length;
}

// Print an Arduino String object to the screen; one without text, as when
// it found no memory, is refused with a line that says so
bool Video::print(uint8_t x, uint8_t y, String str)
{
    ILogger *logger = getLogger();
    if (ILogger::isSet(logger) && str.c_str() == nullptr)
    {
        Model1Class::_logNoStringText(logger, F("Video"), (const __FlashStringHelper *)PRINT_NAME);
        return false;
    }
    return print(x, y, str.c_str());
}

// Print a FlashString to the screen, read from flash as it is written
bool Video::printF(uint8_t x, uint8_t y, const __FlashStringHelper *str)
{
    const __FlashStringHelper *function = F("printF");

    if (!str)
    {
        logNullArgument(getLogger(), function, (const __FlashStringHelper *)STR_NAME);
        return false;
    }

    if (!_placeCursor(x, y, function))
        return false;

    const char *source = (const char *)str;
    for (char character = pgm_read_byte(source); character != '\0'; character = pgm_read_byte(++source))
    {
        if (!_print(character, false, function))
            return false;
    }
    return true;
}

// Print a block of characters to the screen
bool Video::print(uint8_t x, uint8_t y, const char *str, uint16_t length)
{
    const __FlashStringHelper *function = (const __FlashStringHelper *)PRINT_NAME;

    if (!str)
    {
        logNullArgument(getLogger(), function, (const __FlashStringHelper *)STR_NAME);
        return false;
    }
    if (length == 0)
    {
        logZeroLength(getLogger(), function);
        return true; // Nothing to print; no action taken
    }

    if (!_placeCursor(x, y, function))
        return false;

    return write((const uint8_t *)str, length) == length;
}

// Write a block of character codes to the screen as they are
bool Video::writeRaw(uint8_t x, uint8_t y, const uint8_t *data, uint16_t length)
{
    const __FlashStringHelper *function = F("writeRaw");

    if (!data)
    {
        logNullArgument(getLogger(), function, F("data"));
        return false;
    }
    if (length == 0)
    {
        logZeroLength(getLogger(), function);
        return true; // Nothing to write; no action taken
    }

    if (!_placeCursor(x, y, function))
        return false;

    for (uint16_t i = 0; i < length; i++)
    {
        if (!_print(data[i], true, function))
            return false;
    }
    return true;
}

// Set auto scroll mode
void Video::setAutoScroll(bool autoScroll)
{
    _autoScroll = autoScroll;

    // A scroll owed since the last cell was written is not made once scrolling
    // is off: the cursor wraps to the top, as it does from that cell without it
    if (!_autoScroll && _scrollPending)
    {
        _scrollPending = false;
        _cursorPositionY = 0;
    }
}

// Set lower case mode
void Video::setLowerCaseMod(bool hasLowerCaseMod)
{
    _hasLowerCaseMod = hasLowerCaseMod;
}

// Check if auto scroll mode is on
bool Video::isAutoScroll() const
{
    return _autoScroll;
}

// Check if lower case mode is on
bool Video::hasLowerCaseMod() const
{
    return _hasLowerCaseMod;
}

// Lay text out for the 32-character mode or for 64 columns
void Video::set32CharacterLayout(bool enabled)
{
    if (enabled == _wideCharacters)
        return;

    _wideCharacters = enabled;

    // A viewport counts the columns of its layout. That of the other layout
    // gives way to the whole screen, which also brings the cursor inside.
    ViewPort wholeScreen = {0, 0, videoColumns(_wideCharacters), M1_VIDEO_ROWS};
    setViewPort(wholeScreen);
}

// Check if text is laid out for the 32-character mode
bool Video::is32CharacterLayout() const
{
    return _wideCharacters;
}

#if __has_include(<SD.h>)
// Capture current viewport to SD card file
bool Video::captureToSD(const char *filename, bool useLocalCharacterSet)
{
    ILogger *logger = getLogger();
    const __FlashStringHelper *function = F("captureToSD");

    // The start of the other lines, held in flash once
    const __FlashStringHelper *prefix = F("Video: captureToSD(): ");

    if (!filename)
    {
        logNullArgument(logger, function, F("filename"));
        return false;
    }

    // SDCard opens no file for "" and mounts no card, which would be logged
    // as a card that cannot be mounted
    if (filename[0] == '\0')
    {
        ILogger::logErrF(logger, F("%Sfilename is empty"), prefix);
        return false;
    }

    // Verification of access, before anything on the card is touched
    if (!_checkMutability(function))
        return false;

    // Check if file already exists, before opening it for writing creates it.
    // The card is mounted on first use.
    File existingFile = SDCard.open(filename, FILE_READ);
    bool fileExists = existingFile;
    existingFile.close();
    if (!SDCard.isMounted())
    {
        // The card is asked why. With an empty slot that takes as long again
        // as the mount that failed. A card that answers is mounted once more
        // by that question, after the block the SD library keeps was emptied:
        // when that works the capture goes on, as SDCardLogger::begin() does,
        // and the file is looked for on that mount.
        const SDCardStatus status = SDCard.getStatus();
        if (status != SD_CARD_STATUS_OK)
        {
            ILogger::logErrF(logger, F("%Scannot mount the SD card (%S)"), prefix, SDCard.getStatusText(status));
            return false;
        }
        fileExists = SD.exists(filename);
    }

    // Open file for writing. The card has just answered, so this goes straight
    // to the SD library.
    File videoFile = SD.open(filename, FILE_WRITE);
    if (!videoFile)
    {
        ILogger::logErrF(logger, F("%Scannot open %s%S"), prefix, filename, SDCardClass::FOR_WRITING_HINT);
        return false;
    }

    ILogger::logDebugF(logger, F("%Sviewport to %s"), prefix, filename);

    // Every write is checked: a card that is full or was pulled writes nothing
    bool written = true;

    // If file existed before, add an empty line separator
    if (fileExists)
    {
        written = videoFile.println() > 0;
    }

    // Capture the viewport area
    for (uint8_t row = 0; written && row < _viewPort.height; row++)
    {
        for (uint8_t col = 0; written && col < _viewPort.width; col++)
        {
            uint16_t address = getAddress(col, row);
            uint8_t character = Model1.readMemory(address);

            if (useLocalCharacterSet)
            {
                character = convertModel1CharacterToLocal(character);
            }

            written = videoFile.write(character) == 1;
        }
        if (written)
        {
            written = videoFile.println() > 0; // Add newline at end of each row
        }
    }

    videoFile.close();

    if (!written)
    {
        ILogger::logErrF(logger, F("%Swrite to %s failed"), prefix, filename);
        return false;
    }

    ILogger::logInfoF(logger, F("%Sviewport written to %s"), prefix, filename);

    return true;
}
#else
// Declared here and defined nowhere: a sketch that calls an SD function
// without the SD library in its build fails to link, and the error names
// this function, which says what the sketch lacks
void sketch_needs_include_SDCard_h_for_the_SD_card();

// Without the SD library in the build: a call leaves the link error
bool Video::captureToSD(const char *, bool)
{
    sketch_needs_include_SDCard_h_for_the_SD_card();
    return false;
}
#endif

// Capture current viewport to SD card file named by an Arduino String object;
// one without text, as when it found no memory, is refused with a line that
// says so
bool Video::captureToSD(String filename, bool useLocalCharacterSet)
{
    ILogger *logger = getLogger();
    if (ILogger::isSet(logger) && filename.c_str() == nullptr)
    {
        Model1Class::_logNoStringText(logger, F("Video"), F("captureToSD"));
        return false;
    }
    return captureToSD(filename.c_str(), useLocalCharacterSet);
}

// Capture current viewport to SD card file named by a FlashString
bool Video::captureToSDF(const __FlashStringHelper *filename, bool useLocalCharacterSet)
{
    // The SD library takes the name from RAM. A null name is refused by the
    // C-string form; one that cannot be copied, for want of heap, here.
    FlashBuffer name(filename);
    if (filename && !name.valid())
    {
        ILogger *logger = getLogger();
        if (ILogger::isSet(logger) && canLogAllocFailure(logger))
        {
            ILogger::logErrF(logger, F("Video: captureToSDF(): cannot copy the file name"));
        }
        return false;
    }
    return captureToSD(name.c_str(), useLocalCharacterSet);
}

// Convert a character from Model 1 to local representation
char Video::convertModel1CharacterToLocal(char character) const
{
    return videoCharacterToLocal((uint8_t)character);
}

// Convert a character from local representation to Model 1
char Video::convertLocalCharacterToModel1(char character) const
{
    character &= 0x7F; // Clear the high bit - No graphics support

    if (!_hasLowerCaseMod && character >= 96)
    {
        character -= 32; // Shift to upper-case
    }

    return character;
}
