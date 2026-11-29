/*
 * MenuScreen.h - Abstract base class for paginated menu screens
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef MENU_SCREEN_H
#define MENU_SCREEN_H

#include <Arduino.h>
#include "ContentScreen.h"

// Abstract base class for paginated menu screens with navigation support
class MenuScreen : public ContentScreen
{
private:
    char **_menuItems;      // Dynamically allocated array of menu item strings; an item without text is nullptr
    uint8_t _menuItemCount; // Total number of menu items across all pages
    bool _isListLost;       // Whether the list of the items last set could not be allocated: the area says so in place of "No items"

    uint8_t _selectedMenuItemIndex; // Currently selected menu item index (global, not page-relative); 0 when nothing can be selected
    uint8_t _stepFromIndex;         // Item a step of the selection left, while _isDrawingStep holds
    bool _isDrawingStep;            // Whether the menu is drawn for a step: a display on whose page both items lie draws only their rows
    UIHint _activateHint;           // Hint the footer shows for activating the selected item

    uint8_t _getItemsPerPage() const; // Calculate maximum items that can fit on one page
    bool _isRowUnderNotification(uint8_t index) const; // Whether the row of an item would lie under the notification on the display being drawn: one without a footer, where it stands on the bottom of the area
    bool _hidesSelection(uint8_t index);               // Whether a notification would hide the row of an item on an enabled display

    bool _isItemEnabled(uint8_t index) const override; // Whether an item exists, has text and is enabled by this class's own hook

    void _storeMenuItems(const void *menuItems, uint8_t menuItemCount, bool inFlash, uint8_t selected = 0); // Replace the menu items with copies of the strings of an array of const char *, or of const __FlashStringHelper * when inFlash is set, select the item asked for or the next enabled one, and redraw the menu

protected:
    void _drawContent() override; // Draw the menu content area with paginated item list, or a note in its place for a menu without items
    void _drawFooter() override;  // Draw the footer with the hints for the items as they are now

    UIHintSet _getMenuHints() const;       // Hints for the items as they are now: back where the menu button leads back, move where another item can be selected, and the activate hint where the selected one is enabled
    void _setActivateHint(UIHint hint);    // Set the hint the footer shows for activating the selected item (UI_HINT_SELECT unless set)

    ListPosition _getListPosition() const override; // Where the selection stands in the menu, for the header: shown as "n/N" on a display whose page does not hold every item

    void _freeMenuItems(); // Free the menu items and reset the selection without redrawing, for a subclass that needs their memory before it sets new ones

    void _setSelectedMenuItemIndex(uint8_t index); // Set the currently selected menu item by index
    void _setMenuItems(const char *const *menuItems, uint8_t menuItemCount, uint8_t selected); // Set the menu items as setMenuItems() does, with an item selected in place of the first enabled one, or the next enabled one after it, and draw the menu once

    uint8_t _getSelectedMenuItemIndex() const; // Get the index of the currently selected menu item

    uint8_t _getStoredMenuItemCount() const; // Get the number of menu items that hold text: fewer than were set with text when memory ran out while they were copied

    const char *_getMenuItem(uint8_t index) const; // Get the text of a menu item by index, the copy setMenuItems() made; nullptr past the count, for an item without text and for one that could not be copied

    // Abstract method to get the screen for a selected menu item; ITEM_INDEX_BACK asks where the menu button leads when no back screen is set
    virtual Screen *_getSelectedMenuItemScreen(int index) = 0;

    // Get configuration value string for a menu item (optional override)
    virtual const char *_getMenuItemConfigValue(uint8_t index)
    {
        (void)index;
        return nullptr;
    }

    // Get configuration value FlashString for a menu item (optional override)
    virtual const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index)
    {
        (void)index;
        return nullptr;
    }

    // Check if a menu item is enabled/selectable (optional override)
    virtual bool _isMenuItemEnabled(uint8_t index) const
    {
        (void)index;
        return true;
    }

public:
    MenuScreen();          // Constructor
    ~MenuScreen() override; // Destructor - frees dynamically allocated menu items

    void loop() override; // Main loop processing for menu screen updates

    // Handle user input actions and navigate accordingly
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;

    void setMenuItems(const char *const *menuItems, uint8_t menuItemCount);                 // Set the menu items to be displayed and navigated
    void setMenuItems(const String *menuItems, uint8_t menuItemCount);                      // Set the menu items from an array of String objects
    void setMenuItemsF(const __FlashStringHelper *const *menuItems, uint8_t menuItemCount); // Set the menu items (Flash version)

    void clearMenuItems(); // Clear and free all dynamically allocated menu items

    void refreshMenu(); // Refresh just the menu content area (for when menu item values change)
};

#endif /* MENU_SCREEN_H */
