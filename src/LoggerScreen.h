/*
 * LoggerScreen.h - Console screen with logging functionality
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef LOGGER_SCREEN_H
#define LOGGER_SCREEN_H

#include "ConsoleScreen.h"
#include "ILogger.h"

// A console screen with logging functionality compatible with ILogger
class LoggerScreen : public ConsoleScreen
{
private:
    bool _showTimestamps;     // Choice made with setTimestampEnabled(); without one the size of the display decides
    bool _timestampsExplicit; // True once setTimestampEnabled() has been called
    bool _useColorCoding;     // Whether to use color coding for different log levels
    uint8_t _textSize;        // Text size asked for, which the rows of a log line are laid out for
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

    // Color definitions for log levels
    static const uint16_t COLOR_INFO = UI_COLOR_LOG_INFO_FG;           // White for info messages
    static const uint16_t COLOR_WARN = UI_COLOR_LOG_WARN_FG;           // Yellow for warnings
    static const uint16_t COLOR_ERROR = UI_COLOR_LOG_ERROR_FG;         // Red for errors
    static const uint16_t COLOR_DEBUG = UI_COLOR_LOG_DEBUG_FG;         // Cyan for debug messages
    static const uint16_t COLOR_TIMESTAMP = UI_COLOR_LOG_TIMESTAMP_FG; // Light gray for timestamps

public:
    enum LogLevel
    {
        LEVEL_INFO,
        LEVEL_WARN,
        LEVEL_ERROR,
        LEVEL_DEBUG
    };

private:
    static uint16_t _levelColor(ILogger::Level level); // Color of the lines of a level

    uint16_t _getColumns() const; // Characters a row of the console takes

    void _logMessage(ILogger::Level level, const char *fmt, va_list args, bool flashFormat = false); // Internal helper to format and display log messages; flashFormat for a format string held in flash
    void _logLine(ILogger::Level level, const char *message);                                        // Buffer a formatted message and display it if the screen is active

    void _addToBuffer(ILogger::Level level, unsigned long elapsed, const char *message); // Add entry to circular buffer
    void _replayBuffer();                                                                // Replay all buffered entries to console, without waiting for a page to be turned
    void _printLine(ILogger::Level level, unsigned long elapsed, const char *message);   // Print a log line on the console background: timestamp, level and message, laid out and colored as the settings are now

public:
    LoggerScreen(const char *title = "Logger");     // Constructor - create logger screen with optional title
    LoggerScreen(String title);                     // Constructor with title from Arduino String object
    LoggerScreen(const __FlashStringHelper *title); // Constructor with title from FlashString (F() macro)
    virtual ~LoggerScreen();                        // Destructor

    bool open() override; // Override to replay buffered entries when opening

    void setTimestampEnabled(bool enabled); // Enable or disable timestamp display in log messages; lines already logged follow when they are replayed
    bool isTimestampEnabled() const;        // Check if timestamps are enabled: the choice made, or without one whether the display is larger than a small one

    void setColorCodingEnabled(bool enabled); // Enable or disable color coding: timestamps gray and each line in the color of its level, or all in the text color
    bool isColorCodingEnabled() const;        // Check if color coding is enabled

    void setTextSize(uint8_t size); // Set text size for subsequent output (a small display always shows size 1); the rows of a log line are laid out for it

    void resetTimestamp(); // Reset the timestamp reference point to current time

    // Rotational buffer management
    void setLogBufferSize(uint16_t size); // Set the size of the rotational log buffer (0 = disabled)
    uint16_t getLogBufferSize() const;    // Get current buffer size
    void clearLogBuffer();                // Clear all entries from the log buffer
    uint16_t getLogBufferCount() const;   // Get number of entries currently in buffer

    // Logging interface (compatible with ILogger but not inheriting)
    void info(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    void warn(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    void err(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
    void debug(const char *fmt, ...) __attribute__((format(printf, 2, 3)));

    // The String and F() forms its three sibling loggers expose. LoggerScreen
    // does not inherit ILogger, so it could not pick them up the way they do;
    // without them the example kept every literal in SRAM.
    void info(String message);
    void warn(String message);
    void err(String message);
    void debug(String message);

    void infoF(const __FlashStringHelper *fmt, ...);
    void warnF(const __FlashStringHelper *fmt, ...);
    void errF(const __FlashStringHelper *fmt, ...);
    void debugF(const __FlashStringHelper *fmt, ...);

    // The adapter is created by the first call and is never deleted, because
    // whoever was given the pointer (M1Shield, a CompositeLogger, Model1) may
    // keep it for longer than this screen lives. Once the screen is destroyed
    // the adapter takes every call and does nothing. The few bytes of the
    // adapter stay allocated for each LoggerScreen that handed one out.
    ILogger *asLogger(); // Get an ILogger adapter for this LoggerScreen, nullptr when there is no memory for it

private:
    // Inner class that implements ILogger and forwards to the parent LoggerScreen
    class LoggerAdapter;
    LoggerAdapter *_loggerAdapter; // Adapter handed out by asLogger(), nullptr until then
};

#endif /* LOGGER_SCREEN_H */
