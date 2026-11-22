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

    // Levels of a log line, from the least to the most severe
    enum Level : uint8_t
    {
        LOGGER_LEVEL_DEBUG,
        LOGGER_LEVEL_INFO,
        LOGGER_LEVEL_WARN,
        LOGGER_LEVEL_ERROR
    };

    virtual ~ILogger() {} // Lets a logger be deleted through this interface

    // Muting and the minimum level are kept here and are not virtual: a
    // logger pays one byte for them and no entry in its vtable. This class
    // applies them to what it formats or forwards itself, the String and F()
    // forms and the lines of a CompositeLogger. The level methods and write()
    // are the logger's own: each of them asks _accepts() or isMuted() first.

    // Drop everything from now on: lines of every level and the Print path
    void mute()
    {
        _threshold |= MUTED;
    }

    // Log again, from the minimum level up
    void unmute()
    {
        _threshold &= (uint8_t)~MUTED;
    }

    // Check if the logger is muted
    bool isMuted() const
    {
        return (_threshold & MUTED) != 0;
    }

    // Drop the lines below a level; LOGGER_LEVEL_DEBUG, the default, lets every line pass. The Print path has no level and is not affected
    void setMinimumLevel(Level level)
    {
        _threshold = (uint8_t)((_threshold & MUTED) | level);
    }

    // Get the lowest level that is logged
    Level getMinimumLevel() const
    {
        return (Level)(_threshold & (uint8_t)~MUTED);
    }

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
    void info(String message)
    {
        if (_accepts(LOGGER_LEVEL_INFO))
        {
            info("%s", message.c_str());
        }
    }

    // Log warning message from Arduino String object
    void warn(String message)
    {
        if (_accepts(LOGGER_LEVEL_WARN))
        {
            warn("%s", message.c_str());
        }
    }

    // Log error message from Arduino String object
    void err(String message)
    {
        if (_accepts(LOGGER_LEVEL_ERROR))
        {
            err("%s", message.c_str());
        }
    }

    // Log debug message from Arduino String object
    void debug(String message)
    {
        if (_accepts(LOGGER_LEVEL_DEBUG))
        {
            debug("%s", message.c_str());
        }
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

    // F() macro versions for a logger pointer that may be nullptr, which logs
    // nothing. They take the place of `if (logger) logger->errF(...)`: each is
    // expanded where it is called into that very test and call, so it costs
    // what the guarded call cost and nothing is formatted without a logger.
    // The arguments are evaluated before the test: one that reads hardware or
    // takes time belongs behind a test of the caller's own.

    // Log informational message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logInfoF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (logger)
        {
            logger->infoF(fmt, args...);
        }
    }

    // Log warning message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logWarnF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (logger)
        {
            logger->warnF(fmt, args...);
        }
    }

    // Log error message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logErrF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (logger)
        {
            logger->errF(fmt, args...);
        }
    }

    // Log debug message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logDebugF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (logger)
        {
            logger->debugF(fmt, args...);
        }
    }

    virtual size_t write(uint8_t ch) = 0;                         // Write single character (Print interface)
    virtual size_t write(const uint8_t *buffer, size_t size) = 0; // Write buffer of characters (Print interface)

private:
    static const uint8_t MUTED = 0x80; // Bit of _threshold that mute() sets

    uint8_t _threshold = LOGGER_LEVEL_DEBUG; // Lowest level that is logged; with MUTED set it lies above every level

protected:
    // Whether a line of a level is logged: the logger is not muted and the level is not below its minimum level
    bool _accepts(Level level) const
    {
        return level >= _threshold;
    }

    // Log a message that is already formatted. A logger that can write such a
    // message out as it is overrides this, so that the message is not formatted
    // into a second buffer on its way. The default hands it to the level
    // methods as the argument of "%s".
    virtual void _logFormatted(Level level, const char *message)
    {
        _dispatch(level, message);
    }

    // Hand a formatted message to another logger, unless that logger drops the lines of the level
    static void _forwardFormatted(ILogger &logger, Level level, const char *message)
    {
        if (logger._accepts(level))
        {
            logger._logFormatted(level, message);
        }
    }

    static const uint8_t LEVEL_PREFIX_SIZE = 8; // Bytes of the prefix of a level, the terminating zero included

    // Prefix the loggers of the library start a line of a level with, as "[INFO] ". It is held in flash, once for all of them
    static const __FlashStringHelper *_levelPrefix(Level level);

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
    // on its way through loggers that override _logFormatted(). A line the
    // logger drops is not formatted.
    void _formatFlash(Level level, const __FlashStringHelper *fmt, va_list args)
    {
        if (fmt == nullptr || !_accepts(level))
        {
            return;
        }

        char formatted[LOG_MESSAGE_SIZE];
        vsnprintf_P(formatted, sizeof(formatted), (const char *)fmt, args);
        formatted[sizeof(formatted) - 1] = '\0';
        _logFormatted(level, formatted);
    }
};

#endif /* ILOGGER_H */