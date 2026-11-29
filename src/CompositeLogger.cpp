/*
 * CompositeLogger.cpp - Composite logger implementation
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "CompositeLogger.h"

// Constructor initializes empty logger array
CompositeLogger::CompositeLogger() : _loggerCount(0)
{
    // Initialize logger array to null pointers
    for (uint8_t i = 0; i < MAX_LOGGERS; i++)
    {
        _loggers[i] = nullptr;
    }
}

// Add a logger to the composite logger
bool CompositeLogger::addLogger(ILogger *logger)
{
    // Check for null pointer, and for this logger itself: it would forward
    // every line to itself without end
    if (logger == nullptr || logger == this)
    {
        return false;
    }

    // Check if we've reached maximum capacity
    if (_loggerCount >= MAX_LOGGERS)
    {
        return false;
    }

    // Check if logger is already registered (prevent duplicates)
    if (hasLogger(logger))
    {
        return false;
    }

    // Add logger to the first available slot
    _loggers[_loggerCount] = logger;
    _loggerCount++;

    return true;
}

// Add a logger given by reference
bool CompositeLogger::addLogger(ILogger &logger)
{
    return addLogger(&logger);
}

// Index of a logger in the list; the number of loggers when it is not registered
uint8_t CompositeLogger::_indexOf(const ILogger *logger) const
{
    uint8_t index = 0;
    while (index < _loggerCount && _loggers[index] != logger)
    {
        index++;
    }
    return index;
}

// Remove a logger from the composite logger
bool CompositeLogger::removeLogger(ILogger *logger)
{
    const uint8_t index = _indexOf(logger);
    if (logger == nullptr || index >= _loggerCount)
    {
        return false; // No logger, or logger not found
    }

    // Shift remaining loggers down to fill the gap
    for (uint8_t j = index; j < _loggerCount - 1; j++)
    {
        _loggers[j] = _loggers[j + 1];
    }

    // Clear the last slot and decrement count
    _loggers[_loggerCount - 1] = nullptr;
    _loggerCount--;

    return true;
}

// Remove a logger given by reference
bool CompositeLogger::removeLogger(ILogger &logger)
{
    return removeLogger(&logger);
}

// Clear all loggers from the composite logger
void CompositeLogger::clearLoggers()
{
    for (uint8_t i = 0; i < MAX_LOGGERS; i++)
    {
        _loggers[i] = nullptr;
    }
    _loggerCount = 0;
}

// Get the number of registered loggers
uint8_t CompositeLogger::getLoggerCount() const
{
    return _loggerCount;
}

// Check if a specific logger is registered
bool CompositeLogger::hasLogger(ILogger *logger) const
{
    return logger != nullptr && _indexOf(logger) < _loggerCount;
}

// Check if a logger given by reference is registered
bool CompositeLogger::hasLogger(ILogger &logger) const
{
    return hasLogger(&logger);
}

// Format a message once and forward it at a level, unless muted or below the minimum level
void CompositeLogger::_log(Level level, const char *fmt, va_list arguments)
{
    // A null format logs nothing, as in the F() forms
    if (fmt == nullptr || !_accepts(level))
        return;

    char buffer[LOG_MESSAGE_SIZE];
    vsnprintf(buffer, sizeof(buffer), fmt, arguments);

    _logFormatted(level, buffer);
}

// Forward a formatted message to each registered logger
//
// A composite that is registered in one of its own loggers gets its line back
// while it forwards it. That line is dropped, so every logger takes it once.
// A logger that is muted, or whose minimum level lies above the level, is
// passed over.
void CompositeLogger::_logFormatted(Level level, const char *message)
{
    if (_forwarding)
        return;

    _forwarding = true;
    for (uint8_t i = 0; i < _loggerCount; i++)
    {
        if (_loggers[i] != nullptr)
        {
            _forwardFormatted(*_loggers[i], level, message);
        }
    }
    _forwarding = false;
}

// Log informational messages
void CompositeLogger::info(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _log(LOGGER_LEVEL_INFO, fmt, arguments);
    va_end(arguments);
}

// Log warning messages
void CompositeLogger::warn(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _log(LOGGER_LEVEL_WARN, fmt, arguments);
    va_end(arguments);
}

// Log error messages
void CompositeLogger::err(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _log(LOGGER_LEVEL_ERROR, fmt, arguments);
    va_end(arguments);
}

// Log debug messages
void CompositeLogger::debug(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _log(LOGGER_LEVEL_DEBUG, fmt, arguments);
    va_end(arguments);
}

// Write single character to all registered loggers that are not muted
//
// Returns what was taken from the caller, as Print expects of write(): 1 when
// at least one logger took the character and 0 when none did. It is not the
// sum of what the loggers wrote.
size_t CompositeLogger::write(uint8_t ch)
{
    // Data that comes back while it is being forwarded is dropped, and so
    // is all of it while this logger is muted
    if (_forwarding || isMuted())
    {
        return 0;
    }

    bool taken = false;

    // Forward to each registered logger that is not muted
    _forwarding = true;
    for (uint8_t i = 0; i < _loggerCount; i++)
    {
        if (_loggers[i] != nullptr && !_loggers[i]->isMuted() && _loggers[i]->write(ch) > 0)
        {
            taken = true;
        }
    }
    _forwarding = false;

    return taken ? 1 : 0;
}

// Write buffer to all registered loggers that are not muted
//
// Returns what was taken from the caller: `size` when at least one logger
// took characters of the buffer and 0 when none did, whatever the number of
// loggers and whatever one of them added in carriage returns.
size_t CompositeLogger::write(const uint8_t *buffer, size_t size)
{
    // Can't log an error in a logger about null buffer, just return 0. Data
    // that comes back while it is being forwarded is dropped as well, and so
    // is all of it while this logger is muted.
    if (!buffer || _forwarding || isMuted())
    {
        return 0;
    }

    bool taken = false;

    // Forward to each registered logger that is not muted
    _forwarding = true;
    for (uint8_t i = 0; i < _loggerCount; i++)
    {
        if (_loggers[i] != nullptr && !_loggers[i]->isMuted() && _loggers[i]->write(buffer, size) > 0)
        {
            taken = true;
        }
    }
    _forwarding = false;

    return taken ? size : 0;
}

// Flush each registered logger
//
// A logger that holds text back until its line ends, as the SD card logger
// does, writes it. Muting changes nothing about that: what is held was taken
// before.
void CompositeLogger::flush()
{
    // A flush that comes back while it is being forwarded is dropped
    if (_forwarding)
    {
        return;
    }

    _forwarding = true;
    for (uint8_t i = 0; i < _loggerCount; i++)
    {
        if (_loggers[i] != nullptr)
        {
            _loggers[i]->flush();
        }
    }
    _forwarding = false;
}
