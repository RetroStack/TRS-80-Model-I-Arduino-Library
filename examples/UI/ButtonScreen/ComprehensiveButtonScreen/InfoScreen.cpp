/*
 * InfoScreen.cpp - The System Information screen of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "InfoScreen.h"
#include "ComprehensiveButtonScreen.h"
#include "GlobalSettings.h"
#include <new>

InfoScreen::InfoScreen() : ConsoleScreen()
{
    setTitleF(F("System Information"));

    // A console names the menu button in its footer where a back screen is
    // set. This one handles the button itself, so it sets the label.
    const __FlashStringHelper *buttons[] = {F("[M] Back")};
    setButtonItemsF(buttons, 1);
}

void InfoScreen::_executeOnce()
{
    cls();
    println(F("TRS-80 Model I Library"));
    println(F("ButtonScreen Demo"));
    println();
    println(F("Current Settings:"));
    print(F("Audio: "));
    println(onOffText(buttonDemoSettings.audioEnabled));
    print(F("Brightness: "));
    print(buttonDemoSettings.brightness);
    println(F("%"));
    print(F("Volume: "));
    print(buttonDemoSettings.volume);
    println(F("%"));
    print(F("WiFi: "));
    println(onOffText(buttonDemoSettings.wifiEnabled));
    print(F("Contrast: "));
    print(buttonDemoSettings.contrast);
    println(F("%"));
    print(F("Debug: "));
    println(onOffText(buttonDemoSettings.debugMode));
    println();
    println(F("[M] Back"));
}

Screen *InfoScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (action & BUTTON_MENU)
    {
        return new (std::nothrow) ComprehensiveButtonScreen(); // Back to the main screen
    }
    return ConsoleScreen::actionTaken(action, offsetX, offsetY);
}
