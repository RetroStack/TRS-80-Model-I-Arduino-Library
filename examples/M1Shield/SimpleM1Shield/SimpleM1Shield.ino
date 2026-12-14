/*
 * Simple M1Shield Example
 *
 * Buttons, joystick, LED and display of the M1Shield, with every input reported on Serial and on the display.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <M1Shield.h>
#include <SDCard.h> // M1Shield.getSDCardStatus() and SDCard.getStatusText(): the SD code is built only with this include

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

// ===================================================================
// SETUP FUNCTION - Runs once when Arduino starts
// ===================================================================
void setup()
{
    // Start serial communication for debug messages
    Serial.begin(115200);

    Serial.println(F("=== Simple M1Shield Example ==="));
    Serial.println(F("Learning M1Shield basics..."));
    Serial.println();

    // Show display information. The name of a provider carries the size of
    // its panel, as in "ST7789 320x240".
    Serial.print(F("Display: "));
    Serial.println(displayProvider.getName());

    // Initialize M1Shield hardware
    Serial.println(F("Initializing M1Shield..."));
    const bool displayStarted = M1Shield.begin(displayProvider);
    if (!displayStarted)
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Check for SD card. The status is "card mounted", "no card", "card
    // error" or "no FAT volume". An empty slot takes about two seconds to
    // answer.
    Serial.print(F("SD Card Status: "));
    Serial.println(SDCard.getStatusText(M1Shield.getSDCardStatus()));

    // Draw simple test display
    drawSimpleDisplay();

    if (displayStarted)
    {
        Serial.println(F("M1Shield ready!"));
    }
    Serial.println(F("Press buttons and move joystick..."));
    Serial.println(F("====================================="));
}

// ===================================================================
// LOOP FUNCTION - Runs continuously
// ===================================================================
void loop()
{
    // Check for input and provide feedback
    checkButtons();
    checkJoystick();
    updateLED();

    // Read the inputs about every 10 ms. A tap, which lasts some tens of
    // milliseconds, is seen; the bounce of a contact, a few milliseconds, is
    // shorter than the time between two reads, so it does not show as a
    // second press.
    delay(10);
}

// ===================================================================
// DISPLAY FUNCTIONS
// ===================================================================
void drawSimpleDisplay()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Clear screen
    gfx.fillScreen(M1Shield.convertColor(0x0000));

    // A small display (128 pixels or less either way, as the OLEDs are) gets
    // the title at text size 1 and the three lines from its top left corner,
    // 16 rows apart: 21 characters fit a line there
    const bool small = RenderTarget::isSmallSize(M1Shield.getScreenWidth(), M1Shield.getScreenHeight());
    const int16_t x = small ? 0 : 10;

    // Title
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(small ? 1 : 2);
    gfx.setCursor(x, small ? 0 : 10);
    gfx.print(F("Simple M1Shield"));

    // Instructions
    gfx.setTextSize(1);
    gfx.setCursor(x, small ? 16 : 40);
    gfx.print(F("Press buttons to test"));

    // Status line. It reads "Status: Ready" until the first input, and
    // shows the last input from then on.
    drawStatus(F("Status"), F("Ready"));
}

// Write the status line of the display: a name and, behind it, a state
void drawStatus(const __FlashStringHelper *name, const __FlashStringHelper *state)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    // The third line of the display, laid out as in drawSimpleDisplay()
    const bool small = RenderTarget::isSmallSize(M1Shield.getScreenWidth(), M1Shield.getScreenHeight());
    const int16_t x = small ? 0 : 10;
    const int16_t y = small ? 32 : 60;

    // Clear the line first: a panel keeps what was drawn on it, and the new
    // text would be written over the old one. A character at text size 1 is
    // 8 rows high.
    gfx.fillRect(0, y, M1Shield.getScreenWidth(), 8, M1Shield.convertColor(0x0000));

    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);
    gfx.setCursor(x, y);
    gfx.print(name);
    gfx.print(F(": "));
    gfx.print(state);

    // Push the drawing to the panel. A TFT panel shows it as it is drawn, a
    // buffered panel (the OLEDs) only now.
    M1Shield.display();
}

// ===================================================================
// INPUT FUNCTIONS
// ===================================================================
void checkButtons()
{
    static bool lastMenu = false, lastSelect = false, lastUp = false, lastDown = false;
    static bool lastLeft = false, lastRight = false;

    reportButton(F("Menu"), M1Shield.isMenuPressed(), lastMenu);
    reportButton(F("Select"), M1Shield.isSelectPressed(), lastSelect);

    // Directional buttons
    reportButton(F("Up"), M1Shield.isUpPressed(), lastUp);
    reportButton(F("Down"), M1Shield.isDownPressed(), lastDown);
    reportButton(F("Left"), M1Shield.isLeftPressed(), lastLeft);
    reportButton(F("Right"), M1Shield.isRightPressed(), lastRight);
}

// Report a button when its state differs from the one remembered
void reportButton(const __FlashStringHelper *name, bool pressed, bool &lastPressed)
{
    if (pressed != lastPressed)
    {
        reportInput(name, pressed ? F("PRESSED") : F("RELEASED"));
        lastPressed = pressed;
    }
}

// Report an input on Serial and on the status line of the display. The
// longest line, "Joy Button: RELEASED", has 20 characters: a display 128
// pixels wide holds 21.
void reportInput(const __FlashStringHelper *name, const __FlashStringHelper *state)
{
    Serial.print(name);
    Serial.print(F(": "));
    Serial.println(state);

    drawStatus(name, state);
}

void checkJoystick()
{
    static bool lastJoyButton = false;
    static JoystickDirection lastDirection = CENTER;

    // Joystick button
    reportButton(F("Joy Button"), M1Shield.isJoystickPressed(), lastJoyButton);

    // Joystick direction
    JoystickDirection direction = M1Shield.getJoystickDirection();
    if (direction != lastDirection)
    {
        const __FlashStringHelper *name = F("Joystick");
        switch (direction)
        {
        case UP:
            reportInput(name, F("UP"));
            break;
        case DOWN:
            reportInput(name, F("DOWN"));
            break;
        case LEFT:
            reportInput(name, F("LEFT"));
            break;
        case RIGHT:
            reportInput(name, F("RIGHT"));
            break;
        case CENTER:
            reportInput(name, F("CENTER"));
            break;
        default:
            reportInput(name, F("DIAGONAL"));
            break;
        }
        lastDirection = direction;
    }
}

void updateLED()
{
    // LED feedback based on input
    if (M1Shield.isJoystickPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_WHITE);
    }
    else if (M1Shield.isMenuPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_CYAN);
    }
    else if (M1Shield.isSelectPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_YELLOW);
    }
    else if (M1Shield.isUpPressed() || M1Shield.isDownPressed() ||
             M1Shield.isLeftPressed() || M1Shield.isRightPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_BLUE);
    }
    else if (!M1Shield.isJoystickCentered())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_GREEN);
    }
    else
    {
        M1Shield.setLEDColor(LEDColor::COLOR_OFF);
    }
}
