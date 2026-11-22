/**
 * Simple Example Screen - Implementation
 *
 * This shows how to create a basic interactive screen with the M1Shield.
 * Great starting point for beginners!
 */

#include "SimpleScreen.h"
#include <M1Shield.h>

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

    // Show current LED color
    display.setCursor(x, small ? 32 : 80);
    display.print(F("LED Color: "));
    display.print(_ledColor);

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
