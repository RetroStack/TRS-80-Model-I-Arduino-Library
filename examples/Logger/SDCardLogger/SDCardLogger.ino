/*
 * M1Shield SDCardLogger Example
 *
 * Logs to a file on the SD card and to the Serial Monitor at once.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

// First, tell the system which display you have.
// Uncomment exactly one and comment out the rest.

// For ST7789 240x320 displays (most common, landscape becomes 320x240)
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;

// For ST7789 240x240 square displays
// #include <Display_ST7789_240x240.h>
// Display_ST7789_240x240 displayProvider;

// For ST7789 320x170 wide displays (landscape)
// #include <Display_ST7789_320x170.h>
// Display_ST7789_320x170 displayProvider;

// For smaller ST7735 128x160 displays (landscape becomes 160x128)
// #include <Display_ST7735.h>
// Display_ST7735 displayProvider;

// For large ST7796 320x480 displays (landscape becomes 480x320)
// #include <Display_ST7796.h>
// Display_ST7796 displayProvider;

// For ILI9325 240x320 displays (pins as the SPI panels, landscape becomes 320x240)
// #include <Display_ILI9325.h>
// Display_ILI9325 displayProvider;

// For ILI9341 240x320 displays (landscape becomes 320x240)
// #include <Display_ILI9341.h>
// Display_ILI9341 displayProvider;

// For large HX8357 320x480 displays (portrait: the provider keeps rotation 0)
// #include <Display_HX8357.h>
// Display_HX8357 displayProvider;

// For monochrome SSD1306 OLED displays (128x64) on SPI, header J4; on I2C,
// header J5, declare displayProvider(false), or (false, 0x3D)
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

// For monochrome SH1106 OLED displays (128x64) on I2C, header J5, at 0x3C, or
// (false, 0x3D); on SPI, header J4, declare displayProvider(true)
// #include <Display_SH1106.h>
// Display_SH1106 displayProvider;

#include <M1Shield.h>
#include <SDCardLogger.h>
#include <SerialLogger.h>
#include <CompositeLogger.h>

// The logger for the card, with the file it appends to. The SD library opens
// 8.3 names only: up to 8 characters, a dot and up to 3 more. With a name
// such as "session_log.txt" begin() fails. F() cannot stand outside a
// function, so the name is an array in flash. The messages below take it
// from the logger with getFilename(), so it is changed here alone.
const char LOG_NAME[] PROGMEM = "DEMO.LOG";
SDCardLogger sdLogger((const __FlashStringHelper *)LOG_NAME);

// The logger for the Serial Monitor
SerialLogger serialLogger;

// Hands every line to the loggers registered with it
CompositeLogger logger;

const unsigned long HEARTBEAT_INTERVAL = 5000; // Milliseconds between two lines logged in loop()

unsigned long lastHeartbeat = 0; // When loop() logged its last line
uint16_t heartbeats = 0;         // Lines loop() has logged

void setup()
{
    Serial.begin(115200);
    Serial.println(F("=== SDCardLogger Example ==="));

    // The shield is set up before the card is used
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
    drawHint();

    // Timestamps are off unless asked for. With them, a log line in the file
    // starts with the time since power-on, and each run with one marker line
    // that tells it from the run before. The Serial logger has the same
    // switch; it stays off here, so the two outputs can be compared.
    sdLogger.setTimestampEnabled(true);

    // A line on the card costs an open, a write and a close of the file.
    // Debug lines stay off the card; the Serial logger keeps the default
    // minimum level, at which every line passes.
    sdLogger.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO);

    startSDLog();

    logger.addLogger(&serialLogger);
    logger.addLogger(&sdLogger);

    // The four levels. The F forms keep the format string in flash.
    logger.debugF(F("Debug lines stay off the card"));
    logger.infoF(F("Sketch started"));
    logger.warnF(F("A warning with a number: %d"), 42);
    logger.errF(F("An error with an address: 0x%04X"), 0x3C00);

    // A logger is also a Print. Printed text has no level, no prefix and no
    // timestamp. The SD logger holds it back until its line ends and then
    // writes the whole line with one open of the file.
    logger.print(F("Printed at "));
    logger.print(millis());
    logger.println(F(" ms"));

    // Text whose line has not ended is still held back. flush() writes it
    // now, which is what to do before the card is taken out.
    logger.print(F("No line end here"));
    logger.flush();
    logger.println();

    // mute() drops everything, log lines and printed text, until unmute().
    // Here only the SD logger is muted, so the line reaches Serial alone.
    sdLogger.mute();
    logger.infoF(F("The SD logger is muted: Serial only"));
    sdLogger.unmute();
    logger.infoF(F("On the card again"));
}

void loop()
{
    // One line every few seconds: the card is too slow for a line per pass
    if (millis() - lastHeartbeat >= HEARTBEAT_INTERVAL)
    {
        lastHeartbeat = millis();
        heartbeats++;
        logger.infoF(F("Heartbeat %u"), heartbeats);
    }

    // Take the card out while this runs: the SD logger says so once on Serial
    // and drops its lines from then on, while Serial keeps getting them. It
    // does not look for the card again by itself. Put the card back and press
    // MENU, and begin() mounts it again.
    //
    // Take it out between two Heartbeat lines, a second or more after one has
    // appeared and not when the next is due. Serial gets a line just before
    // the SD logger opens the file for it, so a line that appears is being
    // written at that moment. A card that is pulled during the write can lose
    // the line, and its file system may need a repair on a computer.
    if (M1Shield.wasMenuPressed())
    {
        startSDLog();
    }
}

// Mount the card and create the log file, and say on Serial how that went
void startSDLog()
{
    if (sdLogger.begin())
    {
        Serial.print(F("SD log ready: lines go to "));
        Serial.print(sdLogger.getFilename());
        Serial.println(F("."));
    }
    else
    {
        // The logger has said why on Serial, in its own error line: no card,
        // a card that does not answer, no FAT volume, or a file that cannot
        // be opened. It takes calls all the same and drops every line until
        // a begin() succeeds.
        Serial.println(F("SD log not available: lines go to Serial only."));
        Serial.println(F("Fix the card (see the error above), then press MENU to try again."));
    }
}

// Say on the panel what runs here; the log itself is on Serial and on the card
void drawHint()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    gfx.fillScreen(M1Shield.convertColor(0x0000));
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);
    gfx.setCursor(4, 4);
    gfx.print(F("SDCardLogger"));
    gfx.setCursor(4, 20);
    gfx.print(F("Log file: "));
    gfx.print(sdLogger.getFilename());
    gfx.setCursor(4, 36);
    gfx.print(F("[M] Mount the card"));

    // A TFT panel shows the text as it is drawn, a buffered panel (the OLEDs)
    // only now
    M1Shield.display();
}
