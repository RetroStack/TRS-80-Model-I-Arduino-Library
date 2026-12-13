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

// Two settings to a line of 21 columns at most, so that all six and the way
// back fit one page of five lines, as a 128x64 display has. A larger display
// also shows the banner and blank lines.
void InfoScreen::_executeOnce()
{
    const bool small = isSmallDisplay();

    cls();
    if (!small)
    {
        println(F("TRS-80 Model I Library"));
        println(F("ButtonScreen Demo"));
        println();
    }
    println(F("Current settings:"));
    print(F("Audio "));
    print(onOffText(buttonDemoSettings.audioEnabled));
    print(F("  WiFi "));
    println(onOffText(buttonDemoSettings.wifiEnabled));
    print(F("Bright "));
    print(buttonDemoSettings.brightness);
    print(F("% Vol "));
    print(buttonDemoSettings.volume);
    println(F("%"));
    print(F("Contrast "));
    print(buttonDemoSettings.contrast);
    print(F("% Dbg "));
    println(onOffText(buttonDemoSettings.debugMode));
    if (!small)
    {
        println();
    }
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
