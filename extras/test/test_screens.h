/*
 * test_screens.h - What the sources of test_screens share
 *
 * The shield of the test, and the way a check reads what happened on it: the
 * calls the displays recorded, taken as one text and forgotten with that.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_SCREENS_H
#define TEST_SCREENS_H

#include "M1Shield.h"
#include "FakeShield.h"
#include "check.h"
#include <string>
#include <vector>

// ---------- What happened

// The calls the displays recorded so far, a line each, and forget them. With
// textsOnly, the texts that were drawn alone, as "File Browser|> |GAMES".
inline std::string takeCalls(bool textsOnly = false)
{
    std::string text;
    for (const std::string &call : gfxCalls())
    {
        const size_t quote = call.find(" print \"");
        if (!textsOnly)
        {
            text += call + "\n";
        }
        else if (quote != std::string::npos)
        {
            text += (text.empty() ? "" : "|") + call.substr(quote + 8, call.size() - quote - 9);
        }
    }
    gfxCalls().clear();
    return text;
}

inline std::string takeTexts() { return takeCalls(true); }

// CHECK that a text is the one expected; a failure shows both
inline void checkText(const std::string &actual, const std::string &expected, const char *message)
{
    CHECK(actual == expected, message);
    if (actual != expected)
    {
        printf("       expected \"%s\"\n       got      \"%s\"\n", expected.c_str(), actual.c_str());
    }
}

// ---------- The screens

// A screen that draws nothing: what a test starts from, so that
// M1Shield.loop() has a screen to call
class BlankScreen : public Screen
{
protected:
    void _drawScreen() override {}

public:
    void loop() override {}
    Screen *actionTaken(ActionTaken, int8_t, int8_t) override { return nullptr; }
};

// ---------- The shield

// Start over on a display of a size: nobody at the controls, this display
// the only render target, a blank screen the current one, and nothing
// recorded. The display is kept for the whole run, because M1Shield holds
// on to its provider and reaches for it once more behind main().
inline FakeDisplay &startShield(const char *name, uint16_t width, uint16_t height, bool monochrome = false)
{
    static std::vector<FakeDisplay *> &displays = *new std::vector<FakeDisplay *>;
    displays.push_back(new FakeDisplay(name, width, height, monochrome));

    fakeBoardReset();
    M1Shield.deactivateJoystick();
    M1Shield.getRenderManager().clearRenderTargets();
    M1Shield.begin(*displays.back());
    M1Shield.setScreen(new BlankScreen());

    // A pass well after the last press, so that every button counts as let go
    fakeAdvance(100);
    M1Shield.loop();
    M1Shield.wasJoystickPressed();

    gfxCalls().clear();
    return *displays.back();
}

#endif /* TEST_SCREENS_H */
