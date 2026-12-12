/*
 * ILogger.cpp - Interface for a logger
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "ILogger.h"

// No logger is made before the constructors of the global objects run
bool ILogger::_anyCreated = false;

// Prefix the loggers of the library start a line of a level with
//
// The label between the brackets has four characters at every level, so that
// the messages line up. A value that is no level gets the prefix of an
// informational line.
const __FlashStringHelper *ILogger::_levelPrefix(Level level)
{
    // In the order of Level
    static const char PREFIXES[][LEVEL_PREFIX_SIZE] PROGMEM = {"[DBUG] ", "[INFO] ", "[WARN] ", "[ERR ] "};

    return (const __FlashStringHelper *)PREFIXES[level > LOGGER_LEVEL_ERROR ? LOGGER_LEVEL_INFO : level];
}

// Format a line into the one buffer a line takes up and log the result
//
// The level methods of the loggers of the library call it, and the F() forms
// through _formatFlash(): one formatter, with its buffer of LOG_MESSAGE_SIZE
// bytes on the stack, for all of them.
void ILogger::_format(Level level, const char *fmt, va_list args, bool inFlash)
{
    if (fmt == nullptr || !_accepts(level))
    {
        return;
    }

    char formatted[LOG_MESSAGE_SIZE];
    if (inFlash)
    {
        vsnprintf_P(formatted, sizeof(formatted), fmt, args);
    }
    else
    {
        vsnprintf(formatted, sizeof(formatted), fmt, args);
    }
    // Both end what they write with a zero, also a message they cut off
    _logFormatted(level, formatted);
}

// The F() forms and _formatFlash() are defined here, each in a section of
// its own on the ATmega, and the four F() forms are not cloned. A sketch that
// makes no logger calls none of them, but the compiler learns that only when
// it has already emitted them; the link runs without a section per function,
// so a body defined in the header, or one cloned for a constant format such
// as Model1's STEP_FORMAT, stayed in such a sketch with its text, about 140
// bytes. In sections of their own the linker drops them. Keep both
// attributes and keep the bodies out of the header: on an inline body the
// link drops the section. The host compilers take neither attribute.
#if defined(__AVR__)
#define M1_LOG_SECTION(name) __attribute__((section(".text.M1.ILogger." #name)))
#define M1_LOG_NOCLONE __attribute__((noclone))
#else
#define M1_LOG_SECTION(name)
#define M1_LOG_NOCLONE
#endif

// Log informational message from FlashString (F() macro)
M1_LOG_SECTION(infoF) M1_LOG_NOCLONE void ILogger::infoF(const __FlashStringHelper *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _formatFlash(LOGGER_LEVEL_INFO, fmt, args);
    va_end(args);
}

// Log warning message from FlashString (F() macro)
M1_LOG_SECTION(warnF) M1_LOG_NOCLONE void ILogger::warnF(const __FlashStringHelper *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _formatFlash(LOGGER_LEVEL_WARN, fmt, args);
    va_end(args);
}

// Log error message from FlashString (F() macro)
M1_LOG_SECTION(errF) M1_LOG_NOCLONE void ILogger::errF(const __FlashStringHelper *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _formatFlash(LOGGER_LEVEL_ERROR, fmt, args);
    va_end(args);
}

// Log debug message from FlashString (F() macro)
M1_LOG_SECTION(debugF) M1_LOG_NOCLONE void ILogger::debugF(const __FlashStringHelper *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    _formatFlash(LOGGER_LEVEL_DEBUG, fmt, args);
    va_end(args);
}

// Format a format string held in flash into the one buffer a line takes up
// and log the result; a line that the logger drops is not formatted
M1_LOG_SECTION(_formatFlash) void ILogger::_formatFlash(Level level, const __FlashStringHelper *fmt, va_list args)
{
    _format(level, (const char *)fmt, args, true);
}

#undef M1_LOG_SECTION
#undef M1_LOG_NOCLONE

// Format an informational line and log it through _logFormatted()
void FormatLogger::info(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _format(LOGGER_LEVEL_INFO, fmt, arguments, false);
    va_end(arguments);
}

// Format a warning and log it through _logFormatted()
void FormatLogger::warn(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _format(LOGGER_LEVEL_WARN, fmt, arguments, false);
    va_end(arguments);
}

// Format an error line and log it through _logFormatted()
void FormatLogger::err(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _format(LOGGER_LEVEL_ERROR, fmt, arguments, false);
    va_end(arguments);
}

// Format a debug line and log it through _logFormatted()
void FormatLogger::debug(const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    _format(LOGGER_LEVEL_DEBUG, fmt, arguments, false);
    va_end(arguments);
}
