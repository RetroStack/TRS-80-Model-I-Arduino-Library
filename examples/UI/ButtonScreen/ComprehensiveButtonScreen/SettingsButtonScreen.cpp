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
    uint16_t contentHeight = _getContentHeight();

    // The content is also drawn again on its own, over what it showed before
    gfx.fillRect(_getContentLeft(), contentY, _getContentWidth(), contentHeight, M1Shield.convertColor(0x0000));

    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);

    // Draw animated title and instructions. A small display can have as few
    // as 32 rows of content, which hold the three lines 10 rows apart.
    const bool small = isSmallDisplay();
    const uint8_t rowHeight = small ? 10 : 15;
    int16_t y = contentY + (small ? 1 : 8);

    // Add some animation to show the advanced features: the controls of this
    // screen, one after the other
    const __FlashStringHelper *tips[] = {
        F("[<>] Move"),
        F("[S] Select"),
        F("[M] Back")};

    uint8_t tipIndex = _animationFrame / 60; // Change tip every 60 frames

    gfx.setCursor(10, y);
    gfx.print(F("Configuration Panel"));
    y += rowHeight;

    gfx.setCursor(10, y);
    gfx.print(F("Tip: "));
    gfx.print(tips[tipIndex]);
    y += rowHeight;

    // Show current selection info
    gfx.setCursor(10, y);
    gfx.print(F("Selected: "));
    uint8_t selectedIndex = _getSelectedButtonItemIndex();
    const char *buttonItem = _getButtonItem(selectedIndex);
    if (buttonItem)
    {
        gfx.print(buttonItem);
    }
}

Screen *SettingsButtonScreen::_getSelectedButtonItemScreen(int index)
{
    if (index == -1)
    {
        // Exit was requested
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

    case 2: // Volume - adjust if audio is enabled
        if (buttonDemoSettings.audioEnabled)
        {
            cyclePercent(buttonDemoSettings.volume);
            refreshButtons();
        }
        break;

    case 3: // Network - toggle WiFi
        buttonDemoSettings.wifiEnabled = !buttonDemoSettings.wifiEnabled;
        refreshButtons();
        break;

    case 4: // View (Contrast) - cycle if brightness allows
        if (buttonDemoSettings.brightness > 10)
        {
            cyclePercent(buttonDemoSettings.contrast);
            refreshButtons();
        }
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
    static char buffer[16]; // Static buffer for return values

    switch (index)
    {
    case 0: // Audio
        strcpy_P(buffer, (PGM_P)onOffText(buttonDemoSettings.audioEnabled));
        break;

    case 1: // Brightness
        formatPercent(buffer, sizeof(buffer), buttonDemoSettings.brightness);
        break;

    case 2: // Volume
        if (buttonDemoSettings.audioEnabled)
        {
            formatPercent(buffer, sizeof(buffer), buttonDemoSettings.volume);
        }
        else
        {
            strcpy_P(buffer, PSTR("N/A"));
        }
        break;

    case 3: // Network
        strcpy_P(buffer, (PGM_P)onOffText(buttonDemoSettings.wifiEnabled));
        break;

    case 4: // View (Contrast)
        formatPercent(buffer, sizeof(buffer), buttonDemoSettings.contrast);
        break;

    case 5: // Debug - animated status
        if (buttonDemoSettings.debugMode)
        {
            const __FlashStringHelper *frames[] = {F("ACT."), F("ACT-"), F("ACT\\"), F("ACT|")};
            strcpy_P(buffer, (PGM_P)frames[_animationFrame % 4]);
        }
        else
        {
            strcpy_P(buffer, (PGM_P)onOffText(false));
        }
        break;

    default:
        return nullptr;
    }

    return buffer;
}

// Dynamic enable/disable based on current state
bool SettingsButtonScreen::_isButtonItemEnabled(uint8_t index) const
{
    switch (index)
    {
    case 2: // Volume - only enabled if audio is on
        return buttonDemoSettings.audioEnabled;

    case 4: // View options - disabled if brightness too low
        return buttonDemoSettings.brightness > 10;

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

    // Update animation and refresh menu periodically
    unsigned long now = millis();
    if (now - _lastUpdate >= 500)
    {
        _lastUpdate = now;

        // Three tips of 60 frames each, then from the start again
        const uint8_t tipBefore = _animationFrame / 60;
        _animationFrame = (_animationFrame + 1) % 180;

        // Redraw the buttons to update animated config values
        refreshButtons();

        // The content shows the tip, so it is drawn again when the tip changes
        if (_animationFrame / 60 != tipBefore)
        {
            _refreshContent();
        }
    }
}
