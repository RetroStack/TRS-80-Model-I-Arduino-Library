/*
 * SimpleMenu.cpp - Implementation of a simple MenuScreen demonstration
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SimpleMenu.h"
#include <M1Shield.h>

// The LED colors by index, in the order "Cycle LED" steps through them
static const LEDColor ledColors[] = {
    COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE, COLOR_OFF};

SimpleMenu::SimpleMenu()
    : MenuScreen(), _currentLedColor(0) // Start with red LED
{
    // Tell MenuScreen about our menu items. setMenuItemsF() takes an array of
    // flash strings and copies the text, so the array can go when this ends,
    // and the notification reads the name of an item back with
    // _getMenuItem(). A notification is one line of 19 characters on a
    // display 240 pixels wide, so "Selected: " leaves a name 9 of them.
    const __FlashStringHelper *menuItems[] = {F("Red LED"), F("Green LED"), F("Blue LED"), F("Cycle LED"), F("LED Off")};
    setMenuItemsF(menuItems, sizeof(menuItems) / sizeof(menuItems[0]));

    // Set menu title
    setTitleF(F("Simple Menu"));

    // The footer needs no setup: the menu shows the hints for its controls
    // there, "[^v] Move" and "[S] Select". It names the menu button only
    // where a back screen is set, and this menu has none.

    // Set initial LED color
    _setLedColor(_currentLedColor);
}

Screen *SimpleMenu::_getSelectedMenuItemScreen(int index)
{
    // The menu button arrives as ITEM_INDEX_BACK (-1) on a menu without a
    // back screen.
    // This menu is the only screen: there is nothing to go back to.
    if (index < 0)
    {
        return nullptr;
    }

    // Handle each menu item: the color it picks
    switch (index)
    {
    case 0: // Red LED
        _currentLedColor = 0;
        break;

    case 1: // Green LED
        _currentLedColor = 1;
        break;

    case 2: // Blue LED
        _currentLedColor = 2;
        break;

    case 3: // Cycle LED
        _currentLedColor = (_currentLedColor + 1) % 8;
        break;

    case 4:                   // LED Off
        _currentLedColor = 7; // Off
        break;

    default: // No other index arrives: the menu has five items
        return nullptr;
    }

    _setLedColor(_currentLedColor);
    _showSelectionFeedback(_getMenuItem((uint8_t)index));

    return nullptr; // Stay on this menu
}

void SimpleMenu::_setLedColor(int colorIndex)
{
    // Color names for the Serial output, in the order of ledColors
    const __FlashStringHelper *colorNames[] = {
        F("Red"), F("Green"), F("Blue"), F("Yellow"), F("Magenta"), F("Cyan"), F("White"), F("Off")};

    // Set the LED color based on index
    M1Shield.setLEDColor(ledColors[colorIndex]);

    Serial.print(F("LED color changed to: "));
    Serial.println(colorNames[colorIndex]);
}

void SimpleMenu::_showSelectionFeedback(const char *itemName)
{
    // Show a quick notification to the user
    // This uses ContentScreen's notification system
    String feedback = F("Selected: ");
    feedback += itemName;
    notify(feedback, 1500); // Show for 1.5 seconds
}
