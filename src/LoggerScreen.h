/*
 * LoggerScreen.h - Console screen with logging functionality
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef LOGGER_SCREEN_H
#define LOGGER_SCREEN_H

#include <Arduino.h>
#include "ConsoleScreen.h"
#include "ILogger.h"

// A console screen with logging functionality compatible with ILogger
class LoggerScreen : public ConsoleScreen
{
private:
    class LoggerAdapter; // ILogger that asLogger() hands out; it forwards to this screen

    bool _showTimestamps;     // Choice made with setTimestampEnabled(); without one the size of the display decides
    bool _timestampsExplicit; // True once setTimestampEnabled() has been called
    bool _useColorCoding;     // Whether to use color coding for different log levels
    bool _replaying;          // True while open() replays the buffer: a line logged then is drawn, not kept
    unsigned long _startTime; // Start time for relative timestamps

    // Rotational logging buffer
    struct LogEntry
    {
        char *message;         // Dynamically allocated message, without timestamp and level
        unsigned long elapsed; // Time since the start time at which it was logged (ms)
        uint8_t level;         // ILogger::Level it was logged at
    };

    LogEntry *_logBuffer;  // Circular buffer for log entries
    uint16_t _bufferSize;  // Size of the log buffer (0 = disabled)
    uint16_t _bufferHead;  // Head position in circular buffer
    uint16_t _bufferCount; // Number of entries currently in buffer

    LoggerAdapter *_loggerAdapter; // Adapter handed out by asLogger(), nullptr until then

    static uint16_t _levelColor(ILogger::Level level, uint16_t background); // Color of the lines of a level on a console background, light or dark

    uint16_t _getColumns() const; // Characters a row of the console takes
    uint8_t _getPrefixLength() const; // Characters of the timestamp and the level in front of the message of a line
    uint8_t _getLabelLength() const;  // Characters of the level a line shows in brackets

    void _logMessage(ILogger::Level level, const char *fmt, va_list args, bool flashFormat = false); // Format a line of the level methods of this screen and log it; flashFormat for a format string held in flash
    void _logLine(ILogger::Level level, const char *message);                                        // Buffer a formatted message and display it if the screen is active
    bool _takesLines() const;                                                                        // Whether a line logged now is shown or kept: the screen is open, or it has a buffer

    void _addToBuffer(ILogger::Level level, unsigned long elapsed, const char *message); // Add entry to circular buffer
    void _replayBuffer();                                                                // Replay the newest buffered entries that fit one page to the console, without waiting for a page to be turned
    void _printLine(ILogger::Level level, unsigned long elapsed, const char *message);   // Print a log line on the console background: timestamp, level and message, laid out and colored as the settings are now

public:
    // Log levels in the order of the four log methods, kept for compatibility: no method of this class takes one, and the
    // numbers differ from those of ILogger::Level, so one is not cast to the other
    enum LogLevel
    {
        LEVEL_INFO,  // Level of info()
        LEVEL_WARN,  // Level of warn()
        LEVEL_ERROR, // Level of err()
        LEVEL_DEBUG  // Level of debug()
    };

    LoggerScreen();                                          // Constructor - create logger screen with the title "Logger"
    explicit LoggerScreen(const char *title);                // Constructor with title
    explicit LoggerScreen(String title);                     // Constructor with title from Arduino String object
    explicit LoggerScreen(const __FlashStringHelper *title); // Constructor with title from FlashString (F() macro)
    explicit LoggerScreen(decltype(nullptr));                // Constructor for nullptr, which the C-string and the flash forms would both take: no title, as a null title
    ~LoggerScreen() override;                                // Destructor

    bool open() override; // Override to replay buffered entries when opening

    void setTimestampEnabled(bool enabled); // Enable or disable timestamp display in log messages; lines already logged follow when they are replayed
    bool isTimestampEnabled() const;        // Check if timestamps are enabled: the choice made, or without one whether the display is larger than a small one

    void setColorCodingEnabled(bool enabled); // Enable or disable color coding: timestamps gray and each line in the color of its level, or all in the text color
    bool isColorCodingEnabled() const;        // Check if color coding is enabled

    void resetTimestamp(); // Reset the timestamp reference point to current time

    // Rotational buffer management
    void setLogBufferSize(uint16_t size); // Set the size of the rotational log buffer (0 = disabled); it stays off where the heap has no room for it and 512 bytes more
    uint16_t getLogBufferSize() const;    // Get current buffer size
    void clearLogBuffer();                // Clear all entries from the log buffer
    uint16_t getLogBufferCount() const;   // Get number of entries currently in buffer
    void replayLogBuffer();               // Clear the page of an open screen and draw the newest buffered entries that fit it again, with the settings as they are now; nothing without entries or while closed

    // Logging interface (compatible with ILogger but not inheriting)
    void info(const char *fmt, ...) __attribute__((format(printf, 2, 3)));  // Log an informational line from a printf format
    void warn(const char *fmt, ...) __attribute__((format(printf, 2, 3)));  // Log a warning from a printf format
    void err(const char *fmt, ...) __attribute__((format(printf, 2, 3)));   // Log an error from a printf format
    void debug(const char *fmt, ...) __attribute__((format(printf, 2, 3))); // Log a debug line from a printf format

    void info(String message);  // Log an informational line from an Arduino String object, as it is
    void warn(String message);  // Log a warning from an Arduino String object, as it is
    void err(String message);   // Log an error from an Arduino String object, as it is
    void debug(String message); // Log a debug line from an Arduino String object, as it is

    void infoF(const __FlashStringHelper *fmt, ...);  // Log an informational line from a printf format in flash (F() macro)
    void warnF(const __FlashStringHelper *fmt, ...);  // Log a warning from a printf format in flash (F() macro)
    void errF(const __FlashStringHelper *fmt, ...);   // Log an error from a printf format in flash (F() macro)
    void debugF(const __FlashStringHelper *fmt, ...); // Log a debug line from a printf format in flash (F() macro)

    // The adapter is created by the first call and never deleted: whoever holds the pointer (M1Shield, a CompositeLogger, Model1) may
    // keep it for longer than this screen lives. Once the screen is destroyed, the adapter takes every call and does nothing, until
    // attachLogger() of another screen takes it over.
    ILogger *asLogger();                 // Get an ILogger adapter for this LoggerScreen, nullptr when there is no memory for it
    bool attachLogger(ILogger *adapter); // Take over the adapter of a LoggerScreen that is gone, which then logs here; false for any other logger or when this screen has another adapter
};

#endif /* LOGGER_SCREEN_H */
