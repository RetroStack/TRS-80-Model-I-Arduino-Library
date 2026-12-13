/*
 * SettingsScreen.cpp - The console that shows and toggles one setting of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SettingsScreen.h"
#include "GlobalSettings.h"

SettingsScreen::SettingsScreen(SettingType type) : ConsoleScreen(), _settingType(type)
{
    switch (type)
    {
    case SETTING_AUDIO:
        setTitleF(F("Audio"));
        break;

    case SETTING_DEBUG:
        setTitleF(F("Debug"));
        break;
    }
}

// Four lines, which fit the page of five lines a 128x64 display has: a page
// that is full waits, and would hold up every toggle
void SettingsScreen::_executeOnce()
{
    cls();

    switch (_settingType)
    {
    case SETTING_AUDIO:
        println(F("Audio Settings"));
        print(F("Status: "));
        println(onOffText(buttonDemoSettings.audioEnabled));
        break;

    case SETTING_DEBUG:
        println(F("Debug Mode"));
        print(F("Status: "));
        println(onOffText(buttonDemoSettings.debugMode));
        break;
    }

    println(F("[^v] Toggle"));
    println(F("[M] Back"));
}

Screen *SettingsScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    bool needsRefresh = false;

    switch (_settingType)
    {
    case SETTING_AUDIO: // Audio toggle
        if (action & (BUTTON_UP | BUTTON_DOWN))
        {
            buttonDemoSettings.audioEnabled = !buttonDemoSettings.audioEnabled;
            needsRefresh = true;
        }
        break;

    case SETTING_DEBUG: // Debug toggle
        if (action & (BUTTON_UP | BUTTON_DOWN))
        {
            buttonDemoSettings.debugMode = !buttonDemoSettings.debugMode;
            needsRefresh = true;
        }
        break;
    }

    if (needsRefresh)
    {
        _executeOnce(); // Refresh display
        return nullptr; // Stay on this screen
    }

    // The menu button goes to the back screen that whoever opens this screen
    // has set; the parent sees to that
    return ConsoleScreen::actionTaken(action, offsetX, offsetY);
}
