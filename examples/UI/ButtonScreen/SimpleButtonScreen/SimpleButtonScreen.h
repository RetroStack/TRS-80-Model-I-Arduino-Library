/*
 * SimpleButtonScreen.h - The bar of six buttons of the SimpleButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef SIMPLE_BUTTON_SCREEN_H
#define SIMPLE_BUTTON_SCREEN_H

#include <ButtonScreen.h>

class SimpleButtonScreen : public ButtonScreen
{
protected:
    void _drawContent() override;
    Screen *_getSelectedButtonItemScreen(int index) override;
    const __FlashStringHelper *_getButtonItemConfigValueF(uint8_t index) override;
    bool _isButtonItemEnabled(uint8_t index) const override;

public:
    SimpleButtonScreen();
};

#endif /* SIMPLE_BUTTON_SCREEN_H */
