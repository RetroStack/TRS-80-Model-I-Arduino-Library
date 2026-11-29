/*
 * ButtonScreen.h - Button screen with footer-based horizontal navigation
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef BUTTON_SCREEN_H
#define BUTTON_SCREEN_H

#include <Arduino.h>
#include "ContentScreen.h"

struct ListWindow; // The part of a list that a row of cells shows, from utils.h

// Button screen class that displays button items horizontally in an expanded footer
class ButtonScreen : public ContentScreen
{
private:
    uint8_t _selectedButtonItemIndex; // Currently selected button item index (0-based); selects nothing while there is no such button
    uint8_t _viewStartIndex;          // Index of the leftmost visible button item on the primary target

    uint8_t _getMaxVisibleItems() const;               // Calculate maximum items that can fit horizontally, at least one
    bool _isItemEnabled(uint8_t index) const override; // Whether a button exists and is enabled by this class's own hook
    void _validateSelection();                         // Bring the selection back to a button that exists after the buttons changed
    void _adjustViewWindow();                          // Adjust the view window to ensure selected item is visible
    ListWindow _getButtonWindow(uint8_t maxVisible) const; // The buttons a bar of that many cells shows, with those at the end that cannot be selected where the selection never takes it there
    void _showSelection();                             // Draw the buttons once after the selection moved, in place of a notification that covered them

    // How the bar of buttons sits on the display being drawn
    struct BarLayout
    {
        uint16_t footerY;      // Top of the footer the bar fills
        uint16_t footerHeight; // Height of the footer
        uint16_t itemWidth;    // Width of a button
        uint8_t maxVisible;    // Buttons the bar has room for
        uint8_t textSize;      // Size of the text of a label
        uint8_t textHeight;    // Height of the text of a label; the second row begins below it
        uint8_t markSize;      // Size of the mark at an end of the bar beyond which buttons lie
        bool isSmall;          // Whether the display is a small one, which draws no border between buttons
        bool isMono;           // Whether the display is a 1-bit panel
    };

    void _drawButtonItem(const BarLayout &bar, const ListWindow &window, uint8_t slot); // Draw the button in a cell of the bar: its background, the mark at an end of the bar, its label, its second row and the border after it
    void _drawButtonValue(const BarLayout &bar, uint8_t itemIndex, uint16_t textX, uint16_t textWidth, bool isSelected, bool isEnabled); // Draw the second row of a button: its config value, or on a bar with room for one button its position as "n/N" where it has none and that fits

protected:
    void _drawContent() override = 0;           // Pure virtual method for content area rendering
    void _drawFooter() override;                // Draw horizontal button display in expanded footer area
    uint16_t _getFooterHeight() const override; // Override to provide expanded footer height for horizontal buttons

    void _setSelectedButtonItemIndex(uint8_t index); // Set the currently selected button item by index: past the end the last one, a disabled one the next that can be selected; drawn once on an open screen
    uint8_t _getSelectedButtonItemIndex() const;     // Get the index of the currently selected button item

    // Abstract method to get the screen for a selected button item; ITEM_INDEX_BACK asks where the menu button leads when no back screen is set
    virtual Screen *_getSelectedButtonItemScreen(int index) = 0;

    // Get configuration value string for a button item (optional override)
    virtual const char *_getButtonItemConfigValue(uint8_t index)
    {
        (void)index;
        return nullptr;
    }

    // Get configuration value FlashString for a button item (optional override)
    virtual const __FlashStringHelper *_getButtonItemConfigValueF(uint8_t index)
    {
        (void)index;
        return nullptr;
    }

    // Check if a button item is enabled/selectable (optional override)
    virtual bool _isButtonItemEnabled(uint8_t index) const
    {
        (void)index;
        return true;
    }

public:
    ButtonScreen();          // Constructor
    ~ButtonScreen() override; // Destructor - ContentScreen handles button items cleanup

    bool open() override; // Settle the selection and the view, then open the screen

    void loop() override; // Main loop processing for button screen updates

    // Handle user input actions and navigate accordingly
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;

    void refreshButtons(); // Refresh the horizontal button display
};

#endif /* BUTTON_SCREEN_H */
