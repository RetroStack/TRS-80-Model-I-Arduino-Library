/*
 * ComprehensiveConsole.cpp - Advanced ConsoleScreen Implementation
 *
 * This example demonstrates the main ConsoleScreen features, including
 * paging modes, auto-forward, one-time execution, complex formatting,
 * and interactive controls.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "ComprehensiveConsole.h"
#include <UITheme.h> // UI_COLOR_LOG_*_FG: the colors LoggerScreen gives its lines

ComprehensiveConsole::ComprehensiveConsole() : ConsoleScreen()
{
    _currentMode = MODE_WELCOME;
    _lastUpdate = 0;
    _modeStartTime = 0;
    _messageCount = 0;
    _autoMode = false;
    _startTime = 0;
    _totalMessages = 0;
    _averageMessageRate = 0.0;
    _pagingDemoActive = false;
    _pagingStep = 0;

    // Initialize sensor data
    for (int i = 0; i < 5; i++)
    {
        _sensorData[i] = 20.0 + random(0, 200) / 10.0;
    }

    // Configure console with advanced settings
    setTitleF(F("Comprehensive Console"));
    setConsoleBackground(0x0008); // Very dark blue
    setTextColor(0xFFFF);         // White text
    setTextSize(1);
    setTabSize(8);

    // The paging mode stays the default, PAGING_WAIT_BOTH, for the text the
    // console writes first: see _switchToMode()

    // A console names the menu button in its footer where a back screen is
    // set. This one gives the buttons jobs of its own, so it sets the labels.
    const __FlashStringHelper *buttons[] = {F("[M] Status"), F("[^v] Mode"), F("[<] Clear"), F("[>] Auto")};
    setButtonItemsF(buttons, 4);
}

void ComprehensiveConsole::_executeOnce()
{
    // This is called by loop() once the console has been open for 100 ms
    _startTime = millis();

    setTextColor(0x07E0); // Green
    println(F("=== One-Time Execution Triggered ==="));
    println();

    setTextColor(0xFFFF); // White
    println(F("System initialization complete."));
    println(F("Starting comprehensive demo..."));
    println();

    _switchToMode(MODE_WELCOME);
}

void ComprehensiveConsole::loop()
{
    // Call parent ConsoleScreen::loop() to handle paging and notifications
    ConsoleScreen::loop();

    // Once no page of a mode's entry text waits any more, the lines that
    // follow are written under PAGING_AUTO_CLEAR, which never holds them up.
    // The paging demo keeps the mode it sets.
    if (_currentMode != MODE_PAGING_DEMO && !isWaitingForPaging())
    {
        setPagingMode(PAGING_AUTO_CLEAR);
    }

    unsigned long now = millis();

    // Mode-specific updates
    switch (_currentMode)
    {
    case MODE_WELCOME:
        if (now - _lastUpdate >= 2000)
            _runWelcomeMode();
        break;

    case MODE_SYSTEM_LOG:
        if (now - _lastUpdate >= 1500)
            _runSystemLogMode();
        break;

    case MODE_DATA_STREAM:
        if (now - _lastUpdate >= 800)
            _runDataStreamMode();
        break;

    case MODE_INTERACTIVE:
        if (now - _lastUpdate >= 3000)
            _runInteractiveMode();
        break;

    case MODE_PAGING_DEMO:
        if (now - _lastUpdate >= 1000)
            _runPagingDemo();
        break;

    case MODE_PERFORMANCE:
        if (now - _lastUpdate >= 2000)
            _runPerformanceMode();
        break;

    case MODE_COLOR_DEMO:
        if (now - _lastUpdate >= 1200)
            _runColorDemo();
        break;
    }

    // Auto-mode progression
    if (_autoMode && now - _modeStartTime >= 15000) // 15 seconds per mode
    {
        ConsoleMode nextMode = (ConsoleMode)((_currentMode + 1) % MODE_COUNT);
        _switchToMode(nextMode);
    }
}

void ComprehensiveConsole::_switchToMode(ConsoleMode newMode)
{
    // A new mode starts on a fresh page, which also turns a page that waits.
    // The first mode follows the text of _executeOnce() instead.
    if (newMode != _currentMode)
    {
        cls();
    }

    _currentMode = newMode;
    _messageCount = 0;

    // Every mode writes its heading and entry text under PAGING_WAIT_BOTH:
    // a page they fill waits five seconds or for a button, so that it can be
    // read on a small display too. loop() then switches to PAGING_AUTO_CLEAR
    // for the lines that follow, except in the paging demo. The five seconds
    // are set again here, since the paging demo shortens the timeout.
    setPagingMode(PAGING_WAIT_BOTH);
    setPagingTimeout(5000);
    _pagingDemoActive = false;
    _pagingStep = 0;

    // Mode-specific setup
    switch (newMode)
    {
    case MODE_WELCOME:
        setTextColor(0x07FF); // Cyan
        println(F("--- WELCOME MODE ---"));
        _showModeMenu();
        break;

    case MODE_SYSTEM_LOG:
        setTextColor(0xFFE0); // Yellow
        println(F("--- SYSTEM LOG MODE ---"));
        println(F("Simulating system log messages..."));
        break;

    case MODE_DATA_STREAM:
        setTextColor(0x07E0); // Green
        println(F("--- DATA STREAM MODE ---"));
        println(F("Simulated sensor data streaming..."));
        break;

    case MODE_INTERACTIVE:
        setTextColor(0xF81F); // Magenta
        println(F("--- INTERACTIVE MODE ---"));
        _showControls();
        break;

    case MODE_PAGING_DEMO:
        setTextColor(0x841F); // Light blue
        println(F("--- PAGING DEMO MODE ---"));
        _demonstratePagingModes();
        break;

    case MODE_PERFORMANCE:
        setTextColor(0xF800); // Red
        println(F("--- PERFORMANCE MODE ---"));
        _showPerformanceStats();
        break;

    case MODE_COLOR_DEMO:
        setTextColor(0xFFFF); // White
        println(F("--- COLOR DEMO MODE ---"));
        _showColorPalette();
        break;
    }

    println();

    // The time of the mode starts once its entry text is written
    _modeStartTime = millis();
    _lastUpdate = millis();
}

void ComprehensiveConsole::_showModeMenu()
{
    setTextColor(0xBDF7); // Light gray
    println(F("Available demonstration modes:"));
    println(F("1. System Log - Simulated log messages"));
    println(F("2. Data Stream - Simulated sensor data"));
    println(F("3. Interactive - User input examples"));
    println(F("4. Paging Demo - Different paging modes"));
    println(F("5. Performance - Speed and statistics"));
    println(F("6. Color Demo - Color palette showcase"));
    println();

    setTextColor(0x07FF); // Cyan
    println(F("[^v] Mode  [M] Status"));
    println(F("[<] Clear  [>] Auto"));
    println();
}

void ComprehensiveConsole::_showControls()
{
    setTextColor(0x8410); // Gray
    println(F("Interactive Controls:"));
    println(F("  [^v] Previous or next mode"));
    println(F("  [<] Clear the screen"));
    println(F("  [>] Auto-mode on or off"));
    println(F("  [M] Status line"));
    println();
}

void ComprehensiveConsole::_runWelcomeMode()
{
    _lastUpdate = millis();
    _messageCount++;

    _printTag(0x07E0, F("WELCOME: ")); // Green
    print(F("Demo cycle "));
    print(_messageCount);
    print(F(" - Auto-mode: "));
    println(_autoMode ? F("ON") : F("OFF"));
}

void ComprehensiveConsole::_runSystemLogMode()
{
    _lastUpdate = millis();
    _messageCount++;
    _totalMessages++;

    // Simulate different log levels
    uint8_t level = _messageCount % 4;

    const __FlashStringHelper *messages[] = {
        F("System boot sequence completed"),
        F("High CPU temperature detected"),
        F("Network connection established"),
        F("Failed to write to log file")};

    _addLogMessage(level, messages[level]);
}

void ComprehensiveConsole::_runDataStreamMode()
{
    _lastUpdate = millis();
    _totalMessages++;

    _updateSensorData();
    _addFormattedData();
}

void ComprehensiveConsole::_runInteractiveMode()
{
    _lastUpdate = millis();
    _messageCount++;

    _printTag(0xF81F, F("INTERACTIVE: ")); // Magenta
    println(F("Waiting for user input..."));

    if (_messageCount % 3 == 0)
    {
        _showSystemInfo();
    }
}

// Steps 1 to 10 run under PAGING_WAIT_BUTTON and steps 11 to 20 under
// PAGING_WAIT_TIMEOUT; then the demo starts over
void ComprehensiveConsole::_runPagingDemo()
{
    _lastUpdate = millis();
    _pagingStep++;

    if (!_pagingDemoActive)
    {
        _pagingDemoActive = true;
        setPagingMode(PAGING_WAIT_BUTTON);

        setTextColor(0x841F); // Light blue
        println(F("PAGING: Switched to WAIT_BUTTON mode"));
        println(F("A full page now waits: [Any] Next"));
        return;
    }

    if (_pagingStep == 11)
    {
        setPagingTimeout(3000);
        setPagingMode(PAGING_WAIT_TIMEOUT);

        setTextColor(0x841F); // Light blue
        println(F("PAGING: Switched to WAIT_TIMEOUT mode"));
        println(F("A full page now waits 3 s: [>] Next"));
        return;
    }

    _printTag(0x841F, F("PAGING: ")); // Light blue
    print(F("Step "));
    print(_pagingStep);
    println(F(" of 20"));

    if (_pagingStep >= 20)
    {
        setPagingMode(PAGING_AUTO_CLEAR);
        _pagingDemoActive = false;
        _pagingStep = 0;
    }
}

void ComprehensiveConsole::_runPerformanceMode()
{
    _lastUpdate = millis();
    _messageCount++;
    _totalMessages++;

    // Calculate performance metrics
    unsigned long uptime = millis() - _startTime;
    if (uptime > 0)
    {
        _averageMessageRate = (float)_totalMessages / (uptime / 1000.0);
    }

    _printTag(0xF800, F("PERF: ")); // Red
    print(F("Rate: "));
    print(_averageMessageRate, 2);
    print(F(" msg/s, Total: "));
    print(_totalMessages);
    println(F(" messages"));
}

void ComprehensiveConsole::_runColorDemo()
{
    _lastUpdate = millis();
    _messageCount++;

    // Cycle through different colors
    uint16_t colors[] = {0xF800, 0x07E0, 0x841F, 0xFFE0, 0xF81F, 0x07FF, 0xFFFF};
    uint8_t colorIndex = _messageCount % 7;

    _printTag(colors[colorIndex], F("COLOR: "));
    print(F("#"));
    print(colorIndex + 1);
    print(F(" RGB565 0x"));
    print(colors[colorIndex], HEX);
    println();
}

// Print the seconds since start-up in the gray of LoggerScreen and a tag in
// its color, then switch back to white for the text behind them
void ComprehensiveConsole::_printTag(uint16_t color, const __FlashStringHelper *tag)
{
    setTextColor(UI_COLOR_LOG_TIMESTAMP_FG);
    print(F("["));
    print(millis() / 1000);
    print(F(" s] "));

    setTextColor(color);
    print(tag);
    setTextColor(0xFFFF); // White
}

// A log line, its level tag in the color LoggerScreen gives that level
void ComprehensiveConsole::_addLogMessage(int level, const __FlashStringHelper *message)
{
    switch (level)
    {
    case 0: // Info
        _printTag(UI_COLOR_LOG_INFO_FG, F("[INFO] "));
        break;
    case 1: // Warning
        _printTag(UI_COLOR_LOG_WARN_FG, F("[WARN] "));
        break;
    case 2: // Debug
        _printTag(UI_COLOR_LOG_DEBUG_FG, F("[DBUG] "));
        break;
    case 3: // Error
        _printTag(UI_COLOR_LOG_ERROR_FG, F("[ERR ] "));
        break;
    }

    println(message);
}

void ComprehensiveConsole::_updateSensorData()
{
    for (int i = 0; i < 5; i++)
    {
        _sensorData[i] += (random(-50, 51) / 100.0);
        _sensorData[i] = constrain(_sensorData[i], 0.0, 50.0);
    }
}

// The five values in columns of 8, from the first column: with a timestamp
// in front, the fifth would not fit a line of 53 columns, as on a 320x240
// display
void ComprehensiveConsole::_addFormattedData()
{
    setTextColor(0xFFFF); // White
    for (int i = 0; i < 5; i++)
    {
        print(F("S"));
        print(i + 1);
        print(F(":"));
        print(_sensorData[i], 1);
        if (i < 4)
            print(F("\t"));
    }
    println();
}

void ComprehensiveConsole::_showSystemInfo()
{
    setTextColor(0x8410); // Gray
    print(F("SYS: Uptime "));
    print((millis() - _startTime) / 1000);
    print(F(" s, Messages: "));
    print(_totalMessages);
    print(F(", Mode: "));
    print(_currentMode);
    println();
}

void ComprehensiveConsole::_demonstratePagingModes()
{
    setTextColor(0xBDF7); // Light gray
    println(F("Paging Modes Available:"));
    println(F("- PAGING_AUTO_CLEAR - Automatic clearing"));
    println(F("- PAGING_WAIT_BUTTON - Wait for button"));
    println(F("- PAGING_WAIT_TIMEOUT - Wait with timeout"));
    println(F("- PAGING_WAIT_BOTH - Wait for both"));
    println();
}

void ComprehensiveConsole::_showColorPalette()
{
    setTextColor(0xFFFF); // White
    println(F("Color Palette Demonstration:"));

    struct ColorDemo
    {
        uint16_t color;
        const __FlashStringHelper *name;
    };

    ColorDemo colors[] = {
        {0xF800, F("Red")},
        {0x07E0, F("Green")},
        {0x841F, F("Light blue")},
        {0xFFE0, F("Yellow")},
        {0xF81F, F("Magenta")},
        {0x07FF, F("Cyan")},
        {0xFFFF, F("White")}};

    // Four colors on the first row and three on the second, so that no row
    // breaks on a 320x240 display
    for (int i = 0; i < 7; i++)
    {
        setTextColor(colors[i].color);
        print(F("# "));
        print(colors[i].name);
        if (i == 3 || i == 6)
            println();
        else
            print(F(" "));
    }

    // Text on a background color of its own. One color alone puts the text
    // on the console background again.
    setTextColor(0x0000, 0xFFE0); // Black on yellow
    print(F("Black on yellow"));
    setTextColor(0xFFFF); // White
    println();
}

void ComprehensiveConsole::_showPerformanceStats()
{
    setTextColor(0xBDF7); // Light gray
    println(F("Performance Statistics:"));
    print(F("- Total Messages: "));
    println(_totalMessages);
    print(F("- Average Rate: "));
    print(_averageMessageRate, 2);
    println(F(" msg/s"));
    print(F("- Uptime: "));
    print((millis() - _startTime) / 1000);
    println(F(" seconds"));
    println();
}

Screen *ComprehensiveConsole::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // The parent first: it lets a page that waits to be turned have the
    // press. Such a press is spent on the page.
    const bool pageWaited = isWaitingForPaging();
    Screen *backScreen = ConsoleScreen::actionTaken(action, offsetX, offsetY);
    if (backScreen != nullptr || pageWaited)
    {
        return backScreen;
    }

    // The joystick works like the buttons: UP_ANY stands for the UP button
    // and the stick pushed up, and so on
    if (action & UP_ANY)
    {
        // Previous mode
        ConsoleMode prevMode = (ConsoleMode)((_currentMode - 1 + MODE_COUNT) % MODE_COUNT);
        _switchToMode(prevMode);
        return nullptr;
    }

    if (action & DOWN_ANY)
    {
        // Next mode
        ConsoleMode nextMode = (ConsoleMode)((_currentMode + 1) % MODE_COUNT);
        _switchToMode(nextMode);
        return nullptr;
    }

    if (action & LEFT_ANY)
    {
        // Clear screen
        cls();
        setTextColor(0x07FF); // Cyan
        println(F("Screen cleared by user"));
        println();
        return nullptr;
    }

    if (action & RIGHT_ANY)
    {
        // Toggle auto-mode
        _autoMode = !_autoMode;
        setTextColor(0xFFE0); // Yellow
        print(F("Auto-mode "));
        println(_autoMode ? F("ON") : F("OFF"));
        return nullptr;
    }

    if (action & BUTTON_MENU)
    {
        // Show current status. A page that waits never gets here: the parent
        // has turned it with this press.
        _showSystemInfo();
        return nullptr;
    }

    return nullptr;
}
