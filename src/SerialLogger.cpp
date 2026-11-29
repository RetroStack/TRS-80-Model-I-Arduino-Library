/*
 * SerialLogger.cpp - Class for logging to the serial interface
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "SerialLogger.h"
#include "utils.h"

// Format a message and log it at a level, unless muted or below the minimum level
void SerialLogger::_log(Level level, const char *fmt, va_list arguments)
{
    // A null format logs nothing, as in the F() forms
    if (fmt == nullptr || !_accepts(level))
        return;

    char buffer[LOG_MESSAGE_SIZE];
    vsnprintf(buffer, sizeof(buffer), fmt, arguments);

    _logFormatted(level, buffer);
}

// Write a formatted message as one line
//
// With timestamps the line starts with the time since power-on, as
// formatElapsedTime() writes it, and a space. The message goes through
// write(): a line feed in it that does not follow a carriage return is
// written as CR LF. A carriage return printed before the line does not count
// for that.
void SerialLogger::_logFormatted(Level level, const char *message)
{
    if (!_accepts(level))
        return;

    if (_timestamps)
    {
        char timestamp[ELAPSED_TIME_SIZE];
        formatElapsedTime(millis(), timestamp);
        Serial.print(timestamp);
        Serial.write(' ');
    }

    Serial.print(_levelPrefix(level));
    _afterCarriageReturn = false;
    write((const uint8_t *)message, strlen(message));
    Serial.println();
    _afterCarriageReturn = false;
}

// Write single character to serial output
//
// A line feed that does not follow a carriage return is written as CR LF.
// Returns the number of characters written, 0 when muted.
size_t SerialLogger::write(uint8_t ch)
{
    if (isMuted())
        return 0;

    size_t result = 0;
    if (needsCarriageReturn((char)ch, _afterCarriageReturn))
    {
        result += Serial.write('\r');
    }
    return result + Serial.write(ch);
}

// Write buffer to serial output
size_t SerialLogger::write(const uint8_t *buffer, size_t size)
{
    if (isMuted() || buffer == nullptr)
        return 0;

    size_t result = 0;
    for (size_t i = 0; i < size; i++)
    {
        result += write(buffer[i]);
    }
    return result;
}

// Wait until Serial has sent what was written to it
//
// Serial is flushed only while the transmitter of USART0 is on, as it is from
// Serial.begin() to Serial.end(). While it is off the core keeps what was
// written and its flush() waits for those bytes to be sent, without end.
void SerialLogger::flush()
{
    if (UCSR0B & _BV(TXEN0))
    {
        Serial.flush();
    }
}

// Log info message with format string
void SerialLogger::info(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_INFO, fmt, arguments);

    va_end(arguments);
}

// Log warning message with format string
void SerialLogger::warn(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_WARN, fmt, arguments);

    va_end(arguments);
}

// Log error message with format string
void SerialLogger::err(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_ERROR, fmt, arguments);

    va_end(arguments);
}

// Log debug message with format string
void SerialLogger::debug(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_DEBUG, fmt, arguments);

    va_end(arguments);
}

// Set whether each log line starts with a timestamp
void SerialLogger::setTimestampEnabled(bool enabled)
{
    _timestamps = enabled;
}

// Check whether log lines start with a timestamp
bool SerialLogger::isTimestampEnabled() const
{
    return _timestamps;
}
