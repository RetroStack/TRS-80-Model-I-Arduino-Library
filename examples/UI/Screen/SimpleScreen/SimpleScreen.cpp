/**
 * Simple Example Screen - Implementation
 *
 * This shows how to create a basic interactive screen with the M1Shield.
 * Great starting point for beginners!
 */

#include "SimpleScreen.h"
#include <M1Shield.h>

// The names of the LED colors, in the order of LEDColor in M1Shield.h:
// COLOR_OFF is 0 and COLOR_WHITE 7. The names and the table of them are held
// in flash (PROGMEM), where they take no SRAM.
static const char COLOR_NAME_OFF[] PROGMEM = "Off";
static const char COLOR_NAME_RED[] PROGMEM = "Red";
static const char COLOR_NAME_GREEN[] PROGMEM = "Green";
static const char COLOR_NAME_BLUE[] PROGMEM = "Blue";
static const char COLOR_NAME_YELLOW[] PROGMEM = "Yellow";
static const char COLOR_NAME_MAGENTA[] PROGMEM = "Magenta";
static const char COLOR_NAME_CYAN[] PROGMEM = "Cyan";
static const char COLOR_NAME_WHITE[] PROGMEM = "White";
static const char *const COLOR_NAMES[] PROGMEM = {
    COLOR_NAME_OFF, COLOR_NAME_RED, COLOR_NAME_GREEN, COLOR_NAME_BLUE,
    COLOR_NAME_YELLOW, COLOR_NAME_MAGENTA, COLOR_NAME_CYAN, COLOR_NAME_WHITE};

// The name of an LED color, as a flash string print() takes
static const __FlashStringHelper *ledColorName(int color)
{
    return (const __FlashStringHelper *)pgm_read_ptr(&COLOR_NAMES[color]);
}

// Constructor - runs once when screen is created
SimpleScreen::SimpleScreen()
    : Screen()
{
    // Initialize our variables
    _buttonPressCount = 0;
    _ledColor = 0;

    // Set the screen title
    setTitleF(F("Simple Screen Demo"));
}

// This method draws everything you see on the screen
void SimpleScreen::_drawScreen()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // Clear the screen (make it black)
    display.fillScreen(M1Shield.convertColor(0x0000));

    // A small display can be as low as 64 rows and as narrow as 128 pixels:
    // there the six lines are 10 rows apart and start at its left edge, where
    // 21 characters fit a line
    const bool small = isSmallDisplay();
    const int16_t x = small ? 0 : 10;

    // Set text color to white and size
    display.setTextColor(M1Shield.convertColor(0xFFFF));
    if (small)
        display.setTextSize(1); // Use smaller text on small displays
    else
        display.setTextSize(2); // Use larger text on bigger displays

    // Show the title
    display.setCursor(x, small ? 2 : 10);
    const char *title = getTitle();
    if (title != nullptr)
    {
        display.print(title);
    }
    else
    {
        display.print(F("Simple Screen")); // Fallback if no title set
    }

    // Show some instructions
    display.setTextSize(1);
    display.setCursor(x, small ? 12 : 40);
    display.print(F("Press any button!"));

    // Show how many times buttons were pressed
    display.setCursor(x, small ? 22 : 60);
    display.print(F("Button presses: "));
    display.print(_buttonPressCount);

    // Show current LED color by its name
    display.setCursor(x, small ? 32 : 80);
    display.print(F("LED Color: "));
    display.print(ledColorName(_ledColor));

    // Add some helpful text: the controls, the key in brackets
    display.setCursor(x, small ? 42 : 100);
    display.print(F("[^v] Change LED"));
    display.setCursor(x, small ? 52 : 110);
    display.print(F("[M] Reset counter"));
}

// This method runs continuously while the screen is active
void SimpleScreen::loop()
{
    // Set the LED to our current color
    M1Shield.setLEDColor(static_cast<LEDColor>(_ledColor));
}

// This method is called whenever the user presses a button or moves the joystick
Screen *SimpleScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // This method gets called only when something was pressed

    // Count this button press
    _buttonPressCount++;

    // Handle specific buttons
    if (action & (JOYSTICK_UP | BUTTON_UP))
    {
        // Up button: next LED color
        _ledColor++;
        if (_ledColor > 7)
            _ledColor = 0; // Wrap around (colors 0-7)
    }
    else if (action & (JOYSTICK_DOWN | BUTTON_DOWN))
    {
        // Down button: previous LED color
        _ledColor--;
        if (_ledColor < 0)
            _ledColor = 7; // Wrap around
    }
    else if (action & BUTTON_MENU)
    {
        // Menu button: reset the counter
        _buttonPressCount = 0;
    }

    // Tell the system to redraw the screen since something changed
    refresh();

    // Return nullptr to stay on this screen
    // (You could return a different screen to switch to it)
    return nullptr;
}
