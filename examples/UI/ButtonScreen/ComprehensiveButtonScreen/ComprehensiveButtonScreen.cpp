#include "ComprehensiveButtonScreen.h"
#include "GlobalSettings.h"
#include "SettingsScreen.h"
#include "SettingsButtonScreen.h"
#include "InfoScreen.h"
#include "AboutScreen.h"
#include <M1Shield.h>
#include <new>

// Where the menu button leads from the About screen and from the detail
// screen of a setting: a fresh main screen
static Screen *backToMainScreen(void *)
{
    return new (std::nothrow) ComprehensiveButtonScreen();
}

// The detail screen of one setting, by its number in SettingsScreen. The menu
// button on it comes back to the main screen, which then shows the new value.
static Screen *openSetting(int type)
{
    SettingsScreen *settingsScreen = new (std::nothrow) SettingsScreen(type);
    if (settingsScreen != nullptr)
    {
        settingsScreen->setBackScreen(backToMainScreen);
    }
    return settingsScreen;
}

ComprehensiveButtonScreen::ComprehensiveButtonScreen() : ButtonScreen()
{
    setTitleF(F("Comprehensive Demo"));

    const __FlashStringHelper *buttonItems[] = {
        F("Settings"), F("Info"), F("About"), F("Test"), F("Audio"), F("Debug")};
    setButtonItemsF(buttonItems, 6);
}

void ComprehensiveButtonScreen::_drawContent()
{
    auto &gfx = M1Shield.getGFX();

    uint16_t contentY = _getContentTop();

    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);

    // Show current system status in content area. A small display can have
    // as few as 32 rows of content: it gets the four values only, one line of
    // text right below the other.
    const bool small = isSmallDisplay();
    const uint8_t rowHeight = small ? 8 : 10;
    int16_t y = contentY + (small ? 0 : 8);

    if (!small)
    {
        gfx.setCursor(10, y);
        gfx.print(F("System Status:"));
        y += 12;
    }

    gfx.setCursor(15, y);
    gfx.print(F("Audio: "));
    gfx.print(onOffText(buttonDemoSettings.audioEnabled));
    y += rowHeight;

    gfx.setCursor(15, y);
    gfx.print(F("WiFi: "));
    gfx.print(onOffText(buttonDemoSettings.wifiEnabled));
    y += rowHeight;

    gfx.setCursor(15, y);
    gfx.print(F("Debug: "));
    gfx.print(onOffText(buttonDemoSettings.debugMode));
    y += rowHeight;

    gfx.setCursor(15, y);
    gfx.print(F("Volume: "));
    gfx.print(buttonDemoSettings.volume);
    gfx.print(F("%"));
}

Screen *ComprehensiveButtonScreen::_getSelectedButtonItemScreen(int index)
{
    switch (index)
    {
    case 0: // Settings
        return new (std::nothrow) SettingsButtonScreen();
    case 1: // Info
        return new (std::nothrow) InfoScreen();
    case 2: // About
    {
        // Create a simple about screen that shows some info
        AboutScreen *aboutScreen = new (std::nothrow) AboutScreen();
        if (aboutScreen != nullptr)
        {
            // The menu button on it comes back to this screen
            aboutScreen->setBackScreen(backToMainScreen);
        }
        return aboutScreen;
    }
    case 3: // Test - disabled, so stay on current screen
        return nullptr;
    case 4: // Audio - disabled while audio is off
        return openSetting(0); // The audio setting of SettingsScreen
    case 5: // Debug
        return openSetting(5); // Its debug setting
    default:
        return nullptr;
    }
}

// The buttons ask for a flash string first: that is the place for a value
// that is one of a few fixed words. A button this answers nullptr for is
// asked again below, for a string in SRAM.
const __FlashStringHelper *ComprehensiveButtonScreen::_getButtonItemConfigValueF(uint8_t index)
{
    switch (index)
    {
    case 0:
        return F("MANAGE");
    case 1:
        return F("VIEW");
    case 2:
        return F("SHOW");
    case 3:
        return F("N/A"); // Disabled item
    case 4:
        // The volume is a number while audio is on: see below
        return buttonDemoSettings.audioEnabled ? nullptr : onOffText(false);
    case 5:
        // Show debug status
        return onOffText(buttonDemoSettings.debugMode);
    default:
        return nullptr;
    }
}

// A value that is put together at run time goes into a buffer
const char *ComprehensiveButtonScreen::_getButtonItemConfigValue(uint8_t index)
{
    static char buffer[16]; // Static buffer for dynamic values

    if (index == 4 && buttonDemoSettings.audioEnabled)
    {
        formatPercent(buffer, sizeof(buffer), buttonDemoSettings.volume);
        return buffer;
    }
    return nullptr;
}

// Demonstrate dynamic enable/disable functionality
bool ComprehensiveButtonScreen::_isButtonItemEnabled(uint8_t index) const
{
    switch (index)
    {
    case 3: // Test item - always disabled for demo
        return false;
    case 4: // Audio item - only enabled if audio is on
        return buttonDemoSettings.audioEnabled;
    default:
        return true;
    }
}
