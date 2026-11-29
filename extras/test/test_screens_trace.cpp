/*
 * test_screens_trace.cpp - The draw-call trace of the screen layer
 *
 * Part of test_screens. `test_screens --trace` runs a fixed list of
 * scenarios in place of the checks and writes to stdout every call the
 * displays recorded in them: each screen class opened, stepped through a
 * fixed sequence of inputs and closed, on every supported panel geometry and
 * once on two panels. Nothing in it depends on an address or on real time,
 * so two builds that draw the same write the same trace, and a diff of the
 * traces of two commits shows each call one of them draws differently.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "test_screens.h"
#include "BinaryFileViewer.h"
#include "ConsoleScreen.h"
#include "DisplayRenderTarget.h"
#include "FileBrowser.h"
#include "LoggerScreen.h"
#include "TextFileViewer.h"
#include <cstring>
#include <initializer_list>

namespace
{
    // A panel the scenarios are drawn on; withSecond adds a 128x64 1-bit
    // panel as a second render target behind it
    struct Geometry
    {
        const char *name;
        uint16_t width;
        uint16_t height;
        bool monochrome;
        bool withSecond;
    };

    const Geometry GEOMETRIES[] = {
        {"128x64 mono", 128, 64, true, false},
        {"160x128", 160, 128, false, false},
        {"240x240", 240, 240, false, false},
        {"320x170", 320, 170, false, false},
        {"320x240", 320, 240, false, false},
        {"480x320", 480, 320, false, false},
        {"320x240 and 128x64 mono", 320, 240, false, true},
    };

    // Write what the displays recorded and the screens noted since the step
    // before, under a line that names the step that led to it, and forget it
    void flush(const std::string &step)
    {
        printf("-- %s\n", step.c_str());
        for (const std::string &call : gfxCalls())
        {
            printf("%s\n", call.c_str());
        }
        for (const std::string &event : events())
        {
            printf("note %s\n", event.c_str());
        }
        gfxCalls().clear();
        events().clear();
    }

    // Presses of buttons by their names, one after the other, each with what it led to
    void steps(std::initializer_list<const char *> names)
    {
        static const struct
        {
            const char *name;
            uint8_t pin;
        } BUTTONS[] = {{"MENU", FAKE_PIN_MENU}, {"SELECT", FAKE_PIN_SELECT}, {"LEFT", FAKE_PIN_LEFT}, {"RIGHT", FAKE_PIN_RIGHT}, {"UP", FAKE_PIN_UP}, {"DOWN", FAKE_PIN_DOWN}};

        for (const char *name : names)
        {
            for (const auto &button : BUTTONS)
            {
                if (strcmp(button.name, name) == 0)
                {
                    press(button.pin);
                }
            }
            flush(name);
        }
    }

    // Time passing, with M1Shield looking every 50 ms
    void wait(unsigned long ms)
    {
        for (unsigned long waited = 0; waited < ms; waited += 50)
        {
            fakeAdvance(50);
            M1Shield.loop();
        }
        flush("wait " + std::to_string(ms) + " ms");
    }

    // Make a screen the current one, and what opening it drew
    template <typename T>
    T *open(T *screen)
    {
        M1Shield.setScreen(screen);
        flush("open");
        return screen;
    }

    // A screen that draws on each display itself, as Screen leaves it to a subclass
    class TraceScreen : public Screen
    {
    protected:
        void _drawScreen() override
        {
            Adafruit_GFX &gfx = M1Shield.getGFX();
            gfx.fillScreen(M1Shield.convertColor(UI_COLOR_SCREEN_BG));
            gfx.drawRect(0, 0, (int16_t)M1Shield.getScreenWidth(), (int16_t)M1Shield.getScreenHeight(), M1Shield.convertColor(UI_COLOR_SCREEN_FG));
            gfx.setCursor(2, 2);
            gfx.print(isSmallDisplay() ? "small" : "large");
        }

    public:
        void loop() override {}

        Screen *actionTaken(ActionTaken action, int8_t, int8_t) override
        {
            note("Screen " + actionName(action));
            return nullptr;
        }
    };

    void traceScreen()
    {
        Screen *screen = open(new TraceScreen());
        steps({"SELECT"});
        screen->refresh();
        flush("refresh()");
    }

    void traceContentScreen()
    {
        static const char *const LABELS[] = {"Back", "Next"};

        ProbeScreen *screen = open(new ProbeScreen("Content"));
        steps({"SELECT"});
        screen->setProgressValue(40);
        flush("setProgressValue(40)");
        screen->notify("Saved");
        flush("notify()");
        wait(3500);
        tapePress(50, FAKE_PIN_SELECT);
        screen->alert("Disk full");
        flush("alert() and SELECT");
        tapePress(50, FAKE_PIN_RIGHT);
        screen->confirm("Delete file?");
        flush("confirm() and RIGHT");
        screen->setButtonItems(LABELS, 2);
        flush("setButtonItems()");
        steps({"MENU"});
    }

    void traceMenuScreen()
    {
        static const char *const ITEMS[] = {"Zero", "One", nullptr, "Three", "", "Five", "Six", "Seven", "Eight"};

        MenuProbe *menu = new MenuProbe("Menu");
        menu->disabled = (1u << 0) | (1u << 5);
        menu->showValues = true;
        menu->setMenuItems(ITEMS, 9);
        open(menu);
        steps({"DOWN", "DOWN", "DOWN", "DOWN", "DOWN", "UP", "UP", "SELECT", "MENU"});
    }

    void traceButtonScreen()
    {
        static const char *const BUTTONS[] = {"Zero", "One", "Two", "Three", "Four"};

        ButtonProbe *buttons = new ButtonProbe("Buttons");
        buttons->disabled = 1u << 3;
        buttons->showValues = true;
        buttons->setButtonItems(BUTTONS, 5);
        open(buttons);
        steps({"RIGHT", "RIGHT", "RIGHT", "RIGHT", "LEFT", "LEFT", "SELECT", "MENU"});
    }

    // Down into /GAMES/ARCADE, a file viewed and back, up again, and into
    // and out of an empty folder
    void traceFileBrowser()
    {
        open(new FileBrowser("/"));
        steps({"DOWN", "SELECT", "DOWN", "DOWN", "SELECT", "DOWN", "DOWN", "SELECT", "MENU", "UP", "UP", "SELECT", "UP", "SELECT", "SELECT", "MENU"});
    }

    void traceConsoleScreen()
    {
        ConsoleScreen *console = new ConsoleScreen();
        console->setTitle("Console");
        open(console);
        console->print("Hello, Model I\n");
        flush("print()");
        console->setTextColor(0x07E0);
        console->print("A line that is longer than any panel is wide, so that the console has to wrap it\n");
        console->print("Tab\there\n");
        flush("setTextColor() and print()");
        for (unsigned line = 1; line <= 40; line++)
        {
            char text[16];
            snprintf(text, sizeof(text), "Line %u\n", line);
            console->print(text);
        }
        flush("print() of 40 lines");
        steps({"RIGHT"});
        console->cls();
        flush("cls()");
        steps({"MENU"});
    }

    // The console scenario above with its texts held in flash: print(F())
    // and println(F()) take them in parts, and a line of up to 30 characters
    // is one write(). Lines of 31 and 32 characters end where the line end
    // no longer fits the part, and an empty text prints nothing.
    void traceConsoleScreenFlash()
    {
        ConsoleScreen *console = new ConsoleScreen();
        console->setTitle("Console");
        open(console);
        console->print(F("Hello, Model I\n"));
        flush("print(F())");
        console->setTextColor(0x07E0);
        console->println(F("A line that is longer than any panel is wide, so that the console has to wrap it"));
        console->println(F("Tab\there"));
        console->println(F("Thirty-one characters, exactly."));
        console->println(F("Thirty-two characters, just so.."));
        console->print(F(""));
        console->println(F(""));
        flush("setTextColor() and println(F())");
        for (unsigned line = 1; line <= 40; line++)
        {
            console->print(F("Line "));
            console->print(line);
            console->println(F(" of forty, in flash"));
        }
        flush("println(F()) of 40 lines");
        steps({"RIGHT"});
        console->cls();
        flush("cls()");
        steps({"MENU"});
    }

    void traceLoggerScreen()
    {
        LoggerScreen *logger = new LoggerScreen("Logger");
        logger->setLogBufferSize(8);
        logger->info("Booted in %d ms", 120);
        logger->warn("Card slow");
        open(logger);
        logger->err("Read failed at %04X", 0x3C00);
        logger->debug("Retry %d", 2);
        flush("err() and debug()");
        wait(1500);
        for (uint8_t entry = 1; entry <= 30; entry++)
        {
            logger->info("Entry %u", (unsigned)entry);
        }
        flush("info() of 30 lines");
        steps({"SELECT", "MENU"});
    }

    void traceTextFileViewer()
    {
        open(new TextFileViewer("/GAMES/ZORK.TXT"));
        wait(500);
        steps({"DOWN", "DOWN", "RIGHT", "RIGHT", "LEFT", "UP", "SELECT"});
        wait(6000);
        steps({"SELECT", "MENU"});
    }

    void traceBinaryFileViewer()
    {
        open(new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD"));
        steps({"DOWN", "DOWN", "UP", "RIGHT", "LEFT", "SELECT", "MENU"});
    }

    const struct
    {
        const char *name;
        void (*run)();
    } SCENARIOS[] = {
        {"Screen", traceScreen},
        {"ContentScreen", traceContentScreen},
        {"MenuScreen", traceMenuScreen},
        {"ButtonScreen", traceButtonScreen},
        {"FileBrowser", traceFileBrowser},
        {"ConsoleScreen", traceConsoleScreen},
        {"ConsoleScreen F()", traceConsoleScreenFlash},
        {"LoggerScreen", traceLoggerScreen},
        {"TextFileViewer", traceTextFileViewer},
        {"BinaryFileViewer", traceBinaryFileViewer},
    };
}

int traceScreens()
{
    // Kept for the whole run, as startShield() keeps its displays
    static std::vector<FakeDisplay *> &seconds = *new std::vector<FakeDisplay *>;
    static std::vector<DisplayRenderTarget *> &targets = *new std::vector<DisplayRenderTarget *>;

    for (const Geometry &geometry : GEOMETRIES)
    {
        for (const auto &scenario : SCENARIOS)
        {
            // Each scenario starts on a whole 1000 s of the clock, so that
            // what it draws does not depend on how long the ones before it took
            fakeAdvance(1000000 - millis() % 1000000);

            startShield("A", geometry.width, geometry.height, geometry.monochrome);
            if (geometry.withSecond)
            {
                seconds.push_back(new FakeDisplay("B", 128, 64, true));
                targets.push_back(new DisplayRenderTarget(*seconds.back()));
                M1Shield.addDisplay(*targets.back(), 5, 6, -1);
            }
            loadCard();
            gfxCalls().clear();

            printf("== %s %s\n", geometry.name, scenario.name);
            scenario.run();
            M1Shield.setScreen(new BlankScreen());
            flush("close");
        }
    }
    return 0;
}
