/*
 * LoggerScreen.cpp - Screen implementation for logger display
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "LoggerScreen.h"
#include "M1Shield.h"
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
        explicit LineWriter(ConsoleScreen &console) : _console(console), _length(0) {}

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
                if (_length == SIZE)
                {
                    flush();
                }
                _text[_length++] = text[i];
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
// from then on it takes every call and does nothing. Muted, or for a line
// below its minimum level, it passes nothing on to the screen: such a line
// is neither drawn nor buffered.
class LoggerScreen::LoggerAdapter : public ILogger
{
private:
    LoggerScreen *_parent; // Screen logged to, nullptr once that screen is gone

    // Format a message and log it to the screen at a level
    void _log(Level level, const char *fmt, va_list args)
    {
        if (_parent != nullptr && _accepts(level))
        {
            _parent->_logMessage(level, fmt, args);
        }
    }

protected:
    // Log a formatted message to the screen as it is
    void _logFormatted(Level level, const char *message) override
    {
        if (_parent != nullptr && _accepts(level))
        {
            _parent->_logLine(level, message);
        }
    }

public:
    LoggerAdapter(LoggerScreen *parent) : _parent(parent) {}
    virtual ~LoggerAdapter() = default;

    // The level prefixes of the logger family, for the screen that draws them
    using ILogger::_levelPrefix;
    using ILogger::LEVEL_PREFIX_SIZE;

    // Forget the screen
    void detach()
    {
        _parent = nullptr;
    }

    // Log informational messages
    void info(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _log(LOGGER_LEVEL_INFO, fmt, args);
        va_end(args);
    }

    // Log warning messages
    void warn(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _log(LOGGER_LEVEL_WARN, fmt, args);
        va_end(args);
    }

    // Log error messages
    void err(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _log(LOGGER_LEVEL_ERROR, fmt, args);
        va_end(args);
    }

    // Log debug messages
    void debug(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _log(LOGGER_LEVEL_DEBUG, fmt, args);
        va_end(args);
    }

    using ILogger::debug;
    using ILogger::err;
    using ILogger::info;
    using ILogger::warn;

    // Log raw byte output
    // This will be called for each byte written to the logger
    size_t write(uint8_t ch) override
    {
        return (_parent != nullptr && !isMuted()) ? _parent->write(ch) : 0;
    }

    // Log raw byte output
    // This will be called for each byte written to the logger
    size_t write(const uint8_t *buffer, size_t size) override
    {
        return (_parent != nullptr && !isMuted()) ? _parent->write(buffer, size) : 0;
    }
};

// Constructor with title
LoggerScreen::LoggerScreen(const char *title) : ConsoleScreen(), _loggerAdapter(nullptr)
{
    // Set the screen title
    setTitle(title);

    // Initialize logger settings
    // The display size is not known at construction time - for a global
    // LoggerScreen no target is registered yet and getScreenHeight() reads 0.
    // Without a choice of the sketch, isTimestampEnabled() works the
    // size-based default out each time a line is drawn.
    _showTimestamps = true;
    _timestampsExplicit = false;
    _useColorCoding = true;
    _startTime = millis();

    // Initialize rotational buffer (disabled by default)
    _logBuffer = nullptr;
    _bufferSize = 0;
    _bufferHead = 0;
    _bufferCount = 0;

    // Set up console appearance for logging
    setTextColor(COLOR_INFO);
    setConsoleBackground(UI_COLOR_TEXT_BG); // Black background
    setTextSize(1);               // Small text for more lines

    // A full page is cleared and written on at once, so that a log call
    // never waits for a page to be turned
    setPagingMode(PAGING_AUTO_CLEAR);

    // Update button labels for logger screen
    const char *buttonItems[1] = {"[M] Close"};
    setButtonItems(buttonItems, 1);
}

// Constructor with title from Arduino String object
LoggerScreen::LoggerScreen(String title) : LoggerScreen(title.c_str())
{
}

// Constructor with title from FlashString
LoggerScreen::LoggerScreen(const __FlashStringHelper *title) : LoggerScreen((const char *)nullptr)
{
    setTitleF(title);
}

// Destructor
LoggerScreen::~LoggerScreen()
{
    // The adapter is not deleted: whoever holds the pointer may still call it
    if (_loggerAdapter != nullptr)
    {
        _loggerAdapter->detach();
    }

    // Clean up dynamically allocated messages
    if (_logBuffer)
    {
        for (uint16_t i = 0; i < _bufferSize; i++)
        {
            delete[] _logBuffer[i].message;
        }
        delete[] _logBuffer;
    }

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
    }

    return _loggerAdapter;
}

// Override open to replay buffered entries
bool LoggerScreen::open()
{
    // Call parent implementation first
    bool result = ConsoleScreen::open();

    // Replay buffered entries if buffer exists and has content
    if (_logBuffer && _bufferCount > 0)
    {
        _replayBuffer();
    }

    return result;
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

// Set text size
//
// The console keeps the size to itself, so it is remembered here as well:
// the rows of a log line are laid out for it.
void LoggerScreen::setTextSize(uint8_t size)
{
    _textSize = (size < 1) ? 1 : size;
    ConsoleScreen::setTextSize(size);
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
    if (_logBuffer)
    {
        for (uint16_t i = 0; i < _bufferSize; i++)
        {
            delete[] _logBuffer[i].message;
        }
        delete[] _logBuffer;
    }

    _logBuffer = nullptr;
    _bufferSize = 0;
    _bufferHead = 0;
    _bufferCount = 0;

    // Create new buffer if size > 0
    if (size > 0)
    {
        _logBuffer = new (std::nothrow) LogEntry[size];
        if (_logBuffer) // Check allocation success
        {
            _bufferSize = size;
            // Initialize all message pointers to nullptr
            for (uint16_t i = 0; i < size; i++)
            {
                _logBuffer[i].message = nullptr;
                _logBuffer[i].elapsed = 0;
                _logBuffer[i].level = ILogger::LOGGER_LEVEL_INFO;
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
            delete[] _logBuffer[i].message;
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

// Log informational messages
// Log a String as a info message
void LoggerScreen::info(String message)
{
    info("%s", message.c_str());
}

// Log a flash-held format string as a info message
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
    warn("%s", message.c_str());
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

// Log a String as a err message
void LoggerScreen::err(String message)
{
    err("%s", message.c_str());
}

// Log a flash-held format string as a err message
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
    debug("%s", message.c_str());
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

// Color of the lines of a level
uint16_t LoggerScreen::_levelColor(ILogger::Level level)
{
    switch (level)
    {
    case ILogger::LOGGER_LEVEL_WARN:
        return COLOR_WARN;
    case ILogger::LOGGER_LEVEL_ERROR:
        return COLOR_ERROR;
    case ILogger::LOGGER_LEVEL_DEBUG:
        return COLOR_DEBUG;
    default:
        return COLOR_INFO;
    }
}

// Characters a row of the console takes
uint16_t LoggerScreen::_getColumns() const
{
    return _getContentWidth() / uiCharWidth(isSmallDisplay() ? 1 : _textSize);
}

// Log messages
//
// The message is formatted once, by vsnprintf_P when the format string is
// held in flash.
void LoggerScreen::_logMessage(ILogger::Level level, const char *fmt, va_list args, bool flashFormat)
{
    char message[ILogger::LOG_MESSAGE_SIZE];
    (flashFormat ? vsnprintf_P : vsnprintf)(message, sizeof(message), fmt, args);

    _logLine(level, message);
}

// Log a message that is formatted already
//
// It is kept and printed without timestamp and level: those are put in front
// of it when the line is drawn.
void LoggerScreen::_logLine(ILogger::Level level, const char *message)
{
    const unsigned long elapsed = millis() - _startTime;

    // Add to buffer regardless of whether screen is active
    _addToBuffer(level, elapsed, message);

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
    uint8_t prefixLength = 0;

    if (isTimestampEnabled())
    {
        setTextColor(_useColorCoding ? COLOR_TIMESTAMP : foreground, lineBackground);
        writer.putElapsedTime(elapsed);
        writer.put(' ');
        prefixLength = ELAPSED_TIME_SIZE;

        // The rest of the line has another color
        if (_useColorCoding)
        {
            writer.flush();
        }
    }

    const char *label = (const char *)LoggerAdapter::_levelPrefix(level) + 1;
    const uint8_t labelLength = isSmallDisplay() ? 1 : LoggerAdapter::LEVEL_PREFIX_SIZE - 4;

    setTextColor(_useColorCoding ? _levelColor(level) : foreground, lineBackground);
    writer.put('[');
    writer.putFlash(label, labelLength);
    writer.put(']');
    writer.put(' ');
    prefixLength += labelLength + 3;

    const uint16_t columns = _getColumns();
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
void LoggerScreen::_addToBuffer(ILogger::Level level, unsigned long elapsed, const char *message)
{
    // Skip if buffer is not allocated
    if (!_logBuffer || _bufferSize == 0)
        return;

    // Free existing message at head position if buffer is full (about to overwrite)
    if (_bufferCount == _bufferSize && _logBuffer[_bufferHead].message)
    {
        delete[] _logBuffer[_bufferHead].message;
        _logBuffer[_bufferHead].message = nullptr;
    }

    // Allocate memory for the new message
    size_t msgLen = strlen(message) + 1;
    _logBuffer[_bufferHead].message = new (std::nothrow) char[msgLen];
    if (_logBuffer[_bufferHead].message)
    {
        strcpy(_logBuffer[_bufferHead].message, message);
        _logBuffer[_bufferHead].elapsed = elapsed;
        _logBuffer[_bufferHead].level = level;

        // Move head to next position (circular)
        _bufferHead = (_bufferHead + 1) % _bufferSize;

        // Update count (don't exceed buffer size)
        if (_bufferCount < _bufferSize)
        {
            _bufferCount++;
        }
    }
}

// Replay all buffered entries to console
void LoggerScreen::_replayBuffer()
{
    if (!_logBuffer || _bufferCount == 0)
        return;

    // Calculate starting position for replay
    uint16_t startPos;
    if (_bufferCount < _bufferSize)
    {
        // Buffer not full yet, start from beginning
        startPos = 0;
    }
    else
    {
        // Buffer is full, start from head (oldest entry)
        startPos = _bufferHead;
    }

    // The history runs through without a stop, whatever the paging mode: a
    // page that fills is turned by the entry that follows it
    _setPagingBlocking(false);

    // Replay entries in chronological order
    for (uint16_t i = 0; i < _bufferCount; i++)
    {
        uint16_t pos = (startPos + i) % _bufferSize;

        // Skip entries with null message pointers
        if (!_logBuffer[pos].message)
            continue;

        _printLine((ILogger::Level)_logBuffer[pos].level, _logBuffer[pos].elapsed, _logBuffer[pos].message);
    }

    _setPagingBlocking(true);
}
