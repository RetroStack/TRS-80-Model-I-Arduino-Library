/*
 * SettingsButtonScreen.cpp - The Advanced Settings button bar of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SettingsButtonScreen.h"
#include "ComprehensiveButtonScreen.h"
#include "GlobalSettings.h"
#include <M1Shield.h>
#include <new>

SettingsButtonScreen::SettingsButtonScreen() : ButtonScreen()
{
    setTitleF(F("Advanced Settings"));
    _lastUpdate = 0;
    _animationFrame = 0;

    const __FlashStringHelper *buttonItems[] = {
        F("Audio"), F("Bright"), F("Volume"), F("Network"), F("View"), F("Debug")};
    setButtonItemsF(buttonItems, 6);
}

void SettingsButtonScreen::_drawContent()
{
    auto &gfx = M1Shield.getGFX();

    uint16_t contentY = _getContentTop();

    // Nothing is cleared here. A full draw has the screen cleared by the
    // library first; a step of the selection draws the content again on its
    // own, over what it showed before, where clearing the area would make it
    // flash. The texts that stay are drawn over themselves, and the name of
    // the selected button over the old one (see below).
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);

    // Draw the title and the selection at the top and the controls at the
    // bottom. A small display can have as few as 32 rows of content, which
    // hold four lines 8 rows apart.
    const bool small = isSmallDisplay();
    const uint8_t rowHeight = small ? 8 : 15;
    int16_t y = contentY + (small ? 0 : 8);

    // The controls of the bar on the last line of the content area, right
    // above the bar; on a small display, which is too narrow for that line,
    // on the last two
    const int16_t hintX = small ? _getContentLeft() : 10;
    const int16_t bottom = contentY + _getContentHeight();
    if (small)
    {
        gfx.setCursor(hintX, bottom - 16);
        gfx.print(F("[<>] Move [S] Select"));
        gfx.setCursor(hintX, bottom - 8);
        gfx.print(F("[M] Back"));
    }
    else
    {
        gfx.setCursor(hintX, bottom - 10);
        gfx.print(F("[<>] Move [S] Select [M] Back"));
    }

    gfx.setCursor(10, y);
    gfx.print(F("Configuration Panel"));
    y += rowHeight;

    // Show current selection info. The name stands over the old one, with
    // the background color and in a field as wide as the longest, "Network".
    gfx.setCursor(10, y);
    gfx.print(F("Selected: "));
    gfx.setTextColor(M1Shield.convertColor(0xFFFF), M1Shield.convertColor(UI_COLOR_SCREEN_BG));
    uint8_t selectedIndex = _getSelectedButtonItemIndex();
    const char *buttonItem = _getButtonItem(selectedIndex);
    size_t printed = buttonItem ? gfx.print(buttonItem) : 0;
    for (; printed < 7; printed++)
    {
        gfx.print(' ');
    }
}

Screen *SettingsButtonScreen::_getSelectedButtonItemScreen(int index)
{
    if (index == ITEM_INDEX_BACK)
    {
        // MENU on a screen without a back screen: back to the main screen
        return new (std::nothrow) ComprehensiveButtonScreen();
    }

    // Handle toggling/cycling values directly instead of navigating to other screens
    switch (index)
    {
    case 0: // Audio - toggle on/off
        buttonDemoSettings.audioEnabled = !buttonDemoSettings.audioEnabled;
        refreshButtons(); // Update display to show new value
        break;

    case 1: // Brightness - cycle through values
        cyclePercent(buttonDemoSettings.brightness);
        refreshButtons();
        break;

    case 2: // Volume - enabled only while audio is on
        cyclePercent(buttonDemoSettings.volume);
        refreshButtons();
        break;

    case 3: // Network - toggle WiFi
        buttonDemoSettings.wifiEnabled = !buttonDemoSettings.wifiEnabled;
        refreshButtons();
        break;

    case 4: // View (Contrast) - cycle through values
        cyclePercent(buttonDemoSettings.contrast);
        refreshButtons();
        break;

    case 5: // Debug - toggle debug mode
        buttonDemoSettings.debugMode = !buttonDemoSettings.debugMode;
        refreshButtons();
        break;
    }

    return nullptr; // Stay on current screen after toggling
}

const char *SettingsButtonScreen::_getButtonItemConfigValue(uint8_t index)
{
    switch (index)
    {
    case 0: // Audio
        strcpy_P(_configBuffer, (PGM_P)onOffText(buttonDemoSettings.audioEnabled));
        break;

    case 1: // Brightness
        formatPercent(_configBuffer, sizeof(_configBuffer), buttonDemoSettings.brightness);
        break;

    case 2: // Volume
        if (buttonDemoSettings.audioEnabled)
        {
            formatPercent(_configBuffer, sizeof(_configBuffer), buttonDemoSettings.volume);
        }
        else
        {
            strcpy_P(_configBuffer, PSTR("N/A"));
        }
        break;

    case 3: // Network
        strcpy_P(_configBuffer, (PGM_P)onOffText(buttonDemoSettings.wifiEnabled));
        break;

    case 4: // View (Contrast)
        formatPercent(_configBuffer, sizeof(_configBuffer), buttonDemoSettings.contrast);
        break;

    case 5: // Debug - animated status
        if (buttonDemoSettings.debugMode)
        {
            const __FlashStringHelper *frames[] = {F("ACT."), F("ACT-"), F("ACT\\"), F("ACT|")};
            strcpy_P(_configBuffer, (PGM_P)frames[_animationFrame % 4]);
        }
        else
        {
            strcpy_P(_configBuffer, (PGM_P)onOffText(false));
        }
        break;

    default:
        return nullptr;
    }

    return _configBuffer;
}

// Dynamic enable/disable based on current state
bool SettingsButtonScreen::_isButtonItemEnabled(uint8_t index) const
{
    switch (index)
    {
    case 2: // Volume - only enabled if audio is on
        return buttonDemoSettings.audioEnabled;

    default:
        return true;
    }
}

Screen *SettingsButtonScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    const uint8_t selectedBefore = _getSelectedButtonItemIndex();

    Screen *nextScreen = ButtonScreen::actionTaken(action, offsetX, offsetY);

    // ButtonScreen redraws its buttons only. The content names the selected
    // button, so it is drawn again when the selection has moved.
    if (nextScreen == nullptr && _getSelectedButtonItemIndex() != selectedBefore)
    {
        _refreshContent();
    }

    return nextScreen;
}

void SettingsButtonScreen::loop()
{
    ButtonScreen::loop();

    // The Debug value is animated while debug mode is on, and only then is
    // the bar drawn again: twice a second, one frame after the other. A bar
    // that does not change is not drawn again.
    unsigned long now = millis();
    if (buttonDemoSettings.debugMode && now - _lastUpdate >= 500)
    {
        _lastUpdate = now;

        // The four frames of the Debug value, then from the start again
        _animationFrame = (_animationFrame + 1) % 4;

        refreshButtons();
    }
}
