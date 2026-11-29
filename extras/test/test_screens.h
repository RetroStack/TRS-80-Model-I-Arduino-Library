/*
 * test_screens.h - What the sources of test_screens share
 *
 * The shield of the test, screens that note what is done to them, and the
 * ways a check reads what happened: the events of the screens and the calls
 * the displays recorded, each taken as one text and forgotten with that.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef TEST_SCREENS_H
#define TEST_SCREENS_H

#include "M1Shield.h"
#include "ContentScreen.h"
#include "FakeShield.h"
#include "check.h"
#include <functional>
#include <string>
#include <vector>

// ---------- What happened

// What the probe screens did, in the order they did it. Never destroyed:
// M1Shield deletes its last screen behind main().
inline std::vector<std::string> &events()
{
    static std::vector<std::string> &noted = *new std::vector<std::string>;
    return noted;
}

inline void note(const std::string &event) { events().push_back(event); }

// The events so far as one text, "A open; A close", and forget them
inline std::string takeEvents()
{
    std::string text;
    for (const std::string &event : events())
    {
        text += (text.empty() ? "" : "; ") + event;
    }
    events().clear();
    return text;
}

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

// The buttons and directions of an input by name, "MENU" or "LEFT+SELECT"
inline std::string actionName(uint16_t action)
{
    static const char *const NAMES[] = {"stick-left", "stick-right", "stick-up", "stick-down", "stick-up-left", "stick-up-right", "stick-down-left",
                                        "stick-down-right", "MENU", "LEFT", "RIGHT", "UP", "DOWN", "JOYSTICK", "SELECT"};
    std::string name;
    for (uint8_t bit = 0; bit < 15; bit++)
    {
        if (action & (1u << bit))
        {
            name += std::string(name.empty() ? "" : "+") + NAMES[bit];
        }
    }
    return name;
}

// ---------- The screens

// A screen that draws nothing and notes nothing: what a test starts from, so
// that M1Shield.loop() has a screen to call and the screen a test sets first
// replaces one that is quiet
class BlankScreen : public Screen
{
protected:
    void _drawScreen() override {}

public:
    void loop() override {}
    Screen *actionTaken(ActionTaken, int8_t, int8_t) override { return nullptr; }
};

// A screen that notes what is done to it under its name, which is its title
// and its content as well, and runs what a test hooks into it
class ProbeScreen : public ContentScreen
{
protected:
    void _drawContent() override { drawText(0, 0, name.c_str(), UI_COLOR_SCREEN_FG); }

public:
    std::string name;
    bool opens;                                    // What open() answers; a probe that does not open leaves it to M1Shield to activate it
    std::function<void()> onOpen;                  // Run inside open()
    std::function<void()> onClose;                 // Run inside close()
    std::function<void()> onLoop;                  // Run inside loop()
    std::function<Screen *(ActionTaken)> onAction; // Run for an input that did not lead back; what it returns is what actionTaken() returns

    explicit ProbeScreen(const char *probeName) : name(probeName), opens(true) { setTitle(probeName); }
    ~ProbeScreen() override { note(name + " deleted"); }

    bool open() override
    {
        note(name + " open");
        if (onOpen)
        {
            onOpen();
        }
        return opens && ContentScreen::open();
    }

    void close() override
    {
        note(name + " close");
        if (onClose)
        {
            onClose();
        }
        ContentScreen::close();
    }

    void loop() override
    {
        ContentScreen::loop();
        if (onLoop)
        {
            onLoop();
        }
    }

    // The menu button leads back where a back screen is set, as on the screens of the library
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override
    {
        const bool offCenter = (offsetX != 0 || offsetY != 0);
        note(name + " " + actionName(action) + (offCenter ? " at " + std::to_string(offsetX) + "," + std::to_string(offsetY) : ""));

        Screen *result;
        if (!_beginAction(action, result))
        {
            return result;
        }
        return onAction ? onAction(action) : nullptr;
    }
};

// ---------- The shield

// Nobody at the controls: every pin at rest, the tape empty, and a pass well
// after the last press, so that every button counts as let go
inline void settle()
{
    fakeBoardReset();
    fakeAdvance(100);
    M1Shield.loop();
    M1Shield.wasJoystickPressed();
}

// Start over on a display of a size: nobody at the controls, this display
// the only render target, a blank screen the current one, and nothing noted
// or recorded. The display is kept for the whole run, because M1Shield holds
// on to its provider and reaches for it once more behind main().
inline FakeDisplay &startShield(const char *name, uint16_t width, uint16_t height, bool monochrome = false)
{
    static std::vector<FakeDisplay *> &displays = *new std::vector<FakeDisplay *>;
    displays.push_back(new FakeDisplay(name, width, height, monochrome));

    settle();
    M1Shield.deactivateJoystick();
    M1Shield.getRenderManager().clearRenderTargets();
    M1Shield.begin(*displays.back());
    M1Shield.setScreen(new BlankScreen());

    events().clear();
    gfxCalls().clear();
    return *displays.back();
}

// One press of a button as M1Shield.loop() sees it: down for one pass, then
// up for long enough to count as let go
inline void press(uint8_t pin)
{
    fakeBoard().input[pin] = LOW;
    M1Shield.loop();
    fakeBoard().input[pin] = HIGH;
    fakeAdvance(100);
    M1Shield.loop();
}

// Put a press of a button on the tape: down after a time, up again a time later
inline void tapePress(unsigned long afterMs, uint8_t pin, unsigned long heldMs = 100)
{
    fakeTape(afterMs, pin, LOW);
    fakeTape(afterMs + heldMs, pin, HIGH);
}

// ---------- The sources of the suite

void testScreenFlow(); // test_screens_flow.cpp: setScreen(), the back screen, alert() and confirm()

#endif /* TEST_SCREENS_H */
