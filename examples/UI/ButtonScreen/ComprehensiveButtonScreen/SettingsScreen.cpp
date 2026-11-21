#include "SettingsScreen.h"
#include "GlobalSettings.h"

SettingsScreen::SettingsScreen(int type) : ConsoleScreen(), _settingType(type)
{
    const char *titles[] = {"Audio", "Brightness", "Volume", "WiFi", "Contrast", "Debug"};
    if (type >= 0 && type < 6)
    {
        setTitle(titles[type]);
    }
}

void SettingsScreen::_executeOnce()
{
    cls();

    switch (_settingType)
    {
    case 0: // Audio
        println(F("Audio Settings"));
        println();
        print(F("Status: "));
        println(buttonDemoSettings.audioEnabled ? F("ENABLED") : F("DISABLED"));
        println();
        println(F("UP/DOWN: Toggle"));
        break;

    case 1: // Brightness
        println(F("Brightness Control"));
        println();
        print(F("Level: "));
        print(buttonDemoSettings.brightness);
        println(F("%"));
        println();
        println(F("LEFT/RIGHT: Adjust"));
        break;

    case 2: // Volume
        println(F("Volume Control"));
        println();
        if (!buttonDemoSettings.audioEnabled)
        {
            println(F("Audio is disabled!"));
        }
        else
        {
            print(F("Level: "));
            print(buttonDemoSettings.volume);
            println(F("%"));
            println();
            println(F("LEFT/RIGHT: Adjust"));
        }
        break;

    case 3: // WiFi
        println(F("Network Settings"));
        println();
        print(F("WiFi: "));
        println(buttonDemoSettings.wifiEnabled ? F("CONNECTED") : F("DISABLED"));
        println();
        println(F("UP/DOWN: Toggle"));
        break;

    case 4: // Contrast
        println(F("Display Contrast"));
        println();
        print(F("Level: "));
        print(buttonDemoSettings.contrast);
        println(F("%"));
        println();
        println(F("LEFT/RIGHT: Adjust"));
        break;

    case 5: // Debug
        println(F("Debug Mode"));
        println();
        print(F("Status: "));
        println(buttonDemoSettings.debugMode ? F("ACTIVE") : F("INACTIVE"));
        println();
        println(F("UP/DOWN: Toggle"));
        break;
    }

    println();
    println(F("MENU: Return"));
}

Screen *SettingsScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    bool needsRefresh = false;

    switch (_settingType)
    {
    case 0: // Audio toggle
        if (action & (BUTTON_UP | BUTTON_DOWN))
        {
            buttonDemoSettings.audioEnabled = !buttonDemoSettings.audioEnabled;
            needsRefresh = true;
        }
        break;

    case 1: // Brightness adjustment
        needsRefresh = nudgePercent(buttonDemoSettings.brightness, action);
        break;

    case 2: // Volume adjustment
        if (buttonDemoSettings.audioEnabled)
        {
            needsRefresh = nudgePercent(buttonDemoSettings.volume, action);
        }
        break;

    case 3: // WiFi toggle
        if (action & (BUTTON_UP | BUTTON_DOWN))
        {
            buttonDemoSettings.wifiEnabled = !buttonDemoSettings.wifiEnabled;
            needsRefresh = true;
        }
        break;

    case 4: // Contrast adjustment
        needsRefresh = nudgePercent(buttonDemoSettings.contrast, action);
        break;

    case 5: // Debug toggle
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
