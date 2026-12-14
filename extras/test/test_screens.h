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
#include "ButtonScreen.h"
#include "MenuScreen.h"
#include "FakeShield.h"
#include "check.h"
#include <climits>
#include <cstdio>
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

// The text a recorded call printed, behind the ` print "` found at quote and
// before the closing quote
inline std::string printedText(const std::string &call, size_t quote)
{
    return call.substr(quote + 8, call.size() - quote - 9);
}

// The calls the displays recorded so far, a line each, and forget them. With
// textsOnly, the texts that were drawn alone, joined by the separator, as
// "File Browser|> |GAMES"; joined by "", a console line, which a display
// records a character at a time, reads as one text.
inline std::string takeCalls(bool textsOnly = false, const char *separator = "|")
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
            text += (text.empty() ? "" : separator) + printedText(call, quote);
        }
    }
    gfxCalls().clear();
    return text;
}

inline std::string takeTexts(const char *separator = "|") { return takeCalls(true, separator); }

// How often a text, such as a text of calls, holds another one
inline size_t countOf(const std::string &text, const std::string &part)
{
    size_t count = 0;
    for (size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1))
    {
        count++;
    }
    return count;
}

// Whether a text holds another one
inline bool holds(const std::string &text, const char *part)
{
    return text.find(part) != std::string::npos;
}

// The texts one display printed in a text of calls after its own cursor was
// set on a row from fromY down, joined by the separator. Only the lines of
// that display count: a display "A" is not one named "AB".
inline std::string printedOn(const std::string &calls, const std::string &display, int fromY = INT_MIN, const char *separator = "|")
{
    const std::string prefix = display + " ";
    std::string texts;
    int x = 0, y = -1;
    for (size_t at = 0; at < calls.size();)
    {
        size_t end = calls.find('\n', at);
        end = (end == std::string::npos) ? calls.size() : end;
        const std::string line = calls.substr(at, end - at);
        at = end + 1;

        const size_t quote = line.find(" print \"");
        if (line.compare(0, prefix.size(), prefix) != 0 || sscanf(line.c_str() + display.size(), " setCursor %d %d", &x, &y) == 2)
        {
            continue;
        }
        if (quote != std::string::npos && y >= fromY)
        {
            texts += (texts.empty() ? "" : separator) + printedText(line, quote);
        }
    }
    return texts;
}

// The panel of these tests is 320x240, and its footer starts at this row
const int16_t FOOTER_TOP = 208;

// The texts drawn since the calls were last taken whose cursor was set on a
// row from one to before another, as takeTexts() gives them, joined by the
// separator; every call is forgotten
inline std::string takeTextsOf(int16_t fromY, int16_t toY, const char *separator = "|")
{
    std::string text;
    int x = 0, y = -1;
    for (const std::string &call : gfxCalls())
    {
        const size_t cursor = call.find(" setCursor ");
        const size_t quote = call.find(" print \"");
        if (cursor != std::string::npos)
        {
            sscanf(call.c_str() + cursor + 11, "%d %d", &x, &y);
        }
        else if (quote != std::string::npos && y >= fromY && y < toY)
        {
            text += (text.empty() ? "" : separator) + printedText(call, quote);
        }
    }
    gfxCalls().clear();
    return text;
}

// The texts of a screen drawn again in full: above the footer, which are its
// header and its rows with their marks and values, or those of the footer
inline std::string shown(ContentScreen *screen)
{
    takeCalls();
    screen->refresh();
    return takeTextsOf(0, FOOTER_TOP);
}

inline std::string hints(ContentScreen *screen)
{
    takeCalls();
    screen->refresh();
    return takeTextsOf(FOOTER_TOP, 240);
}

// CHECK that a text is the one expected; a failure shows both
inline void checkText(const std::string &actual, const std::string &expected, const char *message)
{
    CHECK(actual == expected, message);
    if (actual != expected)
    {
        printf("       expected \"%s\"\n       got      \"%s\"\n", expected.c_str(), actual.c_str());
    }
}

// A logger that takes every line and keeps none
class QuietLogger : public ILogger
{
public:
    void info(const char *, ...) override {}
    void warn(const char *, ...) override {}
    void err(const char *, ...) override {}
    void debug(const char *, ...) override {}
    size_t write(uint8_t) override { return 1; }
    size_t write(const uint8_t *, size_t size) override { return size; }
};

// A logger that keeps each line it is given, as "level message" and a line feed
class KeptLines : public QuietLogger
{
public:
    std::string lines;

protected:
    void _logFormatted(Level level, const char *message) override
    {
        lines += std::to_string((int)level) + " " + message + "\n";
    }

public:
    // The lines of level LOGGER_LEVEL_ERROR
    std::string errors() const
    {
        std::string kept;
        size_t start = 0;
        while (start < lines.size())
        {
            size_t end = lines.find('\n', start) + 1;
            if (lines.compare(start, 2, "3 ") == 0)
            {
                kept += lines.substr(start, end - start);
            }
            start = end;
        }
        return kept;
    }
};

