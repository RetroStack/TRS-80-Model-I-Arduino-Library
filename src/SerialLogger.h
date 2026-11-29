/*
 * SerialLogger.h - Class for logging to the serial interface
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef SERIAL_LOGGER_H
#define SERIAL_LOGGER_H

#include <Arduino.h>
#include "ILogger.h"

class SerialLogger : public ILogger
{
private:
    bool _timestamps = false;          // Whether a log line starts with the time since power-on
    bool _afterCarriageReturn = false; // Whether the last character written through the Print path was a carriage return

    void _log(Level level, const char *fmt, va_list arguments); // Format a message and log it at a level

protected:
    void _logFormatted(Level level, const char *message) override; // Write a formatted message as one line, unless muted or below the minimum level

public:
    void info(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Log informational message to serial output
    void warn(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Log warning message to serial output
    void err(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));   // Log error message to serial output
    void debug(const char *fmt, ...) override __attribute__((format(printf, 2, 3))); // Log debug message to serial output

    // Keep the String overloads of ILogger beside the overrides above
    using ILogger::debug;
    using ILogger::err;
    using ILogger::info;
    using ILogger::warn;

    size_t write(uint8_t ch) override;                         // Write single character to serial output, a line feed as CR LF; 0 when muted
    size_t write(const uint8_t *buffer, size_t size) override; // Write buffer of characters to serial output; 0 when muted
    void flush() override;                                     // Wait until Serial has sent what was written to it; returns at once while Serial does not transmit

    // Keep the other forms of write() of ILogger beside the two overrides above: a text, a buffer of char and a number
    using ILogger::write;

    void setTimestampEnabled(bool enabled); // Start each log line with the time since power-on as HH:MM:SS (off by default); the Print path is written as it is
    bool isTimestampEnabled() const;        // Check if log lines start with a timestamp
};

#endif /* SERIAL_LOGGER_H */
