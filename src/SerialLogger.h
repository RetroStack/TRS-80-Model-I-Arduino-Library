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

protected:
    void _logFormatted(Level level, const char *message) override; // Write a formatted message as one line, unless muted or below the minimum level; while Serial does not transmit, a line that does not fit in the room the core has left is dropped whole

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

    size_t write(uint8_t ch) override;                         // Write single character to serial output, a line feed as CR LF; 0 when muted, or while Serial does not transmit and the core has no room left for it
    size_t write(const uint8_t *buffer, size_t size) override; // Write buffer of characters to serial output; 0 when muted or for a null buffer; while Serial does not transmit, characters the core has no room for are dropped
    void flush() override;                                     // Wait until Serial has sent what was written to it; returns at once while Serial does not transmit

    // Keep the other forms of write() of ILogger beside the two overrides above: a text, a buffer of char and a number
    using ILogger::write;

    void setTimestampEnabled(bool enabled); // Start each log line with the time since power-on as HH:MM:SS (off by default); the Print path is written as it is
    bool isTimestampEnabled() const;        // Check if log lines start with a timestamp
};

#endif /* SERIAL_LOGGER_H */