// An adapter that LoggerScreen::asLogger() handed out, kept for the whole run
// as a sketch keeps its pointer. LoggerScreen never deletes an adapter, so one
// whose pointer a test dropped would be a leak to LeakSanitizer. The list is
// never destroyed, as events() is not: a destructor at exit would drop the
// pointers before the leak check runs.
inline ILogger *keptAdapter(ILogger *adapter)
{
    static std::vector<ILogger *> &kept = *new std::vector<ILogger *>;
    kept.push_back(adapter);
    return adapter;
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

// A menu that notes which item was activated. A test disables items by a bit
// each; with showValues, item 1 has a value from RAM and item 2 one from flash.
class MenuProbe : public MenuScreen
{
protected:
    Screen *_getSelectedMenuItemScreen(int index) override
    {
        note("menu item " + std::to_string(index));
        return nullptr;
    }

    bool _isMenuItemEnabled(uint8_t index) const override { return (disabled & (1u << index)) == 0; }
    const char *_getMenuItemConfigValue(uint8_t index) override { return (showValues && index == 1) ? value : nullptr; }
    const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override { return (showValues && index == 2) ? F("Auto") : nullptr; }

public:
    uint16_t disabled;
    bool showValues;
    const char *value; // The value of item 1 while showValues holds

    explicit MenuProbe(const char *title) : disabled(0), showValues(false), value("On") { setTitle(title); }
    uint8_t selected() const { return _getSelectedMenuItemIndex(); }
    void select(uint8_t index) { _setSelectedMenuItemIndex(index); }
    const char *item(uint8_t index) const { return _getMenuItem(index); }
};

// The same for a row of buttons, which are the button labels of the screen
class ButtonProbe : public ButtonScreen
{
protected:
    void _drawContent() override { drawText(0, 0, "Buttons", UI_COLOR_SCREEN_FG); }

    Screen *_getSelectedButtonItemScreen(int index) override
    {
        note("button " + std::to_string(index));
        return nullptr;
    }

    bool _isButtonItemEnabled(uint8_t index) const override { return (disabled & (1u << index)) == 0; }
    const char *_getButtonItemConfigValue(uint8_t index) override { return (showValues && index == 1) ? "On" : nullptr; }
    const __FlashStringHelper *_getButtonItemConfigValueF(uint8_t index) override { return (showValues && index == 2) ? F("Auto") : nullptr; }

public:
    uint16_t disabled;
    bool showValues;

    explicit ButtonProbe(const char *title) : disabled(0), showValues(false) { setTitle(title); }
    uint8_t selected() const { return _getSelectedButtonItemIndex(); }
    void select(uint8_t index) { _setSelectedButtonItemIndex(index); }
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

// Time passing with nobody at the controls, with M1Shield looking every 50 ms
inline void idle(unsigned long ms)
{
    for (unsigned long waited = 0; waited < ms; waited += 50)
    {
        fakeAdvance(50);
        M1Shield.loop();
    }
}

// Put a press of a button on the tape: down after a time, up again a time later
inline void tapePress(unsigned long afterMs, uint8_t pin, unsigned long heldMs = 100)
{
    fakeTape(afterMs, pin, LOW);
    fakeTape(afterMs + heldMs, pin, HIGH);
}

// Put the card of the tests into the slot. Its entries are not in the order
// of their names, so that a listing has to sort them:
//
//   /README.TXT
//   /DOCS/MANUAL.TXT
//   /GAMES/ADVENT/                 an empty folder
//   /GAMES/ARCADE/INVADERS.CMD     600 bytes that count up
//   /GAMES/ARCADE/README.TXT
//   /GAMES/DANCING.BAS
//   /GAMES/ZORK.TXT                60 lines, every tenth longer than a panel is wide
//   /GAMES/.HIDDEN                 a hidden file
//   /GAMES.OLD/PONG.CMD            a folder with a dot in its name
//   /GAMESAVE/SLOT1.SAV            a folder whose name starts like /GAMES
inline void loadCard()
{
    std::string program, story;
    for (unsigned i = 0; i < 600; i++)
    {
        program += (char)i;
    }
    for (unsigned line = 1; line <= 60; line++)
    {
        story += "Line " + std::to_string(line) + ((line % 10 == 0) ? " of a story that goes on and on, well past the right edge of every panel there is to read it on" : " of the story") + "\n";
    }

    FakeCard &card = fakeCard();
    card.erase();
    card.inserted = true;
    card.staleBlock = false;
    card.addFolder("/GAMESAVE");
    card.addFile("/README.TXT", "TRS-80 Model I\n");
    card.addFolder("/GAMES");
    card.addFolder("/GAMES.OLD");
    card.addFolder("/DOCS");
    card.addFile("/DOCS/MANUAL.TXT", "Manual\n");
    card.addFile("/GAMESAVE/SLOT1.SAV", "saved");
    card.addFile("/GAMES.OLD/PONG.CMD", "pong");
    card.addFile("/GAMES/ZORK.TXT", story);
    card.addFile("/GAMES/.HIDDEN", "hidden");
    card.addFolder("/GAMES/ARCADE");
    card.addFile("/GAMES/DANCING.BAS", "10 PRINT \"DANCING DEMON\"\n20 GOTO 10\n");
    card.addFolder("/GAMES/ADVENT");
    card.addFile("/GAMES/ARCADE/README.TXT", "Shoot them all\n");
    card.addFile("/GAMES/ARCADE/INVADERS.CMD", program);
}

// ---------- The sources of the suite

void testScreenFlow();  // test_screens_flow.cpp: setScreen(), the back screen, alert() and confirm()
void testScreenLists(); // test_screens_lists.cpp: the selection in a menu and in a row of buttons, a confined file browser
void testScreenViewers(); // test_screens_viewers.cpp: the two file viewers on the card of the test
int traceScreens();     // test_screens_trace.cpp: the draw-call trace of the screen layer, written to stdout; the exit code for main()

#endif /* TEST_SCREENS_H */
