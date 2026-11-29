/*
 * IntroConsole.cpp - The intro of the ComprehensiveConsole example
 *
 * This console shows auto-forward: five seconds after it has written its
 * text, it acts as if MENU had been pressed and goes to its back screen,
 * the demo console.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "IntroConsole.h"
#include "ComprehensiveConsole.h"
#include <new>

// Where MENU and the auto-forward lead: the demo console
static Screen *startDemo(void *)
{
    return new (std::nothrow) ComprehensiveConsole();
}

IntroConsole::IntroConsole() : ConsoleScreen()
{
    setTitleF(F("Comprehensive Console"));
    setConsoleBackground(0x0008); // Very dark blue, as the demo
    setTextColor(0xFFFF);         // White text
    setTextSize(1);

    // MENU and the auto-forward both go to the back screen. Five seconds
    // after _executeOnce() has written the intro, the console goes there by
    // itself, and the progress bar counts that time down. Any input before
    // then stops the count, and MENU is left to move on.
    setBackScreen(startDemo);
    setAutoForward(true, 5000);

    // The footer would name MENU "[M] Back"; here it starts the demo
    const __FlashStringHelper *buttons[] = {F("[M] Start")};
    setButtonItemsF(buttons, 1);
}

void IntroConsole::_executeOnce()
{
    // Called by loop() once the console has been open for 100 ms. The paging
    // mode is the default, PAGING_WAIT_BOTH: where the intro fills a page,
    // the page waits to be read.
    setTextColor(0x07E0); // Green
    println(F("=== Console Demo ==="));
    println();

    setTextColor(0xFFFF); // White
    println(F("Seven modes of output"));
    println(F("follow. [^v] changes"));
    println(F("the mode."));
    println();
    println(F("This intro moves on"));
    println(F("by itself once the"));
    println(F("bar below is full."));
    println();

    setTextColor(0x07FF); // Cyan
    println(F("[M] Start at once"));
    println(F("Other keys stop it"));
}
