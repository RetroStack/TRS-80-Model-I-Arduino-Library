/*
 * BinaryFileMenu.cpp - Menu of the files the ComprehensiveBinaryFileViewer example offers
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "BinaryFileMenu.h"
#include <new>
#include "HexDumpViewer.h"

// The files on offer, by their names in the root folder of the card. The SD
// library opens 8.3 names only: up to 8 characters, a dot and up to 3 more.
// The last one is not meant to be on the card: it shows what the viewer does
// with a file it cannot open.
static const char *FILES[] = {"FIRMWARE.BIN", "LEVEL2.ROM", "NOFILE.BIN"};
static const uint8_t FILE_COUNT = sizeof(FILES) / sizeof(FILES[0]);
static const uint8_t MISSING_FILE = FILE_COUNT - 1; // Row of the file that is not on the card

// Constructor
BinaryFileMenu::BinaryFileMenu() : MenuScreen()
{
    setTitleF(F("Binary Files"));

    // The names are the rows of the menu
    setMenuItems(FILES, FILE_COUNT);

    // This menu is the first screen: there is nothing for the menu button to
    // go back to, so the footer does not offer it
    const __FlashStringHelper *buttons[] = {F("[^v] File"), F("[<>] Open")};
    setButtonItemsF(buttons, 2);
}

// Build the viewer for a row
Screen *BinaryFileMenu::_getSelectedMenuItemScreen(int index)
{
    // The menu button arrives here as index -1 and opens nothing
    if (index < 0 || index >= FILE_COUNT)
    {
        return nullptr;
    }

    HexDumpViewer *viewer = new (std::nothrow) HexDumpViewer(FILES[index]);
    if (viewer == nullptr)
    {
        Serial.println(F("Not enough memory for the viewer."));
        return nullptr; // Stay on the menu
    }

    // The menu button in the viewer leads back to this menu. The back screen
    // is given as a function that builds it: this menu is deleted when the
    // viewer takes over, so there is no menu left that could be returned to.
    viewer->setBackScreen(_backToMenu);

    return viewer;
}

// Back destination of the viewers
Screen *BinaryFileMenu::_backToMenu(void *context)
{
    (void)context; // The menu needs nothing to be built again

    return new (std::nothrow) BinaryFileMenu();
}

// Note at the right of a row
const __FlashStringHelper *BinaryFileMenu::_getMenuItemConfigValueF(uint8_t index)
{
    return (index == MISSING_FILE) ? F("missing") : nullptr;
}
