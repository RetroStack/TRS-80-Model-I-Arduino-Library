/*
 * TargetsScreen.h - Lists the registered render targets and toggles them
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TARGETS_SCREEN_H
#define TARGETS_SCREEN_H

#include <ContentScreen.h>

class RenderTarget;

class TargetsScreen : public ContentScreen
{
private:
    uint8_t _selected;           // Index of the highlighted render target
    RenderTarget *_switchingOff; // The target that draws its last frame, which shows it as off

protected:
    void _drawContent() override;

public:
    TargetsScreen();

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
};

#endif /* TARGETS_SCREEN_H */
