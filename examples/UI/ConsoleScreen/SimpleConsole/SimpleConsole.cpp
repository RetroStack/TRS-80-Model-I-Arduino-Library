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

void SimpleConsole::_showWelcomeMessage()
{
    // Welcome header
    setTextColor(0x07E0); // Green
    println(F("=== Simple Console Demo ==="));
    println();

    setTextColor(0xFFFF); // White
    println(F("This example demonstrates:"));
    println(F("- Text output with colors"));
    println(F("- Paging when the page is full"));
    println(F("- Real-time status updates"));
    println();

    _showControls();

    setTextColor(0xFFE0); // Yellow
    println(F("Status messages will appear below:"));
    println();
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
    println();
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

    // Add automatic status messages every 3 seconds
    if (millis() - _lastUpdate >= 3000)
    {
        _lastUpdate = millis();
        _addStatusMessage();
    }
}

void SimpleConsole::_addStatusMessage()
{
    _messageCount++;

    // Timestamp, in the gray of LoggerScreen
    setTextColor(UI_COLOR_LOG_TIMESTAMP_FG);
    print(F("["));
    print(millis() / 1000);
    print(F(" s] "));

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
        print(F("Free memory: "));
        print(freeMemory()); // Measured: the SRAM between the heap and the stack
        println(F(" bytes"));
        break;

    case 2:
        _printTag(UI_COLOR_LOG_DEBUG_FG, F("[DBUG] "));
        print(F("Message #"));
        println(_messageCount);
        break;

    case 3:
        _printTag(UI_COLOR_LOG_ERROR_FG, F("[ERR ] "));
        println(F("Simulated error condition"));
        break;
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
        println(F("--- Welcome Message ---"));
        _showWelcomeMessage();
        return nullptr;
    }

    if (action & BUTTON_RIGHT)
    {
        // Add a test message immediately
        _printTag(0xF81F, F("USER: ")); // Magenta
        println(F("Manual test message triggered"));
        return nullptr;
    }

    if (action & BUTTON_UP)
    {
        // Show current status
        _printTag(0x07FF, F("STATUS: ")); // Cyan
        print(F("Messages: "));
        print(_messageCount);
        print(F(", Uptime: "));
        print(millis() / 1000);
        println(F(" s"));
        return nullptr;
    }

    if (action & BUTTON_DOWN)
    {
        // Show memory info
        _printTag(0xFFE0, F("MEMORY: ")); // Yellow
        print(freeMemory());
        println(F(" bytes free"));
        return nullptr;
    }

    return nullptr;
}
