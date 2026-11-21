/*
 * ButtonScreen.cpp - Button screen with footer-based horizontal navigation
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "ButtonScreen.h"
#include "M1Shield.h"
#include "utils.h"
#include <Adafruit_GFX.h>

// Display Configuration Constants

// Horizontal Button Layout Constants
constexpr uint16_t BUTTON_FOOTER_HEIGHT = 26;       // Height of expanded footer for horizontal buttons (2 rows of size-2 text)
constexpr uint16_t BUTTON_SMALL_FOOTER_HEIGHT = 20; // Height of expanded footer for small displays
constexpr uint16_t BUTTON_MIN_WIDTH = 100;          // Minimum width of button items to calculate number of buttons

// Constructor
ButtonScreen::ButtonScreen() : ContentScreen()
{
    _selectedButtonItemIndex = 0;
    _viewStartIndex = 0;
}

// Open the button screen
bool ButtonScreen::open()
{
    // The parent draws the first frame, so the selection is settled before it
    // is called. A selection made before the screen opened is kept when its
    // button can be selected; otherwise the next enabled one takes its place,
    // which from the initial selection is the first enabled button.
    if (!_findEnabledItem(_selectedButtonItemIndex, true, _getButtonItemCount()))
    {
        _selectedButtonItemIndex = 0;
    }
    _adjustViewWindow();

    return ContentScreen::open();
}

// Destructor
ButtonScreen::~ButtonScreen()
{
    // ContentScreen will handle cleanup of button items
}

// Calculate maximum items that can fit horizontally
uint8_t ButtonScreen::_getMaxVisibleItems() const
{
    // A target narrower than one button still shows one
    uint8_t maxVisible = M1Shield.getScreenWidth() / BUTTON_MIN_WIDTH;
    return (maxVisible > 0) ? maxVisible : 1;
}

// Whether a button can be selected. The subclass is only asked about buttons
// that exist.
bool ButtonScreen::_isItemEnabled(uint8_t index) const
{
    return index < _getButtonItemCount() && _isButtonItemEnabled(index);
}

// Bring the selection back to a button that exists. setButtonItems() and
// clearButtonItems() can change the buttons at any time; they redraw the
// footer, but this class is not told. A selection whose button is still
// there stays where it is, so that buttons can be relabeled under it. That
// also holds across a time without buttons, after clearButtonItems(): nothing
// is selected then, and the buttons that come next find the position as it
// was.
void ButtonScreen::_validateSelection()
{
    uint8_t buttonItemCount = _getButtonItemCount();
    if (buttonItemCount == 0 || _selectedButtonItemIndex < buttonItemCount)
    {
        return;
    }

    // The last button or, if that one is disabled, the next enabled one
    if (!_findEnabledItem(_selectedButtonItemIndex, true, buttonItemCount))
    {
        _selectedButtonItemIndex = (uint8_t)(buttonItemCount - 1u);
    }
}

// Adjust view window to ensure selected item is visible
void ButtonScreen::_adjustViewWindow()
{
    _viewStartIndex = listWindowOf(_viewStartIndex, _selectedButtonItemIndex, _getButtonItemCount(), _getMaxVisibleItems()).firstIndex;
}

// Set the currently selected button item by index
void ButtonScreen::_setSelectedButtonItemIndex(uint8_t index)
{
    uint8_t buttonItemCount = _getButtonItemCount();
    if (index < buttonItemCount)
    {
        _selectedButtonItemIndex = index;
        _adjustViewWindow();

        if (getLogger())
        {
            const char *title = getTitle();
            getLogger()->infoF(F("ButtonScreen[%s]: Selected item %d, view starts at %d"),
                               title ? title : "Unknown", _selectedButtonItemIndex, _viewStartIndex);
        }
    }
}

// Get the index of the currently selected button item
uint8_t ButtonScreen::_getSelectedButtonItemIndex() const
{
    return _selectedButtonItemIndex;
}

// Get the height needed for horizontal button footer
uint16_t ButtonScreen::_getFooterHeight() const
{
    return isSmallDisplay() ? BUTTON_SMALL_FOOTER_HEIGHT : BUTTON_FOOTER_HEIGHT;
}

// Main loop for horizontal button screen
void ButtonScreen::loop()
{
    ContentScreen::loop(); // Handle notification timeouts
}

// Handle user input actions and navigation
Screen *ButtonScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (!isActive())
    {
        return nullptr;
    }

    // The buttons may have changed since the selection was made
    _validateSelection();

    // Menu selection - activate the selected item (only if enabled)
    if (action & (BUTTON_SELECT | BUTTON_UP | BUTTON_DOWN | BUTTON_JOYSTICK | JOYSTICK_UP | JOYSTICK_DOWN) ||
        ((action & (JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT)) && abs(offsetY) > abs(offsetX)))
    {
        uint8_t selectedIndex = _getSelectedButtonItemIndex();
        if (_isItemEnabled(selectedIndex))
        {
            if (getLogger())
            {
                const char *title = getTitle();
                getLogger()->infoF(F("ButtonScreen[%s]: Selecting button item %d"),
                                   title ? title : "Unknown", selectedIndex);
            }
            return _getSelectedButtonItemScreen(selectedIndex);
        }
        // A disabled item is not activated, and without buttons there is none to activate
        if (getLogger() && selectedIndex < _getButtonItemCount())
        {
            const char *title = getTitle();
            getLogger()->warnF(F("ButtonScreen[%s]: Attempted to select disabled button item %d"),
                               title ? title : "Unknown", selectedIndex);
        }
        return nullptr;
    }

    // Exit menu - to the back screen when one is set, otherwise the subclass
    // decides, with index -1 standing for "back"
    if (action & BUTTON_MENU)
    {
        if (getLogger())
        {
            const char *title = getTitle();
            getLogger()->infoF(F("ButtonScreen[%s]: Exiting button screen via menu button"),
                               title ? title : "Unknown");
        }
        if (hasBackScreen())
        {
            return _handleBackAction(action);
        }
        return _getSelectedButtonItemScreen(-1);
    }

    // Navigate button items horizontally - handle directional input and skip disabled items
    if (action != NONE)
    {
        uint8_t currentSelection = _getSelectedButtonItemIndex();
        uint8_t buttonItemCount = _getButtonItemCount();

        // Move left - find previous enabled item, wrapping to the end
        if (action & (BUTTON_LEFT | JOYSTICK_LEFT) ||
            ((action & (JOYSTICK_UP_LEFT | JOYSTICK_DOWN_LEFT)) && abs(offsetX) > abs(offsetY)))
        {
            if (_stepEnabledItem(currentSelection, false, buttonItemCount))
            {
                _setSelectedButtonItemIndex(currentSelection);
                _showSelection();
            }
        }
        // Move right - find next enabled item, wrapping to the beginning
        else if (action & (BUTTON_RIGHT | JOYSTICK_RIGHT) ||
                 ((action & (JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_RIGHT)) && abs(offsetX) > abs(offsetY)))
        {
            if (_stepEnabledItem(currentSelection, true, buttonItemCount))
            {
                _setSelectedButtonItemIndex(currentSelection);
                _showSelection();
            }
        }
    }

    // No new screen - stay on current screen
    return nullptr;
}

// Draw horizontal button display in expanded footer area
void ButtonScreen::_drawFooter()
{
    // The buttons may have changed since the selection was made; this is
    // where setButtonItems() and clearButtonItems() end up
    _validateSelection();

    uint16_t screenWidth = M1Shield.getScreenWidth();
    uint16_t footerHeight = _getFooterHeight();
    uint16_t footerY = _getFooterTop();

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Clear footer background
    gfx.fillRect(0, footerY, screenWidth, footerHeight, M1Shield.convertColor(UI_COLOR_BUTTON_BG));

    // The buttons this target has room for, from a window that holds the
    // selected one. A target that fits as many as the primary shows the
    // window the primary has.
    uint8_t maxVisible = _getMaxVisibleItems();
    ListWindow window = listWindowOf(_viewStartIndex, _selectedButtonItemIndex, _getButtonItemCount(), maxVisible);
    uint8_t itemsToShow = window.itemCount;

    if (itemsToShow == 0)
        return;

    // Calculate item width (equal distribution)
    uint16_t itemWidth = screenWidth / maxVisible;

    bool isSmall = isSmallDisplay();
    uint8_t textSize = isSmall ? 1 : 2;
    uint8_t textHeight = uiCharHeight(textSize);
    uint8_t configTextHeight = uiCharHeight(textSize);

    // Buttons are light text on dark, inverted for the selection, on a 1-bit
    // panel, where the disabled gray would light the pixel as its text does
    bool isMono = M1Shield.isMonochrome();

    gfx.setTextSize(textSize);

    // Draw each visible button item
    for (uint8_t i = 0; i < itemsToShow; i++)
    {
        uint8_t itemIndex = window.firstIndex + i;
        uint16_t itemX = i * itemWidth;
        bool isSelected = (itemIndex == _selectedButtonItemIndex);
        bool isEnabled = _isButtonItemEnabled(itemIndex);

        // Choose colors based on state
        UIColorPair buttonColors = uiButtonColors(isMono, isSelected, isEnabled);

        // Draw item background
        gfx.fillRect(itemX, footerY, itemWidth, footerHeight, M1Shield.convertColor(buttonColors.background));

        // Draw button item text (first row)
        const char *buttonItemText = _getButtonItem(itemIndex);
        if (buttonItemText != nullptr)
        {
            gfx.setTextColor(M1Shield.convertColor(buttonColors.foreground));

            // Truncate text to fit in item width
            String itemText = String(buttonItemText);
            uint8_t charWidth = uiCharWidth(textSize);
            uint8_t maxChars = (itemWidth - 4) / charWidth; // 4 pixels margin

            if (itemText.length() > maxChars && maxChars > 3)
            {
                itemText = itemText.substring(0, maxChars - 3) + "...";
            }
            else if (itemText.length() > maxChars)
            {
                itemText = itemText.substring(0, maxChars);
            }

            // Center text horizontally in item
            uint16_t textWidth = itemText.length() * charWidth;
            uint16_t textX = itemX + (itemWidth - textWidth) / 2;
            uint16_t textY = footerY + 1; // Minimal margin from top

            gfx.setCursor(textX, textY);
            gfx.print(itemText);
        }

        // Draw config value (second row)
        const __FlashStringHelper *configValueF = _getButtonItemConfigValueF(itemIndex);
        const char *configValue = nullptr;
        // Released when this block ends; the explicit free lived about a
        // hundred lines further down.
        FlashBuffer configCopy(configValueF);

        if (configValueF != nullptr)
        {
            if (configCopy.valid())
            {
                configValue = configCopy.c_str();
            }
            else if (getLogger())
            {
                const char *title = getTitle();
                getLogger()->errF(F("ButtonScreen[%s]: Failed to allocate memory for config value display"),
                                  title ? title : "Unknown");
            }
        }
        else
        {
            configValue = _getButtonItemConfigValue(itemIndex);
        }

        if (configValue != nullptr)
        {
            // Set text size to 1 for config values (second row)
            gfx.setTextSize(1);
            gfx.setTextColor(M1Shield.convertColor(isSelected ? buttonColors.foreground : UI_COLOR_BUTTON_CONFIG_FG));

            // Truncate config text to fit (use size-1 character width)
            String configText = String(configValue);
            uint8_t configCharWidth = UI_CHAR_WIDTH; // Always size-1 text
            uint8_t maxChars = (itemWidth - 4) / configCharWidth;

            if (configText.length() > maxChars && maxChars > 3)
            {
                configText = configText.substring(0, maxChars - 3) + "...";
            }
            else if (configText.length() > maxChars)
            {
                configText = configText.substring(0, maxChars);
            }

            // Center config text horizontally in item (use size-1 text width)
            uint16_t configTextWidth = configText.length() * configCharWidth;
            uint16_t textX = itemX + (itemWidth - configTextWidth) / 2;
            uint16_t textY = footerY + textHeight + 1; // Minimal gap between rows

            gfx.setCursor(textX, textY);
            gfx.print(configText);

            // Reset text size back to original for next iteration
            gfx.setTextSize(textSize);
        }


        // Draw border between items (except last one)
        if (i < itemsToShow - 1 && !isSmall)
        {
            uint16_t borderX = itemX + itemWidth - 1;
            gfx.drawFastVLine(borderX, footerY, footerHeight, M1Shield.convertColor(UI_COLOR_BUTTON_DIVIDER));
        }
    }
}

// Draw the buttons once after the selection moved. A notification covers
// them, and with them the selection: taking it away puts the buttons back.
void ButtonScreen::_showSelection()
{
    if (isNotificationActive())
    {
        dismissNotification();
    }
    else
    {
        refreshButtons();
    }
}

// Refresh the horizontal button display
void ButtonScreen::refreshButtons()
{
    // _drawFooter() is virtual, so this redraws the horizontal button area.
    // A notification that covers the buttons stays; they follow when it goes.
    _refreshFooter();
}
