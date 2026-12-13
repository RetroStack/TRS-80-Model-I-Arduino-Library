/*
 * ComprehensiveConsole.h - Advanced ConsoleScreen Implementation
 *
 * Demonstrates the main ConsoleScreen features:
 * - Multiple paging modes
 * - Auto-forward functionality, in the intro before it (IntroConsole)
 * - One-time execution
 * - Complex formatting
 * - Interactive controls
 * - Performance monitoring
 * - Data logging simulation
 * - Color coding systems
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef COMPREHENSIVE_CONSOLE_H
#define COMPREHENSIVE_CONSOLE_H

#include <ConsoleScreen.h>

enum ConsoleMode
{
    MODE_WELCOME,
    MODE_SYSTEM_LOG,
    MODE_DATA_STREAM,
    MODE_INTERACTIVE,
    MODE_PAGING_DEMO,
    MODE_PERFORMANCE,
    MODE_COLOR_DEMO,
    MODE_COUNT
};

class ComprehensiveConsole : public ConsoleScreen
{
private:
    // State management
    ConsoleMode _currentMode;
    unsigned long _lastUpdate;
    unsigned long _modeStartTime;
    uint32_t _messageCount; // Lines of the current mode
    bool _autoMode;

    // Performance tracking
    unsigned long _startTime;
    uint32_t _totalMessages; // Lines of the log, data and performance modes
    float _averageMessageRate;

    // Data simulation
    float _sensorData[5];

    // Paging demonstration
    bool _pagingDemoActive;
    int _pagingStep;

    // Mode-specific methods
    void _switchToMode(ConsoleMode newMode);
    void _runWelcomeMode();
    void _runSystemLogMode();
    void _runDataStreamMode();
    void _runInteractiveMode();
    void _runPagingDemo();
    void _runPerformanceMode();
    void _runColorDemo();

    // Helper methods
    void _showModeMenu();
    void _showControls();
    void _updateSensorData();
    void _addLogMessage(int level, const __FlashStringHelper *message);
    void _printTag(uint16_t color, const __FlashStringHelper *tag);
    void _showSystemInfo();
    void _demonstratePagingModes();
    void _showColorPalette();
    void _addFormattedData();
    void _showPerformanceStats();
    void _blankLine(); // A blank line between parts of the first text, left out on a small display

protected:
    // Override one-time execution
    void _executeOnce() override;

public:
    ComprehensiveConsole();

    // Override ConsoleScreen methods
    void loop() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
};

#endif /* COMPREHENSIVE_CONSOLE_H */
