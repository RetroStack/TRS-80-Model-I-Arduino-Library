/*
 * MirrorConsole.cpp - The console the SimpleRenderTargets example shows on every target
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "MirrorConsole.h"

MirrorConsole::MirrorConsole() : ConsoleScreen()
{
    setTitleF(F("Render Targets"));
    setTextSize(1);
    // No drawing in the constructor: the screen is not active yet.
}

void MirrorConsole::_executeOnce()
{
    cls();
    println(F("This text is drawn once"));
    println(F("and pushed to every"));
    println(F("registered render target."));
}
