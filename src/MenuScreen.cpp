/*
 * MenuScreen.cpp - Complete menu framework with pagination and navigation
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "MenuScreen.h"
#include "utils.h"
#include "M1Shield.h"
#include <Adafruit_GFX.h>

// Display Configuration Constants
constexpr uint8_t TEXT_SIZE_2_HALF_HEIGHT = 6; // Half-height of size-2 text for centering

// Menu Layout Constants (the character cell and the row colors come from UITheme.h)
constexpr uint16_t ROW_HEIGHT = 26;       // Height of each menu row in pixels
constexpr uint16_t ROW_SMALL_HEIGHT = 10; // Small height of each menu row in pixels

// Constructor
MenuScreen::MenuScreen() : ContentScreen()
{
    _selectedMenuItemIndex = 0;

    _menuItems = nullptr;
    _menuItemCount = 0;

    // Set default button labels - can be overridden by derived classes
    const char *buttonItems[2] = {
        "[M] Exit", "[<>] Select"};
    setButtonItems(buttonItems, 2);
}

// Destructor
MenuScreen::~MenuScreen()
{
    clearMenuItems();
}

// Calculate how many menu items fit on one page
uint8_t MenuScreen::_getItemsPerPage() const
{
    uint16_t contentHeight = _getContentHeight();
    uint8_t itemsPerPage = contentHeight / (isSmallDisplay() ? ROW_SMALL_HEIGHT : ROW_HEIGHT);

    // Ensure at least 1 item per page, even with very small screens
    return (itemsPerPage > 0) ? itemsPerPage : 1;
}

// Whether an item can be selected. The subclass is only asked about items the
// menu has, and an item without text cannot be selected whatever it answers.
bool MenuScreen::_isItemEnabled(uint8_t index) const
{
    return index < _menuItemCount && _menuItems[index] != nullptr && _isMenuItemEnabled(index);
}

// Input Handling and Navigation

// Handle user input actions and navigation
Screen *MenuScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (!isActive())
    {
        return nullptr;
    }

    // Menu selection - activate the selected item (only if enabled)
    if (action & (BUTTON_SELECT | BUTTON_LEFT | BUTTON_RIGHT | BUTTON_JOYSTICK | JOYSTICK_LEFT | JOYSTICK_RIGHT) ||
        ((action & (JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT)) && abs(offsetX) > abs(offsetY)))
    {
        uint8_t selectedIndex = _getSelectedMenuItemIndex();
        if (_isItemEnabled(selectedIndex))
        {
            if (getLogger())
            {
                getLogger()->infoF(F("MenuScreen: Selecting menu item %d: '%s'"), selectedIndex, _menuItems[selectedIndex]);
            }
            return _getSelectedMenuItemScreen(selectedIndex);
        }
        // A disabled item is not activated, and an empty menu has none to activate
        if (getLogger() && selectedIndex < _menuItemCount)
        {
            getLogger()->warnF(F("MenuScreen: Attempted to select disabled menu item %d"), selectedIndex);
        }
        return nullptr;
    }

    // Exit menu - to the back screen when one is set, otherwise the subclass
    // decides, with index -1 standing for "back"
    if (action & BUTTON_MENU)
    {
        if (getLogger())
        {
            getLogger()->infoF(F("MenuScreen: Exiting menu via menu button"));
        }
        if (hasBackScreen())
        {
            return _handleBackAction(action);
        }
        return _getSelectedMenuItemScreen(-1);
    }

    // Navigate menu items - handle directional input and skip disabled items
    if (action != NONE)
    {
        uint8_t currentSelection = _getSelectedMenuItemIndex();

        // Move up - find previous enabled item, wrapping to the end
        if (action & (BUTTON_UP | JOYSTICK_UP) ||
            ((action & (JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT)) && abs(offsetY) > abs(offsetX)))
        {
            if (_stepEnabledItem(currentSelection, false, _menuItemCount))
            {
                _setSelectedMenuItemIndex(currentSelection);
            }
        }
        // Move down - find next enabled item, wrapping to the beginning
        else if (action & (BUTTON_DOWN | JOYSTICK_DOWN) ||
                 ((action & (JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT)) && abs(offsetY) > abs(offsetX)))
        {
            if (_stepEnabledItem(currentSelection, true, _menuItemCount))
            {
                _setSelectedMenuItemIndex(currentSelection);
            }
        }
    }

    // No new screen - stay on current screen
    return nullptr;
}

// Menu Content Rendering

// Refresh the menu content area
void MenuScreen::_drawContent()
{
    if (!isActive())
        return;

    uint16_t top = _getContentTop();
    uint16_t left = _getContentLeft();
    uint16_t width = _getContentWidth();
    uint16_t height = _getContentHeight();
    uint8_t itemsPerPage = _getItemsPerPage();

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Start bulk drawing transaction for better performance
    gfx.startWrite();

    // The page that holds the selected item, for the rows this target has
    ListPage page = listPageOf(_selectedMenuItemIndex, _menuItemCount, itemsPerPage);
    uint8_t itemsDrawn = 0;

    bool isSmall = isSmallDisplay();
    uint16_t rowHeight;
    uint16_t textSizeWidth;
    uint16_t textSizeHalfHeight;
    uint16_t leftPadding;
    uint16_t configGap;
    uint16_t rightPadding;

    if (isSmall)
    {
        gfx.setTextSize(1);
        rowHeight = ROW_SMALL_HEIGHT;
        textSizeWidth = uiCharWidth(1);
        textSizeHalfHeight = 1;
        leftPadding = 0;
        configGap = 2;
        rightPadding = 1;
    }
    else
    {
        gfx.setTextSize(2);
        rowHeight = ROW_HEIGHT;
        textSizeWidth = uiCharWidth(2);
        textSizeHalfHeight = TEXT_SIZE_2_HALF_HEIGHT;
        leftPadding = 5;
        configGap = 6;
        rightPadding = 5;
    }

    // Render up to itemsPerPage items for current page
    // With nothing to show, the loop below painted blank alternating rows and
    // left the user with no idea whether the menu had failed or was simply
    // empty. Say which.
    if (_menuItemCount == 0)
    {
        gfx.fillRect(left, top, width, height, M1Shield.convertColor(UI_COLOR_SCREEN_BG));
        gfx.setTextColor(M1Shield.convertColor(UI_COLOR_ROW_FG));
        _drawCenteredText("No items", left, top + (rowHeight / 2),
                          width, textSizeWidth);
        gfx.endWrite();
        return;
    }

    // Rows are light text on dark, inverted for the selection, on a 1-bit
    // panel, where the row grays would light the pixel as the text does
    bool isMono = M1Shield.isMonochrome();

    for (uint8_t i = 0; i < itemsPerPage; i++)
    {
        int y = top + (i * rowHeight);

        // The rows after the last item are plain rows that stand for no item,
        // so itemIndex means something only while hasItem holds
        bool hasItem = i < page.itemCount;
        uint8_t itemIndex = (uint8_t)(page.firstIndex + i);
        bool isEnabled = !hasItem || _isItemEnabled(itemIndex);
        bool isSelected = hasItem && isEnabled && itemIndex == _selectedMenuItemIndex;

        // Disabled rows are grayed out, the selected row is highlighted and
        // the others alternate between two backgrounds
        UIColorPair rowColors = uiMenuRowColors(isMono, i % 2 != 0, isSelected, isEnabled);

        gfx.fillRect(left, y, width, rowHeight, M1Shield.convertColor(rowColors.background));
        gfx.setTextColor(M1Shield.convertColor(rowColors.foreground));

        // An item without text leaves its row empty
        if (hasItem && _menuItems[itemIndex] != nullptr)
        {
            // Calculate available space for menu text and config value
            // Check FlashString version first, then fall back to regular string
            const __FlashStringHelper *configValueF = _getMenuItemConfigValueF(itemIndex);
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
                    const char *currentTitle = getTitle();
                    getLogger()->errF(F("MenuScreen[%s]: Failed to allocate memory for config value display"),
                                      currentTitle ? currentTitle : "Unknown");
                }
            }
            else
            {
                // Fall back to regular string method
                configValue = _getMenuItemConfigValue(itemIndex);
            }

            uint16_t configWidth = 0;
            uint16_t configX = 0;

            if (configValue != nullptr)
            {
                uint16_t configLen = strlen(configValue);
                configWidth = configLen * textSizeWidth;
                // Clamp: a long config value would underflow this to ~65530
                // and push the value off-screen.
                uint16_t configInset = configWidth + rightPadding;
                configX = (configInset < width) ? (left + width - configInset) : left;
            }

            // Calculate available space for menu text
            uint16_t menuTextStartX = left + leftPadding;
            uint16_t selectorWidth = (isSmall ? 1 : 2) * textSizeWidth; // "> " or "  "
            uint16_t menuTextX = menuTextStartX + selectorWidth;
            // Clamp: without this the subtraction underflows on narrow panels
            // and the truncation below never fires.
            uint16_t usedWidth = (menuTextX - left) + configWidth + configGap;
            uint16_t availableWidth = (usedWidth < width) ? (width - usedWidth) : 0; // gap between text and config

            // Truncate menu text if it would collide with config value
            String menuText = String(_menuItems[itemIndex]);
            uint16_t menuTextWidth = menuText.length() * textSizeWidth;

            // Applied whether or not a config value is present: a plain long
            // item used to run past the row and wrap onto the one below it.
            // _truncateText() is ContentScreen's; this class used to carry its
            // own copy, which had even invented a two-dot ellipsis.
            if (menuTextWidth > availableWidth)
            {
                char *truncated = _truncateText(menuText.c_str(), availableWidth, textSizeWidth);
                menuText = (truncated != nullptr) ? String(truncated) : String();
                if (truncated != nullptr)
                {
                    free(truncated);
                }
            }

            // Draw selection indicator and menu item text
            gfx.setCursor(menuTextStartX, y + textSizeHalfHeight);
            if (isSmall)
            {
                gfx.print(isSelected ? ">" : " ");
            }
            else
            {
                gfx.print(isSelected ? "> " : "  ");
            }
            gfx.print(menuText);

            // Draw configuration value if available (right-aligned)
            if (configValue != nullptr)
            {
                gfx.setCursor(configX, y + textSizeHalfHeight);
                gfx.print(configValue);
            }

        }

        itemsDrawn++;
    }

    // Check if we should show a simple "..." indicator for more pages
    uint16_t usedHeight = itemsDrawn * rowHeight;
    uint16_t remainingHeight = height - usedHeight;

    // Show simple three-dot indicator if there are more pages and we have minimal space
    if (remainingHeight >= 5)
    {
        // Position dots below the last menu item with small gap
        uint16_t dotY = top + usedHeight + 1;
        uint16_t centerX = left + (width / 2);

        if (page.hasMore)
        {
            // Draw three small filled rectangles as dots (3x3 pixels each, spaced 6 pixels apart)
            gfx.fillRect(centerX - 9, dotY, 3, 3, M1Shield.convertColor(UI_COLOR_PAGE_INDICATOR_FG)); // Left dot
            gfx.fillRect(centerX - 1, dotY, 3, 3, M1Shield.convertColor(UI_COLOR_PAGE_INDICATOR_FG)); // Center dot
            gfx.fillRect(centerX + 7, dotY, 3, 3, M1Shield.convertColor(UI_COLOR_PAGE_INDICATOR_FG)); // Right dot
        }
        else
        {
            gfx.fillRect(centerX - 9, dotY, 3, 3, M1Shield.convertColor(UI_COLOR_SCREEN_BG)); // Left dot
            gfx.fillRect(centerX - 1, dotY, 3, 3, M1Shield.convertColor(UI_COLOR_SCREEN_BG)); // Center dot
            gfx.fillRect(centerX + 7, dotY, 3, 3, M1Shield.convertColor(UI_COLOR_SCREEN_BG)); // Right dot
        }
    }

    // End bulk drawing transaction
    gfx.endWrite();
}

// Menu Configuration and State Management

// Set the menu items from an array of FlashStringHelper objects
void MenuScreen::setMenuItemsF(const __FlashStringHelper **menuItems, uint8_t menuItemCount)
{
    if (menuItems == nullptr || menuItemCount == 0)
    {
        clearMenuItems();
        return;
    }

    // Create temporary array of const char* pointers
    const char **tempItems = (const char **)malloc(menuItemCount * sizeof(const char *));
    if (tempItems == nullptr)
    {
        if (getLogger())
        {
            const char *currentTitle = getTitle();
            getLogger()->errF(F("MenuScreen[%s]: Failed to allocate memory for flash menu items array"),
                              currentTitle ? currentTitle : "Unknown");
        }
        clearMenuItems();
        return; // Allocation failed
    }

    // Initialize all pointers to nullptr
    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        tempItems[i] = nullptr;
    }

    // Convert FlashString items to temporary strings
    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        const __FlashStringHelper *menuItem = menuItems[i];
        if (menuItem != nullptr)
        {
            // An empty string is copied as well: it is an item with an empty
            // label, as it is for the other two forms
            size_t len = strlen_P((const char *)menuItem);
            char *buffer = (char *)malloc(len + 1);
            if (buffer != nullptr)
            {
                strcpy_P(buffer, (const char *)menuItem);
                buffer[len] = '\0'; // Ensure null termination
                tempItems[i] = buffer;
            }
            else if (getLogger())
            {
                const char *currentTitle = getTitle();
                getLogger()->errF(F("MenuScreen[%s]: Failed to allocate memory for flash menu item %d"),
                                  currentTitle ? currentTitle : "Unknown", i);
            }
        }
    }

    // Call setMenuItems to handle the rest (it will make its own copies)
    setMenuItems(tempItems, menuItemCount);

    // Clean up temporary allocations
    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        if (tempItems[i] != nullptr)
        {
            free((void *)tempItems[i]);
        }
    }
    free(tempItems);
}

// Set the menu items to be displayed and navigated
void MenuScreen::setMenuItems(const char **menuItems, uint8_t menuItemCount)
{
    // Free any existing menu items first. The menu is drawn once, when the
    // new items are in place.
    _freeMenuItems();

    if (menuItems == nullptr || menuItemCount == 0)
    {
        refreshMenu();
        return; // Just clear and exit
    }

    // Allocate array of string pointers
    _menuItems = (char **)malloc(menuItemCount * sizeof(char *));
    if (_menuItems == nullptr)
    {
        if (getLogger())
        {
            const char *currentTitle = getTitle();
            getLogger()->errF(F("MenuScreen[%s]: Failed to allocate memory for menu items array"),
                              currentTitle ? currentTitle : "Unknown");
        }
        refreshMenu();
        return; // Allocation failed
    }

    // Initialize all pointers to nullptr first
    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        _menuItems[i] = nullptr;
    }

    // Every item keeps the index it was given, because subclasses tell the
    // items apart by index. The count is therefore the number given, which
    // also has clearMenuItems() reach every copy.
    _menuItemCount = menuItemCount;

    // Allocate and copy each menu item string. An entry that is null, or whose
    // copy cannot be allocated, leaves its slot without text: an empty row
    // that cannot be selected.
    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        if (menuItems[i] != nullptr)
        {
            size_t len = strlen(menuItems[i]);
            char *itemCopy = (char *)malloc(len + 1);
            if (itemCopy != nullptr)
            {
                strcpy(itemCopy, menuItems[i]);
                _menuItems[i] = itemCopy;
            }
            else if (getLogger())
            {
                const char *currentTitle = getTitle();
                getLogger()->errF(F("MenuScreen[%s]: Failed to allocate memory for menu item %d"),
                                  currentTitle ? currentTitle : "Unknown", i);
            }
        }
    }

    // Set selection to first enabled item; it stays at 0 when there is none
    _findEnabledItem(_selectedMenuItemIndex, true, _menuItemCount);

    // Update display if active
    refreshMenu();
}

// Set the menu items from an array of String objects
void MenuScreen::setMenuItems(String *menuItems, uint8_t menuItemCount)
{
    if (menuItems == nullptr || menuItemCount == 0)
    {
        clearMenuItems();
        return;
    }

    // Delegate to the const char* form so the copying, the failure handling and
    // the slot rule all live in one place.
    const char **items = (const char **)malloc(menuItemCount * sizeof(const char *));
    if (items == nullptr)
    {
        clearMenuItems();
        if (getLogger())
        {
            const char *currentTitle = getTitle();
            getLogger()->errF(F("MenuScreen[%s]: Failed to allocate memory for menu items array"),
                              currentTitle ? currentTitle : "Unknown");
        }
        return;
    }

    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        items[i] = menuItems[i].c_str();
    }

    setMenuItems(items, menuItemCount);
    free(items);
}

// Set the currently selected menu item by index
void MenuScreen::_setSelectedMenuItemIndex(uint8_t index)
{
    // An index past the end stands for the last item, and a disabled item for
    // the next enabled one. With no item that can be selected, as in an empty
    // menu, nothing changes.
    if (!_findEnabledItem(index, true, _menuItemCount))
    {
        return;
    }

    _selectedMenuItemIndex = index;

    refreshMenu();
}

// Get the currently selected menu item index
uint8_t MenuScreen::_getSelectedMenuItemIndex() const
{
    return _selectedMenuItemIndex;
}

// Get the number of menu items that hold text
//
// setMenuItems() keeps an item it could not copy as a slot without text, and
// keeps no item at all when it could not allocate the array. A caller that
// gave every item a text finds out here whether all of them arrived.
uint8_t MenuScreen::_getStoredMenuItemCount() const
{
    uint8_t stored = 0;

    for (uint8_t i = 0; i < _menuItemCount; i++)
    {
        if (_menuItems[i] != nullptr)
        {
            stored++;
        }
    }

    return stored;
}

// Clear the menu items
void MenuScreen::clearMenuItems()
{
    _freeMenuItems();

    // Update display if active
    refreshMenu();
}

// Free the menu items and reset the selection without redrawing
void MenuScreen::_freeMenuItems()
{
    if (_menuItems != nullptr)
    {
        // Free individual string allocations
        for (uint8_t i = 0; i < _menuItemCount; i++)
        {
            if (_menuItems[i] != nullptr)
            {
                free(_menuItems[i]);
            }
        }

        // Free the array of pointers
        free(_menuItems);
    }

    // Reset state
    _menuItems = nullptr;
    _menuItemCount = 0;
    _selectedMenuItemIndex = 0;
}

// Main loop for menu screen updates
void MenuScreen::loop()
{
    // Call parent ContentScreen::loop() to handle notification timeouts
    ContentScreen::loop();

    // MenuScreen doesn't need additional loop processing by default,
    // but derived classes can override this method for custom behavior
}

// Refresh the menu content area (use this instead of _drawContent() for updating the menu efficiently)
void MenuScreen::refreshMenu()
{
    // Refresh just the menu content area (efficient for when menu item values change).
    // An error takes the place of the menu, here as in a full redraw, and a
    // notification that sits on the rows of a display without a footer stays.
    _refreshContent();
}
