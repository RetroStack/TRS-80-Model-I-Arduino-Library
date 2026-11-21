#include "InfoScreen.h"
#include "ComprehensiveButtonScreen.h"
#include "GlobalSettings.h"
#include <new>

InfoScreen::InfoScreen() : ConsoleScreen()
{
    setTitleF(F("System Information"));
}

void InfoScreen::_executeOnce()
{
    cls();
    println(F("TRS-80 Model I Library"));
    println(F("ButtonScreen Demo"));
    println();
    println(F("Current Settings:"));
    print(F("Audio: "));
    println(buttonDemoSettings.audioEnabled ? F("ON") : F("OFF"));
    print(F("Brightness: "));
    print(buttonDemoSettings.brightness);
    println(F("%"));
    print(F("Volume: "));
    print(buttonDemoSettings.volume);
    println(F("%"));
    print(F("WiFi: "));
    println(buttonDemoSettings.wifiEnabled ? F("ON") : F("OFF"));
    print(F("Contrast: "));
    print(buttonDemoSettings.contrast);
    println(F("%"));
    print(F("Debug: "));
    println(buttonDemoSettings.debugMode ? F("ON") : F("OFF"));
    println();
    println(F("MENU: Return"));
}

Screen *InfoScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (action & BUTTON_MENU)
    {
        return new (std::nothrow) ComprehensiveButtonScreen(); // Back to the main screen
    }
    return ConsoleScreen::actionTaken(action, offsetX, offsetY);
}
