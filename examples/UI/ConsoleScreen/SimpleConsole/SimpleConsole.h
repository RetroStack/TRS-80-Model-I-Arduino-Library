/*
 * SimpleConsole.h - Basic ConsoleScreen Implementation
 *
 * Demonstrates fundamental ConsoleScreen features:
 * - Text output with colors
 * - Page turning
 * - Basic user interaction
 * - Simple status updates
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef SIMPLE_CONSOLE_H
#define SIMPLE_CONSOLE_H

#include <ConsoleScreen.h>

class SimpleConsole : public ConsoleScreen
{
private:
    unsigned long _lastUpdate;
    uint32_t _messageCount; // Status messages since the start or the last clear

    // Helper methods
    void _showWelcomeMessage();
    void _addStatusMessage();
    void _showControls();
    void _printTag(uint16_t color, const __FlashStringHelper *tag);
    void _blankLine(); // A blank line between parts of the welcome text, left out on a small display

protected:
    // One-time initialization after screen opens
    void _executeOnce() override;

public:
    SimpleConsole();

    // Override ConsoleScreen methods
    void loop() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
};

#endif /* SIMPLE_CONSOLE_H */
