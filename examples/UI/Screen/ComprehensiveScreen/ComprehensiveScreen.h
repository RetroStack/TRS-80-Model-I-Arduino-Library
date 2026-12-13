/*
 * ComprehensiveScreen.h - Complete demonstration of Screen base class capabilities
 *
 * This shows the main features of the Screen class and acts as a menu
 * to switch to individual demo screens.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef COMPREHENSIVE_SCREEN_H
#define COMPREHENSIVE_SCREEN_H

#include <Arduino.h>
#include <Screen.h>

/*
 * ComprehensiveScreen
 *
 * A menu screen that demonstrates Screen capabilities and allows switching
 * to individual demo screens. This follows the proper pattern of creating
 * new Screen instances when needed, rather than managing them as member variables.
 */
class ComprehensiveScreen : public Screen
{
private:
    // Track which demo we're currently showing
    int _currentDemo;

    // Track screen state for lifecycle demonstration. The count of openings is
    // shared by every list: each return from a demo creates a new one.
    unsigned long _activationTime;
    static int _screenActivations;

    // Utility methods for demo functionality
    void _drawDemoRows(); // The rows of the demos, over the old ones
    Screen *_launchSelectedDemo();
    const __FlashStringHelper *_getDemoName(int demo); // Name of a demo, held in flash

protected:
    // Core Screen method that EVERY screen must implement
    void _drawScreen() override;

public:
    ComprehensiveScreen();

    // Core Screen methods that EVERY screen must implement
    void loop() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;

    // Lifecycle methods that screens can override for advanced behavior
    bool open() override;
    void close() override;
};

#endif /* COMPREHENSIVE_SCREEN_H */
