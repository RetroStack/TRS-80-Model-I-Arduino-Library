/*
 * ComprehensiveMenuScreen.h - Settings menu with config values, disabled items and a submenu
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef COMPREHENSIVE_MENU_SCREEN_H
#define COMPREHENSIVE_MENU_SCREEN_H

#include <MenuScreen.h>

class ComprehensiveMenuScreen : public MenuScreen
{
private:
    // Configuration settings that will be displayed and managed
    bool _soundEnabled;  // Sound effects on/off
    uint8_t _difficulty; // 0=Easy, 1=Normal, 2=Hard
    uint16_t _timeout;   // Screen timeout in seconds (5-60)
    uint8_t _brightness; // Brightness percentage (10-100)
    bool _autoSave;      // Auto save feature on/off
    uint8_t _language;   // 0=English, 1=Spanish, 2=French

    // Buffer for numeric values (shared to save memory)
    char _numericBuffer[16];

    // Helper methods for setting adjustments
    void _toggleSound();
    void _cycleDifficulty();
    void _adjustTimeout(int delta);
    void _adjustBrightness(int delta);
    void _toggleAutoSave();
    void _cycleLanguage();
    void _resetToDefaults();
    void _showUserFeedbackDemo();

protected:
    // Required MenuScreen virtual method - handles item selection
    Screen *_getSelectedMenuItemScreen(int index) override;

    // Optional MenuScreen virtual methods - provide configuration values, as
    // a flash string or, where that answers nullptr, as a string in SRAM
    const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override;
    const char *_getMenuItemConfigValue(uint8_t index) override;

    // Optional MenuScreen virtual method - controls item enabled/disabled state
    bool _isMenuItemEnabled(uint8_t index) const override;

public:
    // Constructor - sets up the menu with all items and initial settings
    ComprehensiveMenuScreen();

    // Destructor - default is fine since we don't allocate anything special
    virtual ~ComprehensiveMenuScreen() = default;

    // Optional MenuScreen virtual method - custom loop processing
    void loop() override;
};

#endif /* COMPREHENSIVE_MENU_SCREEN_H */
