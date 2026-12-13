/*
 * LoggerScreen.cpp - Screen implementation for logger display
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the Adafruit GFX Library in, by
// including M1Shield.h, a screen header other than Screen.h or a display
// provider. The test comes before every include: avr-gcc 7.3 skips an
// #include of a header that an earlier __has_include did not find (GCC bug
// 80753), and arduino-cli would then not add the library to the build.
// CONTRIBUTING.md has the rule.
#if __has_include(<Adafruit_GFX.h>)

#include "LoggerScreen.h"
#include "utils.h"
#include <Arduino.h>
#include <new>

namespace
{
    // Collects the text of a log line, so that it reaches the console in few
    // writes: each write updates the display
    class LineWriter
    {
    private:
        static const uint8_t SIZE = 32; // Characters collected for one write

        ConsoleScreen &_console; // Console written to
        char _text[SIZE];        // Characters that are not written yet
        uint8_t _length;         // Number of characters in _text

    public:
        explicit LineWriter(ConsoleScreen &console) : _console(console), _length(0) {} // Writer for a console, with nothing collected

        // Write what is collected, in the text color that is set at this moment
        void flush()
        {
            if (_length > 0)
            {
                _console.write((const uint8_t *)_text, _length);
                _length = 0;
            }
        }

        // Collect one character, repeated if asked
        void put(char c, uint8_t count = 1)
        {
            for (uint8_t i = 0; i < count; i++)
            {
                if (_length == SIZE)
                {
                    flush();
                }
                _text[_length++] = c;
            }
        }

        // Collect the first characters of a text
        void put(const char *text, uint16_t length)
        {
            for (uint16_t i = 0; i < length; i++)
            {
                put(text[i]);
            }
        }

        // Collect the first characters of a text that is held in flash
        void putFlash(const char *text, uint8_t length)
        {
            for (uint8_t i = 0; i < length; i++)
            {
                put((char)pgm_read_byte(text + i));
            }
        }

        // Collect a time span as formatElapsedTime() writes it
        void putElapsedTime(uint32_t milliseconds)
        {
            if (_length + ELAPSED_TIME_SIZE > SIZE)
            {
                flush();
            }
            formatElapsedTime(milliseconds, _text + _length);
            _length += ELAPSED_TIME_SIZE - 1;
        }
    };
}

// The ILogger that asLogger() hands out
//
// It outlives its screen: whoever was given the pointer may keep it for
// longer than the screen lives. A screen that is destroyed detaches it, and
// from then on it takes every call and does nothing, until attachLogger()
// of another screen points it there. Muted, or for a line
// below its minimum level, it passes nothing on to the screen: such a line
// is neither drawn nor buffered.
//
// Every line, from a format in RAM or in flash, is formatted once, by the
// formatter of ILogger, and only when the screen shows or keeps it.
class LoggerScreen::LoggerAdapter : public ILogger
{
private:
    LoggerScreen *_parent; // Screen logged to, nullptr once that screen is gone

protected:
    // Format a line and log it to the screen, unless the adapter is detached
    // or the screen neither shows nor keeps the line. ILogger::_format() then
    // drops a null format and a line of a level that is not logged.
    void _format(Level level, const char *fmt, va_list args, bool inFlash) override
    {
        if (_parent != nullptr && _parent->_takesLines())
        {
            ILogger::_format(level, fmt, args, inFlash);
        }
    }

    // Log a formatted message to the screen as it is
    void _logFormatted(Level level, const char *message) override
    {
        if (_parent != nullptr && _accepts(level))
        {
            _parent->_logLine(level, message);
        }
    }

public:
    explicit LoggerAdapter(LoggerScreen *parent) : _parent(parent) {} // Adapter that logs to a screen
    ~LoggerAdapter() override = default;

    // The level prefixes of the logger family, for the screen that draws them
    using ILogger::_levelPrefix;
    using ILogger::LEVEL_PREFIX_SIZE;

    // Forget the screen
    void detach()
    {
        _parent = nullptr;
    }

    // Log to another screen from now on
    void attach(LoggerScreen *parent)
    {
        _parent = parent;
    }

    // Log informational messages
    void info(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _format(LOGGER_LEVEL_INFO, fmt, args, false);
        va_end(args);
    }

    // Log warning messages
    void warn(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _format(LOGGER_LEVEL_WARN, fmt, args, false);
        va_end(args);
    }

    // Log error messages
    void err(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _format(LOGGER_LEVEL_ERROR, fmt, args, false);
        va_end(args);
    }

    // Log debug messages
    void debug(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _format(LOGGER_LEVEL_DEBUG, fmt, args, false);
        va_end(args);
    }

    using ILogger::debug;
    using ILogger::err;
    using ILogger::info;
    using ILogger::warn;

    // Write a raw byte to the screen, unless the adapter is detached or muted
    size_t write(uint8_t ch) override
    {
        return (_parent != nullptr && !isMuted()) ? _parent->write(ch) : 0;
    }

    // Write raw bytes to the screen, unless the adapter is detached or muted
    size_t write(const uint8_t *buffer, size_t size) override
    {
        return (_parent != nullptr && !isMuted()) ? _parent->write(buffer, size) : 0;
    }

    // Keep the other forms of write() of ILogger beside the two overrides above
    using ILogger::write;
};

// The adapter of a destroyed screen that attachLogger() can hand to another,
// nullptr when none waits. It is one: the first adapter detached while the
// slot is free. AVR has no RTTI, so attachLogger() knows an adapter by this
// pointer alone.
static ILogger *spareAdapter = nullptr;

// Constructor with the title "Logger", which is held in flash
LoggerScreen::LoggerScreen() : LoggerScreen(F("Logger"))
{
}

// Constructor with title
// The display size is not known at construction time: for a LoggerScreen
// created before M1Shield.begin() no target is registered yet and
// getScreenHeight() reads 0.
// Without a choice of the sketch, isTimestampEnabled() works the size-based
// default out each time a line is drawn.
LoggerScreen::LoggerScreen(const char *title) : ConsoleScreen(),
                                                _showTimestamps(true),
                                                _timestampsExplicit(false), // Without a choice of the sketch, the size of the display decides
                                                _useColorCoding(true),
                                                _replaying(false),
                                                _startTime(millis()),
                                                _logBuffer(nullptr),        // No buffer until one is asked for
                                                _bufferSize(0),
                                                _bufferHead(0),
                                                _bufferCount(0),
                                                _loggerAdapter(nullptr)
{
    // Set the screen title
    setTitle(title);

    // Set up console appearance for logging
    setTextColor(UI_COLOR_LOG_INFO_FG);
    setBackgroundColor(UI_COLOR_TEXT_BG); // Black background
    setTextSize(1);                       // Small text for more lines

    // A full page is cleared and written on at once, so that a log call
    // never waits for a page to be turned
    setPagingMode(PAGING_AUTO_CLEAR);
}

// Constructor with title from Arduino String object. A String without text,
// as one that found no memory, leaves the screen without a title, as nullptr
// does, and is logged as setTitle() logs one, while the stack has room for
// the line. The logger is the one the screen took from M1Shield.
LoggerScreen::LoggerScreen(String title) : LoggerScreen(title.c_str())
{
    if (title.c_str() == nullptr && ILogger::isSet(getLogger()))
    {
        _logAllocFailure(F("LoggerScreen[%s]: LoggerScreen(): a String argument has no text, as when it found no memory"));
    }
}

// Constructor with title from FlashString
LoggerScreen::LoggerScreen(const __FlashStringHelper *title) : LoggerScreen((const char *)nullptr)
{
    setTitleF(title);
}

// Constructor for a title of nullptr, which the forms that take a C string
// and a FlashString would both take: no title, as a null title
LoggerScreen::LoggerScreen(decltype(nullptr)) : LoggerScreen((const char *)nullptr)
{
}

// Destructor
LoggerScreen::~LoggerScreen()
{
    // The adapter is not deleted: whoever holds the pointer may still call it.
    // It waits for attachLogger() of another screen while the slot is free.
    if (_loggerAdapter != nullptr)
    {
        _loggerAdapter->detach();
        if (spareAdapter == nullptr)
        {
            spareAdapter = _loggerAdapter;
        }
    }

    // Clean up dynamically allocated messages
    clearLogBuffer();
    delete[] _logBuffer;

    // Base class handles cleanup
}

// Get the logger adapter interface
//
// The adapter is created when it is first asked for. nullptr when there is
// no memory for it.
ILogger *LoggerScreen::asLogger()
{
    if (_loggerAdapter == nullptr)
    {
        _loggerAdapter = new (std::nothrow) LoggerAdapter(this);
        if (_loggerAdapter == nullptr)
        {
            _logAllocFailure(F("LoggerScreen[%s]: asLogger(): cannot allocate the adapter; it returns nullptr"));
        }
    }

    return _loggerAdapter;
}

// Take over the adapter of a screen that is gone
//
// The adapter is the one that waits in the slot: the adapter of a destroyed
// screen. It logs to this screen from then on, with its mute and minimum
// level as they were, and asLogger() returns it. The adapter this screen has
// is taken as well. Anything else is refused: nullptr, any other logger, an
// adapter detached while another one waited, and any adapter when this
// screen has one of its own. Each refusal but that of nullptr, which a
// failed asLogger() gives and has logged, is an error line that says what to
// do.
bool LoggerScreen::attachLogger(ILogger *adapter)
{
    if (adapter == nullptr)
    {
        return false;
    }
    if (adapter == _loggerAdapter)
    {
        return true;
    }
    if (_loggerAdapter != nullptr || adapter != spareAdapter)
    {
        ILogger::logErrF(getLogger(), F("LoggerScreen[%s]: attachLogger(): %S"), _logName(),
                         (_loggerAdapter != nullptr) ? F("this screen has its own adapter; call it before asLogger()")
                                                     : F("that is not the adapter that waits; call it once setScreen() has deleted its screen"));
        return false;
    }

    spareAdapter = nullptr;
    _loggerAdapter = static_cast<LoggerAdapter *>(adapter);
    _loggerAdapter->attach(this);
    return true;
}

// Override open to replay buffered entries
bool LoggerScreen::open()
{
    // Call parent implementation first
    if (!ConsoleScreen::open())
    {
        return false;
    }

    // Replay buffered entries if there are any; a count above 0 comes only
    // with a buffer
    if (_bufferCount > 0)
    {
        _replayBuffer();
    }

    return true;
}

// Set whether to show timestamps in log messages
void LoggerScreen::setTimestampEnabled(bool enabled)
{
    _showTimestamps = enabled;
    _timestampsExplicit = true; // An explicit choice outranks the size default
}

// Check whether timestamps are enabled
//
// The choice made with setTimestampEnabled() counts. Without one, timestamps
// are on unless the display is small, where they leave the message little of
// a row. That is worked out on every call, because the display is not known
// before the screen is opened.
bool LoggerScreen::isTimestampEnabled() const
{
    return _timestampsExplicit ? _showTimestamps : !isSmallDisplay();
}

// Set whether to show color coding in log messages
void LoggerScreen::setColorCodingEnabled(bool enabled)
{
    _useColorCoding = enabled;
}

// Check whether color coding is enabled
bool LoggerScreen::isColorCodingEnabled() const
{
    return _useColorCoding;
}

// Reset the timestamp
void LoggerScreen::resetTimestamp()
{
    _startTime = millis();
}

// Set the size of the rotational log buffer
void LoggerScreen::setLogBufferSize(uint16_t size)
{
    // Clean up existing buffer and all message strings
    clearLogBuffer();
    delete[] _logBuffer;

    _logBuffer = nullptr;
    _bufferSize = 0;

    // Create new buffer if size > 0. The entries are one block, as the page
    // of a viewer is: it is allocated only where the heap has room for it and
    // the headroom beside it. The bytes are counted in 32 bits, as the size
    // of the block wraps a 16-bit size_t for a large size.
    if (size > 0)
    {
        const unsigned long bytes = (unsigned long)size * sizeof(LogEntry);
        if (bytes <= (size_t)-1 && heapHasRoom((size_t)bytes))
        {
            _logBuffer = new (std::nothrow) LogEntry[size];
        }
        if (!_logBuffer)
        {
            _logAllocFailure(F("LoggerScreen[%s]: setLogBufferSize(): cannot allocate a buffer of size %u; no line is kept"), size);
        }
        else
        {
            _bufferSize = size;
            // Initialize all message pointers to nullptr; the rest of a slot
            // is written with its message
            for (uint16_t i = 0; i < size; i++)
            {
                _logBuffer[i].message = nullptr;
            }
        }
    }
}

// Get current buffer size
uint16_t LoggerScreen::getLogBufferSize() const
{
    return _bufferSize;
}

// Clear all entries from the log buffer
void LoggerScreen::clearLogBuffer()
{
    if (_logBuffer)
    {
        // Free all dynamically allocated message strings
        for (uint16_t i = 0; i < _bufferSize; i++)
        {
            free(_logBuffer[i].message);
            _logBuffer[i].message = nullptr;
        }
    }

    _bufferHead = 0;
    _bufferCount = 0;
}

// Get number of entries currently in buffer
uint16_t LoggerScreen::getLogBufferCount() const
{
    return _bufferCount;
}

// Draw the buffered entries again
//
// Only an open screen with entries in its buffer draws: the page is cleared
// and the newest entries that fit it are replayed as open() does, with the
// timestamp, color and text size settings as they are now. That brings the
// lines back after refresh(), which leaves the console empty. Not from inside
// a render pass: each line is drawn in passes of its own.
void LoggerScreen::replayLogBuffer()
{
    if (!isActive() || _logBuffer == nullptr || _bufferCount == 0)
    {
        return;
    }

    cls();
    _replayBuffer();
}

// The format the String forms log their text with, held in flash once
static const char STRING_FORMAT[] PROGMEM = "%s";

// Log a String as an info message
void LoggerScreen::info(String message)
{
    // A String that could not be allocated has no text: an empty message
    const char *text = message.c_str();
    infoF((const __FlashStringHelper *)STRING_FORMAT, (text != nullptr) ? text : "");
}

// Log a flash-held format string as an info message
void LoggerScreen::infoF(const __FlashStringHelper *fmt, ...)
{
    if (fmt == nullptr)
        return;

    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_INFO, (const char *)fmt, args, true);
    va_end(args);
}

// Log a String as a warn message
void LoggerScreen::warn(String message)
{
    // A String that could not be allocated has no text: an empty message
    const char *text = message.c_str();
    warnF((const __FlashStringHelper *)STRING_FORMAT, (text != nullptr) ? text : "");
}

// Log a flash-held format string as a warn message
void LoggerScreen::warnF(const __FlashStringHelper *fmt, ...)
{
    if (fmt == nullptr)
        return;

    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_WARN, (const char *)fmt, args, true);
    va_end(args);
}

// Log a String as an err message
void LoggerScreen::err(String message)
{
    // A String that could not be allocated has no text: an empty message
    const char *text = message.c_str();
    errF((const __FlashStringHelper *)STRING_FORMAT, (text != nullptr) ? text : "");
}

// Log a flash-held format string as an err message
void LoggerScreen::errF(const __FlashStringHelper *fmt, ...)
{
    if (fmt == nullptr)
        return;

    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_ERROR, (const char *)fmt, args, true);
    va_end(args);
}

// Log a String as a debug message
void LoggerScreen::debug(String message)
{
    // A String that could not be allocated has no text: an empty message
    const char *text = message.c_str();
    debugF((const __FlashStringHelper *)STRING_FORMAT, (text != nullptr) ? text : "");
}

// Log a flash-held format string as a debug message
void LoggerScreen::debugF(const __FlashStringHelper *fmt, ...)
{
    if (fmt == nullptr)
        return;

    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_DEBUG, (const char *)fmt, args, true);
    va_end(args);
}

// Log informational messages
void LoggerScreen::info(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_INFO, fmt, args);
    va_end(args);
}

// Log warning messages
void LoggerScreen::warn(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_WARN, fmt, args);
    va_end(args);
}

// Log error messages
void LoggerScreen::err(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_ERROR, fmt, args);
    va_end(args);
}

// Log debug messages
void LoggerScreen::debug(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _logMessage(ILogger::LOGGER_LEVEL_DEBUG, fmt, args);
    va_end(args);
}

// Color of the lines of a level on a console background: the light set on a
// dark background, and the dark set on a light one, from half luminance up. A
// level out of range has the color of info, as it has its label.
uint16_t LoggerScreen::_levelColor(ILogger::Level level, uint16_t background)
{
    // In the order of ILogger::Level: on a dark background, then on a light one
    static const uint16_t COLORS[8] PROGMEM = {UI_COLOR_LOG_DEBUG_FG, UI_COLOR_LOG_INFO_FG, UI_COLOR_LOG_WARN_FG, UI_COLOR_LOG_ERROR_FG,
                                               UI_COLOR_LOG_DEBUG_ON_LIGHT_FG, UI_COLOR_LOG_INFO_ON_LIGHT_FG, UI_COLOR_LOG_WARN_ON_LIGHT_FG, UI_COLOR_LOG_ERROR_FG};

    const uint8_t index = (uint8_t)((rgb565Luminance(background) >= 128 ? 4 : 0) + (level > ILogger::LOGGER_LEVEL_ERROR ? ILogger::LOGGER_LEVEL_INFO : level));
    return pgm_read_word(&COLORS[index]);
}

// Characters a row of the console takes
uint16_t LoggerScreen::_getColumns() const
{
    return _getContentWidth() / uiCharWidth(isSmallDisplay() ? 1 : getTextSize());
}

// Characters in front of the message of a line: the time and a space where
// timestamps are shown, and the level in brackets and a space
uint8_t LoggerScreen::_getPrefixLength() const
{
    return (uint8_t)((isTimestampEnabled() ? ELAPSED_TIME_SIZE : 0) + _getLabelLength() + 3);
}

// Characters of the level that a line shows in brackets: its first letter on
// a small display, else its label without the brackets and the space
uint8_t LoggerScreen::_getLabelLength() const
{
    return isSmallDisplay() ? 1 : LoggerAdapter::LEVEL_PREFIX_SIZE - 4;
}

// Log a line of one of the level methods of this screen
//
// The message is formatted once, by vsnprintf_P when the format string is
// held in flash. The adapter of asLogger() is an ILogger and formats its
// lines through ILogger::_format().
void LoggerScreen::_logMessage(ILogger::Level level, const char *fmt, va_list args, bool flashFormat)
{
    // A null format logs nothing, and a line that is neither shown nor kept
    // is not formatted
    if (fmt == nullptr || !_takesLines())
        return;

    char message[ILogger::LOG_MESSAGE_SIZE];
    (flashFormat ? vsnprintf_P : vsnprintf)(message, sizeof(message), fmt, args);

    _logLine(level, message);
}

// Whether a line logged now is shown or kept: the screen is open, or it has a
// buffer that keeps the line for when it opens. Any other line is lost, so it
// is not formatted.
bool LoggerScreen::_takesLines() const
{
    return isActive() || _logBuffer != nullptr;
}

// Log a message that is formatted already
//
// It is kept and printed without timestamp and level: those are put in front
// of it when the line is drawn.
void LoggerScreen::_logLine(ILogger::Level level, const char *message)
{
    const unsigned long elapsed = millis() - _startTime;

    // Add to buffer regardless of whether screen is active, except while the
    // buffer is replayed: a line kept then could free the message being drawn
    // and shift the entries under the replay
    if (!_replaying)
    {
        _addToBuffer(level, elapsed, message);
    }

    // Display the log line if screen is active
    if (isActive())
    {
        _printLine(level, elapsed, message);
    }
}

// Print one log line on the background of the console
//
// The line is "HH:MM:SS [LEVEL] message", without the time when timestamps
// are off. The level is the label of the logger family, the four characters
// between the brackets of its prefix, and on a small display the first of
// them. With color coding the time is gray and the rest in the color of
// the level, without it all of the line is in the text color set. The text
// colors of the console are left as they were.
//
// A message that is longer than its row goes on in the rows below, indented
// as logLineIndent() says, and so does what follows a line feed in it. A
// message with a tab is left to the console to wrap, which alone knows the
// tab stops.
void LoggerScreen::_printLine(ILogger::Level level, unsigned long elapsed, const char *message)
{
    const uint16_t foreground = _getTextColor();
    const uint16_t background = _getTextBackground();
    const bool ownBackground = _hasTextBackground();
    const uint16_t lineBackground = _getConsoleBackground();

    LineWriter writer(*this);

    // The line starts in the first column of a row, which its layout counts
    // from: behind text the console was given otherwise, on the next row
    if (!_isAtLineStart())
    {
        writer.put('\n');
    }

    if (isTimestampEnabled())
    {
        setTextColor(_useColorCoding ? UI_COLOR_LOG_TIMESTAMP_FG : foreground, lineBackground);
        writer.putElapsedTime(elapsed);
        writer.put(' ');

        // The rest of the line has another color
        if (_useColorCoding)
        {
            writer.flush();
        }
    }

    const char *label = (const char *)LoggerAdapter::_levelPrefix(level) + 1;

    setTextColor(_useColorCoding ? _levelColor(level, lineBackground) : foreground, lineBackground);
    writer.put('[');
    writer.putFlash(label, _getLabelLength());
    writer.put(']');
    writer.put(' ');

    const uint16_t columns = _getColumns();
    const uint8_t prefixLength = _getPrefixLength();
    const uint8_t indent = (strchr(message, '\t') == nullptr) ? logLineIndent(columns, prefixLength) : 0;

    if (indent == 0)
    {
        writer.put(message, (uint16_t)strlen(message));
    }
    else
    {
        // One row of the message per turn. A row that a line feed ended is
        // followed by another one, even when nothing is left for it.
        uint16_t room = columns - prefixLength;
        const char *text = message;
        while (true)
        {
            const uint16_t taken = logRowLength(text, room);
            const bool lineFeed = taken > 0 && text[taken - 1] == '\n';
            writer.put(text, lineFeed ? (uint16_t)(taken - 1) : taken);
            text += taken;

            if (*text == '\0' && !lineFeed)
            {
                break;
            }

            writer.put('\n');
            writer.put(' ', indent);
            room = columns - indent;
        }
    }

    writer.put('\n');
    writer.flush();

    // Text without a background of its own stays on that of the console
    if (ownBackground)
    {
        setTextColor(foreground, background);
    }
    else
    {
        setTextColor(foreground);
    }
}

// Add entry to circular buffer
//
// A full buffer gives up its oldest line before the new one is allocated, so
// that the memory of the one is there for the other. A line that still finds
// no memory is not kept, and the buffer then holds one line fewer: the count
// says so, and the lines that are counted all have their text. So is a line
// whose block ends within 512 bytes of the stack: the drawing of this line,
// or any deeper call, would overwrite it, and a later free() of it would
// corrupt the heap. Where the block lies is asked after the allocation, not
// whether the heap has room before it, so that a line which takes the hole
// of the line given up is kept. Nothing is logged about it here: the logger
// of this screen may be this screen.
void LoggerScreen::_addToBuffer(ILogger::Level level, unsigned long elapsed, const char *message)
{
    // Skip if buffer is not allocated; one that is has a size
    if (!_logBuffer)
        return;

    LogEntry &entry = _logBuffer[_bufferHead];

    if (ringMakeRoom(_bufferSize, _bufferCount))
    {
        free(entry.message);
        entry.message = nullptr;
    }

    // Copy the message into a block of its own from malloc(), as the other
    // screens keep their texts; every message block is released with free()
    size_t msgLen = strlen(message) + 1;
    entry.message = (char *)malloc(msgLen);
    if (entry.message && !heapBlockClearOfStack(entry.message, msgLen))
    {
        free(entry.message);
        entry.message = nullptr;
    }
    if (entry.message)
    {
        strcpy(entry.message, message);
        entry.elapsed = elapsed;
        entry.level = level;

        // Move head to next position (circular) and count the line
        ringStored(_bufferSize, _bufferHead, _bufferCount);
    }
}

// Replay the newest buffered entries that fit one page
//
// open() and replayLogBuffer() call it only with a buffer that holds entries.
void LoggerScreen::_replayBuffer()
{
    // The history runs through without a stop, whatever the paging mode: a
    // page that fills is turned by the entry that follows it. The setting it
    // found is set again afterwards.
    const bool wasBlocking = _isPagingBlocking();
    _setPagingBlocking(false);

    // Only the newest entries that fit one page are replayed, so that no page
    // is drawn only to be cleared: their rows are counted backwards, as
    // _printLine() lays them out. The newest entry is replayed whatever its
    // rows. Every entry that is counted holds a message.
    const uint16_t pageLines = _getPageLines();
    const uint16_t columns = _getColumns();
    const uint8_t prefixLength = _getPrefixLength();
    uint16_t first = _bufferCount;
    uint32_t rows = 0;
    while (first > 0)
    {
        const LogEntry &entry = _logBuffer[ringSlot(_bufferSize, _bufferHead, _bufferCount, (uint16_t)(first - 1u))];
        rows += logLineRows(entry.message, columns, prefixLength, getTabSize());
        if (rows > pageLines && first < _bufferCount)
        {
            break;
        }
        first--;
    }

    // Replay those entries in chronological order, from the oldest one on.
    // A line logged while they are drawn is drawn, not kept.
    _replaying = true;
    for (uint16_t i = first; i < _bufferCount; i++)
    {
        const LogEntry &entry = _logBuffer[ringSlot(_bufferSize, _bufferHead, _bufferCount, i)];

        _printLine((ILogger::Level)entry.level, entry.elapsed, entry.message);
    }
    _replaying = false;

    _setPagingBlocking(wasBlocking);
}

#endif // __has_include(<Adafruit_GFX.h>)
