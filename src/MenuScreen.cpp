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

// Said when the list of the menu items cannot be allocated, by both forms of
// setMenuItems() that allocate one. It takes the name of the screen.
static const char NO_ITEM_LIST[] PROGMEM = "MenuScreen[%s]: setMenuItems(): cannot allocate the item list; the menu has no items";

// Constructor
MenuScreen::MenuScreen() : ContentScreen(),
                           _menuItems(nullptr),
                           _menuItemCount(0),
                           _isListLost(false),
                           _selectedMenuItemIndex(0),
                           _stepFromIndex(0),
                           _isDrawingStep(false),
                           _activateHint(UI_HINT_SELECT)  // The footer shows control hints unless a derived class sets button labels
{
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

// Whether the row of an item would lie under the notification on the display
// being drawn. Only a display without a footer has it on the content area,
// over the bottom rows of the menu.
bool MenuScreen::_isRowUnderNotification(uint8_t index) const
{
    if (_getFooterHeight() != 0)
    {
        return false;
    }

    const ListPage page = listPageOf(index, _menuItemCount, _getItemsPerPage());
    const uint16_t rowHeight = isSmallDisplay() ? ROW_SMALL_HEIGHT : ROW_HEIGHT;
    const uint16_t rowTop = (uint16_t)(_getContentTop() + (uint16_t)(index - page.firstIndex) * rowHeight);
    return rowsOverlap(rowTop, rowHeight, _getOverlayTop(), _getOverlayHeight());
}

// Whether a notification would hide the row of an item on an enabled display.
// Each display is asked with its own layout; nothing is drawn.
bool MenuScreen::_hidesSelection(uint8_t index)
{
    if (!isNotificationActive())
    {
        return false;
    }

    bool hidden = false;
    M1Shield.renderAll([this, index, &hidden]
                       {
                           hidden = hidden || _isRowUnderNotification(index);
                       });
    return hidden;
}

// Where the selection stands in the menu, with the rows the display being
// drawn has. Items are counted by index, so an item without text and one that
// cannot be selected count as well.
ListPosition MenuScreen::_getListPosition() const
{
    return {_selectedMenuItemIndex, _menuItemCount, _getItemsPerPage()};
}

// Whether an item can be selected. The subclass is only asked about items the
// menu has, and an item without text cannot be selected whatever it answers.
bool MenuScreen::_isItemEnabled(uint8_t index) const
{
    return index < _menuItemCount && _menuItems[index] != nullptr && _isMenuItemEnabled(index);
}

// The hints for the items as they are now
//
// Up and down have somewhere to go when an item other than the selected one
// can be selected, and the selected one can be activated when it is enabled.
// The menu button is named where a back screen is set: without one it is the
// subclass that decides what it does.
UIHintSet MenuScreen::_getMenuHints() const
{
    uint8_t other = _selectedMenuItemIndex;
    const bool canMove = _stepEnabledItem(other, true, _menuItemCount) && other != _selectedMenuItemIndex;

    return menuHints(hasBackScreen(), canMove, _isItemEnabled(_selectedMenuItemIndex), _activateHint);
}

// Set the hint the footer shows for activating the selected item
void MenuScreen::_setActivateHint(UIHint hint)
{
    _activateHint = hint;
}

// Draw the footer with the hints for the items as they are now
void MenuScreen::_drawFooter()
{
    _drawFooterHints(_getMenuHints());
}

// Input Handling and Navigation

// Handle user input actions and navigation
Screen *MenuScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (!isActive())
    {
        return nullptr;
    }

    // The rows follow each other from top to bottom: up and down move the
    // selection, left and right activate it
    const ItemAction itemAction = _itemActionOf(action, offsetX, offsetY, true);

    // Menu selection - activate the selected item (only if enabled)
    if (itemAction == ITEM_ACTION_ACTIVATE)
    {
        uint8_t selectedIndex = _getSelectedMenuItemIndex();
        if (_isItemEnabled(selectedIndex))
        {
            ILogger::logDebugF(getLogger(), F("MenuScreen[%s]: actionTaken(): item %d '%s' activated"), _logName(), selectedIndex, _menuItems[selectedIndex]);
            return _getSelectedMenuItemScreen(selectedIndex);
        }
        // A disabled item is not activated, and an empty menu has none to activate
        return nullptr;
    }

    // Exit menu - to the back screen when one is set, otherwise the subclass
    // decides, with ITEM_INDEX_BACK standing for "back"
    if (itemAction == ITEM_ACTION_BACK)
    {
        if (hasBackScreen())
        {
            return _handleBackAction(action);
        }
        return _getSelectedMenuItemScreen(ITEM_INDEX_BACK);
    }

    // Navigate menu items - move up to the previous enabled item, wrapping to
    // the end, or down to the next one, wrapping to the beginning
    if (itemAction != ITEM_ACTION_NONE)
    {
        uint8_t currentSelection = _getSelectedMenuItemIndex();

        if (_stepEnabledItem(currentSelection, itemAction == ITEM_ACTION_NEXT, _menuItemCount))
        {
            // A notification that would hide the new selection goes first
            if (_hidesSelection(currentSelection))
            {
                dismissNotification();
            }

            // Drawn as a step: the rows of the two items where they share a page
            _stepFromIndex = _selectedMenuItemIndex;
            _isDrawingStep = true;
            _setSelectedMenuItemIndex(currentSelection);
            _isDrawingStep = false;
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

    // A step that stays on the page this target shows draws only the rows of
    // the item it left and the item it selected; the rest of the page stands
    const bool isStepOnPage = _isDrawingStep && listPageOf(_stepFromIndex, _menuItemCount, itemsPerPage).firstIndex == page.firstIndex;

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

    // A menu without items says so in the middle of the area, where an
    // error would stand, in place of rows that stand for nothing; one whose
    // list could not be allocated says that
    if (_menuItemCount == 0)
    {
        char text[24];
        strncpy_P(text, _isListLost ? (const char *)uiText(UI_TEXT_NO_MEMORY) : PSTR("No items"), sizeof(text) - 1);
        text[sizeof(text) - 1] = '\0';
        _drawContentMessage(text);
        gfx.endWrite();
        return;
    }

    // Rows are light text on dark, inverted for the selection, on a 1-bit
    // panel, where the row grays would light the pixel as the text does
    bool isMono = M1Shield.isMonochrome();

    // Render up to itemsPerPage items for current page
    for (uint8_t i = 0; i < itemsPerPage; i++)
    {
        int y = top + (i * rowHeight);

        // The rows after the last item are plain rows that stand for no item,
        // so itemIndex means something only while hasItem holds
        bool hasItem = i < page.itemCount;
        uint8_t itemIndex = (uint8_t)(page.firstIndex + i);
        if (isStepOnPage && itemIndex != _stepFromIndex && itemIndex != _selectedMenuItemIndex)
        {
            continue;
        }
        bool isEnabled = !hasItem || _isItemEnabled(itemIndex);
        bool isSelected = hasItem && isEnabled && itemIndex == _selectedMenuItemIndex;

        // Disabled rows are grayed out, the selected row is highlighted and
        // the others alternate between two backgrounds. A row without an item
        // is the background of the area.
        UIColorPair rowColors = uiMenuRowColors(isMono, i % 2 != 0, isSelected, isEnabled);
        if (!hasItem)
        {
            rowColors.background = UI_COLOR_SCREEN_BG;
        }

        // A row is filled down to the end of the area at most: an area lower
        // than one row still shows one
        uint16_t fillHeight = saturatingSubtract(height, (uint16_t)(i * rowHeight));
        if (fillHeight > rowHeight)
        {
            fillHeight = rowHeight;
        }
        gfx.fillRect(left, y, width, fillHeight, M1Shield.convertColor(rowColors.background));
        gfx.setTextColor(M1Shield.convertColor(rowColors.foreground));

        // An item without text leaves its row empty
        if (hasItem && _menuItems[itemIndex] != nullptr)
        {
            // Calculate available space for menu text and config value
            // Check FlashString version first, then fall back to regular
            // string. A value in flash is measured and drawn where it lies.
            const __FlashStringHelper *configValueF = _getMenuItemConfigValueF(itemIndex);
            const bool configInFlash = (configValueF != nullptr);
            const char *configValue = configInFlash ? (const char *)configValueF : _getMenuItemConfigValue(itemIndex);

            // The label and the value share the row behind the selector,
            // less a gap: the label keeps its width up to half of that room,
            // and a value that does not fit beside it is cut with "..."
            uint16_t menuTextStartX = left + leftPadding;
            uint16_t selectorWidth = (isSmall ? 1 : 2) * textSizeWidth; // "> " or "  "
            uint16_t menuTextX = menuTextStartX + selectorWidth;
            uint16_t room = saturatingSubtract(width, (uint16_t)((menuTextX - left) + configGap));

            uint16_t configAllowed = 0;
            uint16_t configWidth = 0;
            uint16_t configX = 0;

            if (configValue != nullptr)
            {
                uint16_t configLen = configInFlash ? strlen_P(configValue) : strlen(configValue);
                uint16_t labelWidth = (uint16_t)(strlen(_menuItems[itemIndex]) * textSizeWidth);
                configAllowed = rowValueWidth(room, labelWidth, (uint16_t)(configLen * textSizeWidth));
                TextFit configFit = textFit(configLen, configAllowed, textSizeWidth);
                configWidth = (uint16_t)((configFit.length + configFit.dots) * textSizeWidth);
                configX = left + width - configWidth - rightPadding;
            }

            uint16_t availableWidth = saturatingSubtract(room, configWidth); // gap between text and config

            // Draw selection indicator
            gfx.setCursor(menuTextStartX, y + textSizeHalfHeight);
            gfx.print(uiMenuSelector(isMono, isSelected, isEnabled));
            if (!isSmall)
            {
                gfx.print(' ');
            }

            // Draw the menu item text behind it, truncated if it would
            // collide with the config value or run past the row. That is so
            // whether or not a config value is present.
            _drawTruncatedText(_menuItems[itemIndex], menuTextX, y + textSizeHalfHeight, availableWidth, textSizeWidth, false);

            // Draw configuration value if available (right-aligned), in the
            // colors of the label on a selected or a disabled row and dimmed
            // on the others, as on a button
            if (configValue != nullptr)
            {
                gfx.setTextColor(M1Shield.convertColor((isSelected || !isEnabled) ? rowColors.foreground : UI_COLOR_BUTTON_CONFIG_FG));
                if (configInFlash)
                {
                    _drawTruncatedTextF(configValueF, configX, y + textSizeHalfHeight, configAllowed, textSizeWidth, false);
                }
                else
                {
                    _drawTruncatedText(configValue, configX, y + textSizeHalfHeight, configAllowed, textSizeWidth, false);
                }
            }

        }
    }

    // Check if we should show a simple "..." indicator for more pages. The
    // rows can take more than the area has, where it is lower than a row.
    // The indicator is drawn only where every row of the page was drawn.
    uint16_t usedHeight = itemsPerPage * rowHeight;
    uint16_t remainingHeight = saturatingSubtract(height, usedHeight);

    // Show simple three-dot indicator if there are more pages and we have
    // minimal space; a step on the page leaves it as it stands
    if (!isStepOnPage && remainingHeight >= 5)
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
void MenuScreen::setMenuItemsF(const __FlashStringHelper *const *menuItems, uint8_t menuItemCount)
{
    _storeMenuItems(menuItems, menuItemCount, true);
}

// Set the menu items to be displayed and navigated
void MenuScreen::setMenuItems(const char *const *menuItems, uint8_t menuItemCount)
{
    _storeMenuItems(menuItems, menuItemCount, false);
}

// Replace the menu items with copies of the strings of an array, which holds
// const char *, or const __FlashStringHelper * when inFlash is set
void MenuScreen::_storeMenuItems(const void *menuItems, uint8_t menuItemCount, bool inFlash, uint8_t selected)
{
    // Free any existing menu items first, so that the two lists are never in
    // memory together. The menu is drawn once, when the new items are in
    // place.
    _freeMenuItems();
    _isListLost = false;

    if (menuItems == nullptr || menuItemCount == 0)
    {
        refreshMenu();
        return; // Just clear and exit
    }

    // Allocate array of string pointers
    _menuItems = (char **)malloc(menuItemCount * sizeof(char *));
    if (_menuItems == nullptr)
    {
        _isListLost = true;
        _logAllocFailure((const __FlashStringHelper *)NO_ITEM_LIST);
        refreshMenu();
        return; // Allocation failed
    }

    // Allocate and copy each menu item string, a flash string straight from
    // flash into the block that keeps it. An entry that is null, or whose
    // copy cannot be allocated, leaves its slot without text: an empty row
    // that cannot be selected. An empty string is copied: it is an item with
    // an empty label. The copies that fail are logged in one line: once
    // memory runs out, every copy after it fails as well.
    uint8_t failed = 0;
    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        if (!copyStringAt(menuItems, i, inFlash, true, _menuItems[i]))
        {
            failed++;
        }
    }
    if (failed > 0)
    {
        _logAllocFailure(F("MenuScreen[%s]: setMenuItems(): cannot allocate %d items; their rows stay empty"), failed);
    }

    // Every item keeps the index it was given, because subclasses tell the
    // items apart by index. The count is therefore the number given, which
    // also has clearMenuItems() reach every copy.
    _menuItemCount = menuItemCount;

    // Select the item asked for, the first one unless a subclass asks for
    // another, or the next enabled one after it; 0 when there is none
    _selectedMenuItemIndex = selected;
    if (!_findEnabledItem(_selectedMenuItemIndex, true, _menuItemCount))
    {
        _selectedMenuItemIndex = 0;
    }

    // Update display if active
    refreshMenu();
}

// Set the menu items from an array of String objects
void MenuScreen::setMenuItems(const String *menuItems, uint8_t menuItemCount)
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
        _freeMenuItems();
        _isListLost = true;
        refreshMenu();
        _logAllocFailure((const __FlashStringHelper *)NO_ITEM_LIST);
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

// Set the menu items with an item selected, for a subclass that knows which
// one is to be selected: the menu is drawn once, with that item selected,
// where setMenuItems() followed by _setSelectedMenuItemIndex() draws it twice
void MenuScreen::_setMenuItems(const char *const *menuItems, uint8_t menuItemCount, uint8_t selected)
{
    _storeMenuItems(menuItems, menuItemCount, false, selected);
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

// Get the text of a menu item by index
const char *MenuScreen::_getMenuItem(uint8_t index) const
{
    if (index < _menuItemCount && _menuItems != nullptr)
    {
        return _menuItems[index];
    }
    return nullptr;
}

// Clear the menu items
void MenuScreen::clearMenuItems()
{
    _freeMenuItems();
    _isListLost = false;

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

    // The footer follows when the items no longer take the hints it shows
    _syncFooterHints(_getMenuHints());
}
