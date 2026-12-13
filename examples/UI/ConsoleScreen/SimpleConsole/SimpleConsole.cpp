/*
 * SimpleConsole.cpp - Basic ConsoleScreen Implementation
 *
 * This example demonstrates basic ConsoleScreen functionality including
 * text output, colors, page turning, and simple user interaction.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "SimpleConsole.h"
#include <utils.h>   // freeMemory()
#include <UITheme.h> // UI_COLOR_LOG_*_FG: the colors LoggerScreen gives its lines

SimpleConsole::SimpleConsole() : ConsoleScreen()
{
    _lastUpdate = 0;
    _messageCount = 0;

    // Configure console appearance - these are safe to set in constructor
    setTitleF(F("Simple Console"));

    // A console names the menu button in its footer where a back screen is
    // set. This one gives the buttons jobs of its own, so it sets the labels;
    // _showControls() spells them out.
    const __FlashStringHelper *buttons[] = {F("[M] Clear"), F("[^v] Info"), F("[<] Help"), F("[>] Test")};
    setButtonItemsF(buttons, 4);

    // Note: Do not call display operations here - use _executeOnce() instead
}

void SimpleConsole::_executeOnce()
{
    // This method is called by loop() once the console has been open for
    // 100 ms
    setConsoleBackground(0x0000); // Black background
    setTextColor(0xFFFF);         // White text
    setTextSize(1);
    setTabSize(4);

    // It's the proper place for initial display operations
    cls();
    _showWelcomeMessage();
}

// Every fixed text fits the 21 columns of a 128x64 display
void SimpleConsole::_showWelcomeMessage()
{
    // The welcome text waits page by page, the default, so that it can be
    // read. On a small display a page holds five lines, or thirteen on
    // 160x128, and a status line would wait on many of them: the lines after
    // the welcome text clear a full page and go on there.
    setPagingMode(PAGING_WAIT_BOTH);

    // Welcome header
    setTextColor(0x07E0); // Green
    println(F("== Simple Console =="));
    _blankLine();

    setTextColor(0xFFFF); // White
    println(F("This example shows:"));
    println(F("- Text in colors"));
    println(F("- Paging when full"));
    println(F("- Live status lines"));
    _blankLine();

    _showControls();

    setTextColor(0xFFE0); // Yellow
    println(F("Status lines follow:"));
    _blankLine();

    if (isSmallDisplay())
    {
        setPagingMode(PAGING_AUTO_CLEAR);
    }
}

// A blank line between parts of the welcome text, left out on a small
// display, so that the text takes fewer of its short pages
void SimpleConsole::_blankLine()
{
    if (!isSmallDisplay())
    {
        println();
    }
}

void SimpleConsole::_showControls()
{
    setTextColor(0x07FF); // Cyan
    println(F("Controls:"));
    setTextColor(0xBDF7); // Light gray
    println(F("  [M] Clear screen"));
    println(F("  [^] Status"));
    println(F("  [v] Free memory"));
    println(F("  [<] This help"));
    println(F("  [>] Test message"));
    _blankLine();
}

// Print a tag in its color, then switch back to white for the text behind it
void SimpleConsole::_printTag(uint16_t color, const __FlashStringHelper *tag)
{
    setTextColor(color);
    print(tag);
    setTextColor(0xFFFF); // White
}

void SimpleConsole::loop()
{
    // Call parent ConsoleScreen::loop() to handle auto-forward and notifications
    ConsoleScreen::loop();

    // Add a status message 3 seconds after the last one was written: a page
    // that waited in it does not make the next one due at once
    if (millis() - _lastUpdate >= 3000)
    {
        _addStatusMessage();
        _lastUpdate = millis();
    }
}

void SimpleConsole::_addStatusMessage()
{
    _messageCount++;

    // On a small display a status is one line of 21 columns at most: the
    // timestamp and the line of sample data are left out there
    const bool small = isSmallDisplay();

    // Timestamp, in the gray of LoggerScreen
    if (!small)
    {
        setTextColor(UI_COLOR_LOG_TIMESTAMP_FG);
        print(F("["));
        print(millis() / 1000);
        print(F(" s] "));
    }

    // One of four messages, its level tag in the color LoggerScreen gives
    // that level
    switch (_messageCount % 4)
    {
    case 0:
        _printTag(UI_COLOR_LOG_INFO_FG, F("[INFO] "));
        println(F("Demo running"));
        break;

    case 1:
        _printTag(UI_COLOR_LOG_WARN_FG, F("[WARN] "));
        print(F("Free: "));
        print(freeMemory()); // Measured: the SRAM between the heap and the stack
        println(F(" B"));
        break;

    case 2:
        _printTag(UI_COLOR_LOG_DEBUG_FG, F("[DBUG] "));
        print(F("Message #"));
        println(_messageCount);
        break;

    case 3:
        _printTag(UI_COLOR_LOG_ERROR_FG, F("[ERR ] "));
        println(F("Made-up error"));
        break;
    }

    if (small)
    {
        return;
    }

    // Add some sample data: a made-up temperature, which the line says, and
    // the real uptime
    setTextColor(0xBDF7); // Light gray
    print(F("  Temp (sim): "));
    print(20.0 + (_messageCount % 10), 1);
    print(F(" C, Uptime: "));
    print(millis() / 1000);
    println(F(" s"));
}

Screen *SimpleConsole::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // The parent first: a page that waits to be turned has the press, and
    // such a press is spent on the page
    const bool pageWaited = isWaitingForPaging();
    Screen *backScreen = ConsoleScreen::actionTaken(action, offsetX, offsetY);
    if (backScreen != nullptr || pageWaited)
    {
        return backScreen;
    }

    if (action & BUTTON_MENU)
    {
        // Clear screen and show welcome message
        cls();
        _showWelcomeMessage();
        _messageCount = 0;
        return nullptr;
    }

    if (action & BUTTON_LEFT)
    {
        // Show welcome message again
        setTextColor(0x07FF); // Cyan
        println();
        println(F("--- Welcome ---"));
        _showWelcomeMessage();
        return nullptr;
    }

    if (action & BUTTON_RIGHT)
    {
        // Add a test message immediately
        _printTag(0xF81F, F("USER: ")); // Magenta
        println(F("Test message"));
        return nullptr;
    }

    if (action & BUTTON_UP)
    {
        // Show current status, on two lines that fit a small display
        _printTag(0x07FF, F("STATUS: ")); // Cyan
        print(_messageCount);
        println(F(" messages"));
        print(F("  Uptime: "));
        print(millis() / 1000);
        println(F(" s"));
        return nullptr;
    }

    if (action & BUTTON_DOWN)
    {
        // Show memory info
        _printTag(0xFFE0, F("MEMORY: ")); // Yellow
        print(freeMemory());
        println(F(" B free"));
        return nullptr;
    }

    return nullptr;
}
