/*
 * InfoScreen.h - The System Information screen of the ComprehensiveButtonScreen example
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef INFO_SCREEN_H
#define INFO_SCREEN_H

#include <ConsoleScreen.h>

class InfoScreen : public ConsoleScreen
{
protected:
    void _executeOnce() override;

public:
    InfoScreen();

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
};

#endif /* INFO_SCREEN_H */
