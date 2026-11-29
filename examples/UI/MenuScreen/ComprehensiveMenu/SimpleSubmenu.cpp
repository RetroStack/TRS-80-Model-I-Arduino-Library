/**
 * ===================================================================
 * Simple Submenu Implementation
 * ===================================================================
 *
 * This demonstrates how MenuScreen can navigate to other screens,
 * showcasing the full navigation capabilities of the MenuScreen framework.
 */

#include "SimpleSubmenu.h"
#include <M1Shield.h>
#include "ComprehensiveMenuScreen.h"
#include <new>

// Menu item indices for the submenu
enum SubmenuItems
{
    SUBMENU_OPTION_A = 0,
    SUBMENU_OPTION_B = 1,
    SUBMENU_OPTION_C = 2,
    SUBMENU_BACK = 3
};

// The submenu items, in the order of SubmenuItems: held in flash and written
// here once, for the menu and for the Serial output
static const char ITEM_OPTION_A[] PROGMEM = "Submenu Option A";
static const char ITEM_OPTION_B[] PROGMEM = "Submenu Option B";
static const char ITEM_OPTION_C[] PROGMEM = "Submenu Option C";
static const char ITEM_BACK[] PROGMEM = "Back to Main Menu";
static const char *const MENU_ITEMS[] PROGMEM = {ITEM_OPTION_A, ITEM_OPTION_B, ITEM_OPTION_C, ITEM_BACK};
static const uint8_t MENU_ITEM_COUNT = sizeof(MENU_ITEMS) / sizeof(MENU_ITEMS[0]);

// The text of a submenu item as a flash string
static const __FlashStringHelper *menuItem(uint8_t index)
{
    return (const __FlashStringHelper *)pgm_read_ptr(&MENU_ITEMS[index]);
}

SimpleSubmenu::SimpleSubmenu()
    : MenuScreen()
{
    // Tell MenuScreen about our menu items
    const __FlashStringHelper *menuItems[MENU_ITEM_COUNT];
    for (uint8_t i = 0; i < MENU_ITEM_COUNT; i++)
    {
        menuItems[i] = menuItem(i);
    }
    setMenuItemsF(menuItems, MENU_ITEM_COUNT);

    // Set the title for this submenu
    setTitleF(F("Example Submenu"));

    // The footer needs no setup: MenuScreen shows the hints for its controls
    // there. The main menu sets a back screen on this one, so they are
    // "[M] Back", "[^v] Move" and "[S] Select".

    // Set initial progress
    setProgressValue(0);

    // Turn LED green to show we're in a submenu
    M1Shield.setLEDColor(LEDColor::COLOR_GREEN);

    Serial.println(F("SimpleSubmenu created - demonstrating screen navigation!"));
}

Screen *SimpleSubmenu::_getSelectedMenuItemScreen(int index)
{
    // The menu button would arrive as ITEM_INDEX_BACK (-1), but the main menu
    // gives this one a back screen, which the menu button goes to
    if (index < 0)
    {
        return nullptr;
    }

    // Flash LED white to show selection happened
    M1Shield.setLEDColor(LEDColor::COLOR_WHITE);
    delay(100);
    M1Shield.setLEDColor(LEDColor::COLOR_GREEN);

    Serial.print(F("Submenu item selected: "));
    Serial.print(index);
    Serial.print(F(" - "));
    Serial.println(menuItem(index));

    switch (index)
    {
    case SUBMENU_OPTION_A:
        alertF(F("Option A selected"));
        notifyF(F("Option A activated!"), 2000);
        break;

    case SUBMENU_OPTION_B:
        if (confirmF(F("Execute Option B?"), F("Cancel"), F("Execute")) == CONFIRM_RIGHT)
        {
            alertF(F("Option B executed"));
            Serial.println(F("Option B confirmed and executed"));
        }
        else
        {
            notifyF(F("Option B cancelled"), 2000);
            Serial.println(F("Option B cancelled by user"));
        }
        break;

    case SUBMENU_OPTION_C:
        alertF(F("Option C does nothing"));
        notifyF(F("Nothing happened"), 2000);
        break;

    case SUBMENU_BACK:
        if (confirmF(F("Return to main menu?"), F("Stay"), F("Back")) == CONFIRM_RIGHT)
        {
            Serial.println(F("User confirmed return to main menu"));
            return new (std::nothrow) ComprehensiveMenuScreen();
        }
        else
        {
            Serial.println(F("User cancelled return to main menu"));
            notifyF(F("Staying in submenu"), 2000);
        }
        break;
    }

    // Return nullptr to stay on this submenu screen
    // The menu button goes to the back screen the main menu has set
    return nullptr;
}
