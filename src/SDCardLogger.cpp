/*
 * SDCardLogger.cpp - Class for logging to SD card files
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "SDCardLogger.h"
#include "SDCard.h"
#include "utils.h"

// Line that starts a run in a file with timestamps, behind its timestamp
static const char SESSION_MARKER[] PROGMEM = "[----] Logging started\r\n";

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

// Constructor with filename from Arduino String object
SDCardLogger::SDCardLogger(String filename) : SDCardLogger(filename.c_str())
{
}

// Say on Serial why the card takes no lines
//
// Serial is the one output that is always available, and a logger that
// cannot write has no other. The line is an error line as the loggers write
// them, with the path of the file between the two texts.
void SDCardLogger::_reportFailure(const __FlashStringHelper *before, const __FlashStringHelper *after) const
{
    Serial.print(_levelPrefix(LOGGER_LEVEL_ERROR));
    Serial.print(F("SDCardLogger: "));
    Serial.print(before);
    Serial.print(_filename);
    Serial.println(after);
}

// Initialize SD card and prepare log file
//
// The file is opened for writing once, which creates it. An empty path opens
// the root directory, which takes no line. Why begin() fails is said on
// Serial.
bool SDCardLogger::begin()
{
    // Initialize SD card on every call, whatever mount is remembered
    _failed = true;
    if (!SDCard.remount())
    {
        // The card is asked why. With an empty slot that takes as long again
        // as the mount that failed.
        Serial.print(_levelPrefix(LOGGER_LEVEL_ERROR));
        Serial.print(F("SDCardLogger: begin(): cannot mount the SD card ("));
        Serial.print(SDCard.getStatusText(SDCard.getStatus()));
        Serial.println(F(")"));
        return false;
    }
    if (_filename[0] == '\0')
    {
        _reportFailure(F("begin(): the file name is missing or too long"), F(""));
        return false;
    }

    File logFile = SD.open(_filename, FILE_WRITE);
    _failed = !logFile || logFile.isDirectory();
    logFile.close();
    if (_failed)
    {
        _reportFailure(F("begin(): cannot open "), F(" for writing"));
    }

    _sessionPending = !_failed;

    return !_failed;
}

// Format a message and log it at a level, unless muted or below the minimum level
void SDCardLogger::_log(Level level, const char *fmt, va_list arguments)
{
    if (!_accepts(level))
        return;

    char buffer[LOG_MESSAGE_SIZE];
    vsnprintf(buffer, sizeof(buffer), fmt, arguments);

    _logFormatted(level, buffer);
}

// Append a formatted message as one line
void SDCardLogger::_logFormatted(Level level, const char *message)
{
    if (!_accepts(level))
        return;

    _append(_levelPrefix(level), message);
    _afterCarriageReturn = false;
}

// Append the characters held back and, if given, a log line to the file
//
// The log line starts with the prefix of its level, which is given as it is
// held in flash. With timestamps the time since power-on comes in front of
// that, as formatElapsedTime() writes it, and a space. The first time anything
// is appended after begin() while timestamps are on, a line with that time and
// SESSION_MARKER goes in front of it all, so that one run can be told from
// the next in a file that is appended to forever. Without timestamps the
// file gets what it always got.
//
// All of it goes out with one open. A file that cannot be opened or written
// is reported once on Serial, the one output that is always available, and
// from then on the card is left alone until begin() succeeds: a card that is
// gone would hold up every line for as long as the SD library waits for it.
void SDCardLogger::_append(const __FlashStringHelper *prefix, const char *message)
{
    const uint8_t held = _lineLength;
    _lineLength = 0;

    if (_failed)
        return;

    char timestamp[ELAPSED_TIME_SIZE + 1] = "";
    if (_timestamps)
    {
        formatElapsedTime(millis(), timestamp);
        timestamp[ELAPSED_TIME_SIZE - 1] = ' ';
        timestamp[ELAPSED_TIME_SIZE] = '\0';
    }

    File logFile = SD.open(_filename, FILE_WRITE);
    const bool opened = logFile;
    bool written = opened;
    if (written && _timestamps && _sessionPending)
    {
        char marker[sizeof(SESSION_MARKER)];
        strcpy_P(marker, SESSION_MARKER);
        written = put(logFile, timestamp, ELAPSED_TIME_SIZE) && put(logFile, marker, sizeof(marker) - 1);
        _sessionPending = false;
    }
    written = written && put(logFile, _line, held);
    if (written && message != nullptr)
    {
        char levelPrefix[LEVEL_PREFIX_SIZE];
        strcpy_P(levelPrefix, (const char *)prefix);
        written = put(logFile, timestamp, strlen(timestamp)) && put(logFile, levelPrefix, strlen(levelPrefix)) && put(logFile, message, strlen(message)) && put(logFile, "\r\n", 2);
    }
    logFile.close();

    if (!written)
    {
        _failed = true;
        if (opened)
        {
            _reportFailure(F("write to "), F(" failed"));
        }
        else
        {
            _reportFailure(F("cannot open "), F(" for writing"));
        }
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
    if (isMuted() || _failed || buffer == nullptr)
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
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_INFO, fmt, arguments);

    va_end(arguments);
}

// Log warning message with format string
void SDCardLogger::warn(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_WARN, fmt, arguments);

    va_end(arguments);
}

// Log error message with format string
void SDCardLogger::err(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_ERROR, fmt, arguments);

    va_end(arguments);
}

// Log debug message with format string
void SDCardLogger::debug(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_DEBUG, fmt, arguments);

    va_end(arguments);
}

// Set whether each log line starts with a timestamp and each run with a session marker
void SDCardLogger::setTimestampEnabled(bool enabled)
{
    _timestamps = enabled;
}

// Check whether log lines start with a timestamp
bool SDCardLogger::isTimestampEnabled() const
{
    return _timestamps;
}
