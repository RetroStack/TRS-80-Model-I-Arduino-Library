#include "SelectionDisplay.h"
#include "SimpleButtonScreen.h"
#include <new>

SelectionDisplay::SelectionDisplay(int option) : ConsoleScreen(), _selectedOption(option)
{
    setTitleF(F("Selection Result"));

    // A console names the menu button in its footer where a back screen is
    // set. This one handles the button itself, so it sets the label.
    const __FlashStringHelper *buttons[] = {F("[M] Back")};
    setButtonItemsF(buttons, 1);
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
    case 5:
        println(F("Reset Settings"));
        break;
    default:
        println(F("Unknown Option"));
        break;
    }

    println();
    println(F("[M] Back"));
}

Screen *SelectionDisplay::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (action & BUTTON_MENU)
    {
        return new (std::nothrow) SimpleButtonScreen(); // Return to the main screen
    }
    return ConsoleScreen::actionTaken(action, offsetX, offsetY);
}
