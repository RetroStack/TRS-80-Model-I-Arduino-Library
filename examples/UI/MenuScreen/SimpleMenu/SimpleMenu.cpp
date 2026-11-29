/*
 * SimpleMenu.cpp
 *
 * Implementation of a simple MenuScreen demonstration.
 */

#include "SimpleMenu.h"
#include <M1Shield.h>

// The LED colors by index, in the order "Cycle LED" steps through them
static const LEDColor ledColors[] = {
    COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE, COLOR_OFF};

// The menu items. The strings and the table of them are held in flash
// (PROGMEM) and are written here once: the menu shows them and the
// notification names the one that was selected. A notification is one line
// of 19 characters on a display 240 pixels wide, so "Selected: " leaves a
// name 9 of them.
static const char ITEM_RED[] PROGMEM = "Red LED";
static const char ITEM_GREEN[] PROGMEM = "Green LED";
static const char ITEM_BLUE[] PROGMEM = "Blue LED";
static const char ITEM_CYCLE[] PROGMEM = "Cycle LED";
static const char ITEM_OFF[] PROGMEM = "LED Off";
static const char *const MENU_ITEMS[] PROGMEM = {ITEM_RED, ITEM_GREEN, ITEM_BLUE, ITEM_CYCLE, ITEM_OFF};
static const uint8_t MENU_ITEM_COUNT = sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0]);

// The text of a menu item as a flash string
static const __FlashStringHelper *menuItem(uint8_t index)
{
    return (const __FlashStringHelper *)pgm_read_ptr(&MENU_ITEMS[index]);
}

SimpleMenu::SimpleMenu()
    : MenuScreen(), _currentLedColor(0) // Start with red LED
{
    // Tell MenuScreen about our menu items. setMenuItemsF() takes an array of
    // flash strings and copies the text, so the array can go when this ends.
    const __FlashStringHelper *menuItems[MENU_ITEM_COUNT];
    for (uint8_t i = 0; i < MENU_ITEM_COUNT; i++)
    {
        menuItems[i] = menuItem(i);
    }
    setMenuItemsF(menuItems, MENU_ITEM_COUNT);

    // Set menu title
    setTitleF(F("Simple Menu"));

    // The footer needs no setup: the menu shows the hints for its controls
    // there, "[^v] Move" and "[S] Select". It names the menu button only
    // where a back screen is set, and this menu has none.

    // Set initial LED color
    setLedColor(_currentLedColor);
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

    setLedColor(_currentLedColor);
    showSelectionFeedback(menuItem(index));

    return nullptr; // Stay on this menu
}

void SimpleMenu::setLedColor(int colorIndex)
{
    // Color names for the Serial output, in the order of ledColors
    const __FlashStringHelper *colorNames[] = {
        F("Red"), F("Green"), F("Blue"), F("Yellow"), F("Magenta"), F("Cyan"), F("White"), F("Off")};

    // Set the LED color based on index
    M1Shield.setLEDColor(ledColors[colorIndex]);

    Serial.print(F("LED color changed to: "));
    Serial.println(colorNames[colorIndex]);
}

void SimpleMenu::showSelectionFeedback(const __FlashStringHelper *itemName)
{
    // Show a quick notification to the user
    // This uses ContentScreen's notification system
    String feedback = F("Selected: ");
    feedback += itemName;
    notify(feedback, 1500); // Show for 1.5 seconds
}
