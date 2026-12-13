/*
 * AboutScreen.cpp - The About screen of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "AboutScreen.h"

AboutScreen::AboutScreen() : ConsoleScreen()
{
    setTitleF(F("About"));
}

// Five lines of 21 columns at most, which fit one page of a 128x64 display
void AboutScreen::_executeOnce()
{
    cls();
    println(F("TRS-80 Model I"));
    println(F("Arduino Library"));
    println(F("ButtonScreen Demo"));
    println();
    println(F("[M] Back"));
}
