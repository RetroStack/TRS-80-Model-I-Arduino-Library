/*
 * Support Report Example
 *
 * Prints the facts a bug report asks for: the library version, the compiler, the chip, free memory,
 * the display, the SD card, the joystick and buttons, and the Model I. Once at start and again
 * on SELECT.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <avr/boot.h> // boot_signature_byte_get()
#include <M1Shield.h>
#include <M1Version.h>
#include <Model1.h>
#include <SDCard.h> // M1Shield.getSDCardStatus() and SDCard.getStatusText(): the SD code is built only with this include
#include <SerialLogger.h>
#include <utils.h> // freeMemory(), uint8ToHex()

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

// Model1.logState() and the begin() calls report through this logger
SerialLogger logger;

// What M1Shield.begin() returned
bool displayStarted = false;

void setup()
{
    Serial.begin(115200);
    Serial.println(F("=== Support Report Example ==="));

    // Before the begin() calls, so that what they report is logged
    M1Shield.setLogger(logger);
    Model1.setLogger(logger);

    displayStarted = M1Shield.begin(displayProvider);

    // Leaves every line of the bus an input; nothing is driven. TEST*, WAIT*
    // and INT* get their pull-ups, and begin() warns about each one that
    // still reads low.
    Model1.begin();

    if (displayStarted)
    {
        // Text on the panel shows that it draws, which begin() cannot tell.
        // Each line fits the 21 columns of a 128x64 panel.
        Adafruit_GFX &gfx = M1Shield.getGFX();
        gfx.fillScreen(M1Shield.convertColor(0x0000));
        gfx.setTextColor(M1Shield.convertColor(0xFFFF));
        gfx.setTextSize(1);
        gfx.setCursor(0, 0);
        gfx.print(F("Report on Serial"));
        gfx.setCursor(0, 10);
        gfx.print(F("[S] Print again"));
        M1Shield.display();
    }

    printReport();
}

void loop()
{
    M1Shield.loop();

    if (M1Shield.wasSelectPressed())
    {
        printReport();
    }
}

// Print the report, one fact per line
void printReport()
{
    char hex[3];

    Serial.println();
    Serial.println(F("--- Support report ---"));

    Serial.print(F("Library version: "));
    Serial.println(F(M1_VERSION_STRING));

    // The version number the IDE or arduino-cli hands to the compiler, and
    // the version of avr-gcc
    Serial.print(F("ARDUINO: "));
    Serial.println(ARDUINO);
    Serial.print(F("Compiler: avr-gcc "));
    Serial.println(F(__VERSION__));

    // The clock and the board entry the sketch was built for. The bus timing
    // counts on 16 MHz, and a core that lets the clock be chosen only warns
    // about another one, a warning the IDE hides at its default setting
    Serial.print(F("Clock: "));
    Serial.print(F_CPU);
    Serial.println(F(" Hz"));
#if defined(ARDUINO_AVR_MEGA2560)
    Serial.println(F("Board: Arduino Mega or Mega 2560"));
#elif defined(ARDUINO_AVR_ADK)
    Serial.println(F("Board: Arduino Mega ADK"));
#else
    Serial.println(F("Board: another board entry"));
#endif

    // The signature row of the chip: 1E 98 01 is an ATmega2560
    Serial.print(F("MCU signature:"));
    for (uint8_t address = 0; address <= 4; address += 2)
    {
        Serial.print(' ');
        Serial.print(uint8ToHex(boot_signature_byte_get(address), hex));
    }
    Serial.println();

    Serial.print(F("Free memory: "));
    Serial.print(freeMemory());
    Serial.println(F(" bytes"));

    // The name of a provider carries the size of its panel
    Serial.print(F("Display: "));
    Serial.print(displayProvider.getName());
    Serial.println(displayStarted ? F(", begin() returned true") : F(", begin() returned false"));

    // A card mounted once counts as mounted until the next reset; a card put
    // in after a report that found none is found by the next one
    Serial.print(F("SD card: "));
    Serial.println(SDCard.getStatusText(M1Shield.getSDCardStatus()));

    // Each axis reads from 0 to 255, and 100 to 155 is the center. The axis
    // pins have no pull-up: on a shield without a stick they float
    Serial.print(F("Joystick: X "));
    Serial.print(M1Shield.getJoystickX());
    Serial.print(F(", Y "));
    Serial.println(M1Shield.getJoystickY());

    // The buttons held at this moment, read as levels, which need no
    // activateJoystick(); SELECT reads as down when it asked for this report
    uint8_t held = 0;
    Serial.print(F("Buttons down:"));
    printIfDown(M1Shield.isMenuPressed(), F("MENU"), held);
    printIfDown(M1Shield.isSelectPressed(), F("SELECT"), held);
    printIfDown(M1Shield.isLeftPressed(), F("LEFT"), held);
    printIfDown(M1Shield.isRightPressed(), F("RIGHT"), held);
    printIfDown(M1Shield.isUpPressed(), F("UP"), held);
    printIfDown(M1Shield.isDownPressed(), F("DOWN"), held);
    printIfDown(M1Shield.isJoystickPressed(), F("JOYSTICK"), held);
    if (held == 0)
    {
        Serial.print(F(" none"));
    }
    Serial.println();

    Serial.print(F("Model I powered: "));
    Serial.println(Model1.isPowered() ? F("yes") : F("no"));

    // The direction and level of every bus line, through the logger
    Model1.logState();

    Serial.println(F("--- End of report, SELECT prints it again ---"));
}

// Print the name of a button that is down, and count it
void printIfDown(bool down, const __FlashStringHelper *name, uint8_t &held)
{
    if (down)
    {
        Serial.print(' ');
        Serial.print(name);
        held++;
    }
}
