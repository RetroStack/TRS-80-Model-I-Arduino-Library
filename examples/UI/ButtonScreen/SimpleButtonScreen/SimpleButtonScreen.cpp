/*
 * SimpleButtonScreen.cpp - The bar of six buttons of the SimpleButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SimpleButtonScreen.h"
#include "SelectionDisplay.h"
#include <M1Shield.h>
#include <new>

// Where the menu button leads from the result screen: a new button screen
static Screen *backToButtons(void *)
{
    return new (std::nothrow) SimpleButtonScreen();
}

SimpleButtonScreen::SimpleButtonScreen() : ButtonScreen()
{
    setTitleF(F("Button Screen Demo"));

    // Set up button items - the bar shows as many as fit the display (three at
    // 320 pixels) and moves on with the selection
    const __FlashStringHelper *buttonItems[] = {
        F("Audio"), F("Video"), F("System"), F("Debug"), F("Network"), F("Reset")};
    setButtonItemsF(buttonItems, 6);
}

void SimpleButtonScreen::_drawContent()
{
    // Draw the controls in the content area, two lines centered vertically.
    // drawTextF() takes positions relative to the content area and the lines
    // are short enough for a display 128 pixels wide.
    uint16_t textY = (_getContentHeight() / 2) - 12;

    drawTextF(10, textY, F("[<>] Move"), 0xFFFF);
    drawTextF(10, textY + 12, F("[S] Select"), 0xFFFF);
}

Screen *SimpleButtonScreen::_getSelectedButtonItemScreen(int index)
{
    if (index == ITEM_INDEX_BACK)
    {
        // MENU on a screen without a back screen: this is the first screen
        return nullptr;
    }

    // Create appropriate screen for selection. The menu button on it comes
    // back to a new button screen.
    SelectionDisplay *display = new (std::nothrow) SelectionDisplay(index);
    if (display != nullptr)
    {
        display->setBackScreen(backToButtons);
    }
    return display;
}

const __FlashStringHelper *SimpleButtonScreen::_getButtonItemConfigValueF(uint8_t index)
{
    switch (index)
    {
    case 0:
        return F("HIGH"); // Audio quality
    case 1:
        return F("1024x768"); // Video resolution
    case 2:
        return F("INFO"); // System information
    case 3:
        return F("OFF"); // Debug mode status
    case 4:
        return F("WIFI"); // Network type
    case 5:
        return F("READY"); // Reset status
    default:
        return nullptr;
    }
}

bool SimpleButtonScreen::_isButtonItemEnabled(uint8_t index) const
{
    // For demo: disable the Reset option to show disabled state
    return index != 5;
}
