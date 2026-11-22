/*
 * ComprehensiveConsole.cpp - Advanced ConsoleScreen Implementation
 *
 * This example demonstrates ALL ConsoleScreen features including
 * paging modes, auto-forward, one-time execution, complex formatting,
 * and interactive controls.
 */

#include "ComprehensiveConsole.h"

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

    // Start with PAGING_AUTO_CLEAR mode
    setPagingMode(PAGING_AUTO_CLEAR);

    // Enable auto-forward with 5 second delay
    setAutoForward(true, 5000);

    // A console names the menu button in its footer where a back screen is
    // set. This one gives the buttons jobs of its own, so it sets the labels.
    const __FlashStringHelper *buttons[] = {F("[M] Status"), F("[^v] Mode"), F("[<] Clear"), F("[>] Auto")};
    setButtonItemsF(buttons, 4);
}

void ComprehensiveConsole::_executeOnce()
{
    // This is called 1 second after the console opens
    _startTime = millis();

    setTextColor(0x07E0); // Green
    println(F("=== One-Time Execution Triggered ==="));
    println();

    setTextColor(0xFFFF); // White
    println(F("System initialization complete."));
    println(F("Auto-forward enabled (5 s delay)."));
    println(F("Starting comprehensive demo..."));
    println();

    switchToMode(MODE_WELCOME);
}

void ComprehensiveConsole::loop()
{
    // Call parent ConsoleScreen::loop() to handle auto-forward and notifications
    ConsoleScreen::loop();

    unsigned long now = millis();

    // Mode-specific updates
    switch (_currentMode)
    {
    case MODE_WELCOME:
        if (now - _lastUpdate >= 2000)
            runWelcomeMode();
        break;

    case MODE_SYSTEM_LOG:
        if (now - _lastUpdate >= 1500)
            runSystemLogMode();
        break;

    case MODE_DATA_STREAM:
        if (now - _lastUpdate >= 800)
            runDataStreamMode();
        break;

    case MODE_INTERACTIVE:
        if (now - _lastUpdate >= 3000)
            runInteractiveMode();
        break;

    case MODE_PAGING_DEMO:
        if (now - _lastUpdate >= 1000)
            runPagingDemo();
        break;

    case MODE_PERFORMANCE:
        if (now - _lastUpdate >= 2000)
            runPerformanceMode();
        break;

    case MODE_COLOR_DEMO:
        if (now - _lastUpdate >= 1200)
            runColorDemo();
        break;
    }

    // Auto-mode progression
    if (_autoMode && now - _modeStartTime >= 15000) // 15 seconds per mode
    {
        ConsoleMode nextMode = (ConsoleMode)((_currentMode + 1) % MODE_COUNT);
        switchToMode(nextMode);
    }
}

void ComprehensiveConsole::switchToMode(ConsoleMode newMode)
{
    _currentMode = newMode;
    _modeStartTime = millis();
    _lastUpdate = millis();
    _messageCount = 0;

    // Only the paging demo waits for a button when a page is full. Left on,
    // that would hold up every other mode at each full page.
    if (newMode != MODE_PAGING_DEMO)
    {
        setPagingMode(PAGING_AUTO_CLEAR);
        _pagingDemoActive = false;
        _pagingStep = 0;
    }

    // Mode-specific setup
    switch (newMode)
    {
    case MODE_WELCOME:
        setTextColor(0x07FF); // Cyan
        println(F("--- WELCOME MODE ---"));
        showModeMenu();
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
        showControls();
        break;

    case MODE_PAGING_DEMO:
        setTextColor(0x001F); // Blue
        println(F("--- PAGING DEMO MODE ---"));
        demonstratePagingModes();
        break;

    case MODE_PERFORMANCE:
        setTextColor(0xF800); // Red
        println(F("--- PERFORMANCE MODE ---"));
        showPerformanceStats();
        break;

    case MODE_COLOR_DEMO:
        setTextColor(0xFFFF); // White
        println(F("--- COLOR DEMO MODE ---"));
        showColorPalette();
        break;
    }

    println();
}

void ComprehensiveConsole::showModeMenu()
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

void ComprehensiveConsole::showControls()
{
    setTextColor(0x8410); // Gray
    println(F("Interactive Controls:"));
    println(F("  [^v] Previous or next mode"));
    println(F("  [<] Clear the screen"));
    println(F("  [>] Auto-mode on or off"));
    println(F("  [M] Status line"));
    println();
}

void ComprehensiveConsole::runWelcomeMode()
{
    _lastUpdate = millis();
    _messageCount++;

    addTimestamp();
    setTextColor(0x07E0); // Green
    print(F("WELCOME: "));
    setTextColor(0xFFFF); // White
    print(F("Demo cycle "));
    print(_messageCount);
    print(F(" - Auto-mode: "));
    println(_autoMode ? F("ON") : F("OFF"));
}

void ComprehensiveConsole::runSystemLogMode()
{
    _lastUpdate = millis();
    _messageCount++;
    _totalMessages++;

    // Simulate different log levels
    int level = _messageCount % 4;

    const __FlashStringHelper *messages[] = {
        F("System boot sequence completed"),
        F("High CPU temperature detected"),
        F("Network connection established"),
        F("Failed to write to log file")};

    addLogMessage(level, messages[level]);
}

void ComprehensiveConsole::runDataStreamMode()
{
    _lastUpdate = millis();
    _totalMessages++;

    updateSensorData();
    addFormattedData();
}

void ComprehensiveConsole::runInteractiveMode()
{
    _lastUpdate = millis();
    _messageCount++;

    addTimestamp();
    setTextColor(0xF81F); // Magenta
    print(F("INTERACTIVE: "));
    setTextColor(0xFFFF); // White
    println(F("Waiting for user input..."));

    if (_messageCount % 3 == 0)
    {
        showSystemInfo();
    }
}

