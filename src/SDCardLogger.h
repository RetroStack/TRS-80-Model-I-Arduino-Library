/*
 * SDCardLogger.h - Class for logging to a file on the SD card
 * Authors: Ven Reddy, Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef SD_CARD_LOGGER_H
#define SD_CARD_LOGGER_H

#include <Arduino.h>
#include <SD.h>
#include "ILogger.h"

// Why an SDCardLogger takes no lines, as getFailure() tells it
enum SDCardLoggerFailure : uint8_t
{
    SD_LOGGER_OK,      // Nothing has failed: lines are written
    SD_LOGGER_NO_NAME, // The file name is missing or longer than 31 characters
    SD_LOGGER_NO_CARD, // begin() could not mount the card; SDCard.getStatus() says why
    SD_LOGGER_NO_OPEN, // The file could not be opened for writing, by begin() or for a line
    SD_LOGGER_NO_WRITE // The card did not take all of a line
};

class SDCardLogger : public ILogger
{
private:
    static const uint8_t FILENAME_SIZE = 32; // Bytes kept for the path of the log file, the terminating zero included
    static const uint8_t LINE_SIZE = 64;     // Characters of the Print path held back until their line ends

    char _filename[FILENAME_SIZE];               // Path of the log file, empty when the one given does not fit
    char _line[LINE_SIZE];                       // Characters written through the Print path whose line has not ended yet
    uint8_t _lineLength = 0;                     // Number of characters held in _line
    bool _timestamps = false;                    // Whether a log line starts with the time since power-on
    bool _sessionPending = false;                // Set by begin(): the session marker is still to be written, which happens with timestamps only
    bool _afterCarriageReturn = false;           // Whether the last character written through the Print path was a carriage return
    SDCardLoggerFailure _failure = SD_LOGGER_OK; // Why the file cannot be written; the card is left alone until begin() succeeds

    void _append(const __FlashStringHelper *prefix, const char *message);                          // Append the session marker if it is due, the characters held back and, if given, a log line to the file with one open
    void _reportFailure(const __FlashStringHelper *before, const __FlashStringHelper *detail, const __FlashStringHelper *after, bool stopped) const; // Say on Serial why the card takes no lines: an error line with detail, or the path of the file where detail is nullptr, between two texts held in flash and, if stopped, that no more lines are written until begin() succeeds; nothing while Serial does not transmit

protected:
    void _logFormatted(Level level, const char *message) override; // Append a formatted message as one line, unless muted or below the minimum level

public:
    explicit SDCardLogger(const char *filename = "log.txt");    // Constructor with optional filename, which is copied
    explicit SDCardLogger(String filename);                     // Constructor with filename from Arduino String object, which is copied
    explicit SDCardLogger(const __FlashStringHelper *filename); // Constructor with filename from FlashString (F() macro), which is copied
    explicit SDCardLogger(decltype(nullptr));                   // Constructor for nullptr, which leaves the logger without a file as a null filename does

    bool begin();          // Initialize SD card and open the log file for writing once; false when either fails, which is said on Serial if the sketch has started it
    bool isFailed() const; // Check if the logger has stopped: begin() failed, or the file could not be opened or written since; every line is dropped until a begin() succeeds

    const char *getFilename() const;        // Get the path of the log file as it was copied; empty when the one given was missing or did not fit
    SDCardLoggerFailure getFailure() const; // Get why the logger has stopped, SD_LOGGER_OK while it has not; isFailed() is true for every other value

    void info(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Log informational message to SD card
    void warn(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));  // Log warning message to SD card
    void err(const char *fmt, ...) override __attribute__((format(printf, 2, 3)));   // Log error message to SD card
    void debug(const char *fmt, ...) override __attribute__((format(printf, 2, 3))); // Log debug message to SD card

    // Keep the String overloads of ILogger beside the overrides above
    using ILogger::debug;
    using ILogger::err;
    using ILogger::info;
    using ILogger::warn;

    size_t write(uint8_t ch) override;                         // Write single character to SD card when its line ends; 0 when muted or failed
    size_t write(const uint8_t *buffer, size_t size) override; // Write buffer of characters to SD card, one open per line; 0 when muted or failed; a failure inside the call drops the characters behind it
    void flush() override;                                     // Write a line that has not ended yet to SD card

    // Keep the other forms of write() of ILogger beside the two overrides above: a text, a buffer of char and a number
    using ILogger::write;

    void setTimestampEnabled(bool enabled); // Start each log line with the time since power-on as HH:MM:SS, and each run with one session marker line (off by default); the Print path is written as it is
    bool isTimestampEnabled() const;        // Check if log lines start with a timestamp
};

#endif /* SD_CARD_LOGGER_H */
