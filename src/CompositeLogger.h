/*
 * CompositeLogger.h - Logger that forwards events to multiple registered loggers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef COMPOSITE_LOGGER_H
#define COMPOSITE_LOGGER_H

#include <Arduino.h>
#include "ILogger.h"

// A composite logger that forwards log events to multiple registered ILogger instances
class CompositeLogger : public ILogger
{
private:
    static const uint8_t MAX_LOGGERS = 8; // Maximum number of loggers that can be registered
    ILogger *_loggers[MAX_LOGGERS];       // Array of registered logger pointers
    uint8_t _loggerCount;                 // Current number of registered loggers
    bool _forwarding = false;             // True while this logger forwards to its loggers; what comes back to it in that time is dropped

    void _log(Level level, const char *fmt, va_list arguments); // Format a message once and forward it at a level
    uint8_t _indexOf(const ILogger *logger) const;              // Index of a logger in the list; the number of loggers when it is not registered

protected:
    void _logFormatted(Level level, const char *message) override; // Forward a formatted message to all registered loggers

public:
    CompositeLogger(); // Constructor - initializes empty composite logger

    bool addLogger(ILogger *logger);    // Add a logger to the composite logger; false for no logger, this logger itself, one that is registered already or a full list
    bool addLogger(ILogger &logger);    // Add a logger given by reference; false for this logger itself, one that is registered already or a full list
    bool removeLogger(ILogger *logger); // Remove a specific logger from the composite logger
    bool removeLogger(ILogger &logger); // Remove a specific logger given by reference
    void clearLoggers();                // Remove all registered loggers
    uint8_t getLoggerCount() const;     // Get the number of currently registered loggers

    bool hasLogger(ILogger *logger) const; // Check if a specific logger is registered
    bool hasLogger(ILogger &logger) const; // Check if a specific logger given by reference is registered

    // ILogger interface implementation
    void info(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Log informational message to all registered loggers
    void warn(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Log warning message to all registered loggers
    void err(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));   // Log error message to all registered loggers
    void debug(const char *fmt, ...) override __attribute__((format(printf, 2, 3))); // Log debug message to all registered loggers

    // Keep the String overloads of ILogger beside the overrides above
    using ILogger::debug;
    using ILogger::err;
    using ILogger::info;
    using ILogger::warn;

    size_t write(uint8_t ch) override;                         // Write single character to all registered loggers that are not muted; 1 when a logger took it, 0 when none did or when muted
    size_t write(const uint8_t *buffer, size_t size) override; // Write buffer to all registered loggers that are not muted; size when a logger took any of it, 0 when none did or when muted
    void flush() override;                                     // Flush all registered loggers, so that one that holds text back writes it

    // Keep the other forms of write() of ILogger beside the two overrides above: a text, a buffer of char and a number
    using ILogger::write;
};

#endif /* COMPOSITE_LOGGER_H */
