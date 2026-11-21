/*
 * ILogger.h - Interface for a logger
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef ILOGGER_H
#define ILOGGER_H

#include <Print.h>

class ILogger : public Print
{
public:
    static const size_t LOG_MESSAGE_SIZE = 255; // Bytes a message is formatted into, the terminating zero included; a longer message is cut off

    virtual ~ILogger() {} // Lets a logger be deleted through this interface

    // The format attribute makes the compiler check these call sites. Index 2 is
    // the format and 3 the first variadic argument, because `this` is index 1.
    virtual void info(const char *fmt, ...) __attribute__((format(printf, 2, 3))) = 0;  // Log informational message with format string
    virtual void warn(const char *fmt, ...) __attribute__((format(printf, 2, 3))) = 0;  // Log warning message with format string
    virtual void err(const char *fmt, ...) __attribute__((format(printf, 2, 3))) = 0;   // Log error message with format string
    virtual void debug(const char *fmt, ...) __attribute__((format(printf, 2, 3))) = 0; // Log debug message with format string

    // String versions. These take the message itself, never a format string: a
    // String is usually built at runtime, and a runtime format string turns any
    // stray '%' in it -- an SD filename, a line read from a file -- into a
    // directive that consumes arguments that were never passed.

    // Log informational message from Arduino String object
    void info(const String &message)
    {
        info("%s", message.c_str());
    }

    // Log warning message from Arduino String object
    void warn(const String &message)
    {
        warn("%s", message.c_str());
    }

    // Log error message from Arduino String object
    void err(const String &message)
    {
        err("%s", message.c_str());
    }

    // Log debug message from Arduino String object
    void debug(const String &message)
    {
        debug("%s", message.c_str());
    }

    // F() macro versions with format string support (more memory efficient)

    // Log informational message from FlashString (F() macro)
    void infoF(const __FlashStringHelper *fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        _formatFlash(LOGGER_LEVEL_INFO, fmt, args);
        va_end(args);
    }

    // Log warning message from FlashString (F() macro)
    void warnF(const __FlashStringHelper *fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        _formatFlash(LOGGER_LEVEL_WARN, fmt, args);
        va_end(args);
    }

    // Log error message from FlashString (F() macro)
    void errF(const __FlashStringHelper *fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        _formatFlash(LOGGER_LEVEL_ERROR, fmt, args);
        va_end(args);
    }

    // Log debug message from FlashString (F() macro)
    void debugF(const __FlashStringHelper *fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        _formatFlash(LOGGER_LEVEL_DEBUG, fmt, args);
        va_end(args);
    }

protected:
    enum Level
    {
        LOGGER_LEVEL_INFO,
        LOGGER_LEVEL_WARN,
        LOGGER_LEVEL_ERROR,
        LOGGER_LEVEL_DEBUG
    };

    // Log a message that is already formatted. A logger that can write such a
    // message out as it is overrides this, so that the message is not formatted
    // into a second buffer on its way. The default hands it to the level
    // methods as the argument of "%s".
    virtual void _logFormatted(Level level, const char *message)
    {
        _dispatch(level, message);
    }

    // Hand a formatted message to another logger
    static void _forwardFormatted(ILogger &logger, Level level, const char *message)
    {
        logger._logFormatted(level, message);
    }

    // Prefix the serial and SD card loggers start a line of a level with
    static const char *_levelPrefix(Level level)
    {
        if (level == LOGGER_LEVEL_WARN)
            return "[WARN] ";
        if (level == LOGGER_LEVEL_ERROR)
            return "[ERR ] ";
        return level == LOGGER_LEVEL_DEBUG ? "[DBUG] " : "[INFO] ";
    }

    void _dispatch(Level level, const char *message)
    {
        switch (level)
        {
        case LOGGER_LEVEL_INFO:
            info("%s", message);
            break;
        case LOGGER_LEVEL_WARN:
            warn("%s", message);
            break;
        case LOGGER_LEVEL_ERROR:
            err("%s", message);
            break;
        case LOGGER_LEVEL_DEBUG:
            debug("%s", message);
            break;
        }
    }

    // Formats a flash-held format string, which vsnprintf_P reads straight out
    // of flash, and logs the result. This is the one buffer a line takes up
    // on its way through loggers that override _logFormatted().
    void _formatFlash(Level level, const __FlashStringHelper *fmt, va_list args)
    {
        if (fmt == nullptr)
        {
            return;
        }

        char formatted[LOG_MESSAGE_SIZE];
        vsnprintf_P(formatted, sizeof(formatted), (const char *)fmt, args);
        formatted[sizeof(formatted) - 1] = '\0';
        _logFormatted(level, formatted);
    }

public:
    virtual size_t write(uint8_t ch) = 0;                         // Write single character (Print interface)
    virtual size_t write(const uint8_t *buffer, size_t size) = 0; // Write buffer of characters (Print interface)
};

#endif /* ILOGGER_H */