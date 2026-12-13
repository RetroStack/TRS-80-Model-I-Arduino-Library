/*
 * MenuScreen.cpp - Complete menu framework with pagination and navigation
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the Adafruit GFX Library in, by
// including M1Shield.h, a screen header other than Screen.h or a display
// provider. The test comes before every include: avr-gcc 7.3 skips an
// #include of a header that an earlier __has_include did not find (GCC bug
// 80753), and arduino-cli would then not add the library to the build.
// CONTRIBUTING.md has the rule.
#if __has_include(<Adafruit_GFX.h>)

#include "MenuScreen.h"
#include "M1Shield.h"
#include "utils.h"
#include <Adafruit_GFX.h>

// Display Configuration Constants
constexpr uint8_t TEXT_SIZE_2_HALF_HEIGHT = 6; // Half-height of size-2 text for centering

// Menu Layout Constants (the character cell and the row colors come from UITheme.h)
constexpr uint16_t ROW_HEIGHT = 26; // Height of each menu row in pixels

// The height of a row on a small display is a class constant, which a
// subclass draws by; defined here as well, for a use that needs its address
const uint16_t MenuScreen::ROW_SMALL_HEIGHT;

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
                           _activateHint(UI_HINT_SELECT),  // The footer shows control hints unless a derived class sets button labels
                           _menuButtonHint(UI_HINT_COUNT)
{
}

// Destructor: the items are freed without the menu being drawn
MenuScreen::~MenuScreen()
{
    _freeMenuItems();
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
// While an error state stands its message takes the place of the rows, and
// neither is named. The menu button is named where a back screen is set:
// without one it is the subclass that decides what it does, and the hint it
// set for it, if any.
UIHintSet MenuScreen::_getMenuHints() const
{
    const bool rowsShown = !_hasErrorState();
    uint8_t other = _selectedMenuItemIndex;
    const bool canMove = rowsShown && _stepEnabledItem(other, true, _menuItemCount) && other != _selectedMenuItemIndex;

    UIHintSet hints = menuHints(hasBackScreen(), canMove, rowsShown && _isItemEnabled(_selectedMenuItemIndex), _activateHint);
    if (!hasBackScreen() && _menuButtonHint < UI_HINT_COUNT)
    {
        hints = (UIHintSet)(hints | uiHintBit(_menuButtonHint));
    }
    return hints;
}

// Set the hint the footer shows for activating the selected item
void MenuScreen::_setActivateHint(UIHint hint)
{
    _activateHint = hint;
}

// Set the hint the footer shows for the menu button where no back screen is
// set. It draws nothing: the footer follows when the menu is drawn next.
void MenuScreen::_setMenuButtonHint(UIHint hint)
{
    _menuButtonHint = hint;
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
    // selection, left and right activate it. A disabled item is not
    // activated, and an empty menu has none to activate or to move to.
    const ItemStep step = _itemStepOf(action, offsetX, offsetY, true, _selectedMenuItemIndex, _menuItemCount);

    // While an error state stands its message takes the place of the rows:
    // only the menu button acts. A subclass that offers SELECT there, as
    // FileBrowser's retry, handles it before it calls this one.
    if (_hasErrorState() && step.action != ITEM_ACTION_BACK)
    {
        return nullptr;
    }

    switch (step.action)
    {
    case ITEM_ACTION_ACTIVATE:
        ILogger::logDebugF(getLogger(), F("MenuScreen[%s]: actionTaken(): item %d '%s' activated"), _logName(), step.index, _menuItems[step.index]);
        return _getSelectedMenuItemScreen(step.index);

    case ITEM_ACTION_BACK:
        // To the back screen when one is set, otherwise the subclass decides,
        // with ITEM_INDEX_BACK standing for "back"
        return hasBackScreen() ? _handleBackAction(action) : _getSelectedMenuItemScreen(ITEM_INDEX_BACK);

    case ITEM_ACTION_PREVIOUS:
    case ITEM_ACTION_NEXT:
        // A notification that would hide the new selection goes first
        if (_hidesSelection(step.index))
        {
            dismissNotification();
        }

        // Drawn as a step: the rows of the two items where they share a page
        _stepFromIndex = _selectedMenuItemIndex;
        _isDrawingStep = true;
        _setSelectedMenuItemIndex(step.index);
        _isDrawingStep = false;
        break;

    case ITEM_ACTION_NONE:
        break;
    }

    // No new screen - stay on current screen
    return nullptr;
}

// Menu Content Rendering

// Draw the rows of the page that holds the selected item, or a note for a menu without items
void MenuScreen::_drawContent()
{
    if (!isActive())
        return;

    RowLayout layout;
    layout.top = _getContentTop();
    layout.left = _getContentLeft();
    layout.width = _getContentWidth();
    layout.height = _getContentHeight();
    uint8_t itemsPerPage = _getItemsPerPage();

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Start bulk drawing transaction for better performance
    gfx.startWrite();

    // The page that holds the selected item, for the rows this target has
    ListPage page = listPageOf(_selectedMenuItemIndex, _menuItemCount, itemsPerPage);

    // A step that stays on the page this target shows draws only the rows of
    // the item it left and the item it selected; the rest of the page stands
    const bool isStepOnPage = _isDrawingStep && listPageOf(_stepFromIndex, _menuItemCount, itemsPerPage).firstIndex == page.firstIndex;

    layout.isSmall = isSmallDisplay();
    if (layout.isSmall)
    {
        gfx.setTextSize(1);
        layout.rowHeight = ROW_SMALL_HEIGHT;
        layout.textSizeWidth = uiCharWidth(1);
        layout.textSizeHalfHeight = 1;
        layout.leftPadding = 0;
        layout.configGap = 2;
        layout.rightPadding = 1;
    }
    else
    {
        gfx.setTextSize(2);
        layout.rowHeight = ROW_HEIGHT;
        layout.textSizeWidth = uiCharWidth(2);
        layout.textSizeHalfHeight = TEXT_SIZE_2_HALF_HEIGHT;
        layout.leftPadding = 5;
        layout.configGap = 6;
        layout.rightPadding = 5;
    }

    // A menu without items says so in the middle of the area, where an
    // error would stand, in place of rows that stand for nothing; one whose
    // list could not be allocated says that
    if (_menuItemCount == 0)
    {
        _drawContentMessage(uiText(_isListLost ? UI_TEXT_NO_MEMORY : UI_TEXT_NO_ITEMS));
        gfx.endWrite();
        return;
    }

    // Rows are light text on dark, inverted for the selection, on a 1-bit
    // panel, where the row grays would light the pixel as the text does
    layout.isMono = M1Shield.isMonochrome();

    // Render up to itemsPerPage items for current page
    for (uint8_t i = 0; i < itemsPerPage; i++)
    {
        // The rows after the last item are plain rows that stand for no item,
        // so itemIndex means something only while hasItem holds
        bool hasItem = i < page.itemCount;
        uint8_t itemIndex = (uint8_t)(page.firstIndex + i);
        if (isStepOnPage && itemIndex != _stepFromIndex && itemIndex != _selectedMenuItemIndex)
        {
            continue;
        }
        _drawMenuRow(layout, i, itemIndex, hasItem);
    }

    // Check if we should show a simple "..." indicator for more pages. The
    // rows can take more than the area has, where it is lower than a row.
    // The indicator is drawn only where every row of the page was drawn.
    uint16_t usedHeight = itemsPerPage * layout.rowHeight;
    uint16_t remainingHeight = saturatingSubtract(layout.height, usedHeight);

    // Show simple three-dot indicator if there are more pages and we have
    // minimal space; a step on the page leaves it as it stands
    if (!isStepOnPage && remainingHeight >= 5)
    {
        // Position dots below the last menu item with small gap
        uint16_t dotY = layout.top + usedHeight + 1;
        uint16_t centerX = layout.left + (layout.width / 2);

        // Three dots of 3x3 pixels, 8 apart, drawn over in the background
        // color on the last page
        const uint16_t dotColor = M1Shield.convertColor(page.hasMore ? UI_COLOR_PAGE_INDICATOR_FG : UI_COLOR_SCREEN_BG);
        for (uint8_t dot = 0; dot < 3; dot++)
        {
            gfx.fillRect(centerX - 9 + 8 * dot, dotY, 3, 3, dotColor);
        }
    }

    // End bulk drawing transaction
    gfx.endWrite();
}

// Draw a row of the page: its background, and the text of the item it
// stands for
void MenuScreen::_drawMenuRow(const RowLayout &layout, uint8_t row, uint8_t itemIndex, bool hasItem)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();
    int y = layout.top + (row * layout.rowHeight);

    bool isEnabled = !hasItem || _isItemEnabled(itemIndex);
    bool isSelected = hasItem && isEnabled && itemIndex == _selectedMenuItemIndex;

    // Disabled rows are grayed out, the selected row is highlighted and
    // the others alternate between two backgrounds. A row without an item
    // is the background of the area.
    UIColorPair rowColors = uiMenuRowColors(layout.isMono, row % 2 != 0, isSelected, isEnabled);
    if (!hasItem)
    {
        rowColors.background = UI_COLOR_SCREEN_BG;
    }

    // A row is filled down to the end of the area at most: an area lower
    // than one row still shows one
    uint16_t fillHeight = saturatingSubtract(layout.height, (uint16_t)(row * layout.rowHeight));
    if (fillHeight > layout.rowHeight)
    {
        fillHeight = layout.rowHeight;
    }
    gfx.fillRect(layout.left, y, layout.width, fillHeight, M1Shield.convertColor(rowColors.background));
    gfx.setTextColor(M1Shield.convertColor(rowColors.foreground));

    // An item without text leaves its row empty
    if (hasItem && _menuItems[itemIndex] != nullptr)
    {
        _drawMenuRowText(layout, itemIndex, y, isSelected, isEnabled, rowColors.foreground);
    }
}

// Draw the selector, the label and the config value of an item into its row
void MenuScreen::_drawMenuRowText(const RowLayout &layout, uint8_t itemIndex, int y, bool isSelected, bool isEnabled, uint16_t foreground)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Calculate available space for menu text and config value
    // Check FlashString version first, then fall back to regular
    // string. A value in flash is measured and drawn where it lies.
    const __FlashStringHelper *configValueF = _getMenuItemConfigValueF(itemIndex);
    const bool configInFlash = (configValueF != nullptr);
    const char *configValue = configInFlash ? (const char *)configValueF : _getMenuItemConfigValue(itemIndex);

    // The label and the value share the row behind the selector,
    // less a gap: the label keeps its width up to half of that room,
    // and a value that does not fit beside it is cut with "..."
    uint16_t menuTextStartX = layout.left + layout.leftPadding;
    uint16_t selectorWidth = (layout.isSmall ? 1 : 2) * layout.textSizeWidth; // "> " or "  "
    uint16_t menuTextX = menuTextStartX + selectorWidth;
    uint16_t room = saturatingSubtract(layout.width, (uint16_t)((menuTextX - layout.left) + layout.configGap));

    uint16_t configAllowed = 0;
    uint16_t configWidth = 0;
    uint16_t configX = 0;

    if (configValue != nullptr)
    {
        uint16_t configLen = configInFlash ? strlen_P(configValue) : strlen(configValue);
        uint16_t labelWidth = (uint16_t)(strlen(_menuItems[itemIndex]) * layout.textSizeWidth);
        configAllowed = rowValueWidth(room, labelWidth, (uint16_t)(configLen * layout.textSizeWidth));
        TextFit configFit = textFit(configLen, configAllowed, layout.textSizeWidth);
        configWidth = (uint16_t)((configFit.length + configFit.dots) * layout.textSizeWidth);
        configX = layout.left + layout.width - configWidth - layout.rightPadding;
    }

    uint16_t availableWidth = saturatingSubtract(room, configWidth); // gap between text and config

    // Draw selection indicator
    gfx.setCursor(menuTextStartX, y + layout.textSizeHalfHeight);
    gfx.print(uiMenuSelector(layout.isMono, isSelected, isEnabled));
    if (!layout.isSmall)
    {
        gfx.print(' ');
    }

    // Draw the menu item text behind it, truncated if it would
    // collide with the config value or run past the row. That is so
    // whether or not a config value is present.
    _drawTruncatedText(_menuItems[itemIndex], menuTextX, y + layout.textSizeHalfHeight, availableWidth, layout.textSizeWidth, false);

    // Draw configuration value if available (right-aligned), in the
    // colors of the label on a selected or a disabled row and dimmed
    // on the others, as on a button
    if (configValue != nullptr)
    {
        gfx.setTextColor(M1Shield.convertColor((isSelected || !isEnabled) ? foreground : UI_COLOR_BUTTON_CONFIG_FG));
        if (configInFlash)
        {
            _drawTruncatedTextF(configValueF, configX, y + layout.textSizeHalfHeight, configAllowed, layout.textSizeWidth, false);
        }
        else
        {
            _drawTruncatedText(configValue, configX, y + layout.textSizeHalfHeight, configAllowed, layout.textSizeWidth, false);
        }
    }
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

// The same for nullptr: no array, so the menu is emptied
void MenuScreen::setMenuItems(decltype(nullptr), uint8_t menuItemCount)
{
    _storeMenuItems(nullptr, menuItemCount, false);
}

// Whether a text of an array points into one of the blocks of a list of
// items: at its start, within it or at its end
static bool pointsIntoItems(const char *const *texts, uint8_t count, char *const *items, uint8_t itemCount)
{
    for (uint8_t i = 0; i < count; i++)
    {
        for (uint8_t j = 0; j < itemCount; j++)
        {
            const char *item = items[j];
            if (item != nullptr && texts[i] >= item && texts[i] <= item + strlen(item))
            {
                return true;
            }
        }
    }
    return false;
}

// Replace the menu items with copies of the strings of an array, which holds
// const char *, or const __FlashStringHelper * when inFlash is set
void MenuScreen::_storeMenuItems(const void *menuItems, uint8_t menuItemCount, bool inFlash, uint8_t selected)
{
    // Free any existing menu items first, so that the two lists are never in
    // memory together, unless a new text points into one of them, as the
    // results of _getMenuItem() do: then they are freed once the new ones are
    // copied. The menu is drawn once, when the new items are in place.
    if (inFlash || menuItems == nullptr || !pointsIntoItems((const char *const *)menuItems, menuItemCount, _menuItems, _menuItemCount))
    {
        _freeMenuItems();
    }
    _isListLost = false;

    if (menuItems == nullptr || menuItemCount == 0)
    {
        refreshMenu();
        return; // Just clear and exit
    }

    // Allocate array of string pointers
    char **items = (char **)malloc(menuItemCount * sizeof(char *));
    if (items == nullptr)
    {
        _freeMenuItems();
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
        if (!copyStringAt(menuItems, i, inFlash, true, items[i]))
        {
            failed++;
        }
    }
    if (failed > 0)
    {
        _logAllocFailure(F("MenuScreen[%s]: setMenuItems(): cannot allocate %d of the items; their rows stay empty"), failed);
    }

    // Items a new text pointed into are freed now that the copies are made
    _freeMenuItems();
    _menuItems = items;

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

    // A String without text leaves its row empty, as nullptr does, and the
    // call says so once, while the stack has room for the line
    bool withoutText = false;
    for (uint8_t i = 0; i < menuItemCount; i++)
    {
        items[i] = menuItems[i].c_str();
        withoutText = withoutText || items[i] == nullptr;
    }
    if (withoutText && ILogger::isSet(getLogger()))
    {
        _logAllocFailure(F("MenuScreen[%s]: setMenuItems(): a String argument has no text, as when it found no memory"));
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

// The same for an array of flash strings, copied straight from flash
void MenuScreen::_setMenuItems(const __FlashStringHelper *const *menuItems, uint8_t menuItemCount, uint8_t selected)
{
    _storeMenuItems(menuItems, menuItemCount, true, selected);
}

// The same for nullptr: no array, so the menu is emptied
void MenuScreen::_setMenuItems(decltype(nullptr), uint8_t menuItemCount, uint8_t selected)
{
    _storeMenuItems(nullptr, menuItemCount, false, selected);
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
    // A count above 0 comes only with the array it counts
    return (index < _menuItemCount) ? _menuItems[index] : nullptr;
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
    freeStringList(_menuItems, _menuItemCount);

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

#endif // __has_include(<Adafruit_GFX.h>)