void ComprehensiveConsole::runPagingDemo()
{
    _lastUpdate = millis();
    _pagingStep++;

    if (!_pagingDemoActive)
    {
        _pagingDemoActive = true;
        setPagingMode(PAGING_WAIT_BUTTON);

        setTextColor(0x001F); // Blue
        println(F("PAGING: Switched to WAIT_BUTTON mode"));
        println(F("A full page now waits: [Any] Next"));
        return;
    }

    addTimestamp();
    setTextColor(0x001F); // Blue
    print(F("PAGING: "));
    setTextColor(0xFFFF); // White
    print(F("Step "));
    print(_pagingStep);
    println(F(" - Demonstrating paging control"));

    if (_pagingStep >= 10)
    {
        setPagingMode(PAGING_AUTO_CLEAR);
        _pagingDemoActive = false;
        _pagingStep = 0;
    }
}

void ComprehensiveConsole::runPerformanceMode()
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

    addTimestamp();
    setTextColor(0xF800); // Red
    print(F("PERF: "));
    setTextColor(0xFFFF); // White
    print(F("Rate: "));
    print(_averageMessageRate, 2);
    print(F(" msg/s, Total: "));
    print(_totalMessages);
    println(F(" messages"));
}

void ComprehensiveConsole::runColorDemo()
{
    _lastUpdate = millis();
    _messageCount++;

    // Cycle through different colors
    uint16_t colors[] = {0xF800, 0x07E0, 0x001F, 0xFFE0, 0xF81F, 0x07FF, 0xFFFF};
    int colorIndex = _messageCount % 7;

    addTimestamp();
    setTextColor(colors[colorIndex]);
    print(F("COLOR: "));
    setTextColor(0xFFFF); // White
    print(F("Demonstrating color #"));
    print(colorIndex + 1);
    print(F(" - RGB value: 0x"));
    print(colors[colorIndex], HEX);
    println();
}

void ComprehensiveConsole::addTimestamp()
{
    setTextColor(0x8410); // Gray
    print(F("["));
    print(millis() / 1000);
    print(F(" s] "));
}

void ComprehensiveConsole::addLogMessage(int level, const __FlashStringHelper *message)
{
    addTimestamp();

    switch (level)
    {
    case 0: // Info
        setTextColor(0x07E0); // Green
        print(F("[INFO] "));
        break;
    case 1: // Warning
        setTextColor(0xFFE0); // Yellow
        print(F("[WARN] "));
        break;
    case 2: // Debug
        setTextColor(0x07FF); // Cyan
        print(F("[DBUG] "));
        break;
    case 3: // Error
        setTextColor(0xF800); // Red
        print(F("[ERR ] "));
        break;
    }

    setTextColor(0xFFFF); // White
    println(message);
}

void ComprehensiveConsole::updateSensorData()
{
    for (int i = 0; i < 5; i++)
    {
        _sensorData[i] += (random(-50, 51) / 100.0);
        _sensorData[i] = constrain(_sensorData[i], 0.0, 50.0);
    }
}

void ComprehensiveConsole::addFormattedData()
{
    addTimestamp();
    setTextColor(0x07E0); // Green
    print(F("DATA: "));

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

void ComprehensiveConsole::showSystemInfo()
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

void ComprehensiveConsole::demonstratePagingModes()
{
    setTextColor(0xBDF7); // Light gray
    println(F("Paging Modes Available:"));
    println(F("- PAGING_AUTO_CLEAR - Automatic clearing"));
    println(F("- PAGING_WAIT_BUTTON - Wait for button"));
    println(F("- PAGING_WAIT_TIMEOUT - Wait with timeout"));
    println(F("- PAGING_WAIT_BOTH - Wait for both"));
    println();
}

void ComprehensiveConsole::showColorPalette()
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
        {0x001F, F("Blue")},
        {0xFFE0, F("Yellow")},
        {0xF81F, F("Magenta")},
        {0x07FF, F("Cyan")},
        {0xFFFF, F("White")}};

    for (int i = 0; i < 7; i++)
    {
        setTextColor(colors[i].color);
        print(F("# "));
        print(colors[i].name);
        print(F(" "));
    }
    println();
}

void ComprehensiveConsole::showPerformanceStats()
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
    // The parent first: it cancels a pending auto-forward and lets a page that
    // waits to be turned have the press. Such a press is spent on the page.
    const bool pageWaited = isWaitingForPaging();
    Screen *backScreen = ConsoleScreen::actionTaken(action, offsetX, offsetY);
    if (backScreen != nullptr || pageWaited)
    {
        return backScreen;
    }

    if (action & BUTTON_UP)
    {
        // Previous mode
        ConsoleMode prevMode = (ConsoleMode)((_currentMode - 1 + MODE_COUNT) % MODE_COUNT);
        switchToMode(prevMode);
        return nullptr;
    }

    if (action & BUTTON_DOWN)
    {
        // Next mode
        ConsoleMode nextMode = (ConsoleMode)((_currentMode + 1) % MODE_COUNT);
        switchToMode(nextMode);
        return nullptr;
    }

    if (action & BUTTON_LEFT)
    {
        // Clear screen
        cls();
        setTextColor(0x07FF); // Cyan
        println(F("Screen cleared by user"));
        println();
        return nullptr;
    }

    if (action & BUTTON_RIGHT)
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
        // Manual continue for paging mode
        if (isWaitingForPaging())
        {
            continuePaging();
            setTextColor(0x07E0); // Green
            println(F("Paging continued manually"));
        }
        else
        {
            // Show current status
            showSystemInfo();
        }
        return nullptr;
    }

    return nullptr;
}
