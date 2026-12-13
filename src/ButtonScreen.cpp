/*
 * ButtonScreen.cpp - Button screen with footer-based horizontal navigation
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

#include "ButtonScreen.h"
#include "M1Shield.h"
#include "utils.h"
#include <Adafruit_GFX.h>

// Horizontal Button Layout Constants
constexpr uint16_t BUTTON_FOOTER_HEIGHT = 26;       // Height of expanded footer for horizontal buttons (a row of size-2 text and a row of size-1 text)
constexpr uint16_t BUTTON_SMALL_FOOTER_HEIGHT = 20; // Height of expanded footer for small displays
constexpr uint16_t BUTTON_MIN_WIDTH = 100;          // Minimum width of button items to calculate number of buttons
constexpr uint8_t EDGE_MARK_SIZE = 6;               // Width of the mark at an end of the bar that buttons lie beyond; its height is twice that less one
constexpr uint8_t EDGE_MARK_SMALL_SIZE = 4;         // Width of that mark on small displays

// Draw the mark that says buttons lie beyond an end of the bar: a filled
// triangle whose tip is one pixel at the edge and points out of the bar, two
// pixels higher in each column behind it
static void drawEdgeMark(Adafruit_GFX &gfx, uint16_t tipX, bool atRightEdge, uint16_t centerY, uint8_t size, uint16_t color)
{
    for (uint8_t i = 0; i < size; i++)
    {
        gfx.drawFastVLine(atRightEdge ? tipX - i : tipX + i, centerY - i, 2 * i + 1, color);
    }
}

// Constructor
ButtonScreen::ButtonScreen() : ContentScreen(),
                               _selectedButtonItemIndex(0),
                               _viewStartIndex(0)
{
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
    _viewStartIndex = _getButtonWindow(_getMaxVisibleItems()).firstIndex;
}

// The buttons a bar of that many cells shows: a window that holds the
// selected one and, where the buttons after it cannot be selected, shows
// them as well
ListWindow ButtonScreen::_getButtonWindow(uint8_t maxVisible) const
{
    const uint8_t buttonItemCount = _getButtonItemCount();
    uint8_t lastSelectable = (uint8_t)(buttonItemCount - 1u);
    _findEnabledItem(lastSelectable, false, buttonItemCount);
    return buttonWindowOf(_viewStartIndex, _selectedButtonItemIndex, buttonItemCount, maxVisible, lastSelectable);
}

// Set the currently selected button item by index
//
// As in MenuScreen, an index past the end stands for the last button and a
// disabled button for the next enabled one. With no button that can be
// selected nothing changes. On an open screen the buttons are drawn once.
void ButtonScreen::_setSelectedButtonItemIndex(uint8_t index)
{
    if (!_findEnabledItem(index, true, _getButtonItemCount()))
    {
        return;
    }

    _selectedButtonItemIndex = index;
    _adjustViewWindow();

    ILogger::logDebugF(getLogger(), F("ButtonScreen[%s]: _setSelectedButtonItemIndex(): item %d selected; the view starts at item %d"), _logName(), _selectedButtonItemIndex, _viewStartIndex);

    if (isActive())
    {
        _showSelection();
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

    // The buttons follow each other from left to right: left and right move
    // the selection, up and down activate it. A disabled button is not
    // activated, and without buttons there is none to activate or to move to.
    const ItemStep step = _itemStepOf(action, offsetX, offsetY, false, _selectedButtonItemIndex, _getButtonItemCount());

    switch (step.action)
    {
    case ITEM_ACTION_ACTIVATE:
    {
        // With its label, as a menu logs its item; empty for a button without one
        const char *label = _getButtonItem(step.index);
        ILogger::logDebugF(getLogger(), F("ButtonScreen[%s]: actionTaken(): item %d '%s' activated"), _logName(), step.index, (label != nullptr) ? label : "");
        return _getSelectedButtonItemScreen(step.index);
    }

    case ITEM_ACTION_BACK:
        // To the back screen when one is set, otherwise the subclass decides,
        // with ITEM_INDEX_BACK standing for "back"
        return hasBackScreen() ? _handleBackAction(action) : _getSelectedButtonItemScreen(ITEM_INDEX_BACK);

    case ITEM_ACTION_PREVIOUS:
    case ITEM_ACTION_NEXT:
        _setSelectedButtonItemIndex(step.index);
        break;

    case ITEM_ACTION_NONE:
        break;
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
    BarLayout bar;
    bar.footerHeight = _getFooterHeight();
    bar.footerY = _getFooterTop();

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // The buttons this target has room for, from a window that holds the
    // selected one. A target that fits as many as the primary shows the
    // window the primary has.
    bar.maxVisible = _getMaxVisibleItems();
    ListWindow window = _getButtonWindow(bar.maxVisible);
    uint8_t itemsToShow = window.itemCount;

    // Calculate item width (equal distribution)
    bar.itemWidth = screenWidth / bar.maxVisible;

    // Each button fills its own cell, so only the part of the bar that no
    // cell covers is cleared here, the whole bar where there is no button.
    // The whole bar painted first would blank every button for a moment on
    // a panel that shows what is drawn at once.
    const uint16_t covered = itemsToShow * bar.itemWidth;
    gfx.fillRect(covered, bar.footerY, screenWidth - covered, bar.footerHeight, M1Shield.convertColor(UI_COLOR_BUTTON_BG));

    if (itemsToShow == 0)
        return;

    bar.isSmall = isSmallDisplay();
    bar.textSize = bar.isSmall ? 1 : 2;
    bar.textHeight = uiCharHeight(bar.textSize);
    bar.markSize = bar.isSmall ? EDGE_MARK_SMALL_SIZE : EDGE_MARK_SIZE;

    // Buttons are light text on dark, inverted for the selection, on a 1-bit
    // panel, where the disabled gray would light the pixel as its text does
    bar.isMono = M1Shield.isMonochrome();

    gfx.setTextSize(bar.textSize);

    // Draw each visible button item
    for (uint8_t i = 0; i < itemsToShow; i++)
    {
        _drawButtonItem(bar, window, i);
    }
}

// Draw the button in a cell of the bar
void ButtonScreen::_drawButtonItem(const BarLayout &bar, const ListWindow &window, uint8_t slot)
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    uint8_t itemIndex = window.firstIndex + slot;
    uint16_t itemX = slot * bar.itemWidth;
    bool isSelected = (itemIndex == _selectedButtonItemIndex);
    bool isEnabled = _isButtonItemEnabled(itemIndex);

    // Choose colors based on state
    UIColorPair buttonColors = uiButtonColors(bar.isMono, isSelected, isEnabled);

    // Draw item background
    gfx.fillRect(itemX, bar.footerY, bar.itemWidth, bar.footerHeight, M1Shield.convertColor(buttonColors.background));

    // The text of an item keeps 2 pixels clear of either edge. Where
    // buttons lie beyond the window, the item at that end of the bar
    // carries a mark at its outer edge, in the color of its text, and its
    // text keeps clear of the mark as well.
    uint16_t textX = itemX + 2;
    uint16_t textWidth = bar.itemWidth - 4;
    if (slot == 0 && window.hasBefore)
    {
        drawEdgeMark(gfx, itemX, false, bar.footerY + bar.footerHeight / 2, bar.markSize, M1Shield.convertColor(buttonColors.foreground));
        textX += bar.markSize;
        textWidth = saturatingSubtract(textWidth, bar.markSize);
    }
    if (slot == window.itemCount - 1 && window.hasAfter)
    {
        drawEdgeMark(gfx, itemX + bar.itemWidth - 1, true, bar.footerY + bar.footerHeight / 2, bar.markSize, M1Shield.convertColor(buttonColors.foreground));
        textWidth = saturatingSubtract(textWidth, bar.markSize);
    }

    // Draw button item text (first row)
    const char *buttonItemText = _getButtonItem(itemIndex);
    if (buttonItemText != nullptr)
    {
        gfx.setTextColor(M1Shield.convertColor(buttonColors.foreground));

        // Centered in that width and truncated to it, with a minimal
        // margin from the top
        _drawCenteredText(buttonItemText, textX, bar.footerY + 1, textWidth, uiCharWidth(bar.textSize));
    }

    _drawButtonValue(bar, itemIndex, textX, textWidth, isSelected, isEnabled);

    // Draw border between items (except last one)
    if (slot < window.itemCount - 1 && !bar.isSmall)
    {
        uint16_t borderX = itemX + bar.itemWidth - 1;
        gfx.drawFastVLine(borderX, bar.footerY, bar.footerHeight, M1Shield.convertColor(UI_COLOR_BUTTON_DIVIDER));
    }
}

// Draw the second row of a button, below its label
void ButtonScreen::_drawButtonValue(const BarLayout &bar, uint8_t itemIndex, uint16_t textX, uint16_t textWidth, bool isSelected, bool isEnabled)
{
    // Draw config value (second row): one in flash is measured and drawn
    // where it lies
    const __FlashStringHelper *configValueF = _getButtonItemConfigValueF(itemIndex);
    const bool configInFlash = (configValueF != nullptr);
    const char *configValue = configInFlash ? (const char *)configValueF : _getButtonItemConfigValue(itemIndex);

    // A bar with room for one button shows which of the buttons it is,
    // as "n/N", in the second row of a button that has no config value
    // and where that fits whole
    char position[LIST_POSITION_SIZE];
    if (configValue == nullptr && bar.maxVisible == 1)
    {
        uint8_t length = formatListPosition(itemIndex, _getButtonItemCount(), bar.maxVisible, position);
        if (length > 0 && (uint16_t)(length * UI_CHAR_WIDTH) <= textWidth)
        {
            configValue = position;
        }
    }

    if (configValue == nullptr)
        return;

    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Set text size to 1 for config values (second row)
    gfx.setTextSize(1);
    gfx.setTextColor(M1Shield.convertColor(uiButtonValueColor(bar.isMono, isSelected, isEnabled)));

    // Centered and truncated as the label is, at the width of
    // size-1 text and with a minimal gap between the rows
    if (configInFlash)
    {
        _drawTruncatedTextF(configValueF, textX, bar.footerY + bar.textHeight + 1, textWidth, UI_CHAR_WIDTH, true);
    }
    else
    {
        _drawCenteredText(configValue, textX, bar.footerY + bar.textHeight + 1, textWidth, UI_CHAR_WIDTH);
    }

    // Reset text size back to original for next iteration
    gfx.setTextSize(bar.textSize);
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

#endif // __has_include(<Adafruit_GFX.h>)
