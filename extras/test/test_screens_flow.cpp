/*
 * test_screens_flow.cpp - Native tests for how one screen follows another, and for the dialogs that block
 *
 * Part of test_screens. M1Shield.setScreen() from the sketch and from inside
 * the current screen, the back screen and the text of a ContentScreen, and
 * alert() and confirm() with the buttons arriving from the tape. The checks
 * pin what the code does today.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "test_screens.h"
#include "ConsoleScreen.h"
#include "LoggerScreen.h"
#include "FileBrowser.h"
#include "TextFileViewer.h"
#include "BinaryFileViewer.h"
#include "DisplayRenderTarget.h"
#include "FakeRenderTarget.h"

// The current screen, which these tests know to be a probe
static ProbeScreen *current()
{
    return static_cast<ProbeScreen *>(M1Shield.getScreen());
}

// Make a new probe the current screen and forget what that noted and drew
static ProbeScreen *openProbe(const char *name)
{
    ProbeScreen *probe = new ProbeScreen(name);
    M1Shield.setScreen(probe);
    takeEvents();
    takeCalls();
    return probe;
}

// Cut the first render pass off a text of calls: the lines up to and with
// the first push to a display
static std::string cutPass(std::string &calls)
{
    const size_t push = calls.find(" display\n");
    const size_t end = (push == std::string::npos) ? calls.size() : push + 9;
    const std::string pass = calls.substr(0, end);
    calls.erase(0, end);
    return pass;
}

static void testScreenOnShield()
{
    printf("a screen on the shield\n");

    FakeBoard &board = fakeBoard();
    FakeDisplay &panel = startShield("A", 320, 240);

    ProbeScreen *probe = new ProbeScreen("Probe");
    CHECK(M1Shield.setScreen(probe) && M1Shield.getScreen() == probe && probe->isActive(), "setScreen() opens the screen and makes it the current one");
    checkText(takeEvents(), "Probe open", "its open() is called once");

    const std::string frame = takeCalls();
    CHECK(frame.find("A setTextWrap 0\nA fillScreen 0000\n") == 0 && frame.rfind("A display\n") == frame.size() - 10 && countOf(frame, "A display") == 1,
          "opening draws the screen in one pass: text wrap off, the display cleared, and one push at the end");
    probe->refresh();
    checkText(takeTexts(), "Probe|Probe", "the texts of a frame are the title in the header and the content of the screen");

    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "Probe SELECT", "a press of a button reaches actionTaken() of the current screen once");
    board.input[FAKE_PIN_LEFT] = LOW;
    board.input[FAKE_PIN_MENU] = LOW;
    M1Shield.loop();
    M1Shield.loop();
    checkText(takeEvents(), "Probe MENU+LEFT", "buttons that go down in the same pass arrive together, and a pass with nothing new is not sent");

    settle();
    board.analogInput[FAKE_PIN_JOYSTICK_X] = 0;
    M1Shield.loop();
    M1Shield.activateJoystick();
    M1Shield.loop();
    board.analogInput[FAKE_PIN_JOYSTICK_X] = 512;
    M1Shield.loop();
    M1Shield.deactivateJoystick();
    checkText(takeEvents(), "Probe stick-left at -127,1", "the stick is read only while the joystick is active, and sends its direction with its offsets from the center");
    CHECK(takeCalls().empty(), "input that the screen does nothing with draws nothing");

    FakeDisplay small("B", 128, 64, true);
    DisplayRenderTarget second(small);
    CHECK(M1Shield.addDisplay(second, 5, 6, -1) && M1Shield.getRenderManager().getRenderTargetCount() == 2 && &M1Shield.getGFX() == &panel.getGFX(),
          "addDisplay() registers a second panel behind the primary, which stays the one M1Shield answers for");
    takeCalls();
    probe->refresh();
    const std::string both = takeCalls();
    CHECK(both.find("B setTextWrap 0\nB fillScreen 0000\nB fillRect 0 0 128 9 0001\n") == 0 && both.find("B display\nA setTextWrap 0\nA fillScreen 0000\nA fillRect 0 0 320 34 07E0\n") != std::string::npos,
          "a frame is drawn on every display in turn, the primary last, each laid out for its own size and in its own colors; the lit header of the 1-bit panel leaves its last row dark");
    CHECK(countOf(both, "B display") == 1 && countOf(both, "A display") == 1 && both.rfind("A display\n") == both.size() - 10, "and each display is pushed once, when its frame is whole");
    M1Shield.getRenderManager().removeRenderTarget(&second);
}

static void testSetScreenFromSketch()
{
    printf("setScreen() from the sketch\n");

    startShield("A", 320, 240);

    Screen *blank = M1Shield.getScreen();
    CHECK(!M1Shield.setScreen(nullptr) && M1Shield.getScreen() == blank, "no screen is refused, and the current screen stays");

    ProbeScreen *a = new ProbeScreen("A");
    CHECK(M1Shield.setScreen(a) && M1Shield.getScreen() == a && a->isActive(), "a screen that opens is the current one, and active, when setScreen() returns true");
    CHECK(M1Shield.setScreen(a), "the current screen set again is true as well");
    checkText(takeEvents(), "A open", "and nothing more is done to it");

    M1Shield.setScreen(new ProbeScreen("B"));
    checkText(takeEvents(), "A close; A deleted; B open", "the screen before is closed and deleted before the next one opens: M1Shield owns every screen it is given");

    ProbeScreen *c = new ProbeScreen("C");
    c->opens = false;
    takeCalls();
    CHECK(!M1Shield.setScreen(c) && M1Shield.getScreen() == c && c->isActive(), "a screen whose open() fails is the answer false, and is the current screen and active all the same");
    checkText(takeEvents(), "B close; B deleted; C open", "the screen before it is gone by then, and open() was asked once");
    checkText(takeTexts(), "C|C", "it is drawn as it is, by the open() of Screen");

    M1Shield.setScreen(new ProbeScreen("D"));
    checkText(takeEvents(), "C close; C deleted; D open", "and it is closed and deleted like any other when the next screen comes");
}

static void testSetScreenFromInside()
{
    printf("setScreen() from inside the current screen\n");

    startShield("A", 320, 240);

    openProbe("A")->onAction = [](ActionTaken) -> Screen *
    {
        const bool accepted = M1Shield.setScreen(new ProbeScreen("B"));
        note(std::string(accepted ? "B accepted" : "B refused") + " with " + current()->name + " current");
        return nullptr;
    };
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "A SELECT; B accepted with A current; A close; A deleted; B open",
              "asked for from actionTaken(), the switch waits until that call has returned, and setScreen() answers true before it");

    current()->onAction = [](ActionTaken) -> Screen *
    {
        M1Shield.setScreen(new ProbeScreen("C"));
        M1Shield.setScreen(new ProbeScreen("D"));
        return nullptr;
    };
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "B SELECT; C deleted; B close; B deleted; D open", "the last screen asked for wins, and the one it overtakes is deleted without having been opened");

    current()->onAction = [](ActionTaken) -> Screen *
    {
        M1Shield.setScreen(new ProbeScreen("E"));
        return new ProbeScreen("F");
    };
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "D SELECT; E deleted; D close; D deleted; F open", "a screen that actionTaken() returns comes after one it asked for, and overtakes it");

    current()->onLoop = []
    { M1Shield.setScreen(new ProbeScreen("G")); };
    M1Shield.loop();
    checkText(takeEvents(), "F close; F deleted; G open", "asked for from loop(), the switch follows when loop() has returned");

    ProbeScreen *h = new ProbeScreen("H");
    h->onOpen = []
    { M1Shield.setScreen(new ProbeScreen("I")); };
    CHECK(M1Shield.setScreen(h) && current()->name == "I", "a screen that asks for another one while it opens is replaced before setScreen() returns: the screen the sketch passed is deleted by then");
    checkText(takeEvents(), "G close; G deleted; H open; H close; H deleted; I open", "it is opened, closed and deleted in turn, and the answer is that of the screen that took over");

    current()->onClose = []
    { M1Shield.setScreen(new ProbeScreen("K")); };
    CHECK(M1Shield.setScreen(new ProbeScreen("J")) && current()->name == "K", "a screen that asks for another one while it closes has its way, and setScreen() answers true for a screen that never opened");
    checkText(takeEvents(), "I close; J deleted; I deleted; K open", "the screen that was to replace it is overtaken and deleted unopened");

    current()->onAction = [](ActionTaken) -> Screen *
    {
        ProbeScreen *l = new ProbeScreen("L");
        l->opens = false;
        note(M1Shield.setScreen(l) ? "L accepted" : "L refused");
        return nullptr;
    };
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "K SELECT; L accepted; K close; K deleted; L open", "asked for from inside, setScreen() answers true whatever becomes of open()");
    CHECK(current()->name == "L" && current()->isActive(), "and a screen that then does not open is the current one and active");

    current()->onAction = [](ActionTaken action) -> Screen *
    {
        if (!(action & BUTTON_SELECT))
        {
            return M1Shield.getScreen();
        }

        ProbeScreen *m = new ProbeScreen("M");
        M1Shield.setScreen(m);
        note(M1Shield.setScreen(m) ? "M accepted again" : "M refused");
        return m;
    };
    press(FAKE_PIN_UP);
    checkText(takeEvents(), "L UP", "a screen that returns itself from actionTaken() stays, and is not opened again");
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "L SELECT; M accepted again; L close; L deleted; M open", "a screen asked for twice and returned as well is opened once");

    current()->onAction = [](ActionTaken) -> Screen *
    { return new ProbeScreen("N"); };
    fakeBoard().input[FAKE_PIN_DOWN] = LOW;
    for (uint8_t pass = 0; pass < 13; pass++)
    {
        M1Shield.loop();
        fakeAdvance(50);
    }
    checkText(takeEvents(), "M DOWN; M close; M deleted; N open", "a direction button that is held while the screens change is not sent to the new screen in 600 ms, where a held one repeats");

    fakeBoard().input[FAKE_PIN_DOWN] = HIGH;
    M1Shield.loop();
    fakeBoard().input[FAKE_PIN_DOWN] = LOW;
    for (uint8_t pass = 0; pass < 10; pass++)
    {
        M1Shield.loop();
        fakeAdvance(50);
    }
    checkText(takeEvents(), "N DOWN; N DOWN", "let go and pressed again, it is sent, and again after 400 ms");
    settle();
}

static int contextOne, contextTwo; // Two back contexts, told apart by their address
static bool factoryBuilds = true;  // Whether backFactory() builds a screen

static std::string contextName(void *context)
{
    return (context == &contextOne) ? "one" : (context == &contextTwo) ? "two" : (context == nullptr) ? "none" : "another";
}

static Screen *backFactory(void *context)
{
    note("factory(" + contextName(context) + ")");
    return factoryBuilds ? new ProbeScreen("Back") : nullptr;
}

static void freeContext(void *context)
{
    note("free(" + contextName(context) + ")");
}

// A probe that runs what a test hooks into its destructor
class DeletingProbe : public ProbeScreen
{
public:
    std::function<void()> onDelete; // Run first as it is deleted

    explicit DeletingProbe(const char *probeName) : ProbeScreen(probeName) {}
    ~DeletingProbe() override
    {
        if (onDelete)
        {
            onDelete();
        }
    }
};

// Releases a back context, the name of a probe, by asking for that probe,
// once: a second delete of the same screen would ask again
static void freeIntoProbe(void *context)
{
    static bool asked = false;
    note("free");
    if (!asked)
    {
        asked = true;
        M1Shield.setScreen(new ProbeScreen(static_cast<const char *>(context)));
    }
}

// A screen asked for while the current one is deleted, by its destructor or
// by the function that frees its back context, waits for the switch: the
// screen is deleted once, and the one asked for opens after it
static void testSetScreenWhileDeleted()
{
    printf("setScreen() while the current screen is deleted\n");

    startShield("A", 320, 240);
    DeletingProbe *leaving = new DeletingProbe("P");
    bool asked = false;
    leaving->onDelete = [&asked]
    {
        if (!asked)
        {
            asked = true;
            M1Shield.setScreen(new ProbeScreen("R"));
        }
    };
    M1Shield.setScreen(leaving);
    takeEvents();
    M1Shield.setScreen(new ProbeScreen("Q"));
    checkText(takeEvents(), "P close; Q deleted; P deleted; R open",
              "a screen its destructor asks for overtakes the one the sketch asked for, which is deleted unopened, and opens once the delete is done");
    CHECK(current()->name == "R", "and is the current screen");

    ProbeScreen *owner = new ProbeScreen("S");
    owner->setBackScreen(backFactory, const_cast<char *>("T"), freeIntoProbe);
    M1Shield.setScreen(owner);
    takeEvents();
    M1Shield.setScreen(new ProbeScreen("U"));
    checkText(takeEvents(), "S close; S deleted; free; U deleted; T open", "so does one that the function freeing its back context asks for");
    CHECK(current()->name == "T", "which is then the current screen");

    M1Shield.setScreen(new BlankScreen());
    takeEvents();
}

// A screen that is not on the heap, as a global one or a local of setup():
// setScreen() takes it with one error that says so and never deletes it,
// neither at the next switch nor when a screen asked for after it overtakes
// it unopened; screens from new are deleted as before
static void testScreenNotOnHeap()
{
    printf("a screen that is not on the heap\n");

    static KeptLines &log = *new KeptLines; // M1Shield keeps a reference to it
    startShield("A", 320, 240);
    M1Shield.setLogger(log);
    std::string events;
    ProbeScreen *global = new ProbeScreen("G"); // Played as a global: the seam names it as not on the heap
    fakeNotHeapBlock() = global;
    takeEvents();
    log.lines.clear();
    CHECK(M1Shield.setScreen(global) && current() == global, "setScreen() takes a screen that is not on the heap, and opens it");
    checkText(log.errors(), "3 M1Shield: setScreen(): screen 'G' is not on the heap: it is taken and never deleted, and a local one is gone once its function returns; make screens with new\n",
              "with one error that says so and what to do");
    M1Shield.setScreen(new ProbeScreen("H"));
    events = takeEvents();
    checkText(events, "G open; G close; H open", "the next switch closes it and does not delete it");
    M1Shield.setScreen(new ProbeScreen("I"));
    checkText(takeEvents(), "H close; H deleted; I open", "a screen from new is deleted as before");

    ProbeScreen *local = new ProbeScreen("L"); // Played as a local of a function
    fakeNotHeapBlock() = local;
    current()->onAction = [local](ActionTaken) -> Screen *
    {
        M1Shield.setScreen(local);
        M1Shield.setScreen(new ProbeScreen("J"));
        return nullptr;
    };
    log.lines.clear();
    press(FAKE_PIN_UP);
    const std::string overtaken = takeEvents();
    checkText(overtaken, "I UP; I close; I deleted; J open", "one that a later screen overtakes before it opened is not deleted either");
    CHECK(countOf(log.errors(), "screen 'L' is not on the heap") == 1, "and has its error as it is asked for");

    // The two probes are on the host heap; delete what the library left
    fakeNotHeapBlock() = nullptr;
    if (events.find("G deleted") == std::string::npos)
    {
        delete global;
    }
    if (overtaken.find("L deleted") == std::string::npos)
    {
        delete local;
    }
    M1Shield.setScreen(new BlankScreen());
    takeEvents();
    log.mute();
}

// A screen whose open() returns true without the open() of its parent
// class, which alone makes a screen active: it is left as it is, inactive,
// and one error in the log names it and what its open() has to do
class ForgetfulScreen : public BlankScreen
{
public:
    bool open() override { return true; }
};

static void testOpenWithoutParent()
{
    printf("a screen whose open() does not call the open() of its parent\n");

    static KeptLines &log = *new KeptLines; // M1Shield keeps a reference to it
    startShield("A", 320, 240);
    M1Shield.setLogger(log);
    log.lines.clear();
    ForgetfulScreen *forgetful = new ForgetfulScreen();
    CHECK(M1Shield.setScreen(forgetful) && !forgetful->isActive(), "setScreen() returns what its open() returned, and the screen stays inactive");
    checkText(log.errors(), "3 M1Shield: setScreen(): screen 'Unknown' is not active; its open() has to call the open() of its parent class first\n",
              "one error names the screen and what its open() has to do");

    log.lines.clear();
    ProbeScreen *probe = new ProbeScreen("P");
    M1Shield.setScreen(probe);
    ProbeScreen *refusing = new ProbeScreen("R");
    refusing->opens = false;
    M1Shield.setScreen(refusing);
    CHECK(countOf(log.errors(), "is not active;") == 0 && countOf(log.errors(), "open() of screen 'R' returned false") == 1,
          "a screen that calls it logs nothing of the kind, and one whose open() returns false only the line it always had");
    M1Shield.setScreen(new BlankScreen());
    takeEvents();
    log.mute();
}

static void testBackScreen()
{
    printf("the back screen\n");

    startShield("A", 320, 240);

    ProbeScreen *a = openProbe("A");
    press(FAKE_PIN_MENU);
    CHECK(!a->hasBackScreen() && takeEvents() == "A MENU" && current() == a, "without a back screen the menu button is the screen's own to handle, and the screen stays");

    a->setBackScreen(backFactory);
    checkText(takeCalls(), "A setTextWrap 0\nA startWrite\nA fillRect 0 208 320 20 0000\nA endWrite\nA display\n", "setting a back screen on an open screen draws its footer again");
    a->setBackScreen(backFactory, &contextOne, freeContext);
    CHECK(a->hasBackScreen() && takeCalls().empty() && takeEvents().empty(), "and setting another one where there was one draws nothing");
    a->setBackScreen(backFactory, &contextTwo, freeContext);
    a->setBackScreen(backFactory, &contextTwo, freeContext);
    checkText(takeEvents(), "free(one)", "a context that is replaced is released through its function, and one that is set again is not");
    a->setBackScreen(nullptr);
    CHECK(!a->hasBackScreen() && takeEvents() == "free(two)" && !takeCalls().empty(), "taking the back screen away releases its context and draws the footer again");

    a->setBackScreen(backFactory);
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "A MENU; factory(none); A close; A deleted; Back open", "the menu button builds the back screen through the factory, and M1Shield switches to it");

    a = openProbe("A");
    factoryBuilds = false;
    a->setBackScreen(backFactory);
    takeCalls();
    press(FAKE_PIN_MENU);
    press(FAKE_PIN_MENU);
    CHECK(takeEvents() == "A MENU; factory(none); A MENU; factory(none)" && current() == a && a->hasBackScreen() && takeCalls().empty(),
          "a factory without a context that builds nothing leaves the screen as it is, and is asked again by the next press");

    a->setBackScreen(backFactory, &contextOne, freeContext);
    takeCalls();
    press(FAKE_PIN_MENU);
    CHECK(takeEvents() == "A MENU; factory(one)" && current() == a && !a->hasBackScreen(), "a factory that took its context and built nothing leaves the screen without a back screen");
    checkText(takeCalls(), "A setTextWrap 0\nA startWrite\nA fillRect 0 208 320 20 0000\nA endWrite\nA display\n"
                           "A setTextWrap 0\nA fillRect 0 208 320 20 FFE0\nA setTextColor 0000\nA setTextSize 2\nA setCursor 82 210\nA print \"Out of memory\"\nA display\n",
              "whose footer is drawn again, and a notification then says Out of memory, as a browser does that cannot open a file");
    CHECK(a->isNotificationActive(), "and stays for its time");
    a->dismissNotification();
    takeCalls();
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "A MENU", "the context changed hands once: the next press asks no factory, and nothing releases it");
    factoryBuilds = true;

    a->setBackScreen(backFactory, &contextOne, freeContext);
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "A MENU; factory(one); A close; A deleted; Back open", "a factory that takes its context owns it: the screen that goes does not release it");

    a = openProbe("A");
    a->setBackScreen(backFactory, &contextTwo, freeContext);
    M1Shield.setScreen(new ProbeScreen("B"));
    checkText(takeEvents(), "A close; A deleted; free(two); B open", "a context that no factory received is released when its screen is deleted");

    a = openProbe("A");
    a->setBackScreen(backFactory, &contextTwo);
    M1Shield.setScreen(new ProbeScreen("B"));
    checkText(takeEvents(), "A close; A deleted; B open", "and is left alone where no function was given to release it");

    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    takeCalls();
    console->setBackScreen(backFactory);
    checkText(takeTexts(), "[M] Back", "a screen that shows control hints names the menu button in its footer once it leads back");
    console->setBackScreen(nullptr);
    CHECK(countOf(takeCalls(), "print") == 0, "and no longer when it does not");
}

// A probe that hands out the protected helpers that fit a text to a width
class TextProbe : public ProbeScreen
{
public:
    explicit TextProbe(const char *probeName) : ProbeScreen(probeName) {}
    using ContentScreen::_drawTruncatedText;
    using ContentScreen::_drawTruncatedTextF;
};

// A probe with a secondary content area of 20 rows
class SecondaryProbe : public ProbeScreen
{
protected:
    uint16_t _getSecondaryContentHeight() const override { return 20; }

public:
    explicit SecondaryProbe(const char *probeName) : ProbeScreen(probeName) {}
};

static void testContentText()
{
    printf("the text of a content screen\n");

    // The content area of 320x240 starts at 1,36 and is 318 by 170 pixels
    startShield("A", 320, 240);
    TextProbe *probe = new TextProbe("Probe");
    M1Shield.setScreen(probe);
    takeEvents();
    takeCalls();

    probe->drawText(4, 2, "Inside", 0xFFFF);
    checkText(takeCalls(), "A setTextColor FFFF\nA setTextSize 1\nA setCursor 5 38\nA print \"Inside\"\n", "drawText() draws at a position relative to the corner of the content area");
    probe->drawText(317, 169, "Edge", 0xFFFF);
    checkText(takeTexts(), "Edge", "the last column and the last row of the area are inside it");
    probe->drawText(318, 0, "Right", 0xFFFF);
    probe->drawText(0, 170, "Below", 0xFFFF);
    CHECK(takeCalls().empty(), "the column behind the area and the row below it are outside, and nothing is drawn");
    probe->drawText(0, (uint16_t)-5, "Header", 0xFFFF);
    CHECK(takeCalls().empty(), "a row 5 above the area, as a sketch computes it in 16 bits, is outside: nothing is drawn into the header");
    probe->drawText((uint16_t)-1, 0, "Border", 0xFFFF);
    CHECK(takeCalls().empty(), "nor is a column 1 left of the area drawn on the border");

    probe->drawTextF(4, 2, F("Inside"), 0xFFFF);
    checkText(takeCalls(), "A setTextColor FFFF\nA setTextSize 1\nA setCursor 5 38\nA print \"Inside\"\n", "drawTextF() draws its text from flash as drawText() does");
    probe->drawTextF(0, (uint16_t)-5, F("Header"), 0xFFFF);
    probe->drawTextF(318, 0, F("Right"), 0xFFFF);
    CHECK(takeCalls().empty(), "and nothing outside the area");

    // Texts that fit, that are cut and that are clipped, at two text sizes
    static const char *const TEXTS[] = {"", "A", "Disk full", "The card is full and nothing more can be saved to it"};
    bool same = true;
    for (const char *text : TEXTS)
    {
        for (uint8_t charWidth : {6, 12})
        {
            for (uint16_t width = 0; width <= 120; width++)
            {
                for (bool centered : {false, true})
                {
                    probe->_drawTruncatedText(text, 10, 20, width, charWidth, centered);
                    const std::string fromRam = takeCalls();
                    probe->_drawTruncatedTextF(reinterpret_cast<const __FlashStringHelper *>(text), 10, 20, width, charWidth, centered);
                    same = same && takeCalls() == fromRam;
                }
            }
        }
    }
    CHECK(same, "_drawTruncatedTextF() draws a text from flash exactly as _drawTruncatedText() draws it from RAM: whole, cut or clipped, from the left edge and centered, in every width up to 120");
    probe->_drawTruncatedTextF(nullptr, 10, 20, 100, 6, true);
    CHECK(takeCalls().empty(), "and no text as nothing");

    probe->notify("Saved");
    const std::string notified = takeCalls();
    CHECK(notified.find("A setCursor 130 210\nA print \"Saved\"") != std::string::npos,
          "a notification stands on the line of the text of a dialog of one line, row 210 of the 20-pixel band from row 208: centered as overlayTextY() centers the dialogs");
    probe->notifyF(F("Saved"));
    CHECK(!notified.empty() && takeCalls() == notified && probe->isNotificationActive(), "notifyF() shows its text from flash as notify() shows it from RAM, in place of the notification that is showing");
    probe->dismissNotification();
    takeCalls();

    probe->setTitleF(F("Flash title"));
    probe->setTitle(probe->getTitle() + 6);
    CHECK(probe->getTitle() != nullptr && strcmp(probe->getTitle(), "title") == 0, "setTitleF() keeps a copy of a title from flash, and setTitle() takes a part of the title it replaces");
    probe->setTitleF(F(""));
    CHECK(probe->getTitle() == nullptr, "an empty title from flash clears the title");
    probe->setTitle("Probe");

    // An empty text draws nothing in either area and in either form: the
    // display is left as it was
    SecondaryProbe *secondary = new SecondaryProbe("Second");
    M1Shield.setScreen(secondary);
    takeCalls();
    secondary->drawSecondaryTextF(4, 4, F("Edge"), 0xFFFF);
    checkText(takeTexts(), "Edge", "drawSecondaryTextF() draws into the secondary area of a screen that has one");
    secondary->drawTextF(4, 4, F(""), 0xFFFF);
    secondary->drawText(4, 4, "", 0xFFFF);
    secondary->drawSecondaryText(4, 4, "", 0xFFFF);
    CHECK(takeCalls().empty(), "an empty text in drawTextF(), drawText() and drawSecondaryText() records no call");
    secondary->drawSecondaryTextF(4, 4, F(""), 0xFFFF);
    CHECK(takeCalls().empty(), "and none in drawSecondaryTextF() either: no color, size or cursor is set");
}

// Whether a text of texts drawn ends in this one
static bool endsWithText(const std::string &texts, const std::string &text)
{
    return texts.size() >= text.size() && texts.compare(texts.size() - text.size(), text.size(), text) == 0 &&
           (texts.size() == text.size() || texts[texts.size() - text.size() - 1] == '|');
}

static void testNotificationWithoutFooter()
{
    printf("a notification on a panel without a footer\n");

    startShield("A", 128, 64, true);
    ProbeScreen *probe = openProbe("Probe");
    probe->notify("Saved");
    takeCalls();
    probe->clearContentArea();
    const std::string cleared = takeCalls();
    const size_t fill = cleared.find("A fillRect 1 10 126 52 0000\n");
    CHECK(fill != std::string::npos && cleared.find("A print \"Saved\"", fill) != std::string::npos,
          "clearContentArea() clears the content area and draws the notification that stands on its bottom rows again");
    probe->dismissNotification();

    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    console->setPagingMode(PAGING_AUTO_CLEAR);
    console->notify("Saved");
    takeCalls();
    console->print("Line 1\nLine 2\nLine 3\nLine 4\nLine 5\nLine 6");
    CHECK(endsWithText(takeTexts(), "Saved"), "text a console prints down to its last line, under the notification, is followed by the notification, drawn again on top");
    console->print("!");
    CHECK(endsWithText(takeTexts(), "Saved"), "and so is every print while the notification shows");
    fakeAdvance(3200);
    console->loop();
    CHECK(!console->isNotificationActive() && takeTexts().find("Saved") == std::string::npos, "when it ends, the notification is not drawn again");

    M1Shield.setScreen(new BlankScreen());
}

static void testPageThatEndsFull()
{
    printf("a console page that ends full\n");

    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    takeCalls();

    // 21 lines fill a page of 21 in the default mode, which waits for a
    // button or the timeout of 5 s
    std::string lines;
    for (unsigned line = 1; line <= 21; line++)
    {
        lines += "Line " + std::to_string(line) + "\n";
    }
    console->print(lines.c_str());
    CHECK(!console->isWaitingForPaging() && takeTexts().find("Next") == std::string::npos, "text that ends on the last line of a page leaves it shown, without the prompt");
    idle(6000);
    CHECK(!console->isWaitingForPaging() && takeCalls().empty(), "and the page stays past the timeout, where it was cleared before");

    const unsigned long start = millis();
    console->print("Line 22\n");
    const std::string texts = "|" + takeTexts() + "|";
    CHECK(texts.find("|5s [<] Pause [>] Next|") != std::string::npos && millis() - start >= 5000 && texts.find("|L|i|n|e| |2|2|") != std::string::npos,
          "the next line brings the prompt, waits for the timeout and goes on the new page");

    M1Shield.setScreen(new BlankScreen());
}

static void testPromptAndNotification()
{
    printf("the paging prompt and a notification\n");

    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    console->notify("Saved", 1000);
    takeCalls();

    // 25 lines on a page of 21: the print waits for the timeout of 5 s
    std::string lines;
    for (unsigned line = 1; line <= 25; line++)
    {
        lines += "Line " + std::to_string(line) + "\n";
    }
    const unsigned long start = millis();
    console->print(lines.c_str());
    const std::string texts = "|" + takeTexts() + "|";

    const size_t firstPrompt = texts.find("s [<] Pause [>] Next|");
    CHECK(firstPrompt != std::string::npos && texts.compare(firstPrompt - 2, 2, "|4") == 0,
          "a page that fills while a notification shows waits without its prompt; the prompt comes when the notification has ended, inside the print that waits, with the 4 seconds then left");
    CHECK(texts.find("|3s [<] Pause [>] Next|") != std::string::npos && texts.find("|1s [<] Pause [>] Next|") != std::string::npos, "and counts down from there");
    CHECK(texts.find("|Saved|", firstPrompt) == std::string::npos && !console->isNotificationActive(), "the notification is not drawn again after it ended in the wait");
    CHECK(millis() - start >= 5000 && texts.find("|L|i|n|e| |2|5|") != std::string::npos, "the page turns at the timeout and the print goes on");

    M1Shield.setScreen(new BlankScreen());
}

// A page turned by text that needs room is cleared and pushed once, with
// that text: no empty page is pushed before it
static void testPageTurnPush()
{
    printf("a console page turn pushes the next text with it\n");

    // Six lines fill the page of 128x64 in PAGING_AUTO_CLEAR
    startShield("A", 128, 64, true);
    ConsoleScreen *console = new ConsoleScreen();
    console->setPagingMode(PAGING_AUTO_CLEAR);
    M1Shield.setScreen(console);
    console->print("Line 1\nLine 2\nLine 3\nLine 4\nLine 5\nLine 6\n");
    takeCalls();
    console->print("Line 7\n");
    std::string calls = takeCalls();
    std::string pass = cutPass(calls);
    const size_t fill = pass.find("A fillRect 1 10 126 52 0000\n");
    CHECK(fill != std::string::npos && pass.find("A print \"L\"", fill) != std::string::npos, "the page turned by Line 7 is cleared before Line 7 is drawn, with no push in between");
    CHECK(countOf(pass + calls, " display\n") == 1, "and pushed once, with Line 7");

    // In the default mode five lines fill the page, and a sixth waits for
    // a button; RIGHT turns the page
    console = new ConsoleScreen();
    M1Shield.setScreen(console);
    console->print("Line 1\nLine 2\nLine 3\nLine 4\nLine 5\n");
    takeCalls();
    tapePress(200, FAKE_PIN_RIGHT);
    console->print("Line 6\n");
    calls = takeCalls();
    const std::string prompt = cutPass(calls);
    pass = cutPass(calls);
    CHECK(prompt.find("A print \"L\"") == std::string::npos && pass.find("A fillRect 1 10 126 52 0000\n") != std::string::npos && pass.find("A print \"L\"") != std::string::npos,
          "a page that waited is cleared, after the push of its prompt, before Line 6 is drawn, with no push in between");
    CHECK(countOf(calls, " display\n") == 0, "and pushed once, with Line 6");

    M1Shield.setScreen(new BlankScreen());
}

static void testConsoleTextSize()
{
    printf("a console whose text grows\n");

    // A page of 170 pixels: 21 lines of size 1, the last at row 160
    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    console->setPagingMode(PAGING_AUTO_CLEAR);
    for (unsigned line = 1; line <= 20; line++)
    {
        console->print("Line\n");
    }
    takeCalls();

    console->setTextSize(2);
    console->print("Big");
    const std::string calls = takeCalls();
    CHECK(calls.find("A setCursor 1 36\nA print \"B\"") != std::string::npos && calls.find("A print \"g\"") != std::string::npos,
          "text of size 2 that has no room on the last line of size 1, 16 pixels where 10 are left, turns the page and is drawn at its top, not counted and lost");

    M1Shield.setScreen(new BlankScreen());
}

static void testConsoleOverlayRestore()
{
    printf("a console under a dialog\n");

    // 20 lines of size 1 on 320x240: line 20 lies on rows 188 to 195
    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    for (unsigned line = 1; line <= 20; line++)
    {
        console->print("Line\n");
    }
    console->print("Line");
    settle();
    takeCalls();

    // A message of two lines raises the band by a line of 16, to row 192
    tapePress(50, FAKE_PIN_SELECT);
    console->alert("Disk full: nothing more can be saved");
    std::string calls = takeCalls();
    cutPass(calls);
    CHECK(calls.find("A fillRect 0 192 320 16 0000\n") != std::string::npos && calls.find("A fillRect 1 188 318 18 0000\n") != std::string::npos,
          "when the dialog goes, the console blanks the whole line of text its band cut, from row 188, not only the rows from 192 down");

    M1Shield.setScreen(new BlankScreen());
}

// Print a text on a console and return the calls it made
static std::string printed(ConsoleScreen *console, const char *text)
{
    takeCalls();
    console->print(text);
    return takeCalls();
}

// A console on a 1-bit panel, with colors that light the same pixels as its
// background. GFX draws no background behind text of the same color, so such
// text lies on the background of the console.
static void testConsoleMonoColors()
{
    printf("a console on a 1-bit panel and colors that come out alike\n");

    startShield("A", 128, 64, true);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    CHECK(printed(console, "Hi").find("A setTextColor 0001 0000\nA setTextSize 1\nA setCursor 1 10\nA print \"H\"") != std::string::npos,
          "with the default colors the text lights its pixels on the dark console");

    console = new ConsoleScreen();
    console->setBackgroundColor(0x4208);
    M1Shield.setScreen(console);
    CHECK(takeCalls().find("A fillRect 1 10 126 52 0001\n") != std::string::npos, "a dark gray console background lights every pixel of the content on a 1-bit panel");
    CHECK(printed(console, "Hi").find("A setTextColor 0000 0001\nA setTextSize 1\nA setCursor 1 10\nA print \"H\"") != std::string::npos,
          "the white text, which would light them as well, leaves its pixels dark on it");
    console->setTextColor(0xFFFF, 0xF800);
    CHECK(printed(console, "Hi").find("A setTextColor 0000 0001\n") != std::string::npos, "so does white text on a red background of its own, which lights the same pixels there");
    console->setTextColor(0x0000);
    CHECK(printed(console, "Hi").find("A setTextColor 0000 0001\n") != std::string::npos, "black text, which reads on that background, is drawn as it is");

    console->setBackgroundColor(0x0000);
    console->cls();
    CHECK(printed(console, "Hi").find("A setTextColor 0001 0000\n") != std::string::npos, "on a black console black text is drawn lit, where it would vanish");
    console->setTextColor(0xFFFF, 0xF800);
    CHECK(printed(console, "Hi").find("A setTextColor 0001 0001\n") != std::string::npos,
          "white text on red, which GFX draws without that background, lights its pixels on the black console as before");

    LoggerScreen *logger = new LoggerScreen("Log");
    logger->setTimestampEnabled(true);
    logger->setBackgroundColor(0x4208);
    M1Shield.setScreen(logger);
    takeCalls();
    logger->warn("Low");
    std::string calls = takeCalls();
    CHECK(calls.find("A setTextColor 0000 0001\n") != std::string::npos && calls.find("A setTextColor 0001") == std::string::npos,
          "a logger screen on that background draws the gray time and the yellow warning dark on it");
    logger->setBackgroundColor(0x0000);
    logger->cls();
    takeCalls();
    logger->err("Lost");
    logger->debug("Retry");
    calls = takeCalls();
    CHECK(calls.find("A setTextColor 0001 0000\n") != std::string::npos && calls.find("A setTextColor 0000") == std::string::npos,
          "and on black every color of its lines lit, as before");

    startShield("A", 320, 240);
    console = new ConsoleScreen();
    console->setBackgroundColor(0x4208);
    M1Shield.setScreen(console);
    CHECK(printed(console, "Hi").find("A setTextColor FFFF 4208\n") != std::string::npos, "a color panel draws the white text on that background as it is set");
    console->setTextColor(0x4208, 0x4208);
    CHECK(printed(console, "Hi").find("A setTextColor 4208 4208\n") != std::string::npos, "and text in the color of its own background as well");

    M1Shield.setScreen(new BlankScreen());
}

static void testLoggerLightBackground()
{
    printf("the level colors of a logger screen on a light console background\n");

    startShield("A", 320, 240);
    LoggerScreen *logger = new LoggerScreen("Log");
    logger->setTimestampEnabled(true);
    logger->setBackgroundColor(0xFFFF);
    M1Shield.setScreen(logger);
    takeCalls();
    logger->info("Ready");
    std::string calls = takeCalls();
    CHECK(calls.find("A setTextColor 7BEF FFFF\n") != std::string::npos, "on a white console the time stays gray");
    CHECK(calls.find("A setTextColor 0000 FFFF\n") != std::string::npos && calls.find("A setTextColor FFFF FFFF\n") == std::string::npos,
          "an info line is black, not white on white");
    logger->warn("Low");
    CHECK(takeCalls().find("A setTextColor 8400 FFFF\n") != std::string::npos, "a warning is dark yellow, not yellow");
    logger->err("Lost");
    CHECK(takeCalls().find("A setTextColor F800 FFFF\n") != std::string::npos, "an error stays red");
    logger->debug("Retry");
    CHECK(takeCalls().find("A setTextColor 0410 FFFF\n") != std::string::npos, "a debug line is dark cyan, not cyan");

    // The set changes where the luminance reaches half: 0x8410 is 129, 0x7BEF 123
    logger->setBackgroundColor(0x8410);
    logger->cls();
    takeCalls();
    logger->warn("Low");
    CHECK(takeCalls().find("A setTextColor 8400 8410\n") != std::string::npos, "a gray from half luminance up takes the dark set");
    logger->setBackgroundColor(0x7BEF);
    logger->cls();
    takeCalls();
    logger->warn("Low");
    CHECK(takeCalls().find("A setTextColor FFE0 7BEF\n") != std::string::npos, "a gray below it keeps the light set");

    logger->setBackgroundColor(0x0000);
    logger->cls();
    takeCalls();
    logger->info("Ready");
    logger->warn("Low");
    logger->err("Lost");
    logger->debug("Retry");
    calls = takeCalls();
    CHECK(calls.find("A setTextColor FFFF 0000\n") != std::string::npos && calls.find("A setTextColor FFE0 0000\n") != std::string::npos &&
              calls.find("A setTextColor F800 0000\n") != std::string::npos && calls.find("A setTextColor 07FF 0000\n") != std::string::npos,
          "on the default black console the levels are white, yellow, red and cyan, as before");

    logger->setBackgroundColor(0xFFFF);
    logger->setTextColor(0xFFE0);
    logger->setColorCodingEnabled(false);
    logger->cls();
    takeCalls();
    logger->info("Ready");
    calls = takeCalls();
    CHECK(calls.find("A setTextColor FFE0 FFFF\n") != std::string::npos && calls.find("A setTextColor 0000 FFFF\n") == std::string::npos,
          "without color coding a line is in the text color the sketch set, on any background");

    startShield("A", 128, 64, true);
    logger = new LoggerScreen("Log");
    logger->setTimestampEnabled(true);
    logger->setBackgroundColor(0xFFFF);
    M1Shield.setScreen(logger);
    takeCalls();
    logger->warn("Low");
    logger->debug("Retry");
    calls = takeCalls();
    CHECK(calls.find("A setTextColor 0000 0001\n") != std::string::npos && calls.find("A setTextColor 0001") == std::string::npos,
          "a 1-bit panel draws every part of a line dark on a white console, as before");

    M1Shield.setScreen(new BlankScreen());
}

static void testLoggerLineStart()
{
    printf("a log line after other text\n");

    // Rows of 8 pixels from row 36, 53 columns of 6 pixels from column 1
    startShield("A", 320, 240);
    LoggerScreen *logger = new LoggerScreen("Log");
    M1Shield.setScreen(logger);
    logger->print("abc");
    takeCalls();
    logger->info("Ready");
    const std::string calls = takeCalls();
    const size_t cursor = calls.find("A setCursor ");
    CHECK(cursor != std::string::npos && calls.compare(cursor, 21, "A setCursor 1 44\nA pr") == 0,
          "a log line that follows text printed on the screen starts in the first column of the next row, not behind that text");

    logger->info("Again");
    const std::string next = takeCalls();
    CHECK(next.find("A setCursor 1 52\n") != std::string::npos && next.find("A setCursor 1 60\n") == std::string::npos, "a log line that follows another starts on the row below it, with no row left empty");

    M1Shield.setScreen(new BlankScreen());
}

static void testLoggerReplay()
{
    printf("the lines a logger screen replays\n");

    // 21 rows of 53 columns on 320x240, behind a prefix of 16
    startShield("A", 320, 240);
    LoggerScreen *logger = new LoggerScreen("Log");
    logger->setLogBufferSize(50);
    for (unsigned entry = 1; entry <= 30; entry++)
    {
        logger->info("Entry %u", entry);
    }
    takeCalls();
    M1Shield.setScreen(logger);
    std::string texts = "|" + takeTexts() + "|";
    CHECK(texts.find("|E|n|t|r|y| |1|0|") != std::string::npos && texts.find("|E|n|t|r|y| |3|0|") != std::string::npos && texts.find("|E|n|t|r|y| |9|") == std::string::npos,
          "of 30 lines in the buffer the newest 21, which fill the page, are replayed, and no older one is drawn on the way");

    LoggerScreen *wrapped = new LoggerScreen("Log");
    wrapped->setLogBufferSize(50);
    for (unsigned entry = 1; entry <= 25; entry++)
    {
        wrapped->info("Entry %u", entry);
    }
    wrapped->info("%s", std::string(80, 'x').c_str());
    takeCalls();
    M1Shield.setScreen(wrapped);
    texts = "|" + takeTexts() + "|";
    CHECK(texts.find("|E|n|t|r|y| |8|") != std::string::npos && texts.find("|E|n|t|r|y| |7|") == std::string::npos,
          "a line that wraps onto three rows counts three: with it the page holds 18 lines before it");

    M1Shield.setScreen(new BlankScreen());
}

// A target whose push logs one line, as a target or a provider of a sketch
// that logs in display() would; it draws on a display of its own, "M"
class LoggingTarget : public FakeRenderTarget
{
private:
    Adafruit_GFX _drawn;
    unsigned _pushes = 0;

public:
    ILogger *logger = nullptr; // Where the line goes, once
    unsigned logsAt = 0;       // The push, counted from 0, that logs it

    LoggingTarget() : FakeRenderTarget("M"), _drawn(320, 240, "M") {}

    Adafruit_GFX &getGFX() override { return _drawn; }

    bool display() override
    {
        if (logger != nullptr && _pushes++ == logsAt)
        {
            ILogger *once = logger;
            logger = nullptr;
            once->info("logged by a push");
        }
        return FakeRenderTarget::display();
    }
};

// The text drawn on one display in a text of calls, its characters joined
static std::string textOn(const std::string &calls, const char *display)
{
    const std::string start = std::string(display) + " print \"";
    std::string text;
    size_t at = 0;
    while (at < calls.size())
    {
        const size_t end = calls.find('\n', at);
        const std::string line = calls.substr(at, end - at);
        if (line.compare(0, start.size(), start) == 0)
        {
            text += line.substr(start.size(), line.size() - start.size() - 1);
        }
        at = (end == std::string::npos) ? calls.size() : end + 1;
    }
    return text;
}

static void testLoggerReplayLogged()
{
    printf("a line logged while a logger screen replays\n");

    startShield("A", 320, 240);
    LoggerScreen *logger = new LoggerScreen("Log");
    logger->setLogBufferSize(2);
    logger->info("First of the lines kept");
    logger->info("Second of the lines kept");

    // Push 0 is that of the frame open() draws, push 1 the first of the replay
    LoggingTarget mirror;
    mirror.logger = logger->asLogger();
    mirror.logsAt = 1;
    M1Shield.getRenderManager().addRenderTarget(&mirror);
    takeCalls();
    M1Shield.setScreen(logger);
    const std::string calls = takeCalls();
    const std::string onA = textOn(calls, "A");

    CHECK(mirror.logger == nullptr, "a push of the replay logs a line to the screen");
    CHECK(onA.find("First of the lines kept") != std::string::npos && onA.find("Second of the lines kept") != std::string::npos,
          "the two lines the full buffer holds are replayed whole, though the line logged during the replay would have taken the place of the first");
    CHECK(countOf(onA + textOn(calls, "M"), "logged by a push") == 1, "the line logged during the replay is drawn once, by the push that logged it, and is not replayed from the buffer");
    CHECK(logger->getLogBufferCount() == 2, "the buffer still holds its two lines");

    M1Shield.getRenderManager().removeRenderTarget(&mirror);
    M1Shield.setScreen(new BlankScreen());
}

// The time M1Shield has looked every 50 ms, with what the screens noted
static std::string waitNoting(unsigned long ms)
{
    for (unsigned long waited = 0; waited < ms; waited += 50)
    {
        fakeAdvance(50);
        M1Shield.loop();
    }
    return takeEvents();
}

static Screen *notingFactory(void *)
{
    note("forward");
    return nullptr;
}

static void testAutoForwardStart()
{
    printf("auto-forward switched on later\n");

    // _executeOnce() runs 100 ms after the console opened
    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    console->setBackScreen(notingFactory);
    waitNoting(200);

    press(FAKE_PIN_SELECT);
    takeEvents();
    console->setAutoForward(true, 1000);
    CHECK(waitNoting(900).empty() && waitNoting(200) == "forward", "switched on after an input, it goes ahead when its delay has run from then on");

    console = new ConsoleScreen();
    M1Shield.setScreen(console);
    console->setBackScreen(notingFactory);
    waitNoting(3000);
    console->setAutoForward(true, 1000);
    CHECK(waitNoting(900).empty() && waitNoting(200) == "forward", "switched on long after _executeOnce(), it waits its delay from then on and does not go ahead at once");

    console = new ConsoleScreen();
    M1Shield.setScreen(console);
    console->setBackScreen(notingFactory);
    console->setAutoForward(true, 1000);
    waitNoting(600);
    console->setAutoForward(true, 1000);
    CHECK(waitNoting(600) == "forward", "switched on again while it runs, it is not put back: it goes ahead 1000 ms after _executeOnce()");

    M1Shield.setScreen(new BlankScreen());
    takeEvents();
}

// An auto-forward on a console without a back screen has nowhere to go
static void testAutoForwardNowhere()
{
    printf("auto-forward without a back screen\n");

    static KeptLines &log = *new KeptLines;
    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    console->setTitle("Console");
    console->setLogger(log);
    console->setAutoForward(true, 1000);
    M1Shield.setScreen(console);
    log.lines.clear();
    waitNoting(1200);
    checkText(log.lines, "2 ConsoleScreen[Console]: actionTaken(): the auto-forward leads nowhere; no back screen is set\n",
              "when its delay has run it warns that it leads nowhere, once");
    log.lines.clear();
    waitNoting(2000);
    CHECK(log.lines.empty() && M1Shield.getScreen() == console, "it stays on the console and does not try again");

    console = new ConsoleScreen();
    console->setLogger(log);
    console->setBackScreen(notingFactory);
    console->setAutoForward(true, 1000);
    M1Shield.setScreen(console);
    log.lines.clear();
    CHECK(waitNoting(1200) == "forward" && log.lines.find("leads nowhere") == std::string::npos, "with a back screen it goes there without the warning");

    log.mute();
    M1Shield.setScreen(new BlankScreen());
    takeEvents();
}

// A console that counts the MENU inputs it is given and notes the time its
// _executeOnce() runs at. One that handles MENU itself keeps it, as a status
// page does, and passes every other input on to ConsoleScreen.
class AutoForwardProbe : public ConsoleScreen
{
public:
    bool handlesMenu = false;     // Whether MENU stops here
    unsigned menus = 0;           // The MENU inputs that reached actionTaken()
    unsigned long executedAt = 1; // What millis() read in _executeOnce()

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override
    {
        if ((action & BUTTON_MENU) != 0)
        {
            menus++;
            if (handlesMenu)
            {
                return nullptr;
            }
        }
        return ConsoleScreen::actionTaken(action, offsetX, offsetY);
    }

protected:
    void _executeOnce() override { executedAt = millis(); }
};

// An auto-forward is over once its call to actionTaken() has returned, also
// where a subclass handles MENU itself, and it is not lost when _executeOnce()
// returns as millis() reads 0
static void testAutoForwardEnds()
{
    printf("auto-forward handled by a subclass, and at millis() 0\n");

    static KeptLines &log = *new KeptLines;
    startShield("A", 320, 240);

    // A status page without a back screen
    AutoForwardProbe *console = new AutoForwardProbe();
    console->handlesMenu = true;
    console->setLogger(log);
    console->setAutoForward(true, 1000);
    M1Shield.setScreen(console);
    waitNoting(1200);
    CHECK(console->menus == 1 && M1Shield.getScreen() == console, "the auto-forward reaches a subclass that handles MENU itself, which stays on the console");
    log.lines.clear();
    press(FAKE_PIN_RIGHT);
    CHECK(log.lines.find("leads nowhere") == std::string::npos, "RIGHT pressed afterwards is not taken for the auto-forward: no warning that it leads nowhere");

    // Switched on again after its first auto-forward, a press cancels it
    console = new AutoForwardProbe();
    console->handlesMenu = true;
    console->setLogger(log);
    console->setAutoForward(true, 1000);
    M1Shield.setScreen(console);
    waitNoting(1200);
    console->setAutoForward(true, 1000);
    waitNoting(300);
    press(FAKE_PIN_SELECT);
    CHECK(console->getProgressValue() == 0, "switched on again, its countdown is cancelled by a press of SELECT: the bar is empty");
    waitNoting(2000);
    CHECK(console->menus == 1, "and the console does not go ahead a second time");

    // _executeOnce() runs 100 ms after the console opened, here as millis()
    // passes from its highest value to 0
    console = new AutoForwardProbe();
    console->setBackScreen(notingFactory);
    console->setAutoForward(true, 1000);
    fakeBoard().now = 0UL - 100;
    M1Shield.setScreen(console);
    takeEvents();
    const std::string early = waitNoting(1000);
    CHECK(console->executedAt == 0, "_executeOnce() ran as millis() read 0");
    CHECK(early.empty() && waitNoting(200) == "forward", "an auto-forward whose _executeOnce() returns as millis() reads 0 goes ahead when its delay has run, not before");

    log.mute();
    M1Shield.setScreen(new BlankScreen());
    takeEvents();
}

// A probe that hands out the mapping of the buttons of a confirmation
class DialogProbe : public ProbeScreen
{
public:
    explicit DialogProbe(const char *probeName) : ProbeScreen(probeName) {}
    using ContentScreen::_confirmAnswerOf;
};

// How long a call took on the clock of the board, as " after 50 ms"
static std::string after(unsigned long start)
{
    return " after " + std::to_string(millis() - start) + " ms";
}

static const uint8_t BUTTON_PINS[] = {FAKE_PIN_MENU, FAKE_PIN_SELECT, FAKE_PIN_LEFT, FAKE_PIN_RIGHT, FAKE_PIN_UP, FAKE_PIN_DOWN, FAKE_PIN_JOYSTICK_BUTTON};
static const char *const BUTTON_NAMES[] = {"MENU", "SELECT", "LEFT", "RIGHT", "UP", "DOWN", "JOYSTICK"};

static void testAlert()
{
    printf("alert()\n");

    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");

    std::string answers;
    for (uint8_t button = 0; button < 7; button++)
    {
        settle();
        tapePress(50, BUTTON_PINS[button]);
        const unsigned long start = millis();
        probe->alert("Disk full");
        answers += std::string(answers.empty() ? "" : "; ") + BUTTON_NAMES[button] + after(start);
    }
    checkText(answers, "MENU after 50 ms; SELECT after 50 ms; LEFT after 50 ms; RIGHT after 50 ms; UP after 50 ms; DOWN after 50 ms; JOYSTICK after 50 ms",
              "every button acknowledges an alert at its press, the button of the stick also while the joystick is not active");

    settle();
    takeCalls();
    tapePress(50, FAKE_PIN_SELECT);
    probe->alert("Disk full");
    std::string calls = takeCalls();
    checkText(cutPass(calls), "A setTextWrap 0\nA fillRect 0 208 320 20 07FF\nA setTextColor 0000\nA setTextSize 2\n"
                              "A setCursor 106 210\nA print \"Disk full\"\nA display\n",
              "an alert is a cyan band in place of the footer: the message in black, centered, without markers, pushed once");
    checkText(calls, "A setTextWrap 0\nA startWrite\nA fillRect 0 208 320 20 0000\nA endWrite\nA display\n", "acknowledged, it gives way to the footer, and nothing else is drawn again");

    settle();
    tapePress(50, FAKE_PIN_SELECT);
    probe->alert("The card is full and nothing more can be saved to it");
    calls = takeCalls();
    checkText(cutPass(calls), "A setTextWrap 0\nA fillRect 0 176 320 52 07FF\nA setTextColor 0000\nA setTextSize 2\n"
                              "A setCursor 40 178\nA print \"The card is full and\"\nA setCursor 46 194\nA print \"nothing more can be\"\n"
                              "A setCursor 94 210\nA print \"saved to it\"\nA display\n",
              "a message of several lines makes the band higher, upwards over the content: each line centered, with no marker on the last row");
    checkText(calls, "A setTextWrap 0\nA fillRect 0 176 320 32 0000\nA setTextColor FFFF\nA setTextSize 1\nA setCursor 1 36\nA print \"Probe\"\n"
                     "A drawRect 0 35 320 172 FFFF\nA startWrite\nA fillRect 0 208 320 20 0000\nA endWrite\nA display\n",
              "when it goes, the rows above the footer are cleared and the content, its border and the footer are drawn again");

    probe->notify("Saved");
    settle();
    tapePress(50, FAKE_PIN_SELECT);
    probe->alert("Disk full");
    calls = takeCalls();
    CHECK(!probe->isNotificationActive() && calls.find("Saved", calls.find("Disk full")) == std::string::npos, "an alert ends a notification that is showing: the footer comes back, not the notification");

    settle();
    probe->onAction = [probe](ActionTaken) -> Screen *
    {
        const unsigned long start = millis();
        probe->alert("Held");
        note("acknowledged" + after(start));
        return nullptr;
    };
    fakeBoard().input[FAKE_PIN_SELECT] = LOW;
    fakeTape(300, FAKE_PIN_SELECT, HIGH);
    tapePress(500, FAKE_PIN_SELECT);
    M1Shield.loop();
    checkText(takeEvents(), "Probe SELECT; acknowledged after 500 ms", "the button that is held when an alert comes up does not acknowledge it, nor does letting it go: its next press does");
    probe->onAction = nullptr;

    settle();
    fakeBoard().input[FAKE_PIN_DOWN] = LOW;
    const unsigned long start = millis();
    probe->alert("Down");
    const std::string atOnce = after(start);
    for (uint8_t pass = 0; pass < 13; pass++)
    {
        M1Shield.loop();
        fakeAdvance(50);
    }
    CHECK(atOnce == " after 0 ms" && takeEvents().empty(), "a button that went down since M1Shield last looked acknowledges at once, and that press is taken: the screen is not sent it, however long it is held");

    settle();
    takeCalls();
    const unsigned long startClosed = millis();
    ProbeScreen("Closed").alert("Nobody sees this");
    probe->alert((const char *)nullptr);
    CHECK(after(startClosed) == " after 0 ms" && takeCalls().empty(), "an alert on a screen that is not open, and one without a text, returns at once and draws nothing");

    startShield("A", 128, 64, true);
    probe = openProbe("Probe");
    tapePress(50, FAKE_PIN_SELECT);
    probe->alert("Disk full");
    calls = takeCalls();
    checkText(cutPass(calls), "A setTextWrap 0\nA fillRect 0 52 128 10 0001\nA setTextColor 0000\nA setTextSize 1\n"
                              "A setCursor 37 53\nA print \"Disk full\"\nA display\n",
              "a panel without a footer lends the alert the bottom 10 rows of its content area, in text of size 1 and, on a 1-bit panel, dark on lit");
    checkText(calls, "A setTextWrap 0\nA fillRect 0 52 128 10 0000\nA setTextColor 0001\nA setTextSize 1\nA setCursor 1 10\nA print \"Probe\"\nA display\n",
              "and gets them back cleared, with the content drawn again");
}

// A logger that records each line among the calls of the primary display,
// so that a check sees where in the drawing a line was logged
class CallLogger : public ILogger
{
private:
    void _line(const char *fmt, va_list args)
    {
        char text[160];
        vsnprintf(text, sizeof(text), fmt, args);
        M1Shield.getGFX().record("log");
        gfxCalls().back() += std::string(" ") + text; // record() keeps a line of 96 characters
    }

public:
    void info(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _line(fmt, args);
        va_end(args);
    }
    void warn(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _line(fmt, args);
        va_end(args);
    }
    void err(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _line(fmt, args);
        va_end(args);
    }
    void debug(const char *fmt, ...) override
    {
        va_list args;
        va_start(args, fmt);
        _line(fmt, args);
        va_end(args);
    }
    size_t write(uint8_t) override { return 1; }
    size_t write(const uint8_t *, size_t size) override { return size; }
};

static void testDialogAnswerLogged()
{
    printf("the answer of a dialog in the log\n");

    static CallLogger logger;
    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");
    probe->setLogger(logger);
    const std::string footer = "A fillRect 0 208 320 20 0000\n";

    settle();
    tapePress(50, FAKE_PIN_SELECT);
    probe->alert("Disk full");
    std::string calls = takeCalls();
    const size_t acknowledged = calls.find("A log ContentScreen[Probe]: alert(): acknowledged\n");
    CHECK(acknowledged != std::string::npos && acknowledged > calls.rfind(footer), "alert() logs that it was acknowledged once the band it covered is put back, so that a log on the screen itself does not print into the band");

    settle();
    tapePress(50, FAKE_PIN_LEFT);
    probe->confirm("Delete file?");
    calls = takeCalls();
    const size_t left = calls.find("A log ContentScreen[Probe]: confirm(): 'Delete file?' answered with the left choice 'Cancel'\n");
    CHECK(left != std::string::npos && left > calls.rfind(footer), "confirm() logs the left choice once the band is put back");

    settle();
    tapePress(50, FAKE_PIN_RIGHT);
    probe->confirm("Delete file?");
    calls = takeCalls();
    const size_t right = calls.find("A log ContentScreen[Probe]: confirm(): 'Delete file?' answered with the right choice 'OK'\n");
    CHECK(right != std::string::npos && right > calls.rfind(footer), "and the right choice");

    // A dialog asked of a screen that is not open is refused with an error
    // that says what the sketch is answered
    static KeptLines kept;
    ProbeScreen closed("Closed");
    closed.setLogger(kept);
    closed.alert("Nobody sees this");
    const bool answeredLeft = closed.confirm("Delete file?") == CONFIRM_LEFT && closed.confirm(String("Format card?")) == CONFIRM_LEFT;
    CHECK(answeredLeft, "confirm() on a screen that is not open answers the left choice");
    checkText(kept.lines,
              "3 ContentScreen[Closed]: alert(): the screen is not open; 'Nobody sees this' is not shown\n"
              "3 ContentScreen[Closed]: confirm(): the screen is not open; 'Delete file?' is not shown; the left choice is answered\n"
              "3 ContentScreen[Closed]: confirm(): the screen is not open; 'Format card?' is not shown; the left choice is answered\n",
              "the line of a refused alert says the text is not shown, and that of a refused confirm() also that the left choice is answered, the String form as well");
    takeEvents();
}

static void testAllocFailureLog()
{
    printf("a line about a failed allocation\n");

    // A factory that took its context and built nothing failed for want of
    // memory, as the factories of the library do: an error on each press
    static int context;
    static KeptLines kept;
    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");
    probe->setLogger(kept);
    auto pressBack = [probe]()
    {
        probe->setBackScreen([](void *) -> Screen * { return nullptr; }, &context);
        press(FAKE_PIN_MENU);
        probe->dismissNotification();
    };
    const std::string line = "3 ContentScreen[Probe]: _handleBackAction(): the back screen was not created; this screen stays\n";

    pressBack();
    checkText(kept.errors(), line, "with room between the heap and the stack the line is logged");

    kept.lines.clear();
    fakeHeapStackGap() = 799;
    pressBack();
    pressBack();
    CHECK(kept.errors().empty(), "with less room than the deepest logging path needs and a margin, 800 bytes, it is not logged: its frames would reach into the heap");
    fakeHeapStackGap() = 800;
    pressBack();
    checkText(kept.errors(), "3 utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: 2\n" + line,
              "the next one that has room is logged behind a line that counts the ones that were not");
    kept.lines.clear();
    pressBack();
    checkText(kept.errors(), line, "and the count starts over");

    fakeHeapStackGap() = 8192;
    takeEvents();
    takeCalls();
}

static void testBackFactoryStays()
{
    printf("a back factory without a context that builds nothing in the log\n");

    // Such a factory returns nullptr to keep the screen, as ContentScreen.md
    // says: a debug line on each press, not a failed allocation
    static KeptLines kept;
    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");
    probe->setLogger(kept);
    probe->setBackScreen([](void *) -> Screen * { return nullptr; });
    const std::string line = "0 ContentScreen[Probe]: _handleBackAction(): the back screen was not created; this screen stays\n";

    press(FAKE_PIN_MENU);
    press(FAKE_PIN_MENU);
    checkText(kept.lines, line + line, "a factory without a context that builds nothing gets a debug line on each press, not an error");

    kept.lines.clear();
    fakeHeapStackGap() = 799;
    press(FAKE_PIN_MENU);
    CHECK(kept.lines.empty(), "it waits for the stack all the same, as a factory of new (std::nothrow) returns nullptr without memory as well");
    fakeHeapStackGap() = 800;
    press(FAKE_PIN_MENU);
    checkText(kept.lines, line, "and the press it skipped is not counted among the lines about a failed allocation");

    static int context;
    kept.lines.clear();
    probe->setBackScreen([](void *) -> Screen * { return nullptr; }, &context);
    press(FAKE_PIN_MENU);
    checkText(kept.errors(), "3 ContentScreen[Probe]: _handleBackAction(): the back screen was not created; this screen stays\n",
              "so the next failed allocation is logged with no count in front of it");

    fakeHeapStackGap() = 8192;
    probe->dismissNotification();
    takeEvents();
    takeCalls();
}

static void testButtonActivationLogged()
{
    printf("a button activation in the log\n");

    static CallLogger logger;
    static const char *const BUTTONS[] = {"Zero", "One", "Two"};
    startShield("A", 320, 240);
    ButtonProbe *buttons = new ButtonProbe("Buttons");
    buttons->setButtonItems(BUTTONS, 3);
    buttons->setLogger(logger);
    M1Shield.setScreen(buttons);
    takeCalls();
    press(FAKE_PIN_SELECT);
    CHECK(takeCalls().find("A log ButtonScreen[Buttons]: actionTaken(): item 0 'Zero' activated\n") != std::string::npos, "the line of an activation names the button by its label, as that of a menu names its item");
    takeEvents();
    M1Shield.setScreen(new BlankScreen());
}

static void testRecoveryLogged()
{
    printf("an error state that clears in the log\n");

    static CallLogger logger;
    startShield("A", 320, 240);
    loadCard();

    FileBrowser *browser = new FileBrowser("/GAMES", "", true);
    browser->setLogger(logger);
    M1Shield.setScreen(browser);
    CHECK(takeCalls().find("is listed again") == std::string::npos, "a listing with no reason shown before it says nothing more");
    fakeCard().inserted = false;
    browser->reloadDirectory();
    takeCalls();
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    CHECK(takeCalls().find("A log FileBrowser[File Browser]: _showDirectory(): '/GAMES' is listed again\n") != std::string::npos, "a browser that lists its folder after it showed why it could not says that it is listed again");

    fakeCard().inserted = false;
    BinaryFileViewer *hex = new BinaryFileViewer("/GAMES/ARCADE/INVADERS.CMD");
    hex->setLogger(logger);
    M1Shield.setScreen(hex);
    takeCalls();
    fakeCard().inserted = true;
    press(FAKE_PIN_RIGHT);
    CHECK(takeCalls().find("_showCurrentPage(): '/GAMES/ARCADE/INVADERS.CMD' is shown again\n") != std::string::npos, "a hex viewer that reads its page after it showed an error says that the file is shown again");

    fakeCard().inserted = false;
    TextFileViewer *text = new TextFileViewer("/GAMES/ZORK.TXT");
    text->setLogger(logger);
    M1Shield.setScreen(text);
    takeCalls();
    fakeCard().inserted = true;
    press(FAKE_PIN_DOWN);
    CHECK(takeCalls().find("_showPage(): '/GAMES/ZORK.TXT' is shown again\n") != std::string::npos, "and so does a text viewer that reads its file again");

    loadCard();
    M1Shield.setScreen(new BlankScreen());
}

static void testConfirm()
{
    printf("confirm()\n");

    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");

    std::string answers;
    for (uint8_t button = 0; button < 7; button++)
    {
        settle();
        tapePress(50, BUTTON_PINS[button]);
        tapePress(400, FAKE_PIN_LEFT);
        const unsigned long start = millis();
        const ConfirmResult result = probe->confirm("Delete file?");
        answers += std::string(answers.empty() ? "" : "; ") + BUTTON_NAMES[button] + ((result == CONFIRM_LEFT) ? " left" : " right") + after(start);
    }
    checkText(answers, "MENU left after 50 ms; SELECT right after 50 ms; LEFT left after 50 ms; RIGHT right after 50 ms; UP left after 400 ms; DOWN left after 400 ms; JOYSTICK right after 50 ms",
              "LEFT and MENU answer the left choice; RIGHT, SELECT and the button of the stick, also while the joystick is not active, the right one; UP and DOWN do not answer, and the dialog waits on, here for a LEFT at 400 ms");

    settle();
    fakeTape(50, FAKE_PIN_RIGHT, LOW);
    fakeTape(50, FAKE_PIN_LEFT, LOW);
    CHECK(probe->confirm("Delete file?") == CONFIRM_LEFT, "LEFT and RIGHT in the same poll are the left choice");
    settle();
    fakeTape(50, FAKE_PIN_SELECT, LOW);
    fakeTape(50, FAKE_PIN_MENU, LOW);
    CHECK(probe->confirm("Delete file?") == CONFIRM_LEFT, "and so are MENU and SELECT: the safe answer wins");

    bool mapped = true;
    for (uint32_t pressed = 0; pressed <= 0xFFFFu; pressed++)
    {
        ConfirmResult result = CONFIRM_RIGHT;
        const bool answered = DialogProbe::_confirmAnswerOf((uint16_t)pressed, result);
        const bool left = (pressed & (BUTTON_LEFT | BUTTON_MENU)) != 0;
        const bool right = (pressed & (BUTTON_RIGHT | BUTTON_SELECT | BUTTON_JOYSTICK)) != 0;
        mapped = mapped && answered == (left || right) && (!answered || result == (left ? CONFIRM_LEFT : CONFIRM_RIGHT));
    }
    CHECK(mapped, "_confirmAnswerOf() maps every set of pressed buttons: LEFT or MENU the left choice, else RIGHT, SELECT or the push of the stick the right one, and nothing else answers");

    settle();
    takeCalls();
    takeEvents();
    fakeTape(50, FAKE_PIN_MENU, LOW);
    tapePress(100, FAKE_PIN_LEFT, 400);
    probe->confirm("Delete file?");
    std::string calls = takeCalls();
    M1Shield.loop();
    checkText(takeEvents(), "", "a MENU press answers the dialog with the left choice and is not sent to the screen afterwards, though the button is still down");

    checkText(cutPass(calls), "A setTextWrap 0\nA fillRect 0 208 320 20 F81F\nA setTextColor 0000\nA setTextSize 2\nA setCursor 2 210\nA print \"<Cancel\"\n"
                              "A setCursor 112 210\nA print \"Delete file?\"\nA setCursor 282 210\nA print \"OK>\"\nA display\n",
              "a confirmation is a magenta band in place of the footer: <Cancel at the left, OK> at the right and the message centered between them");
    checkText(calls, "A setTextWrap 0\nA startWrite\nA fillRect 0 208 320 20 0000\nA endWrite\nA display\n", "answered, it gives way to the footer");

    settle();
    tapePress(50, FAKE_PIN_RIGHT);
    CHECK(probe->confirm("Overwrite the file that is on the card?", "Keep it", "Overwrite") == CONFIRM_RIGHT, "a message that does not fit between its labels is answered like any other");
    checkText(takeTexts(), "<Keep it|Overwrite the file that is|on the card?|Overwrite>|Probe", "it is wrapped above the labels, which have the last row to themselves, and the content it covered is drawn again");

    settle();
    const unsigned long start = millis();
    const bool safeAnswers = ProbeScreen("Closed").confirm("Nobody sees this") == CONFIRM_LEFT && probe->confirm((const char *)nullptr) == CONFIRM_LEFT &&
                             probe->confirmF(nullptr, F("Keep"), F("OK")) == CONFIRM_LEFT;
    CHECK(safeAnswers && after(start) == " after 0 ms" && takeCalls().empty(), "a screen that is not open, and no text, also in confirmF(), answer the left choice at once and draw nothing");

    settle();
    tapePress(50, FAKE_PIN_RIGHT);
    probe->confirm("Sure?", nullptr, "OK");
    const std::string withoutLeft = takeCalls();
    settle();
    tapePress(50, FAKE_PIN_RIGHT);
    CHECK(probe->confirmF(F("Sure?"), nullptr, F("OK")) == CONFIRM_RIGHT && takeCalls() == withoutLeft && withoutLeft.find("A print \"OK>\"") != std::string::npos && withoutLeft.find("<") == std::string::npos,
          "confirmF() with a left label that is null shows the dialog with no label at that end and waits for its answer, as confirm() does");

    FakeDisplay small("B", 128, 64, true);
    DisplayRenderTarget second(small);
    M1Shield.addDisplay(second, 5, 6, -1);
    takeCalls();
    tapePress(50, FAKE_PIN_SELECT);
    probe->confirm("Delete file?");
    calls = takeCalls();
    CHECK(countOf(calls, "B print \"Delete file?\"") == 1 && countOf(calls, "A print \"Delete file?\"") == 1 && countOf(calls, "B display") == 2 && countOf(calls, "A display") == 2 &&
              calls.find("A print") > calls.find("B display"),
          "with a second panel the dialog is drawn on each display and taken off each again, the primary last, with a push each time");
    M1Shield.getRenderManager().removeRenderTarget(&second);
}

// The stick on a confirmation and on an alert
static void testConfirmStick()
{
    printf("the stick on a confirmation\n");

    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");
    M1Shield.activateJoystick();

    // Each direction 100 ms into the dialog and back at the center 100 ms
    // later; a LEFT at 500 ms answers a dialog the stick leaves waiting
    struct Push
    {
        const char *name;
        int x;
        int y;
    };
    static const Push PUSHES[] = {{"left", 0, 512}, {"right", 1023, 512}, {"up", 512, 0}, {"down", 512, 1023}, {"up-left", 0, 0}, {"up-right", 1023, 0}, {"down-left", 0, 1023}, {"down-right", 1023, 1023}};
    std::string answers;
    for (const Push &push : PUSHES)
    {
        settle();
        fakeTapeAnalog(100, FAKE_PIN_JOYSTICK_X, push.x);
        fakeTapeAnalog(100, FAKE_PIN_JOYSTICK_Y, push.y);
        fakeTapeAnalog(200, FAKE_PIN_JOYSTICK_X, 512);
        fakeTapeAnalog(200, FAKE_PIN_JOYSTICK_Y, 512);
        tapePress(500, FAKE_PIN_LEFT);
        const unsigned long start = millis();
        const ConfirmResult result = probe->confirm("Delete file?");
        answers += std::string(answers.empty() ? "" : "; ") + push.name + ((result == CONFIRM_LEFT) ? " left" : " right") + after(start);
    }
    checkText(answers, "left left after 100 ms; right right after 100 ms; up left after 500 ms; down left after 500 ms; up-left left after 100 ms; up-right right after 100 ms; down-left left after 100 ms; down-right right after 100 ms",
              "with the joystick active the stick to the left, a diagonal on the left included, answers the left choice and the stick to the right the right one; up and down do not answer, and the dialog waits on, here for a LEFT at 500 ms");

    // A stick held right since before the dialog, sent by loop(), and a RIGHT
    // at 4 s in case nothing else answers
    settle();
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_X] = 1023;
    M1Shield.loop();
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(2000, FAKE_PIN_JOYSTICK_X, 0);
    fakeTapeAnalog(2100, FAKE_PIN_JOYSTICK_X, 512);
    tapePress(4000, FAKE_PIN_RIGHT);
    unsigned long start = millis();
    ConfirmResult result = probe->confirm("Delete file?");
    checkText(std::string((result == CONFIRM_LEFT) ? "left" : "right") + after(start), "left after 2000 ms",
              "a stick held right since before the confirmation does not answer it; at the center at 1 s and pushed left at 2 s it answers the left choice");

    // One push to the left that leans into up-left on its way, while a second
    // confirmation follows the first at once
    settle();
    fakeTapeAnalog(100, FAKE_PIN_JOYSTICK_X, 0);
    fakeTapeAnalog(150, FAKE_PIN_JOYSTICK_Y, 0);
    fakeTapeAnalog(250, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(250, FAKE_PIN_JOYSTICK_Y, 512);
    tapePress(600, FAKE_PIN_RIGHT);
    tapePress(1000, FAKE_PIN_MENU);
    start = millis();
    std::string turned;
    for (uint8_t dialog = 0; dialog < 2; dialog++)
    {
        result = probe->confirm("Delete file?");
        turned += std::string(turned.empty() ? "" : "; ") + ((result == CONFIRM_LEFT) ? "left" : "right") + after(start);
    }
    checkText(turned, "left after 100 ms; right after 600 ms",
              "a push to the left that turns into up-left is one answer: the turn does not answer the confirmation that follows at once, which waits for the RIGHT at 600 ms");

    // One push up that leans into up-left on its way
    settle();
    fakeTapeAnalog(100, FAKE_PIN_JOYSTICK_Y, 0);
    fakeTapeAnalog(150, FAKE_PIN_JOYSTICK_X, 0);
    fakeTapeAnalog(250, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(250, FAKE_PIN_JOYSTICK_Y, 512);
    tapePress(600, FAKE_PIN_RIGHT);
    start = millis();
    result = probe->confirm("Delete file?");
    checkText(std::string((result == CONFIRM_LEFT) ? "left" : "right") + after(start), "left after 150 ms",
              "a push up that leans into up-left answers the left choice at the lean: straight up is followed, not taken, and the lean has a side");

    // One push down that leans into down-right on its way
    settle();
    fakeTapeAnalog(100, FAKE_PIN_JOYSTICK_Y, 1023);
    fakeTapeAnalog(150, FAKE_PIN_JOYSTICK_X, 1023);
    fakeTapeAnalog(250, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(250, FAKE_PIN_JOYSTICK_Y, 512);
    tapePress(600, FAKE_PIN_LEFT);
    start = millis();
    result = probe->confirm("Delete file?");
    checkText(std::string((result == CONFIRM_LEFT) ? "left" : "right") + after(start), "right after 150 ms",
              "a push down that leans into down-right answers the right choice at the lean");

    // A stick held up since before the dialog, sent by loop(), that leans
    // into up-left half a second in, and a RIGHT at 2 s. The push down-right
    // before ended as settle() began: up within the rebound after it would
    // count as the center, so the push up comes later.
    settle();
    fakeAdvance(100);
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_Y] = 0;
    M1Shield.loop();
    fakeTapeAnalog(500, FAKE_PIN_JOYSTICK_X, 0);
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_Y, 512);
    tapePress(2000, FAKE_PIN_RIGHT);
    start = millis();
    result = probe->confirm("Delete file?");
    checkText(std::string((result == CONFIRM_LEFT) ? "left" : "right") + after(start), "right after 2000 ms",
              "a stick held up since before the confirmation does not answer it when it leans into up-left: the RIGHT at 2 s does");

    // The stick leaves an alert waiting, pushed to each of the four sides
    settle();
    fakeTapeAnalog(100, FAKE_PIN_JOYSTICK_X, 0);
    fakeTapeAnalog(200, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(300, FAKE_PIN_JOYSTICK_X, 1023);
    fakeTapeAnalog(400, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(500, FAKE_PIN_JOYSTICK_Y, 0);
    fakeTapeAnalog(600, FAKE_PIN_JOYSTICK_Y, 512);
    fakeTapeAnalog(700, FAKE_PIN_JOYSTICK_Y, 1023);
    fakeTapeAnalog(800, FAKE_PIN_JOYSTICK_Y, 512);
    tapePress(900, FAKE_PIN_SELECT);
    start = millis();
    probe->alert("Disk full");
    checkText(after(start), " after 900 ms", "the directions of the stick do not acknowledge an alert, also while the joystick is active: SELECT at 900 ms does");

    // With the joystick not active the stick is not read
    M1Shield.deactivateJoystick();
    settle();
    fakeTapeAnalog(100, FAKE_PIN_JOYSTICK_X, 0);
    fakeTapeAnalog(200, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(300, FAKE_PIN_JOYSTICK_X, 1023);
    fakeTapeAnalog(400, FAKE_PIN_JOYSTICK_X, 512);
    tapePress(500, FAKE_PIN_RIGHT);
    start = millis();
    result = probe->confirm("Delete file?");
    checkText(std::string((result == CONFIRM_LEFT) ? "left" : "right") + after(start), "right after 500 ms",
              "with the joystick not active the stick pushed left and right does not answer a confirmation: the RIGHT at 500 ms does");

    M1Shield.setScreen(new BlankScreen());
}

// refresh() called inside a render pass draws on the target of the pass and
// leaves the push to it, as the other drawing helpers of the screens do
static void testRefreshInsidePass()
{
    printf("refresh() inside a render pass\n");

    startShield("A", 320, 240);
    FakeDisplay small("B", 128, 64, true);
    DisplayRenderTarget second(small);
    M1Shield.addDisplay(second, 5, 6, -1);
    ProbeScreen *probe = openProbe("Probe");

    // A pass that draws the screen and something of its own over it, and
    // pushes its frame when it is whole
    M1Shield.renderAll([probe]
                       {
                           probe->refresh();
                           M1Shield.getGFX().fillRect(0, 0, 4, 4, 0xF800);
                           M1Shield.display(); });
    const std::string calls = takeCalls();
    CHECK(countOf(calls, "A display") == 1 && countOf(calls, "B display") == 1,
          "each display is pushed once, by the pass, and not a second time from inside it");
    CHECK(calls.find("B fillRect 0 0 4 4 F800\nB display\n") != std::string::npos && calls.rfind("A fillRect 0 0 4 4 F800\nA display\n") == calls.size() - 34,
          "and each push comes when the frame of its display is whole, after what the pass drew over the screen");

    probe->refresh();
    const std::string own = takeCalls();
    CHECK(countOf(own, "A display") == 1 && countOf(own, "B display") == 1, "outside a pass refresh() pushes each display itself, once");

    // A console written to and cleared inside a pass, as a logger that
    // draws does from inside one
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    takeCalls();
    M1Shield.renderAll([console]
                       {
                           console->print("x");
                           M1Shield.getGFX().fillRect(0, 0, 4, 4, 0xF800);
                           M1Shield.display(); });
    std::string calls2 = takeCalls();
    CHECK(countOf(calls2, "A display") == 1 && countOf(calls2, "B display") == 1 && calls2.find("B print \"x\"") != std::string::npos &&
              calls2.find("B fillRect 0 0 4 4 F800\nB display\n") != std::string::npos,
          "print() on a console inside a pass draws on the target of the pass, and each display is pushed once, by the pass, when its frame is whole");
    M1Shield.renderAll([console]
                       {
                           console->cls();
                           M1Shield.display(); });
    calls2 = takeCalls();
    CHECK(countOf(calls2, "A display") == 1 && countOf(calls2, "B display") == 1, "and so does cls()");
    console->print("y");
    calls2 = takeCalls();
    CHECK(countOf(calls2, "A display") == 1 && countOf(calls2, "B display") == 1, "outside a pass print() pushes each display itself, once");
    console->cls();
    calls2 = takeCalls();
    CHECK(countOf(calls2, "A display") == 1 && countOf(calls2, "B display") == 1, "and so does cls()");

    M1Shield.getRenderManager().removeRenderTarget(&second);
    M1Shield.setScreen(new BlankScreen());
}

// The stick on a console page that waits to be turned
static void testConsoleStick()
{
    printf("the stick on a console page that waits\n");

    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    M1Shield.activateJoystick();

    // 21 lines, each with its line end, fill a page of 21. The line after
    // them waits in print() for the page to be turned, 5 s at most.
    std::string page;
    for (unsigned line = 1; line <= 21; line++)
    {
        page += "Line " + std::to_string(line) + "\n";
    }
    const std::string rest = page.substr(page.find('\n') + 1);
    console->print(page.c_str());
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_X, 1023);
    fakeTapeAnalog(1100, FAKE_PIN_JOYSTICK_X, 512);
    unsigned long start = millis();
    console->print("Next\n");
    unsigned long waited = millis() - start;
    CHECK(waited >= 1000 && waited < 1100 && !console->isWaitingForPaging(), "the stick pushed right 1 s into the wait turns the page, as RIGHT does, well before the timeout");

    // The page now holds the line that waited; 20 more fill it
    console->print(rest.c_str());
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_X, 0);
    fakeTapeAnalog(1100, FAKE_PIN_JOYSTICK_X, 512);
    tapePress(8000, FAKE_PIN_RIGHT);
    start = millis();
    console->print("Next\n");
    waited = millis() - start;
    CHECK(waited >= 8000 && waited < 8100, "the stick pushed left holds the timeout, as LEFT does: the page waits past the 5 s until RIGHT turns it at 8 s");

    // A stick held right from before the wait does not turn the page; let go
    // and pushed again it does
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_X] = 1023;
    M1Shield.loop();
    console->print(rest.c_str());
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(2000, FAKE_PIN_JOYSTICK_X, 1023);
    fakeTapeAnalog(2100, FAKE_PIN_JOYSTICK_X, 512);
    start = millis();
    console->print("Next\n");
    waited = millis() - start;
    CHECK(waited >= 2000 && waited < 2100, "a stick held right since before the wait leaves the page; at the center at 1 s and pushed right again at 2 s it turns it");

    // A push up that leans into up-right turns the page at the lean
    console->print(rest.c_str());
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_Y, 0);
    fakeTapeAnalog(1050, FAKE_PIN_JOYSTICK_X, 1023);
    fakeTapeAnalog(1200, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(1200, FAKE_PIN_JOYSTICK_Y, 512);
    start = millis();
    console->print("Next\n");
    waited = millis() - start;
    CHECK(waited >= 1050 && waited < 1100, "a push up that leans into up-right 50 ms later turns the page at the lean, as RIGHT does");

    // A push up in one wait, held through the next: that wait drops it as
    // it begins, so the lean into up-right does not turn its page
    console->print(rest.c_str());
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_Y, 0);
    tapePress(1500, FAKE_PIN_RIGHT);
    start = millis();
    console->print("Next\n");
    waited = millis() - start;
    CHECK(waited >= 1500 && waited < 1600, "straight up does not turn a page: RIGHT at 1.5 s does");
    console->print(rest.c_str());
    fakeTapeAnalog(1000, FAKE_PIN_JOYSTICK_X, 1023);
    fakeTapeAnalog(1500, FAKE_PIN_JOYSTICK_X, 512);
    fakeTapeAnalog(1500, FAKE_PIN_JOYSTICK_Y, 512);
    tapePress(3000, FAKE_PIN_RIGHT);
    start = millis();
    console->print("Next\n");
    waited = millis() - start;
    CHECK(waited >= 3000 && waited < 3100, "held up into the next wait and leaned into up-right there, the stick does not turn that page: RIGHT at 3 s does");

    M1Shield.deactivateJoystick();
    M1Shield.setScreen(new BlankScreen());
}

// A probe whose footer has the height a test gives it in place of the one of
// the display, and shows the hints a test gives it
class FooterProbe : public ProbeScreen
{
protected:
    uint16_t _getFooterHeight() const override { return footerHeight; }
    void _drawFooter() override { _drawFooterHints(footerHints); }

public:
    uint16_t footerHeight;
    UIHintSet footerHints;

    FooterProbe(const char *probeName, uint16_t height) : ProbeScreen(probeName), footerHeight(height), footerHints(0) {}
    using ContentScreen::_setErrorState;
    using ContentScreen::_hasErrorState;
};

// A menu whose error state and menu-button hint a test sets
class ErrorMenu : public MenuProbe
{
public:
    explicit ErrorMenu(const char *title) : MenuProbe(title) {}
    using ContentScreen::_setErrorState;
    using ContentScreen::_clearErrorState;
    using MenuScreen::_setMenuButtonHint;
};

// Every footer path asks _getFooterHeight() whether there is a footer
static void testFooterHeight()
{
    printf("a footer of the height a subclass gives it\n");

    // 12 rows on a 128x64 panel, which has no footer of its own: from row
    // 50 down to the progress bar
    static const char *const LABELS[] = {"Back", "Next"};
    startShield("A", 128, 64, true);
    FooterProbe *probe = new FooterProbe("Probe", 12);
    probe->setButtonItems(LABELS, 2);
    M1Shield.setScreen(probe);
    CHECK(takeCalls().find("A fillRect 0 50 128 12 0000\n") != std::string::npos, "a subclass that gives a small display a footer has it filled");
    probe->refresh();
    checkText(takeTextsOf(50, 62), "Back|Next", "and its labels drawn in it");
    probe->notify("Saved");
    takeCalls();
    idle(3500);
    const std::string expired = takeCalls();
    CHECK(!probe->isNotificationActive() && expired.find("A fillRect 0 50 128 12 0000\n") != std::string::npos && expired.find("A print \"Back\"") != std::string::npos &&
              expired.find("A print \"Next\"") != std::string::npos,
          "a notification in that footer is drawn over with the footer when it ends");

    // No footer on a 320x240 panel, which has one of its own: the hints
    // stand under the message of an error state, as on a small display
    startShield("A", 320, 240);
    FooterProbe *bare = new FooterProbe("Bare", 0);
    bare->footerHints = uiHintBit(UI_HINT_RETRY);
    M1Shield.setScreen(bare);
    bare->_setErrorState(F("No card"));
    std::string texts = takeTexts();
    CHECK(endsWithText(texts, "[S]Retry") && texts.find("[S] Retry") == std::string::npos, "a subclass that takes the footer of a large display has the hints of an error state under its message, and no labels below it");
    bare->footerHints = uiHintBit(UI_HINT_BACK) | uiHintBit(UI_HINT_RETRY);
    bare->refresh();
    texts = takeTexts();
    CHECK(endsWithText(texts, "[M]Back [S]Retry") && texts.find("[M] Back") == std::string::npos, "and the line follows when its hints change");

    // A menu on a 128x64 panel that names MENU while the error shows: the
    // hints gain [M]Up
    static const char *const ITEMS[] = {"Zero", "One"};
    startShield("A", 128, 64, true);
    ErrorMenu *menu = new ErrorMenu("Menu");
    menu->setMenuItems(ITEMS, 2);
    M1Shield.setScreen(menu);
    menu->_setErrorState(F("No card"));
    takeCalls();
    menu->_setMenuButtonHint(UI_HINT_UP);
    menu->refreshMenu();
    const std::string calls = takeCalls();
    // Both lines of hints are cleared, rows 42 to 59: the hints before may
    // have taken the second one
    const size_t cleared = calls.rfind("A fillRect 1 42 126 18 0000\n");
    CHECK(cleared != std::string::npos && calls.find("A print \"[M]Up\"", cleared) != std::string::npos && calls.rfind("A display\n") > cleared,
          "refreshMenu() after its hints changed draws the line again over its cleared lines, with the new hints, and pushes it");

    M1Shield.setScreen(new BlankScreen());
}

// While an error state stands its message takes the place of the rows: a
// menu offers no move and no select, and the hidden rows take no input. Only
// MENU acts, and a subclass's own SELECT comes first, as FileBrowser's retry
// and [M]Up do.
static void testMenuUnderError()
{
    printf("a menu under an error state\n");

    static const char *const ITEMS[] = {"Zero", "One"};
    startShield("A", 320, 240);
    ErrorMenu *menu = new ErrorMenu("Menu");
    menu->setMenuItems(ITEMS, 2);
    M1Shield.setScreen(menu);
    checkText(hints(menu), "[^v] Move|[S] Select", "a menu of two items names the buttons that move and select");
    menu->_setErrorState(F("No card"));
    checkText(hints(menu), "", "under an error state its footer names neither");
    takeEvents();
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    press(FAKE_PIN_RIGHT);
    CHECK(takeEvents().empty() && menu->selected() == 0 && takeCalls().empty(), "DOWN, SELECT and RIGHT move and activate no hidden row, and draw nothing");
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "menu item -1", "MENU still asks the subclass where it leads without a back screen");
    menu->_clearErrorState();
    press(FAKE_PIN_DOWN);
    CHECK(menu->selected() == 1, "once the error is cleared DOWN moves again");

    startShield("A", 128, 64, true);
    menu = new ErrorMenu("Menu");
    menu->setMenuItems(ITEMS, 2);
    M1Shield.setScreen(menu);
    menu->_setErrorState(F("No card"));
    takeCalls();
    menu->refresh();
    const std::string texts = takeTexts();
    CHECK(texts.find("No card") != std::string::npos && texts.find("Move") == std::string::npos && texts.find("Select") == std::string::npos,
          "on a small display the line under the message names neither");

    // A browser in a folder below its root that shows an error: MENU goes
    // up, and SELECT reads the card again
    loadCard();
    startShield("A", 320, 240);
    FileBrowser *browser = new FileBrowser("/GAMES", "", true);
    M1Shield.setScreen(browser);
    browser->navigateToDirectory("ARCADE");
    fakeCard().inserted = false;
    browser->reloadDirectory();
    checkText(hints(browser), "[M] Up|[S] Retry", "a browser that shows No SD card below its root names MENU, which goes up, and SELECT, which retries");
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    CHECK(strcmp(browser->getCurrentDirectory().c_str(), "/GAMES/ARCADE") == 0 && hints(browser).find("[S] Open") != std::string::npos, "SELECT lists the folder again once the card is back");
    fakeCard().inserted = false;
    browser->reloadDirectory();
    fakeCard().inserted = true;
    press(FAKE_PIN_MENU);
    CHECK(strcmp(browser->getCurrentDirectory().c_str(), "/GAMES") == 0, "MENU under the error goes to the folder above");

    M1Shield.setScreen(new BlankScreen());
}

// A line feed or a carriage return in a text cut to its region shows as a
// space, on the line of the region; the band of a notification on 320x240
// starts at row 208, and size 2 has 12 pixels to a character
static void testFittedLineEnds()
{
    printf("a line end in a text cut to its region\n");

    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");
    probe->notify("Saved\nOK");
    std::string calls = takeCalls();
    CHECK(calls.find("A setCursor 112 210\nA print \"Saved OK\"\n") != std::string::npos && calls.find("\\x0A") == std::string::npos,
          "a notification shows a line feed as a space, centered on the line of its band");
    probe->notifyF(F("Saved\nOK"));
    CHECK(takeCalls() == calls, "and so does a notification from flash");
    probe->notify("Saved\r");
    calls = takeCalls();
    CHECK(calls.find("A setCursor 124 210\nA print \"Saved \"\n") != std::string::npos && calls.find("\\x0D") == std::string::npos,
          "a carriage return shows as a space as well, and counts as a character where the text is centered");
    probe->dismissNotification();

    tapePress(50, FAKE_PIN_RIGHT);
    takeCalls();
    probe->confirm("Delete?", "No\nway", "OK");
    calls = takeCalls();
    CHECK(calls.find("No way") != std::string::npos && calls.find("\\x0A") == std::string::npos, "a line feed in an answer of a confirmation shows as a space");

    M1Shield.setScreen(new BlankScreen());
}

// The String forms given a String without text: on the board one that found
// no memory, or one built from nullptr, which it cannot tell apart. Each does
// what its C-string form does with nullptr, and logs one line that says so.
static void testStringWithoutText()
{
    printf("a String without text\n");

    static CallLogger logger;
    startShield("A", 320, 240);
    FooterProbe *probe = new FooterProbe("Probe", 20);
    M1Shield.setScreen(probe);
    probe->setLogger(logger);
    probe->_setErrorState(F("No card"));
    takeCalls();

    const std::string line = "A log ContentScreen[Probe]: %s(): a String argument has no text, as when it found no memory\n";
    auto lineOf = [&line](const char *function)
    {
        std::string text = line;
        text.replace(text.find("%s"), 2, function);
        return text;
    };

    probe->_setErrorState(String::invalid());
    std::string calls = takeCalls();
    CHECK(!probe->_hasErrorState() && calls.find(lineOf("_setErrorState")) == 0 && countOf(calls, " log ") == 1,
          "_setErrorState() clears the error, as nullptr does, and logs one line that the String has no text");

    probe->alert(String::invalid());
    checkText(takeCalls(), lineOf("alert"), "alert() shows nothing and returns at once, as with nullptr, and logs the line");
    probe->notify(String::invalid());
    checkText(takeCalls(), lineOf("notify"), "notify() shows nothing, and logs the line");
    CHECK(!probe->isNotificationActive(), "and no notification is active");
    CHECK(probe->confirm(String::invalid()) == CONFIRM_LEFT, "confirm() without a message returns the left choice at once, as with nullptr");
    checkText(takeCalls(), lineOf("confirm"), "and logs the line, and shows nothing");
    CHECK(probe->confirm(String::invalid(), String::invalid(), String::invalid()) == CONFIRM_LEFT, "with none of its three texts as well");
    checkText(takeCalls(), lineOf("confirm"), "where it logs the line once");

    settle();
    tapePress(50, FAKE_PIN_RIGHT);
    takeCalls();
    CHECK(probe->confirm(String("Delete?"), String::invalid(), String("OK")) == CONFIRM_RIGHT, "confirm() with a label without text shows the dialog and waits for the answer");
    calls = takeCalls();
    CHECK(calls.find(lineOf("confirm")) == 0 && countOf(calls, "has no text") == 1 && calls.find("print \"Delete?\"") != std::string::npos && calls.find("Cancel") == std::string::npos,
          "without that label, after the line");

    probe->setTitle(String::invalid());
    calls = takeCalls();
    CHECK(probe->getTitle() == nullptr && calls == "A log Screen[Probe]: setTitle(): a String argument has no text, as when it found no memory\n",
          "setTitle() clears the title, as nullptr does, and logs the line under the name the screen had");
    probe->setTitle("Probe");

    probe->alert((const char *)nullptr);
    probe->notify(String("Saved"));
    calls = takeCalls();
    CHECK(probe->isNotificationActive() && countOf(calls, "has no text") == 0, "nullptr to a C-string form and a String with text log no such line");
    probe->dismissNotification();

    // Short of stack the line is counted, as every line about a failed
    // allocation is, and the next one that has room says how many were not
    fakeHeapStackGap() = 799;
    takeCalls();
    probe->alert(String::invalid());
    CHECK(takeCalls().empty(), "below 800 bytes of stack the line is not logged");
    fakeHeapStackGap() = 8192;
    probe->alert(String::invalid());
    checkText(takeCalls(), "A log utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: 1\n" + lineOf("alert"), "the next one with room is, behind the count");
    M1Shield.setScreen(new BlankScreen());
}

// The String forms of the lists and the String constructor of LoggerScreen,
// given a String without text: each leaves its place empty, as nullptr does,
// and logs one line for the call that says so
static void testStringListsWithoutText()
{
    printf("a String without text in a list or in the title of a logger screen\n");

    static CallLogger logger;
    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Menu");
    M1Shield.setScreen(menu);
    menu->setLogger(logger);
    takeCalls();

    const String items[] = {String("One"), String::invalid(), String::invalid()};
    menu->setMenuItems(items, 3);
    std::string calls = takeCalls();
    CHECK(countOf(calls, "A log MenuScreen[Menu]: setMenuItems(): a String argument has no text, as when it found no memory\n") == 1 && countOf(calls, " log ") == 1,
          "setMenuItems() logs one line for the call, however many of its Strings have no text");
    CHECK(strcmp(menu->item(0), "One") == 0 && menu->item(1) == nullptr && menu->item(2) == nullptr, "and their rows stay empty, as with nullptr");
    const String good[] = {String("One"), String("Two")};
    menu->setMenuItems(good, 2);
    CHECK(countOf(takeCalls(), "has no text") == 0, "Strings with text log no such line");

    ButtonProbe *buttons = new ButtonProbe("Buttons");
    M1Shield.setScreen(buttons);
    buttons->setLogger(logger);
    takeCalls();
    const String labels[] = {String("A"), String::invalid()};
    buttons->setButtonItems(labels, 2);
    calls = takeCalls();
    CHECK(countOf(calls, "A log ContentScreen[Buttons]: setButtonItems(): a String argument has no text, as when it found no memory\n") == 1 && countOf(calls, " log ") == 1,
          "setButtonItems() logs the line once as well");
    buttons->setButtonItems(good, 2);
    CHECK(countOf(takeCalls(), "has no text") == 0, "and none for labels with text");

    static KeptLines &shieldLog = *new KeptLines; // M1Shield keeps a reference to it
    M1Shield.setLogger(shieldLog);
    shieldLog.lines.clear();
    LoggerScreen *untitled = new LoggerScreen(String::invalid());
    CHECK(untitled->getTitle() == nullptr, "a logger screen built from a String without text has no title, as one built from nullptr");
    checkText(shieldLog.lines, "3 LoggerScreen[Unknown]: LoggerScreen(): a String argument has no text, as when it found no memory\n",
              "and logs the line to the logger it took from M1Shield");
    shieldLog.lines.clear();
    LoggerScreen *titled = new LoggerScreen(String("Log"));
    CHECK(titled->getTitle() != nullptr && strcmp(titled->getTitle(), "Log") == 0 && shieldLog.lines.empty(), "one built from a String with text has that title and logs nothing");
    delete untitled;
    delete titled;
    shieldLog.mute();
    M1Shield.setScreen(new BlankScreen());
}

// A console that notes what reaches it, and runs what a test hooks in after
// its loop(), as a subclass that prints there does
class ConsoleProbe : public ConsoleScreen
{
public:
    std::function<void()> afterLoop; // Run after ConsoleScreen::loop()

    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override
    {
        note("Console " + actionName(action));
        return ConsoleScreen::actionTaken(action, offsetX, offsetY);
    }

    void loop() override
    {
        ConsoleScreen::loop();
        if (afterLoop)
        {
            afterLoop();
        }
    }

    void setBlocking(bool blocking) { _setPagingBlocking(blocking); }
};

// A button or a direction held through a dialog or a console page wait
// sends nothing more once it ends, until it has been let go
static void testHeldThroughDialog()
{
    printf("a direction held through a dialog\n");

    startShield("A", 320, 240);
    ProbeScreen *probe = openProbe("Probe");
    bool opened = false;
    bool useAlert = false;
    probe->onAction = [probe, &opened, &useAlert](ActionTaken action) -> Screen *
    {
        // The first RIGHT opens the dialog, which SELECT answers
        if ((action & (BUTTON_RIGHT | JOYSTICK_RIGHT)) != 0 && !opened)
        {
            opened = true;
            if (useAlert)
            {
                probe->alert("Reset done");
            }
            else
            {
                probe->confirm("Reset?");
            }
        }
        return nullptr;
    };

    for (bool alert : {false, true})
    {
        settle();
        takeEvents();
        opened = false;
        useAlert = alert;
        tapePress(500, FAKE_PIN_SELECT);
        fakeBoard().input[FAKE_PIN_RIGHT] = LOW;
        M1Shield.loop();
        idle(1000);
        fakeBoard().input[FAKE_PIN_RIGHT] = HIGH;
        idle(100);
        checkText(takeEvents(), "Probe RIGHT", alert ? "RIGHT held through the alert it opened, and 1 s after it, is not sent again" : "RIGHT held through the confirmation it opened, and 1 s after it, is not sent again");
    }

    settle();
    takeEvents();
    opened = false;
    useAlert = false;
    M1Shield.activateJoystick();
    idle(100);
    takeEvents();
    tapePress(500, FAKE_PIN_SELECT);
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_X] = 1023;
    M1Shield.loop();
    idle(1000);
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_X] = 512;
    idle(100);
    std::string events = takeEvents();
    CHECK(countOf(events, "stick-right") == 1, "nor is the stick held right through the confirmation it opened");
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_X] = 1023;
    idle(100);
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_X] = 512;
    idle(100);
    CHECK(countOf(takeEvents(), "stick-right") == 1, "back at the center and pushed again, it is");
    M1Shield.deactivateJoystick();

    // UP is not polled by a confirmation: pressed during it, it reaches the
    // screen afterwards
    settle();
    takeEvents();
    tapePress(200, FAKE_PIN_UP, 1000);
    tapePress(500, FAKE_PIN_SELECT);
    probe->confirm("Reset?");
    idle(100);
    checkText(takeEvents(), "Probe UP", "UP pressed for the first time during a confirmation reaches actionTaken() after the answer");
    idle(1000);
    takeEvents();

    // DOWN held from before a console page wait, which the timeout ends
    ConsoleProbe *console = new ConsoleProbe();
    M1Shield.setScreen(console);
    settle();
    takeEvents();
    std::string page;
    for (unsigned line = 1; line <= 21; line++)
    {
        page += "Line " + std::to_string(line) + "\n";
    }
    console->print(page.c_str());
    fakeBoard().input[FAKE_PIN_DOWN] = LOW;
    M1Shield.loop();
    console->print("Next\n");
    idle(1000);
    fakeBoard().input[FAKE_PIN_DOWN] = HIGH;
    idle(100);
    checkText(takeEvents(), "Console DOWN", "DOWN held through a console page wait, and 1 s after it, is not sent again");

    M1Shield.setScreen(new BlankScreen());
}

// The back screen of the consoles below: a probe named Back
static Screen *backProbe(void *)
{
    return new ProbeScreen("Back");
}

// A console in PAGING_WAIT_TIMEOUT made the current screen, with Back as its
// back screen or none, and nobody at the controls
static ConsoleProbe *openTimedConsole(bool withBack)
{
    ConsoleProbe *console = new ConsoleProbe();
    console->setPagingMode(PAGING_WAIT_TIMEOUT);
    if (withBack)
    {
        console->setBackScreen(backProbe);
    }
    M1Shield.setScreen(console);
    settle();
    takeEvents();
    takeCalls();
    return console;
}

// A page that waits for its timeout polls every button: Menu leads back
// where a back screen is set, and a button held past the wait stays out
static void testTimedPageButtons()
{
    printf("the buttons on a console page that waits for its timeout\n");

    startShield("A", 320, 240);

    // 21 lines fill a page of 21; 25 need the next page as well, and the
    // print waits at Line 22 for the timeout of 5 s
    std::string page, lines;
    for (unsigned line = 1; line <= 25; line++)
    {
        lines += "Line " + std::to_string(line) + "\n";
        if (line == 21)
        {
            page = lines;
        }
    }

    ConsoleProbe *console = openTimedConsole(true);
    tapePress(500, FAKE_PIN_MENU);
    unsigned long start = millis();
    console->print(lines.c_str());
    unsigned long waited = millis() - start;
    const std::string texts = "|" + takeTexts() + "|";
    CHECK(waited >= 500 && waited < 600 && !console->isWaitingForPaging(), "a tap of MENU 500 ms into the wait ends it, where a back screen is set, well before the timeout");
    CHECK(texts.find("|L|i|n|e| |2|1|") != std::string::npos && texts.find("|L|i|n|e| |2|2|") == std::string::npos, "the rest of the text that waited is not drawn");
    console->print("More\n");
    CHECK(takeTexts().empty(), "nor is what is printed after it while the console is on its way back");
    M1Shield.loop();
    CHECK(M1Shield.getScreen() != console, "the next M1Shield.loop() leads back");
    checkText(takeEvents(), "Back open", "to the back screen, with no MENU sent to actionTaken() of the console");

    // A subclass that prints a page after ConsoleScreen::loop()
    console = openTimedConsole(true);
    console->print(page.c_str());
    unsigned prints = 0;
    console->afterLoop = [console, &page, &prints]
    {
        prints++;
        console->print(page.c_str());
    };
    tapePress(500, FAKE_PIN_MENU);
    start = millis();
    M1Shield.loop();
    waited = millis() - start;
    CHECK(waited >= 500 && waited < 600 && prints == 1 && M1Shield.getScreen() == console, "the print of a subclass after ConsoleScreen::loop() waits on the full page until MENU ends the wait");
    takeCalls();
    start = millis();
    M1Shield.loop();
    CHECK(millis() == start && prints == 2 && M1Shield.getScreen() != console, "the next pass leads back, and the print the subclass makes in it returns at once");
    CHECK(takeTexts().find("L|i|n|e") == std::string::npos, "and draws nothing");
    checkText(takeEvents(), "Back open", "the back screen opens once");

    // Without a back screen MENU does nothing there, and DOWN does not turn
    // the page either; held past the timeout it is not sent afterwards
    console = openTimedConsole(false);
    console->print(page.c_str());
    tapePress(300, FAKE_PIN_MENU);
    fakeTape(500, FAKE_PIN_DOWN, LOW);
    fakeTape(5600, FAKE_PIN_DOWN, HIGH);
    start = millis();
    console->print("Next\n");
    waited = millis() - start;
    CHECK(waited >= 5000 && waited < 5100, "without a back screen MENU and DOWN leave the page to its timeout");
    idle(700);
    checkText(takeEvents(), "", "DOWN pressed in the wait and held past it is not sent to actionTaken() once the page has turned, nor is the tap of MENU");
    fakeBoard().input[FAKE_PIN_DOWN] = LOW;
    M1Shield.loop();
    fakeBoard().input[FAKE_PIN_DOWN] = HIGH;
    idle(100);
    checkText(takeEvents(), "Console DOWN", "let go and pressed again, DOWN is");

    // Without blocking no page waits between prints, and every button
    // reaches actionTaken()
    console = openTimedConsole(true);
    console->setBlocking(false);
    start = millis();
    console->print(lines.c_str());
    CHECK(millis() == start && !console->isWaitingForPaging(), "without blocking the print turns the page and returns at once");
    press(FAKE_PIN_UP);
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "Console UP; Console MENU; Back open", "UP and MENU reach actionTaken(), and MENU leads back");

    M1Shield.setScreen(new BlankScreen());
    takeEvents();
}

// The texts drawn in the rows of the console on 320x240, which start at row
// 36, as one text: the display records each character as a text of its own
static std::string consoleText()
{
    std::string text;
    for (char c : takeTextsOf(36, FOOTER_TOP))
    {
        if (c != '|')
        {
            text += c;
        }
    }
    return text;
}

// replayLogBuffer(): the lines of the buffer drawn again on an open screen
static void testLoggerReplayAgain()
{
    printf("a logger screen draws its buffer again\n");

    startShield("A", 320, 240);
    LoggerScreen *logger = new LoggerScreen("Log");
    logger->setLogBufferSize(5);
    logger->info("First line");
    logger->warn("Second line");
    logger->err("Third line");
    takeCalls();
    M1Shield.setScreen(logger);
    const std::string opened = consoleText();
    CHECK(opened.find("First line") != std::string::npos && opened.find("Third line") != std::string::npos && opened.find("00:00:00") != std::string::npos,
          "open() replays the three lines with their time");

    logger->refresh();
    CHECK(consoleText().find("line") == std::string::npos, "refresh() draws the console again, and it is empty");
    logger->replayLogBuffer();
    CHECK(consoleText() == opened, "replayLogBuffer() draws the same lines open() drew");
    CHECK(logger->getLogBufferCount() == 3, "and the buffer still holds three lines, not six");

    logger->info("Fourth line");
    takeCalls();
    logger->setTimestampEnabled(false);
    logger->replayLogBuffer();
    const std::string again = consoleText();
    CHECK(again.find("00:00:00") == std::string::npos && again.find("[INFO] First line") != std::string::npos && again.find("[INFO] Fourth line") != std::string::npos,
          "after setTimestampEnabled(false) the lines shown are drawn again without their time, the newest one included");
    logger->replayLogBuffer();
    std::string top;
    for (char c : takeTextsOf(36, 44))
    {
        if (c != '|')
        {
            top += c;
        }
    }
    CHECK(top == "[INFO] First line", "the page is cleared first: a replay starts on the top row, not below the lines already shown");

    logger->clearLogBuffer();
    takeCalls();
    logger->replayLogBuffer();
    CHECK(takeCalls().empty(), "with an empty buffer it draws nothing and leaves the page as it is");

    LoggerScreen *unbuffered = new LoggerScreen("Log");
    M1Shield.setScreen(unbuffered);
    unbuffered->info("Shown");
    takeCalls();
    unbuffered->replayLogBuffer();
    CHECK(takeCalls().empty(), "nor does it on a screen without a buffer");

    LoggerScreen *dropped = new LoggerScreen("Log");
    dropped->setLogBufferSize(5);
    M1Shield.setScreen(dropped);
    dropped->info("Kept, then dropped");
    dropped->setLogBufferSize(0);
    takeCalls();
    dropped->replayLogBuffer();
    CHECK(takeCalls().empty() && dropped->getLogBufferCount() == 0, "nor on one whose buffer setLogBufferSize(0) took away after it kept a line");

    dropped->setLogBufferSize(5);
    dropped->info("Kept again");
    fakeHeapRoomLimit() = 512;
    dropped->setLogBufferSize(4);
    fakeHeapRoomLimit() = SIZE_MAX;
    takeCalls();
    dropped->replayLogBuffer();
    CHECK(dropped->getLogBufferSize() == 0 && takeCalls().empty(), "nor on one whose new buffer found no room, which left it without one");

    LoggerScreen *closed = new LoggerScreen("Log");
    closed->setLogBufferSize(5);
    closed->info("Kept");
    takeCalls();
    closed->replayLogBuffer();
    CHECK(takeCalls().empty() && closed->getLogBufferCount() == 1, "nor on a screen that is not open, which keeps its line for open()");
    delete closed;

    M1Shield.setScreen(new BlankScreen());
}

void testScreenFlow()
{
    testScreenOnShield();
    testSetScreenFromSketch();
    testSetScreenFromInside();
    testSetScreenWhileDeleted();
    testScreenNotOnHeap();
    testOpenWithoutParent();
    testBackScreen();
    testContentText();
    testNotificationWithoutFooter();
    testPageThatEndsFull();
    testPromptAndNotification();
    testPageTurnPush();
    testConsoleStick();
    testConsoleTextSize();
    testConsoleOverlayRestore();
    testConsoleMonoColors();
    testLoggerLightBackground();
    testLoggerLineStart();
    testLoggerReplay();
    testLoggerReplayLogged();
    testAutoForwardStart();
    testAutoForwardNowhere();
    testAutoForwardEnds();
    testAlert();
    testConfirm();
    testConfirmStick();
    testRefreshInsidePass();
    testFooterHeight();
    testMenuUnderError();
    testFittedLineEnds();
    testStringWithoutText();
    testStringListsWithoutText();
    testHeldThroughDialog();
    testTimedPageButtons();
    testDialogAnswerLogged();
    testAllocFailureLog();
    testBackFactoryStays();
    testRecoveryLogged();
    testButtonActivationLogged();
    testLoggerReplayAgain();
}
