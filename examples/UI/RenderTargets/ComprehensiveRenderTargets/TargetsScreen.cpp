/*
 * TargetsScreen.cpp - Lists the registered render targets and toggles them
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <M1Shield.h>
#include <RenderManager.h>
#include <RenderTarget.h>
#include <UITheme.h> // uiCharWidth(), UI_COLOR_SCREEN_BG
#include "TargetsScreen.h"

// Whether a panel other than this target is switched on. A target without a
// provider, such as the serial mirror, is not a panel: nobody looks at it.
static bool otherPanelEnabled(RenderManager &targets, const RenderTarget *except)
{
    for (uint8_t i = 0; i < targets.getRenderTargetCount(); i++)
    {
        RenderTarget *target = targets.getRenderTarget(i);
        if (target != nullptr && target != except && target->isEnabled() && target->getProvider() != nullptr)
        {
            return true;
        }
    }
    return false;
}

TargetsScreen::TargetsScreen() : ContentScreen(), _selected(0), _switchingOff(nullptr)
{
    setTitleF(F("Render Targets"));

    // The footer names the controls of this screen, in the notation of the
    // library's own hints. This is the only screen, so it offers no exit.
    const __FlashStringHelper *buttons[] = {F("[^v] Move"), F("[S] Toggle")};
    setButtonItemsF(buttons, 2);
}

void TargetsScreen::_drawContent()
{
    RenderManager &targets = M1Shield.getRenderManager();
    const uint8_t count = targets.getRenderTargetCount();

    const uint8_t rowHeight = isSmallDisplay() ? 10 : 16;
    const uint8_t textSize = isSmallDisplay() ? 1 : 2;

    // drawText() takes positions relative to the content area
    const uint16_t contentHeight = _getContentHeight();
    uint16_t x = 2;
    uint16_t y = 2;

    for (uint8_t i = 0; i < count; i++)
    {
        RenderTarget *target = targets.getRenderTarget(i);
        if (!target)
        {
            continue;
        }

        // A target whose row does not fit the content area is left out
        if (y + rowHeight > contentHeight)
        {
            break;
        }

        // "> " marks the highlighted row, "[x]" its enabled state, which the
        // target being switched off already shows as off. A row wider than
        // the content area ends in "...". The text has the background color
        // of the content area, so a row drawn again covers its old marks
        // without the area being cleared first.
        String row = (i == _selected) ? F("> ") : F("  ");
        row += (target->isEnabled() && target != _switchingOff) ? F("[x] ") : F("[ ] ");
        row += target->getName();

        Adafruit_GFX &gfx = M1Shield.getGFX();
        gfx.setTextColor(M1Shield.convertColor(0xFFFF), M1Shield.convertColor(UI_COLOR_SCREEN_BG));
        gfx.setTextSize(textSize);
        _drawTruncatedText(row.c_str(), _getContentLeft() + x, _getContentTop() + y,
                           _getContentWidth() - x, uiCharWidth(textSize), false);
        y += rowHeight;

        if (!isSmallDisplay() && y + 10 <= contentHeight)
        {
            String size = F("      ");
            size += String(target->getScreenWidth());
            size += 'x';
            size += String(target->getScreenHeight());

            drawText(x, y, size.c_str(), 0x7BEF, 1);
            y += 10;
        }
    }

    if (count == 0)
    {
        drawTextF(x, y, F("No render targets"), 0xFFFF, textSize);
    }
}


Screen *TargetsScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    (void)offsetX;
    (void)offsetY;

    RenderManager &targets = M1Shield.getRenderManager();
    const uint8_t count = targets.getRenderTargetCount();
    if (count == 0)
    {
        return nullptr;
    }

    // A move or a switch changes the rows only: they are drawn again over
    // themselves, and header and footer stay as they are
    if (action & (BUTTON_UP | JOYSTICK_UP))
    {
        _selected = (_selected == 0) ? (count - 1) : (_selected - 1);
        _refreshContent();
    }
    else if (action & (BUTTON_DOWN | JOYSTICK_DOWN))
    {
        _selected = (_selected + 1) % count;
        _refreshContent();
    }
    else if (action & (BUTTON_SELECT | BUTTON_LEFT))
    {
        RenderTarget *target = targets.getRenderTarget(_selected);
        if (target)
        {
            // The only panel that is on stays on: switched off, it would
            // show this screen no more, and nothing could be seen to switch
            // it on again
            if (target->isEnabled() && target->getProvider() != nullptr &&
                !otherPanelEnabled(targets, target))
            {
                notifyF(F("Last panel stays on"), 2000);
                return nullptr;
            }

            // Toggling the primary is allowed: it stops being drawn and
            // pushed, but it remains the layout authority.
            if (target->isEnabled())
            {
                // Redraw with the target as off while it is still on, so
                // that the last picture it keeps shows it as off, and so
                // does every other enabled target
                _switchingOff = target;
                _refreshContent();
                target->setEnabled(false);
                _switchingOff = nullptr;
            }
            else
            {
                // Redraw so the change is visible on every enabled target,
                // this one among them
                target->setEnabled(true);
                _refreshContent();
            }
        }
    }

    return nullptr;
}
