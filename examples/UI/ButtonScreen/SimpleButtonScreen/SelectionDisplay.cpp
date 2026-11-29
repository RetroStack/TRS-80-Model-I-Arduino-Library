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
    default: // Reset (5) is disabled and is never activated
        println(F("Unknown Option"));
        break;
    }

    println();
    println(F("[M] Back"));
}
