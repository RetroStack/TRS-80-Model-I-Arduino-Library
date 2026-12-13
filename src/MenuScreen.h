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
    UIHint _menuButtonHint;         // Hint the footer shows for the menu button where no back screen is set; UI_HINT_COUNT for none

    uint8_t _getItemsPerPage() const; // Calculate maximum items that can fit on one page
    bool _isRowUnderNotification(uint8_t index) const; // Whether the row of an item would lie under the notification on the display being drawn: one without a footer, where it stands on the bottom of the area
    bool _hidesSelection(uint8_t index);               // Whether a notification would hide the row of an item on an enabled display

    bool _isItemEnabled(uint8_t index) const override; // Whether an item exists, has text and is enabled by this class's own hook

    void _storeMenuItems(const void *menuItems, uint8_t menuItemCount, bool inFlash, uint8_t selected = 0); // Replace the menu items with copies of the strings of an array of const char *, or of const __FlashStringHelper * when inFlash is set, select the item asked for or the next enabled one, and redraw the menu

    // How the rows of the menu sit on the display being drawn
    struct RowLayout
    {
        uint16_t top;                // Top of the content area
        uint16_t left;               // Left edge of the content area
        uint16_t width;              // Width of the content area
        uint16_t height;             // Height of the content area
        uint16_t rowHeight;          // Height of a row
        uint16_t textSizeWidth;      // Width of a character of the text of a row
        uint16_t textSizeHalfHeight; // Distance from the top of a row to its text
        uint16_t leftPadding;        // Space before the selector
        uint16_t configGap;          // Least space between the label and the config value of a row
        uint16_t rightPadding;       // Space after the config value of a row
        bool isSmall;                // Whether the display is a small one, whose selector has no space after it
        bool isMono;                 // Whether the display is a 1-bit panel
    };

    void _drawMenuRow(const RowLayout &layout, uint8_t row, uint8_t itemIndex, bool hasItem); // Draw a row of the page: its background in the colors of the item it stands for, and the text of an item that has text; a row without hasItem stands for no item
    void _drawMenuRowText(const RowLayout &layout, uint8_t itemIndex, int y, bool isSelected, bool isEnabled, uint16_t foreground); // Draw the selector, the label and the config value of an item into its row at y; the value takes the row's foreground on a selected or a disabled row

protected:
    static const uint16_t ROW_SMALL_HEIGHT = 10; // Height of a menu row on a small display, in pixels

    void _drawContent() override; // Draw the menu content area with paginated item list, or a note in its place for a menu without items
    void _drawFooter() override;  // Draw the footer with the hints for the items as they are now

    UIHintSet _getMenuHints() const;       // Hints for the items as they are now: back where the menu button leads back, else the hint set for it, move where another item can be selected, and the activate hint where the selected one is enabled
    void _setActivateHint(UIHint hint);    // Set the hint the footer shows for activating the selected item (UI_HINT_SELECT unless set)
    void _setMenuButtonHint(UIHint hint);  // Set the hint the footer shows for the menu button where no back screen is set (none unless set: UI_HINT_COUNT)

    ListPosition _getListPosition() const override; // Where the selection stands in the menu, for the header: shown as "n/N" on a display whose page does not hold every item

    void _freeMenuItems(); // Free the menu items and reset the selection without redrawing, for a subclass that needs their memory before it sets new ones

    void _setSelectedMenuItemIndex(uint8_t index); // Set the currently selected menu item by index
    void _setMenuItems(const char *const *menuItems, uint8_t menuItemCount, uint8_t selected); // Set the menu items as setMenuItems() does, with an item selected in place of the first enabled one, or the next enabled one after it, and draw the menu once
    void _setMenuItems(const __FlashStringHelper *const *menuItems, uint8_t menuItemCount, uint8_t selected); // The same for an array of FlashString (F() macro) items, as setMenuItemsF() takes them
    void _setMenuItems(decltype(nullptr), uint8_t menuItemCount, uint8_t selected);                          // The same for nullptr, which a call would leave ambiguous: the menu is emptied, as a null array does

    uint8_t _getSelectedMenuItemIndex() const; // Get the index of the currently selected menu item

    uint8_t _getStoredMenuItemCount() const; // Get the number of menu items that hold text: fewer than were set with text when memory ran out while they were copied

    const char *_getMenuItem(uint8_t index) const; // Get the text of a menu item by index, the copy setMenuItems() made, which may be passed back to it; nullptr past the count, for an item without text and for one that could not be copied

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
    void setMenuItems(decltype(nullptr), uint8_t menuItemCount);                            // The same for nullptr, which a call would leave ambiguous: the menu is emptied, as a null array does

    void clearMenuItems(); // Clear and free all dynamically allocated menu items

    void refreshMenu(); // Refresh just the menu content area (for when menu item values change)
};

#endif /* MENU_SCREEN_H */
