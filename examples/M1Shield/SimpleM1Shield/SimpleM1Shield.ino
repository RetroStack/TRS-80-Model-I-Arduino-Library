/*
 * Simple M1Shield Example
 *
 * Buttons, joystick, LED and display of the M1Shield, with every input reported on Serial.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <M1Shield.h>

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

// For smaller ST7735 128x160 displays
// #include <Display_ST7735.h>
// Display_ST7735 displayProvider;

// For large ST7796 320x480 displays (landscape becomes 480x320)
// #include <Display_ST7796.h>
// Display_ST7796 displayProvider;

// For parallel ILI9325 240x320 displays (landscape becomes 320x240)
// #include <Display_ILI9325.h>
// Display_ILI9325 displayProvider;

// For ILI9341 240x320 displays (landscape becomes 320x240)
// #include <Display_ILI9341.h>
// Display_ILI9341 displayProvider;

// For large HX8357 320x480 displays
// #include <Display_HX8357.h>
// Display_HX8357 displayProvider;

// For monochrome SSD1306 OLED displays (128x64)
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

// For monochrome SH1106 OLED displays (128x64)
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

    // Show display information
    Serial.print(F("Display: "));
    Serial.print(displayProvider.getName());
    Serial.print(F(" ("));
    Serial.print(displayProvider.getScreenWidth());
    Serial.print(F("x"));
    Serial.print(displayProvider.getScreenHeight());
    Serial.println(F(")"));

    // Initialize M1Shield hardware
    Serial.println(F("Initializing M1Shield..."));
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Check for SD card
    Serial.print(F("SD Card Status: "));
    if (M1Shield.isSDCardInserted())
    {
        Serial.println(F("Detected and initialized"));
    }
    else
    {
        Serial.println(F("Not detected or initialization failed"));
    }

    // Draw simple test display
    drawSimpleDisplay();

    Serial.println(F("M1Shield ready!"));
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

    // Small delay for readability
    delay(100);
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

    // Status area
    gfx.setCursor(x, small ? 32 : 60);
    gfx.print(F("Status: Ready"));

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

// Report a button on Serial when its state differs from the one remembered
void reportButton(const __FlashStringHelper *name, bool pressed, bool &lastPressed)
{
    if (pressed != lastPressed)
    {
        Serial.print(name);
        Serial.print(F(": "));
        Serial.println(pressed ? F("PRESSED") : F("RELEASED"));
        lastPressed = pressed;
    }
}

void checkJoystick()
{
    static bool lastJoyButton = false;
    static JoystickDirection lastDirection = CENTER;

    // Joystick button
    reportButton(F("Joystick Button"), M1Shield.isJoystickPressed(), lastJoyButton);

    // Joystick direction
    JoystickDirection direction = M1Shield.getJoystickDirection();
    if (direction != lastDirection)
    {
        Serial.print(F("Joystick: "));
        switch (direction)
        {
        case UP:
            Serial.println(F("UP"));
            break;
        case DOWN:
            Serial.println(F("DOWN"));
            break;
        case LEFT:
            Serial.println(F("LEFT"));
            break;
        case RIGHT:
            Serial.println(F("RIGHT"));
            break;
        case CENTER:
            Serial.println(F("CENTER"));
            break;
        default:
            Serial.println(F("DIAGONAL"));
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
