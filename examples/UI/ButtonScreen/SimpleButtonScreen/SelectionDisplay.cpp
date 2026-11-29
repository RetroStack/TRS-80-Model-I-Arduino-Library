/*
 * SelectionDisplay.cpp - The screen of the SimpleButtonScreen example that names the button that was activated
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SelectionDisplay.h"

SelectionDisplay::SelectionDisplay(int option) : ConsoleScreen(), _selectedOption(option)
{
    setTitleF(F("Selection Result"));

    // The footer needs no setup: the button screen that opens this one sets
    // its back screen, so the console names the menu button there.
}

void SelectionDisplay::_executeOnce()
{
    cls();
    println(F("You selected:"));
    println();

    // Only an enabled button opens this screen: Reset (5) is disabled
    switch (_selectedOption)
    {
    case 0:
        println(F("Audio Settings"));
        break;
    case 1:
        println(F("Video Settings"));
        break;
    case 2:
        println(F("System Info"));
        break;
    case 3:
        println(F("Debug Mode"));
        break;
    case 4:
        println(F("Network Config"));
        break;
    }

    println();
    println(F("[M] Back"));
}
