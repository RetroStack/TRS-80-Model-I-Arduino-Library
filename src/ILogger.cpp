/*
 * ILogger.cpp - Interface for a logger
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "ILogger.h"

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
