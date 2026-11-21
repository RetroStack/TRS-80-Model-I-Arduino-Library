/*
 * SDCardLogger.cpp - Class for logging to SD card files
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "SDCardLogger.h"
#include "SDCard.h"
#include "utils.h"

// Write text to an open file; false when the card did not take all of it
static bool put(File &file, const char *text, size_t length)
{
    return length == 0 || file.write((const uint8_t *)text, length) == length;
}

// Constructor with optional filename parameter
//
// The path is copied. One that does not fit is not cut short, which would
// name another file: the logger has no file then and begin() fails.
SDCardLogger::SDCardLogger(const char *filename)
{
    const bool fits = filename != nullptr && strlen(filename) < sizeof(_filename);
    strcpy(_filename, fits ? filename : "");
    _failed = _filename[0] == '\0';
}

// Initialize SD card and prepare log file
//
// The file is opened for writing once, which creates it. An empty path opens
// the root directory, which takes no line.
bool SDCardLogger::begin()
{
    // Initialize SD card on every call, whatever mount is remembered
    _failed = true;
    if (!SDCard.remount() || _filename[0] == '\0')
    {
        return false;
    }

    File logFile = SD.open(_filename, FILE_WRITE);
    _failed = !logFile || logFile.isDirectory();
    logFile.close();

    return !_failed;
}

// Format a message and log it at a level
void SDCardLogger::_log(Level level, const char *fmt, va_list arguments)
{
    char buffer[LOG_MESSAGE_SIZE];
    vsnprintf(buffer, sizeof(buffer), fmt, arguments);

    _logFormatted(level, buffer);
}

// Append a formatted message as one line
void SDCardLogger::_logFormatted(Level level, const char *message)
{
    if (_silent)
        return;

    _append(_levelPrefix(level), message);
    _afterCarriageReturn = false;
}

// Append the characters held back and, if given, a log line to the file
//
// All of it goes out with one open. A file that cannot be opened or written
// is reported once on Serial, the one output that is always available, and
// from then on the card is left alone until begin() succeeds: a card that is
// gone would hold up every line for as long as the SD library waits for it.
void SDCardLogger::_append(const char *prefix, const char *message)
{
    const uint8_t held = _lineLength;
    _lineLength = 0;

    if (_failed)
        return;

    File logFile = SD.open(_filename, FILE_WRITE);
    const bool opened = logFile;
    bool written = opened && put(logFile, _line, held);
    if (written && message != nullptr)
    {
        written = put(logFile, prefix, strlen(prefix)) && put(logFile, message, strlen(message)) && put(logFile, "\r\n", 2);
    }
    logFile.close();

    if (!written)
    {
        _failed = true;
        Serial.print(F("SDCardLogger: cannot "));
        Serial.print(opened ? F("write ") : F("open "));
        Serial.println(_filename);
    }
}

// Write single character to SD card log file
size_t SDCardLogger::write(uint8_t ch)
{
    return write(&ch, 1);
}

// Write buffer to SD card log file
//
// The characters are held back and go to the card when their line ends, when
// LINE_SIZE of them have come together, with the next log line or on flush().
// A line feed that does not follow a carriage return is written as CR LF.
// Returns the number of characters taken, 0 when muted or after a failure.
size_t SDCardLogger::write(const uint8_t *buffer, size_t size)
{
    if (_silent || _failed || buffer == nullptr)
        return 0;

    size_t result = 0;
    for (size_t i = 0; i < size; i++)
    {
        const char ch = (char)buffer[i];
        const uint8_t count = needsCarriageReturn(ch, _afterCarriageReturn) ? 2 : 1;
        if (_lineLength + count > LINE_SIZE)
        {
            flush();
        }

        if (count == 2)
        {
            _line[_lineLength++] = '\r';
        }
        _line[_lineLength++] = ch;
        result += count;

        if (ch == '\n')
        {
            flush();
        }
    }
    return result;
}

// Write a line that has not ended yet to SD card
void SDCardLogger::flush()
{
    if (_lineLength > 0)
    {
        _append(nullptr, nullptr);
    }
}

// Log info message with format string
void SDCardLogger::info(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_INFO, fmt, arguments);

    va_end(arguments);
}

// Log warning message with format string
void SDCardLogger::warn(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_WARN, fmt, arguments);

    va_end(arguments);
}

// Log error message with format string
void SDCardLogger::err(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_ERROR, fmt, arguments);

    va_end(arguments);
}

// Log debug message with format string
void SDCardLogger::debug(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_DEBUG, fmt, arguments);

    va_end(arguments);
}

// Disable logging output
void SDCardLogger::mute()
{
    _silent = true;
}

// Enable logging output
void SDCardLogger::unmute()
{
    _silent = false;
}
