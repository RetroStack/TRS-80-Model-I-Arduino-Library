/*
 * SimpleMenu.cpp
 *
 * Implementation of a simple MenuScreen demonstration.
 */

#include "SimpleMenu.h"

// The LED colors by index, in the order "Cycle Colors" steps through them
static const LEDColor ledColors[] = {
    COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE, COLOR_OFF};

// Color names for debugging output
static const char *const colorNames[] = {
    "Red", "Green", "Blue", "Yellow", "Magenta", "Cyan", "White", "Off"};

SimpleMenu::SimpleMenu()
    : MenuScreen(), _currentLedColor(0) // Start with red LED
{
    Serial.println("=== SimpleMenu::constructor() ===");
    Serial.println("Setting up simple menu...");

    // Set up the menu items array
    const char *menuItems[] = {
        "Red LED",
        "Green LED",
        "Blue LED",
        "Cycle Colors",
        "LED Off"};

    Serial.println("About to call setMenuItems...");
    // Tell MenuScreen about our menu items
    setMenuItems(menuItems, 5);
    Serial.println("setMenuItems completed");

    Serial.println("About to call setTitle...");
    // Set menu title
    setTitle("Simple Menu");
    Serial.println("setTitle completed");

    Serial.println("About to call setButtonItems...");
    // Set up footer buttons
    const char *buttons[] = {"Back", "Select"};
    setButtonItems(buttons, 2);
    Serial.println("setButtonItems completed");

    Serial.println("About to call setLedColor...");
    // Set initial LED color
    setLedColor(_currentLedColor);
    Serial.println("Constructor completed successfully");
}

void SimpleMenu::_drawContent()
{
    Serial.println("=== SimpleMenu::_drawContent() called ===");
    MenuScreen::_drawContent(); // Call parent implementation
    Serial.println("MenuScreen::_drawContent() completed");
}

Screen *SimpleMenu::_getSelectedMenuItemScreen(int index)
{
    // The menu button arrives as index -1 on a menu without a back screen.
    // This menu is the only screen: there is nothing to go back to.
    if (index < 0)
    {
        return nullptr;
    }

    Serial.println("=== Menu Item Selected ===");
    Serial.print("Selected item: ");
    Serial.print(index);
    Serial.print(" - ");

    // Handle each menu item: the color it picks and what it reports
    const char *feedback;
    switch (index)
    {
    case 0: // Red LED
        _currentLedColor = 0;
        feedback = "Red LED";
        break;

    case 1: // Green LED
        _currentLedColor = 1;
        feedback = "Green LED";
        break;

    case 2: // Blue LED
        _currentLedColor = 2;
        feedback = "Blue LED";
        break;

    case 3: // Cycle Colors
        _currentLedColor = (_currentLedColor + 1) % 8;
        feedback = "Color Cycled";
        break;

    case 4:                   // LED Off
        _currentLedColor = 7; // Off
        feedback = "LED Off";
        break;

    default:
        Serial.println("Unknown item");
        return nullptr;
    }

    setLedColor(_currentLedColor);
    showSelectionFeedback(feedback);

    return nullptr; // Stay on this menu
}

void SimpleMenu::setLedColor(int colorIndex)
{
    // Set the LED color based on index
    M1Shield.setLEDColor(ledColors[colorIndex]);

    Serial.print("LED color changed to: ");
    Serial.println(colorNames[colorIndex]);
}

void SimpleMenu::showSelectionFeedback(const char *itemName)
{
    Serial.print("Action: ");
    Serial.println(itemName);

    // Show a quick notification to the user
    // This uses ContentScreen's notification system
    String feedback = "Selected: ";
    feedback += itemName;
    notify(feedback, 1500); // Show for 1.5 seconds
}
