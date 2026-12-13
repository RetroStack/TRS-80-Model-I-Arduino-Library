/*
 * M1Shield Comprehensive LoggerScreen Example
 *
 * Visual logging with the rotational buffer that keeps log history.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <LoggerScreen.h>
#include <utils.h> // freeMemory()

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

// The logger screen. M1Shield owns it once setScreen() has it and deletes it
// when another screen takes over. This sketch never shows another screen, so
// the pointer stays good for as long as the sketch runs. A sketch that does
// leave its logger screen logs through logger->asLogger() instead: that
// ILogger outlives the screen and drops what it is given afterwards, until
// attachLogger() hands it to the next logger screen the sketch makes.
LoggerScreen *logger;

// Variables for demonstrating rotational buffer
int messageCount = 0;
unsigned long lastLogTime = 0;

void setup()
{
    // Initialize serial for debugging
    Serial.begin(115200);
    Serial.println(F("=== Comprehensive LoggerScreen Example ==="));

    // Initialize M1Shield
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
    else
    {
        Serial.println(F("M1Shield initialized"));
    }

    // Create logger screen with title
    logger = new (std::nothrow) LoggerScreen(F("Logger with Buffer"));
    if (!logger)
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }

    // Configure rotational buffer for 15 log entries
    logger->setLogBufferSize(15);
    Serial.print(F("Log buffer: ")); // The size the screen has: 0 if it found no memory for 15
    Serial.print(logger->getLogBufferSize());
    Serial.println(F(" entries"));

    // Configure logger options. Timestamps keep their default: shown, except
    // on a small display, where they would leave a message 8 of 21 columns.
    logger->setColorCodingEnabled(true); // Use color coding
    logger->setTextSize(1);              // Small text for more lines

    // Pre-fill buffer with some log entries BEFORE activating screen
    // This demonstrates the buffer's ability to capture logs when screen is
    // inactive. The sketch has no configuration and no network: the lines
    // about them are made up and say "(demo)".
    Serial.println(F("Pre-filling buffer with historical logs..."));
    logger->infoF(F("System initialization started"));
    logger->debugF(F("Loading configuration (demo)"));
    logger->infoF(F("Configuration loaded (demo)"));
    logger->infoF(F("Free memory: %d bytes"), freeMemory()); // Measured, not made up
    logger->infoF(F("Network module ready (demo)"));
    logger->errF(F("WiFi connection failed (demo)"));
    logger->warnF(F("Retrying network (demo)"));
    logger->infoF(F("Network connected (demo)"));
    logger->debugF(F("System startup complete"));
    logger->infoF(F("Ready for user interaction"));

    Serial.println(F("Buffer pre-filled"));
    Serial.print(F("Buffer contains "));
    Serial.print(logger->getLogBufferCount());
    Serial.println(F(" entries"));

    // Wait 2 seconds to simulate time passing
    delay(2000);

    // NOW activate the screen: open() shows the newest buffered lines that fit
    // one page. Its footer would offer "[M] Back" if a back screen were set;
    // this logger is the only screen and sets none, so the footer is empty.
    Serial.println(F("Activating logger screen"));
    M1Shield.setScreen(logger);

    // A buffer that found no memory kept no line, and nothing is replayed
    Serial.print(F("Logger screen activated"));
    if (logger->getLogBufferCount() > 0)
    {
        Serial.print(F(" with buffer replay"));
    }
    Serial.println();
    Serial.print(F("New entries follow every 4 seconds; the buffer keeps the last "));
    Serial.println(logger->getLogBufferSize());
}

void loop()
{
    // Handle M1Shield processing
    M1Shield.loop();

    unsigned long currentTime = millis();

    // Continue logging new messages every 4 seconds after screen activation,
    // where there was memory for the screen
    if (logger != nullptr && currentTime - lastLogTime >= 4000)
    {
        lastLogTime = currentTime;
        messageCount++;

        // Demonstrate different log levels. The sketch has no sensor: the
        // warning and the error are made up and say "(demo)".
        switch (messageCount % 6)
        {
        case 1:
            logger->infoF(F("Runtime message #%d"), messageCount);
            break;
        case 2:
            logger->debugF(F("Processing cycle %d complete"), messageCount);
            break;
        case 3:
            logger->warnF(F("Message #%d: Temperature high (demo)"), messageCount);
            break;
        case 4:
            logger->infoF(F("Message #%d: %d bytes free"), messageCount, freeMemory()); // Measured
            break;
        case 5:
            logger->errF(F("Message #%d: Sensor timeout (demo)"), messageCount);
            break;
        case 0:
            logger->infoF(F("Status: uptime %lu s"), millis() / 1000);
            break;
        }

        // Show buffer status in serial
        Serial.print(F("Buffer status: "));
        Serial.print(logger->getLogBufferCount());
        Serial.print(F("/"));
        Serial.print(logger->getLogBufferSize());
        Serial.println(F(" entries"));

        // Reset counter after 30 messages to prevent overflow
        if (messageCount >= 30)
        {
            messageCount = 0;
            logger->infoF(F("Session complete - restarting message cycle"));
        }
    }
}
