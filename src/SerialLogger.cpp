/*
 * SerialLogger.cpp - Class for logging to the serial interface
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "SerialLogger.h"
#include "utils.h"

// Format a message and log it at a level
void SerialLogger::_log(Level level, const char *fmt, va_list arguments)
{
    char buffer[LOG_MESSAGE_SIZE];
    vsnprintf(buffer, sizeof(buffer), fmt, arguments);

    _logFormatted(level, buffer);
}

// Write a formatted message as one line
void SerialLogger::_logFormatted(Level level, const char *message)
{
    if (_silent)
        return;

    Serial.print(_levelPrefix(level));
    Serial.println(message);
    _afterCarriageReturn = false;
}

// Write single character to serial output
//
// A line feed that does not follow a carriage return is written as CR LF.
// Returns the number of characters written, 0 when muted.
size_t SerialLogger::write(uint8_t ch)
{
    if (_silent)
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
    if (_silent)
        return 0;

    size_t result = 0;
    for (uint16_t i = 0; i < size; i++)
    {
        result += write(buffer[i]);
    }
    return result;
}

// Log info message with format string
void SerialLogger::info(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_INFO, fmt, arguments);

    va_end(arguments);
}

// Log warning message with format string
void SerialLogger::warn(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_WARN, fmt, arguments);

    va_end(arguments);
}

// Log error message with format string
void SerialLogger::err(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_ERROR, fmt, arguments);

    va_end(arguments);
}

// Log debug message with format string
void SerialLogger::debug(const char *fmt, ...)
{
    if (_silent)
        return;

    va_list arguments;
    va_start(arguments, fmt);

    _log(LOGGER_LEVEL_DEBUG, fmt, arguments);

    va_end(arguments);
}

// Disable logging output
void SerialLogger::mute()
{
    _silent = true;
}

// Enable logging output
void SerialLogger::unmute()
{
    _silent = false;
}
