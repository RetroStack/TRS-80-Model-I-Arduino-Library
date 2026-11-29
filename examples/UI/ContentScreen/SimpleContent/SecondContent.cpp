/*
 * SecondContent.cpp - Second ContentScreen for demonstrating screen switching
 *
 * Simple second screen to show navigation between ContentScreens
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SecondContent.h"
#include "SimpleContent.h"
#include <new>

SecondContent::SecondContent() : ContentScreen()
{
    // Set the title that appears in the header
    setTitleF(F("Second Screen"));

    // Set footer button hints, in the notation of the library's own hints:
    // the key in brackets, then what it does here
    const __FlashStringHelper *buttons[] = {F("[M] Back"), F("[^] Notify"), F("[v] Confirm")};
    setButtonItemsF(buttons, 3);
}

void SecondContent::_drawContent()
{
    // This method draws content in the main area
    // (between header and footer)

    // A small display has no footer and as few as 52 rows of content: there
    // the title is of text size 1, the three lines of explanation are left
    // out and the controls follow 10 rows apart. The texts are short enough
    // for a display 128 pixels wide, the title at size 2 for one of 240.
    const bool small = isSmallDisplay();
    const uint8_t x = small ? 2 : 10;

    drawTextF(x, small ? 2 : 10, F("Welcome to Screen 2"), 0x07E0, small ? 1 : 2);

    // Elsewhere the three lines of explanation start at row 40 and the
    // controls follow 10 rows further down. The six lines share the rows the
    // content area has below row 40, at most 15 apart: the 114 rows of the
    // short 320x170 panel give 11.
    int controlsY = 14;
    int pitch = 10;
    if (!small)
    {
        pitch = min(15, ((int)_getContentHeight() - 58) / 5);
        drawTextF(x, 40, F("This demonstrates screen"), 0xFFFF, 1);
        drawTextF(x, 40 + pitch, F("switching between"), 0xFFFF, 1);
        drawTextF(x, 40 + 2 * pitch, F("ContentScreen instances."), 0xFFFF, 1);
        controlsY = 50 + 3 * pitch;
    }
    drawTextF(x, controlsY, F("[M] Back"), 0x07FF, 1);
    drawTextF(x, controlsY + pitch, F("[^] Notify"), 0x07FF, 1);
    drawTextF(x, controlsY + 2 * pitch, F("[v] Confirm"), 0x07FF, 1);
}

void SecondContent::loop()
{
    // Call base class loop to handle notification timeouts
    ContentScreen::loop();

    // Add any additional loop logic here if needed
    // For simple screens, the base class handling is usually sufficient
}

Screen *SecondContent::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // Handle button presses
    if (action & BUTTON_MENU)
    {
        // Switch back to the first screen
        return new (std::nothrow) SimpleContent();
    }

    if (action & BUTTON_UP)
    {
        // Show a notification
        notifyF(F("Hello from screen 2"));
        return nullptr; // Stay on this screen
    }

    if (action & BUTTON_DOWN)
    {
        // Show a confirmation dialog
        // The choice that says yes goes on the right: SELECT answers it, as
        // RIGHT does
        ConfirmResult result = confirmF(F("Sure?"), F("No"), F("Yes"));
        if (result == CONFIRM_RIGHT)
        {
            notifyF(F("You chose Yes!"));
        }
        else
        {
            notifyF(F("You chose No!"));
        }
        return nullptr; // Stay on this screen
    }

    // For any other buttons, stay on this screen
    return nullptr;
}
