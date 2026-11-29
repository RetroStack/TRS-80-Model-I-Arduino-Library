/*
 * SettingsButtonScreen.h - The Advanced Settings button bar of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef SETTINGS_BUTTON_SCREEN_H
#define SETTINGS_BUTTON_SCREEN_H

#include <ButtonScreen.h>

class SettingsButtonScreen : public ButtonScreen
{
private:
    unsigned long _lastUpdate;
    uint8_t _animationFrame;
    char _configBuffer[16]; // A button value put together at run time

protected:
    void _drawContent() override;
    Screen *_getSelectedButtonItemScreen(int index) override;
    const char *_getButtonItemConfigValue(uint8_t index) override;
    bool _isButtonItemEnabled(uint8_t index) const override;

public:
    SettingsButtonScreen();

    void loop() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
};

#endif /* SETTINGS_BUTTON_SCREEN_H */
