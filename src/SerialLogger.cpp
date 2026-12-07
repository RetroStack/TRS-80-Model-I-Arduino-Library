/*
 * SerialLogger.cpp - Class for logging to the serial interface
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "SerialLogger.h"
#include "utils.h"

// Whether the transmitter of USART0 is on, as it is from Serial.begin() to
// Serial.end()
//
// While it is off the core keeps what is written, 64 bytes at the most, and
// the write that brings one more waits for room that never comes.
static inline bool transmitterOn()
{
    return (UCSR0B & _BV(TXEN0)) != 0;
}

// Write a formatted message as one line
//
// With timestamps the line starts with the time since power-on, as
// formatElapsedTime() writes it, and a space. The message goes through
// write(): a line feed in it that does not follow a carriage return is
// written as CR LF. A carriage return printed before the line does not count
// for that. While Serial does not transmit, a line that does not fit in the
// room the core has left is dropped whole.
void SerialLogger::_logFormatted(Level level, const char *message)
{
    if (!_accepts(level))
        return;

    if (!transmitterOn())
    {
        // The time and a space, the prefix, the message as write() sends it and CR LF
        int length = (_timestamps ? ELAPSED_TIME_SIZE : 0) + (LEVEL_PREFIX_SIZE - 1) + 2;
        bool afterCarriageReturn = false;
        for (const char *c = message; *c != '\0'; c++)
        {
            length += needsCarriageReturn(*c, afterCarriageReturn) ? 2 : 1;
        }
        if (length > Serial.availableForWrite())
            return;
    }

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
// Returns the number of characters written, 0 when muted. While Serial does
// not transmit, a character for which the core has no room left, its carriage
// return included, is dropped and 0 returned.
size_t SerialLogger::write(uint8_t ch)
{
    if (isMuted())
        return 0;

    const bool carriageReturn = needsCarriageReturn((char)ch, _afterCarriageReturn);
    if (!transmitterOn() && Serial.availableForWrite() < 1 + carriageReturn)
        return 0;

    size_t result = 0;
    if (carriageReturn)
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
    if (transmitterOn())
    {
        Serial.flush();
    }
}

// Log info message with format string
void SerialLogger::info(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _format(LOGGER_LEVEL_INFO, fmt, arguments, false);

    va_end(arguments);
}

// Log warning message with format string
void SerialLogger::warn(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _format(LOGGER_LEVEL_WARN, fmt, arguments, false);

    va_end(arguments);
}

// Log error message with format string
void SerialLogger::err(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _format(LOGGER_LEVEL_ERROR, fmt, arguments, false);

    va_end(arguments);
}

// Log debug message with format string
void SerialLogger::debug(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);

    _format(LOGGER_LEVEL_DEBUG, fmt, arguments, false);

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
