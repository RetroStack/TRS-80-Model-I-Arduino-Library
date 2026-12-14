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

// The console breaks its lines for the panel, target 0, and the mirror shows
// the first 21 columns of each: so no line is longer than that.
void MirrorConsole::_executeOnce()
{
    cls();
    println(F("This text is drawn"));
    println(F("on every enabled"));
    println(F("render target and"));
    println(F("pushed to each."));
}
