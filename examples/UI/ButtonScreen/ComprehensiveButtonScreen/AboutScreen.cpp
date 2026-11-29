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

void AboutScreen::_executeOnce()
{
    cls();
    println(F("TRS-80 Model I Library"));
    println(F("ButtonScreen Demo"));
    println();
    println(F("[M] Back"));
}
