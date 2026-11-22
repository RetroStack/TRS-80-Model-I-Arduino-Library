/*
 * SimpleContent.cpp - Minimal ContentScreen Example
 *
 * Bare minimum ContentScreen demonstration:
 * - Header with title
 * - Simple content display
 * - Basic button interaction
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SimpleContent.h"
#include "SecondContent.h"
#include <new>

SimpleContent::SimpleContent() : ContentScreen()
{
    // Set the title that appears in the header
    setTitleF(F("Simple Content"));

    // Set footer button hints, in the notation of the library's own hints:
    // the key in brackets, then what it does here
    const __FlashStringHelper *buttons[] = {F("[M] Screen 2"), F("[^] Alert")};
    setButtonItemsF(buttons, 2);
}

void SimpleContent::_drawContent()
{
    // This method draws content in the main area
    // (between header and footer)

    // A small display has no footer and as few as 52 rows of content: there
    // the four lines are of text size 1 and 12 rows apart. The texts are short
    // enough for a display 128 pixels wide, the title at size 2 for one of 240.
    const bool small = isSmallDisplay();
    const uint8_t x = small ? 2 : 10;

    drawTextF(x, small ? 2 : 10, F("Hello ContentScreen"), 0xFFFF, small ? 1 : 2);
    drawTextF(x, small ? 14 : 40, F("The content area"), 0xFFFF, 1);
    drawTextF(x, small ? 26 : 60, F("[^] Alert"), 0x07FF, 1);
    drawTextF(x, small ? 38 : 75, F("[M] Screen 2"), 0x07FF, 1);
}

void SimpleContent::loop()
{
    // Call base class loop to handle notification timeouts
    ContentScreen::loop();

    // Add any additional loop logic here if needed
    // For simple screens, the base class handling is usually sufficient
}

Screen *SimpleContent::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // Handle button presses
    if (action & BUTTON_MENU)
    {
        // Switch to the second screen
        return new (std::nothrow) SecondContent();
    }

    if (action & BUTTON_UP)
    {
        // Show a simple alert
        alertF(F("Button pressed!"));
        return nullptr; // Stay on this screen
    }

    // For any other buttons, stay on this screen
    return nullptr;
}
