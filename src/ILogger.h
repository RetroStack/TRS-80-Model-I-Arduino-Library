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
        LOGGER_LEVEL_DEBUG, // Detail for following what the code does
        LOGGER_LEVEL_INFO,  // What happened, in normal operation
        LOGGER_LEVEL_WARN,  // Something unexpected that the code carries on from
        LOGGER_LEVEL_ERROR  // Something that failed
    };

    virtual ~ILogger() {} // Lets a logger be deleted through this interface

    // Muting and the minimum level are kept here and are not virtual. The level
    // methods and write() of a logger each ask _accepts() or isMuted() first.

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
    // '%' in a String that is built at runtime would be read as a directive.

    // Log informational message from Arduino String object
    void info(String message)
    {
        _logString(LOGGER_LEVEL_INFO, message);
    }

    // Log warning message from Arduino String object
    void warn(String message)
    {
        _logString(LOGGER_LEVEL_WARN, message);
    }

    // Log error message from Arduino String object
    void err(String message)
    {
        _logString(LOGGER_LEVEL_ERROR, message);
    }

    // Log debug message from Arduino String object
    void debug(String message)
    {
        _logString(LOGGER_LEVEL_DEBUG, message);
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

    // Whether a logger pointer is set: not nullptr. In a sketch that makes no
    // logger object at all it is false without a test of the pointer, which
    // lets the compiler drop every line, and its text, that is logged only
    // when this is true. Inlined always: a call would keep the false from
    // the code that tests it.
    __attribute__((always_inline)) static inline bool isSet(const ILogger *logger)
    {
        return _anyCreated && logger != nullptr;
    }

    // Whether a line of a level would be logged: the logger pointer is set,
    // the logger is not muted and the level is not below its minimum level.
    // It asks that logger alone, not the loggers a CompositeLogger holds. In
    // a sketch that makes no logger object it is false as isSet() is, and
    // inlined always for the same reason.
    __attribute__((always_inline)) static inline bool accepts(const ILogger *logger, Level level)
    {
        return isSet(logger) && logger->_accepts(level);
    }

    // F() macro versions for a logger pointer that may be nullptr, which logs nothing. The arguments are
    // evaluated before that test: one that reads hardware or takes time belongs behind a test of the caller's own.

    // Log informational message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logInfoF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (isSet(logger))
        {
            logger->infoF(fmt, args...);
        }
    }

    // Log warning message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logWarnF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (isSet(logger))
        {
            logger->warnF(fmt, args...);
        }
    }

    // Log error message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logErrF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (isSet(logger))
        {
            logger->errF(fmt, args...);
        }
    }

    // Log debug message from FlashString (F() macro) to a logger that may be nullptr
    template <typename... Args>
    __attribute__((always_inline)) static inline void logDebugF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)
    {
        if (isSet(logger))
        {
            logger->debugF(fmt, args...);
        }
    }

    virtual size_t write(uint8_t ch) = 0;                         // Write single character (Print interface)
    virtual size_t write(const uint8_t *buffer, size_t size) = 0; // Write buffer of characters (Print interface)

    // Keep write(const char *) and write(const char *, size_t) of Print beside the two above, which hide them
    using Print::write;

    // The four forms for a number are the ones Serial has. A number is written as the one byte it is, its
    // low byte; with them write(0) is that byte, where it could as well be a text that is not there.

    // Write the low byte of an unsigned long as one character
    size_t write(unsigned long n)
    {
        return write((uint8_t)n);
    }

    // Write the low byte of a long as one character
    size_t write(long n)
    {
        return write((uint8_t)n);
    }

    // Write the low byte of an unsigned int as one character
    size_t write(unsigned int n)
    {
        return write((uint8_t)n);
    }

    // Write the low byte of an int, or a character, as one character
    size_t write(int n)
    {
        return write((uint8_t)n);
    }

private:
    static const uint8_t MUTED = 0x80; // Bit of _threshold that mute() sets

    // Whether a logger object was ever made. Only the constructor sets it, so
    // in a sketch that makes none nothing writes it and the compiler takes it
    // for the false it starts as.
    static bool _anyCreated;

    uint8_t _threshold = LOGGER_LEVEL_DEBUG; // Lowest level that is logged; with MUTED set it lies above every level

    // Hand the text of a String to the level method of its level, as the argument of "%s", unless the line is dropped
    void _logString(Level level, const String &message)
    {
        if (_accepts(level))
        {
            const char *text = message.c_str(); // nullptr for a String that could not be allocated, logged as an empty message
            _dispatch(level, (text != nullptr) ? text : "");
        }
    }

protected:
    // Every logger is made through this: it notes that there is a logger
    ILogger()
    {
        _anyCreated = true;
    }

    // Whether a line of a level is logged: the logger is not muted and the level is not below its minimum level
    bool _accepts(Level level) const
    {
        return level >= _threshold;
    }

    // Log a message that is already formatted, by default as the argument of
    // "%s" of a level method. A logger that can write it out as it is overrides this.
    // A logger whose level methods call _format() must override it: _format()
    // hands its message here, and the default would hand it back to the level
    // method, which recurses until the stack overflows.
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

    // Hand a formatted message to the level method of its level, as the argument of "%s"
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

    // Format a line into the one buffer a line takes up and log the result,
    // from a format held in RAM or, with inFlash, in flash. A null format
    // logs nothing, and a line that the logger drops is not formatted.
    // Virtual, so that the F() forms reach it through the logger object: a
    // sketch that makes no logger links no formatter. The result goes to
    // _logFormatted(), so a logger that calls this from its level methods,
    // or from its own override of it, overrides _logFormatted() as well.
    virtual void _format(Level level, const char *fmt, va_list args, bool inFlash);

    // Format a format string held in flash into the one buffer a line takes
    // up and log the result; a line that the logger drops is not formatted
    void _formatFlash(Level level, const __FlashStringHelper *fmt, va_list args)
    {
        _format(level, (const char *)fmt, args, true);
    }
};

// A logger whose level methods format a line with _format() and hand it to _logFormatted(), which a logger built on it implements
class FormatLogger : public ILogger
{
protected:
    void _logFormatted(Level level, const char *message) override = 0; // Log a message the level methods formatted; pure, because the default of ILogger hands it back to them, which recurses

public:
    void info(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Format an informational line and log it through _logFormatted()
    void warn(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Format a warning and log it through _logFormatted()
    void err(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));   // Format an error line and log it through _logFormatted()
    void debug(const char *fmt, ...) override __attribute__((format(printf, 2, 3))); // Format a debug line and log it through _logFormatted()

    // Keep the String overloads of ILogger beside the overrides above
    using ILogger::debug;
    using ILogger::err;
    using ILogger::info;
    using ILogger::warn;
};

#endif /* ILOGGER_H */
