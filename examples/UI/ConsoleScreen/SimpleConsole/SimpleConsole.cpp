/*
 * SimpleConsole.cpp - Basic ConsoleScreen Implementation
 *
 * This example demonstrates basic ConsoleScreen functionality including
 * text output, colors, scrolling, and simple user interaction.
 */

#include "SimpleConsole.h"
#include <utils.h> // freeMemory()

SimpleConsole::SimpleConsole() : ConsoleScreen()
{
    _lastUpdate = 0;
    _messageCount = 0;

    // Configure console appearance - these are safe to set in constructor
    setTitleF(F("Simple Console"));

    // A console names the menu button in its footer where a back screen is
    // set. This one gives the buttons jobs of its own, so it sets the labels;
    // showControls() spells them out.
    const __FlashStringHelper *buttons[] = {F("[M] Clear"), F("[^v] Info"), F("[<] Help"), F("[>] Test")};
    setButtonItemsF(buttons, 4);

    // Note: Do not call display operations here - use _executeOnce() instead
}

void SimpleConsole::_executeOnce()
{
    // This method is called automatically 1 second after the screen opens
    setConsoleBackground(0x0000); // Black background
    setTextColor(0xFFFF);         // White text
    setTextSize(1);
    setTabSize(4);

    // It's the proper place for initial display operations
    cls();
    showWelcomeMessage();
}

void SimpleConsole::showWelcomeMessage()
{
    // Welcome header
    setTextColor(0x07E0); // Green
    println(F("=== Simple Console Demo ==="));
    println();

    setTextColor(0xFFFF); // White
    println(F("This example demonstrates:"));
    println(F("- Text output with colors"));
    println(F("- Automatic scrolling"));
    println(F("- Real-time status updates"));
    println();

    showControls();

    setTextColor(0xFFE0); // Yellow
    println(F("Status messages will appear below:"));
    println();
}

void SimpleConsole::showControls()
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

void SimpleConsole::loop()
{
    // Call parent ConsoleScreen::loop() to handle auto-forward and notifications
    ConsoleScreen::loop();

    // Add automatic status messages every 3 seconds
    if (millis() - _lastUpdate >= 3000)
    {
        _lastUpdate = millis();
        addStatusMessage();
    }
}

void SimpleConsole::addStatusMessage()
{
    _messageCount++;

    // Timestamp
    setTextColor(0x8410); // Gray
    print(F("["));
    print(millis() / 1000);
    print(F(" s] "));

    // Message with varying colors
    switch (_messageCount % 4)
    {
    case 0:
        setTextColor(0x07E0); // Green
        print(F("[INFO] "));
        setTextColor(0xFFFF); // White
        println(F("Demo running"));
        break;

    case 1:
        setTextColor(0xFFE0); // Yellow
        print(F("[WARN] "));
        setTextColor(0xFFFF); // White
        print(F("Free memory: "));
        print(freeMemory()); // Measured: the SRAM between the heap and the stack
        println(F(" bytes"));
        break;

    case 2:
        setTextColor(0x001F); // Blue
        print(F("[DBUG] "));
        setTextColor(0xFFFF); // White
        print(F("Message #"));
        println(_messageCount);
        break;

    case 3:
        setTextColor(0xF800); // Red
        print(F("[ERR ] "));
        setTextColor(0xFFFF); // White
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
        showWelcomeMessage();
        _messageCount = 0;
        return nullptr;
    }

    if (action & BUTTON_LEFT)
    {
        // Show welcome message again
        setTextColor(0x07FF); // Cyan
        println();
        println(F("--- Welcome Message ---"));
        showWelcomeMessage();
        return nullptr;
    }

    if (action & BUTTON_RIGHT)
    {
        // Add a test message immediately
        setTextColor(0xF81F); // Magenta
        print(F("USER: "));
        setTextColor(0xFFFF); // White
        println(F("Manual test message triggered"));
        return nullptr;
    }

    if (action & BUTTON_UP)
    {
        // Show current status
        setTextColor(0x07FF); // Cyan
        print(F("STATUS: "));
        setTextColor(0xFFFF); // White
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
        setTextColor(0xFFE0); // Yellow
        print(F("MEMORY: "));
        setTextColor(0xFFFF); // White
        print(freeMemory());
        println(F(" bytes free"));
        return nullptr;
    }

    return nullptr;
}
