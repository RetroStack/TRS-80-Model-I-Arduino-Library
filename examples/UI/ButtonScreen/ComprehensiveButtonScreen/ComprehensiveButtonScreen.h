/*
 * ComprehensiveButtonScreen.h - The main button bar of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef COMPREHENSIVE_BUTTON_SCREEN_H
#define COMPREHENSIVE_BUTTON_SCREEN_H

#include <ButtonScreen.h>

class ComprehensiveButtonScreen : public ButtonScreen
{
private:
    char _configBuffer[16]; // A button value put together at run time

protected:
    void _drawContent() override;
    Screen *_getSelectedButtonItemScreen(int index) override;
    const __FlashStringHelper *_getButtonItemConfigValueF(uint8_t index) override;
    const char *_getButtonItemConfigValue(uint8_t index) override;
    bool _isButtonItemEnabled(uint8_t index) const override;

public:
    ComprehensiveButtonScreen();
};

#endif /* COMPREHENSIVE_BUTTON_SCREEN_H */
