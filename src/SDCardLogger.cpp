/*
 * SDCardLogger.cpp - Class for logging to SD card files
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the SD library in, by including
// SDCard.h or another header that includes SD.h. The test comes before every
// include of SD.h: avr-gcc 7.3 skips an #include of a header that an earlier
// __has_include did not find (GCC bug 80753), and arduino-cli would then not
// add the library to the build. CONTRIBUTING.md has the rule.
#if __has_include(<SD.h>)

#include "SDCardLogger.h"
#include "SDCard.h"
#include "utils.h"

// Line that starts a run in a file with timestamps, behind its timestamp
static const char SESSION_MARKER[] PROGMEM = "[----] Logging started\r\n";

// The end of the two lines about a file that cannot be opened, held in flash once
static const char FOR_WRITING[] PROGMEM = " for writing";

// Write text to an open file; false when the card did not take all of it
static bool put(File &file, const char *text, size_t length)
{
    return length == 0 || file.write((const uint8_t *)text, length) == length;
}

// Write a message to an open file, with a carriage return in front of every
// line feed that does not follow one, as write() does it for the Print path;
// false when the card did not take all of it
static bool putMessage(File &file, const char *message)
{
    const char carriageReturn = '\r';
    bool afterCarriageReturn = false;
    const char *pending = message; // First character that is not written yet
    for (const char *c = message; *c != '\0'; c++)
    {
        if (needsCarriageReturn(*c, afterCarriageReturn))
        {
            if (!put(file, pending, (size_t)(c - pending)) || !put(file, &carriageReturn, 1))
            {
                return false;
            }
            pending = c;
        }
    }
    return put(file, pending, strlen(pending));
}

// Constructor with optional filename parameter
//
// The path is copied. One that does not fit is not cut short, which would
// name another file: the logger has no file then and begin() fails.
SDCardLogger::SDCardLogger(const char *filename)
{
    const bool fits = filename != nullptr && strlen(filename) < sizeof(_filename);
    strcpy(_filename, fits ? filename : "");
    _failure = (_filename[0] == '\0') ? SD_LOGGER_NO_NAME : SD_LOGGER_OK;
}

// Constructor with filename from Arduino String object
SDCardLogger::SDCardLogger(String filename) : SDCardLogger(filename.c_str())
{
}

// Constructor with filename from FlashString (F() macro)
//
// The path is copied out of flash, with the rule of the constructor that
// takes a C string, and without the heap.
SDCardLogger::SDCardLogger(const __FlashStringHelper *filename)
{
    const char *name = reinterpret_cast<const char *>(filename);
    const bool fits = name != nullptr && strlen_P(name) < sizeof(_filename);
    if (fits)
    {
        strcpy_P(_filename, name);
    }
    else
    {
        _filename[0] = '\0';
    }
    _failure = (_filename[0] == '\0') ? SD_LOGGER_NO_NAME : SD_LOGGER_OK;
}

// Constructor for nullptr, which the forms that take a C string and a
// FlashString would both take
SDCardLogger::SDCardLogger(decltype(nullptr)) : SDCardLogger((const char *)nullptr)
{
}

// Whether Serial sends what it is given: the transmitter of USART0 is on, as
// it is from Serial.begin() to Serial.end()
//
// While it is off the core keeps what is written, 64 bytes at the most, and
// the write that brings one more waits for room that never comes.
static bool serialTransmits()
{
    return (UCSR0B & _BV(TXEN0)) != 0;
}

// Say on Serial why the card takes no lines, while Serial transmits
//
// Serial is the one output a logger that cannot write has. In a sketch that
// has not started it nothing is said, as the call would not return once the
// port is full. The line is an error line as the loggers write them, with
// detail between the two texts, or the path of the file where detail is
// nullptr. A logger that was writing says as well that it stopped: it drops
// every line until begin() succeeds.
void SDCardLogger::_reportFailure(const __FlashStringHelper *before, const __FlashStringHelper *detail, const __FlashStringHelper *after, bool stopped) const
{
    if (!serialTransmits())
    {
        return;
    }

    Serial.print(_levelPrefix(LOGGER_LEVEL_ERROR));
    Serial.print(F("SDCardLogger: "));
    Serial.print(before);
    if (detail != nullptr)
    {
        Serial.print(detail);
    }
    else
    {
        Serial.print(_filename);
    }
    Serial.print(after);
    if (stopped)
    {
        Serial.print(F("; no more lines are written until begin() succeeds"));
    }
    Serial.println();
}

// Initialize SD card and prepare log file
//
// The file is opened for writing once, which creates it. A path that is
// missing or names a directory takes no line and is refused. Why begin()
// fails is said on Serial while that transmits.
bool SDCardLogger::begin()
{
    // The error line below names the longest path the logger keeps
    static_assert(FILENAME_SIZE == 32, "begin() says that a name has 31 characters at most");

    // Initialize SD card on every call, whatever mount is remembered
    _failure = SD_LOGGER_NO_CARD;
    if (!SDCard.remount())
    {
        // The card is asked why. With an empty slot that takes as long again
        // as the mount that failed. A card that answers is mounted once more
        // by that question: when that works there is nothing to report, and
        // the file checks follow.
        const SDCardStatus status = SDCard.getStatus();
        if (status != SD_CARD_STATUS_OK)
        {
            _reportFailure(F("begin(): cannot mount the SD card ("), SDCard.getStatusText(status), F(")"), false);
            return false;
        }
    }
    if (_filename[0] == '\0')
    {
        _failure = SD_LOGGER_NO_NAME;
        _reportFailure(F("begin(): the file name is missing or longer than 31 characters"), nullptr, F(""), false);
        return false;
    }

    File logFile = SD.open(_filename, FILE_WRITE);
    const bool opened = logFile && !logFile.isDirectory();
    logFile.close();
    _failure = opened ? SD_LOGGER_OK : SD_LOGGER_NO_OPEN;
    if (!opened)
    {
        _reportFailure(F("begin(): cannot open "), nullptr, (const __FlashStringHelper *)FOR_WRITING, false);
    }

    _sessionPending = opened;

    return opened;
}

// Check whether the logger has stopped
//
// True from a begin() that failed, from the first file that did not open or
// write that came back short, and from the start for a name that is missing
// or too long. A begin() that succeeds ends it. Before the first begin()
// nothing has failed yet.
bool SDCardLogger::isFailed() const
{
    return _failure != SD_LOGGER_OK;
}

// Get the path of the log file
//
// It is the copy the constructor made, and empty when the name given was
// missing or longer than 31 characters. Never nullptr.
const char *SDCardLogger::getFilename() const
{
    return _filename;
}

// Get why the logger has stopped
//
// SD_LOGGER_OK while it has not. A begin() sets the first of its checks that
// fails, the card, the name, then the file, or SD_LOGGER_OK when all pass. A
// line whose file does not open sets SD_LOGGER_NO_OPEN, and one the card
// does not take all of sets SD_LOGGER_NO_WRITE. A name that is missing or too
// long gives SD_LOGGER_NO_NAME from the start. The call reads one byte and
// does not touch the card.
SDCardLoggerFailure SDCardLogger::getFailure() const
{
    return _failure;
}

// Append a formatted message as one line
//
// A line feed in the message that does not follow a carriage return is
// written as CR LF. A carriage return printed before the line does not count
// for that.
void SDCardLogger::_logFormatted(Level level, const char *message)
{
    if (!_accepts(level))
        return;

    _append(_levelPrefix(level), message);
    _afterCarriageReturn = false;
}

// Append the session marker if it is due, the characters held back and, if
// given, a log line to the file, all with one open
//
// With timestamps the log line starts with the time since power-on, and the
// first append after begin() puts a line with SESSION_MARKER in front, which
// tells one run from the next. A file that cannot be opened or written is
// reported once on Serial, while that transmits; the card is then left alone
// until begin() succeeds, as a card that is gone would hold up every line.
void SDCardLogger::_append(const __FlashStringHelper *prefix, const char *message)
{
    const uint8_t held = _lineLength;
    _lineLength = 0;

    if (_failure != SD_LOGGER_OK)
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
        written = put(logFile, timestamp, strlen(timestamp)) && put(logFile, levelPrefix, strlen(levelPrefix)) && putMessage(logFile, message) && put(logFile, "\r\n", 2);
    }
    logFile.close();

    if (!written)
    {
        if (opened)
        {
            _failure = SD_LOGGER_NO_WRITE;
            _reportFailure(F("write to "), nullptr, F(" failed"), true);
        }
        else
        {
            _failure = SD_LOGGER_NO_OPEN;
            _reportFailure(F("cannot open "), nullptr, (const __FlashStringHelper *)FOR_WRITING, true);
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
// Returns the number of characters that go to the file, which counts the
// added carriage returns as SerialLogger does; 0 when muted or after a
// failure. A failure inside the call ends it: what was taken up to there is
// counted, and the characters behind it are dropped.
size_t SDCardLogger::write(const uint8_t *buffer, size_t size)
{
    if (isMuted() || _failure != SD_LOGGER_OK || buffer == nullptr)
        return 0;

    size_t result = 0;
    for (size_t i = 0; i < size; i++)
    {
        const char ch = (char)buffer[i];
        const uint8_t count = needsCarriageReturn(ch, _afterCarriageReturn) ? 2 : 1;
        if (_lineLength + count > LINE_SIZE)
        {
            flush();
            if (_failure != SD_LOGGER_OK)
                return result;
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
            if (_failure != SD_LOGGER_OK)
                return result;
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

    _format(LOGGER_LEVEL_INFO, fmt, arguments, false);

    va_end(arguments);
}

// Log warning message with format string
void SDCardLogger::warn(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _format(LOGGER_LEVEL_WARN, fmt, arguments, false);

    va_end(arguments);
}

// Log error message with format string
void SDCardLogger::err(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _format(LOGGER_LEVEL_ERROR, fmt, arguments, false);

    va_end(arguments);
}

// Log debug message with format string
void SDCardLogger::debug(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _format(LOGGER_LEVEL_DEBUG, fmt, arguments, false);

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

#endif // __has_include(<SD.h>)
