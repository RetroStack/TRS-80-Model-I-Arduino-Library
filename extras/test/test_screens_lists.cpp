/*
 * test_screens_lists.cpp - Native tests for the selection in a menu and in a row of buttons, and for a file browser that is confined to a folder
 *
 * Part of test_screens. MenuScreen and ButtonScreen step their selection
 * over items that cannot be selected, FileBrowser lists the card of
 * stub/FakeShield.h and stays inside its root, and TextFileViewer says
 * whether a sideways step moved its view. The checks pin what the code does
 * today, one expectation each.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "test_screens.h"
#include "BinaryFileViewer.h"
#include "FileBrowser.h"
#include "LoggerScreen.h"
#include "SDCard.h"
#include "TextFileViewer.h"
#include <algorithm>
#include <type_traits>
#include <utility>

// Press a button a number of times and say where the selection stood after each press, as "3 4 6 "
template <typename Probe>
static std::string walk(Probe *probe, uint8_t pin, uint8_t presses)
{
    std::string selections;
    for (uint8_t i = 0; i < presses; i++)
    {
        press(pin);
        selections += std::to_string(probe->selected()) + " ";
    }
    return selections;
}

static void testMenuSelection()
{
    printf("the selection in a menu\n");

    static const char *const ITEMS[] = {"Zero", "One", nullptr, "Three", "", "Five", "Six", "Seven"};

    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Menu");
    menu->disabled = (1u << 0) | (1u << 5);
    menu->setMenuItems(ITEMS, 8);
    checkText(std::to_string(menu->selected()), "1", "setMenuItems() selects the first item that can be selected, which here is the second");

    M1Shield.setScreen(menu);
    CHECK(takeCalls().find("A fillRect 151 193 3 3 FFFF\n") != std::string::npos, "a page that is followed by another one has three dots below its rows");
    checkText(shown(menu), "Menu|2/8|  |Zero|> |One|  |Three|  |  |Five",
              "a page is six rows on this panel: the selected row has the marker, an item without text leaves its row empty, and the header counts the selected item among all eight");
    checkText(hints(menu), "[^v] Move|[S] Select", "the footer names the buttons that move and that select");

    checkText(walk(menu, FAKE_PIN_DOWN, 2), "3 4 ", "DOWN steps over an item without text and takes one whose text is empty");
    takeCalls();
    checkText(walk(menu, FAKE_PIN_DOWN, 1), "6 ", "it steps over a disabled item, here onto the next page");
    const std::vector<std::string> &turned = gfxCalls();
    CHECK(std::find(turned.begin(), turned.end(), "A fillRect 151 193 3 3 0000") != turned.end(), "the last page has its three dots drawn in the background color");
    checkText(takeTexts(), "7/8|> |Six|  |Seven", "the next page is drawn with its two items and four rows that stand for none, and the position in the header follows");
    checkText(walk(menu, FAKE_PIN_DOWN, 5), "7 1 3 4 6 ", "from the last item DOWN wraps to the first that can be selected, on the first page");
    checkText(walk(menu, FAKE_PIN_UP, 5), "4 3 1 7 6 ", "UP does the same the other way");
    takeEvents();

    press(FAKE_PIN_SELECT);
    press(FAKE_PIN_RIGHT);
    press(FAKE_PIN_LEFT);
    checkText(takeEvents(), "menu item 6; menu item 6; menu item 6", "SELECT, RIGHT and LEFT activate the selected item");
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "menu item -1", "MENU without a back screen asks the subclass with ITEM_INDEX_BACK");

    menu->setBackScreen([](void *) -> Screen *
                        {
                            note("back factory");
                            return nullptr;
                        });
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "back factory", "with a back screen MENU builds that, and the subclass is not asked");
    menu->setBackScreen(nullptr);

    menu->select(200);
    checkText(std::to_string(menu->selected()), "7", "the selection setter takes an index past the end for the last item");
    menu->select(5);
    checkText(std::to_string(menu->selected()), "6", "it takes a disabled item for the next item that can be selected");
    menu->select(2);
    checkText(std::to_string(menu->selected()), "3", "and an item without text the same");

    menu->disabled = 0xFFFF;
    menu->setMenuItems(ITEMS, 8);
    std::string none = walk(menu, FAKE_PIN_DOWN, 2);
    none += walk(menu, FAKE_PIN_UP, 1);
    checkText(none, "0 0 0 ", "in a menu where nothing can be selected the selection rests on item 0 and does not move");
    takeEvents();
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "", "SELECT activates nothing there");
    checkText(shown(menu), "Menu|1/8|  |Zero|  |One|  |Three|  |  |Five", "no row has the marker, and the header counts item 0 as the selected one");
    checkText(hints(menu), "", "and the footer has no hint");

    menu->clearMenuItems();
    takeCalls();
    std::string empty = walk(menu, FAKE_PIN_DOWN, 1);
    empty += walk(menu, FAKE_PIN_UP, 1);
    checkText(empty, "0 0 ", "in an empty menu UP and DOWN leave the selection on 0");
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "", "SELECT activates nothing");
    CHECK(takeCalls().empty(), "and none of the three draws anything");
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "menu item -1", "MENU still asks the subclass");
    checkText(shown(menu), "Menu|No items", "it says No items in place of its rows");
    menu->refresh();
    CHECK(takeCalls().find("A setCursor 112 113\nA print \"No items\"") != std::string::npos, "centered in the area of 170 rows from row 36 as overlayTextY() centers a line: from row 113");
    checkText(hints(menu), "", "and its footer has no hint");

    static const char *const NAMED[] = {"Zero", "One", "Two"};
    MenuProbe *values = new MenuProbe("Values");
    values->showValues = true;
    values->setMenuItems(NAMED, 3);
    M1Shield.setScreen(values);
    checkText(shown(values), "Values|> |Zero|  |One|On|  |Two|Auto", "a value from RAM and one from flash are drawn in the rows of their items, behind the labels");

    // A notification on 128x64 stands on rows 52 to 61, over the fifth menu
    // row, rows 50 to 59
    static const char *const MANY[] = {"Zero", "One", "Two", "Three", "Four", "Five", "Six"};
    startShield("A", 128, 64, true);
    MenuProbe *covered = new MenuProbe("Covered");
    covered->setMenuItems(MANY, 7);
    M1Shield.setScreen(covered);
    covered->notify("Saved");
    walk(covered, FAKE_PIN_DOWN, 3);
    CHECK(covered->isNotificationActive(), "a step to a row above the band of a notification leaves the notification");
    takeCalls();
    walk(covered, FAKE_PIN_DOWN, 1);
    CHECK(!covered->isNotificationActive() && takeTexts().find("Saved") == std::string::npos, "a step to the row the band covers dismisses the notification, so that the selected row shows");

    // A panel of 128x20: a content area of 8 rows from row 10, lower than a
    // menu row of 10, which the menu shows one of all the same
    startShield("A", 128, 20, true);
    MenuProbe *low = new MenuProbe("Low");
    low->setMenuItems(NAMED, 3);
    M1Shield.setScreen(low);
    const std::string calls = takeCalls();
    CHECK(calls.find("A fillRect 1 10 126 8 ") != std::string::npos && calls.find("A fillRect 1 10 126 10 ") == std::string::npos,
          "a content area lower than a row: the one row it shows is filled down to the end of the area, not over the progress bar");
    CHECK(calls.find(" 3 3 ") == std::string::npos, "and no page dots are drawn below the area, where the room left below the row was taken as 65534 pixels");
}

// The texts one display printed in a string of calls after its cursor was set
// on a row from fromY down, joined by |
static std::string printedOn(const std::string &calls, char display, int fromY)
{
    std::string texts;
    int x = 0, y = -1;
    for (size_t at = 0; at < calls.size();)
    {
        size_t end = calls.find('\n', at);
        end = (end == std::string::npos) ? calls.size() : end;
        const std::string line = calls.substr(at, end - at);
        at = end + 1;

        const size_t quote = line.find(" print \"");
        if (line.empty() || line[0] != display || sscanf(line.c_str() + 1, " setCursor %d %d", &x, &y) == 2)
        {
            continue;
        }
        if (quote != std::string::npos && y >= fromY)
        {
            texts += (texts.empty() ? "" : "|") + printedText(line, quote);
        }
    }
    return texts;
}

static void testDeletedOpen()
{
    printf("a menu deleted while it is open\n");

    static const char *const ITEMS[] = {"Zero", "One"};
    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Gone");
    menu->setMenuItems(ITEMS, 2);
    menu->setButtonItems(ITEMS, 2);
    menu->open();
    takeCalls();
    delete menu;
    CHECK(takeCalls().empty(), "frees its items and its labels without drawing the menu or the footer again");
}

// The stored texts of the first items of a menu, joined by |, with - for an item without text
static std::string itemsOf(MenuProbe *menu, uint8_t count)
{
    std::string texts;
    for (uint8_t i = 0; i < count; i++)
    {
        const char *text = menu->item(i);
        texts += (i == 0 ? "" : "|") + std::string(text == nullptr ? "-" : text);
    }
    return texts;
}

static void testMenuOwnItems()
{
    printf("a menu given the texts of its own items\n");

    static const char *const ITEMS[] = {"Alpha", "Beta", "Gamma"};
    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Own");
    menu->setMenuItems(ITEMS, 3);
    M1Shield.setScreen(menu);

    const char *const again[] = {menu->item(0), menu->item(1) + 1, menu->item(2), "New"};
    menu->setMenuItems(again, 4);
    checkText(itemsOf(menu, 4), "Alpha|eta|Gamma|New", "setMenuItems() takes the texts _getMenuItem() returns, and a pointer into one of them, as a subclass that rebuilds its list passes them");
    checkText(shown(menu), "Own|> |Alpha|  |eta|  |Gamma|  |New", "and draws the four rows with them");
}

// String() has a buffer of one byte on the AVR core, as String("") has, and
// the stub of WString.h keeps that: only a String whose allocation failed has
// no text
static void testMenuStringItems()
{
    printf("a menu given an array of Strings\n");

    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Strings");
    const String items[] = {String("A"), String(), String("C")};
    menu->setMenuItems(items, 3);
    M1Shield.setScreen(menu);
    checkText(walk(menu, FAKE_PIN_DOWN, 1), "1 ", "DOWN selects the item of String(), a row without a label that can be selected, as String(\"\") gives");
    checkText(menu->item(1) != nullptr ? menu->item(1) : "(nullptr)", "", "its text is empty, not missing");

    const String broken[] = {String("A"), String::invalid(), String("C")};
    menu->setMenuItems(broken, 3);
    checkText(walk(menu, FAKE_PIN_DOWN, 1), "2 ", "DOWN steps over the item of a String whose allocation failed, an empty row that cannot be selected");
}

// A menu that sets its items with one of them selected, as a subclass does
class PreselectProbe : public MenuProbe
{
    // Whether a call of _setMenuItems() with a T for its items compiles; P
    // puts the lookup off until the class is complete
    template <typename T, typename P = PreselectProbe>
    static auto takes(int) -> decltype(std::declval<P &>()._setMenuItems(std::declval<T>(), (uint8_t)0, (uint8_t)0), true) { return true; }
    template <typename T>
    static bool takes(...) { return false; }

public:
    explicit PreselectProbe(const char *title) : MenuProbe(title) {}
    template <typename T>
    static bool setsFrom() { return takes<T>(0); }
    void setFromRam(const char *const *items, uint8_t count, uint8_t selected) { _setMenuItems(items, count, selected); }
    void setFromFlash(const __FlashStringHelper *const *items, uint8_t count, uint8_t selected) { _setMenuItems(items, count, selected); }
    void setFromNullptr(uint8_t count, uint8_t selected) { _setMenuItems(nullptr, count, selected); }
    void setFromNullArray(uint8_t count, uint8_t selected) { _setMenuItems((const char *const *)nullptr, count, selected); }
};

// The items of a menu set with one selected, from RAM, from flash or nullptr
static void testMenuPreselect()
{
    printf("a menu that sets its items with one selected, from RAM, from flash or nullptr\n");

    CHECK(PreselectProbe::setsFrom<const __FlashStringHelper *const *>(), "_setMenuItems() takes an array of texts in flash");
    CHECK(PreselectProbe::setsFrom<std::nullptr_t>() && PreselectProbe::setsFrom<const char *const *>(), "a call with nullptr and one with an array of C strings compile beside it");

    static const char *const ITEMS[] = {"Zero", "One", "Two", "Three", "Four"};
    const __FlashStringHelper *const flashItems[] = {F("Zero"), F("One"), F("Two"), F("Three"), F("Four")};
    startShield("A", 320, 240);
    PreselectProbe *menu = new PreselectProbe("Pick");
    menu->setMenuItems(ITEMS, 5);
    M1Shield.setScreen(menu);
    takeCalls();
    menu->setFromRam(ITEMS, 5, 3);
    const std::string fromRam = takeCalls();
    menu->setFromRam(ITEMS, 5, 0);
    takeCalls();
    menu->setFromFlash(flashItems, 5, 3);
    const std::string fromFlash = takeCalls();
    CHECK(menu->selected() == 3 && itemsOf(menu, 5) == "Zero|One|Two|Three|Four", "items from flash on an open menu are copied, with item 3 selected");
    CHECK(countOf(fromFlash, " print \"Three\"") == 1 && fromFlash == fromRam, "and the menu is drawn once, as the same items from RAM draw it");

    menu->setFromNullArray(5, 3);
    const std::string fromNullArray = takeCalls();
    menu->setFromRam(ITEMS, 5, 0);
    takeCalls();
    menu->setFromNullptr(5, 3);
    const std::string fromNullptr = takeCalls();
    CHECK(fromNullptr == fromNullArray && fromNullptr.find(" print \"No items\"") != std::string::npos && itemsOf(menu, 1) == "-",
          "nullptr empties the menu and says so, as a null array of C strings does");
}

// A screen that sets its error state from outside, for the forms it takes
class NullErrorProbe : public ProbeScreen
{
public:
    explicit NullErrorProbe(const char *probeName) : ProbeScreen(probeName) {}
    using ContentScreen::_setErrorState;
    using ContentScreen::_hasErrorState;
};

// Whether a call with nullptr compiles, as std::true_type or std::false_type:
// the items of a menu, the labels of a footer and the error state of a screen
template <typename S>
static auto nullItemsCall(int) -> decltype(std::declval<S &>().setMenuItems(nullptr, (uint8_t)0), std::true_type());
template <typename S>
static std::false_type nullItemsCall(...);
template <typename S>
static auto nullLabelsCall(int) -> decltype(std::declval<S &>().setButtonItems(nullptr, (uint8_t)0), std::true_type());
template <typename S>
static std::false_type nullLabelsCall(...);
template <typename S>
static auto nullErrorCall(int) -> decltype(std::declval<S &>()._setErrorState(nullptr), std::true_type());
template <typename S>
static std::false_type nullErrorCall(...);

// The calls with nullptr where they compile; nothing where they do not, so
// that the suite builds either way. The calls stand in templates that are
// made only for the forms that compile.
template <typename S>
static void setItemsFromNullptr(S *menu, uint8_t count, std::true_type) { menu->setMenuItems(nullptr, count); }
template <typename S>
static void setItemsFromNullptr(S *, uint8_t, std::false_type) {}
template <typename S>
static void setLabelsFromNullptr(S *screen, uint8_t count, std::true_type) { screen->setButtonItems(nullptr, count); }
template <typename S>
static void setLabelsFromNullptr(S *, uint8_t, std::false_type) {}
template <typename S>
static void setErrorFromNullptr(S *screen, std::true_type) { screen->_setErrorState(nullptr); }
template <typename S>
static void setErrorFromNullptr(S *, std::false_type) {}
template <typename V>
static V *makeFromNullptr(std::true_type) { return new V(nullptr); }
template <typename V>
static V *makeFromNullptr(std::false_type) { return nullptr; }
template <typename V>
static V *makeFromNullptr() { return makeFromNullptr<V>(std::integral_constant<bool, std::is_constructible<V, std::nullptr_t>::value>()); }

// The text of a title, "(null)" for none
static std::string titleText(const Screen *screen)
{
    return (screen->getTitle() != nullptr) ? screen->getTitle() : "(null)";
}

// nullptr in the overload sets of the screens that take a text or an array of
// texts by its type: each takes it, beside the forms that typed nulls and
// literals reach, and does what its C-string form does with a null pointer
static void testNullptrForms()
{
    printf("nullptr in every text overload set of the screens\n");

    using NullItems = decltype(nullItemsCall<MenuProbe>(0));
    using NullLabels = decltype(nullLabelsCall<ProbeScreen>(0));
    using NullError = decltype(nullErrorCall<NullErrorProbe>(0));
    CHECK(NullItems::value && decltype(nullItemsCall<ButtonProbe>(0))::value == false, "setMenuItems(nullptr, n) compiles beside its array forms");
    CHECK(NullLabels::value && decltype(nullLabelsCall<ButtonProbe>(0))::value, "setButtonItems(nullptr, n) compiles, on a screen with a footer and on a row of buttons");
    CHECK(NullError::value, "_setErrorState(nullptr) compiles beside its three forms");
    CHECK((std::is_constructible<TextFileViewer, std::nullptr_t>::value && std::is_constructible<BinaryFileViewer, std::nullptr_t>::value && std::is_constructible<LoggerScreen, std::nullptr_t>::value),
          "TextFileViewer(nullptr), BinaryFileViewer(nullptr) and LoggerScreen(nullptr) compile, as FileBrowser(nullptr) does");
    CHECK((std::is_constructible<TextFileViewer, const char(&)[9]>::value && std::is_constructible<TextFileViewer, const __FlashStringHelper *>::value && std::is_constructible<TextFileViewer, String>::value),
          "a literal, a text in flash and a String still reach their own constructors");

    static const char *const ITEMS[] = {"One", "Two", "Three"};
    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Menu");
    menu->setMenuItems(ITEMS, 3);
    M1Shield.setScreen(menu);
    takeCalls();
    setItemsFromNullptr(menu, 3, NullItems());
    checkText(shown(menu), "Menu|No items", "setMenuItems(nullptr, 3) empties the menu, as a null array does");

    ProbeScreen *probe = new ProbeScreen("Probe");
    static const char *const LABELS[] = {"Left", "Right"};
    probe->setButtonItems(LABELS, 2);
    M1Shield.setScreen(probe);
    checkText(hints(probe), "Left|Right", "a footer with two labels");
    setLabelsFromNullptr(probe, 2, NullLabels());
    checkText(hints(probe), "", "setButtonItems(nullptr, 2) leaves it without labels, as a null array does");

    NullErrorProbe *errors = new NullErrorProbe("Errors");
    M1Shield.setScreen(errors);
    errors->_setErrorState(F("No card"));
    takeCalls();
    setErrorFromNullptr(errors, NullError());
    const std::string cleared = takeCalls();
    CHECK(!errors->_hasErrorState() && cleared.find(" print \"Errors\"") != std::string::npos, "_setErrorState(nullptr) clears the error and draws the content again, as a null C string does");

    TextFileViewer *text = makeFromNullptr<TextFileViewer>();
    TextFileViewer textNull((const char *)nullptr);
    CHECK(text != nullptr && std::string(text->getFilename()) == "" && titleText(text) == titleText(&textNull), "TextFileViewer(nullptr) has no file and the title of a null path");
    delete text;
    BinaryFileViewer *hex = makeFromNullptr<BinaryFileViewer>();
    BinaryFileViewer hexNull((const char *)nullptr);
    CHECK(hex != nullptr && std::string(hex->getFilename()) == "" && titleText(hex) == titleText(&hexNull), "BinaryFileViewer(nullptr) as well");
    delete hex;
    LoggerScreen *logger = makeFromNullptr<LoggerScreen>();
    LoggerScreen loggerNull((const char *)nullptr);
    CHECK(logger != nullptr && titleText(logger) == titleText(&loggerNull), "LoggerScreen(nullptr) has the title of a null C string");
    delete logger;
    takeEvents();
}

static void testMenuStepRows()
{
    printf("the rows a step in a menu draws\n");

    static const char *const ITEMS[] = {"Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven"};
    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Rows");
    menu->setMenuItems(ITEMS, 8);
    M1Shield.setScreen(menu);

    takeCalls();
    press(FAKE_PIN_DOWN);
    std::string step = takeCalls();
    checkText(printedOn(step, 'A', 36), "  |Zero|> |One", "a step that stays on the page draws the row it leaves and the row it selects, and no other");
    CHECK(countOf(step, " 318 26 ") == 2 && step.find("A fillRect 151 193 3 3") == std::string::npos, "two rows are filled, and the dots below the page are not drawn again");
    CHECK(step.find("A print \"2/8\"") != std::string::npos && countOf(step, "A display") == 1, "the header shows the new position, and the panel is pushed once");
    press(FAKE_PIN_UP);
    checkText(printedOn(takeCalls(), 'A', 36), "> |Zero|  |One", "a step up draws the same two rows");

    walk(menu, FAKE_PIN_DOWN, 5);
    takeCalls();
    press(FAKE_PIN_DOWN);
    checkText(printedOn(takeCalls(), 'A', 36), "> |Six|  |Seven", "a step onto the next page draws that page whole");
    press(FAKE_PIN_DOWN);
    checkText(printedOn(takeCalls(), 'A', 36), "  |Six|> |Seven", "a step on it the two rows again");
    press(FAKE_PIN_DOWN);
    checkText(printedOn(takeCalls(), 'A', 36), "> |Zero|  |One|  |Two|  |Three|  |Four|  |Five", "and the wrap from the last item to the first the whole first page");

    menu->refreshMenu();
    checkText(printedOn(takeCalls(), 'A', 36), "> |Zero|  |One|  |Two|  |Three|  |Four|  |Five", "refreshMenu() draws every row");
    menu->select(1);
    checkText(printedOn(takeCalls(), 'A', 36), "  |Zero|> |One|  |Two|  |Three|  |Four|  |Five", "and so does the selection setter, after which a subclass may have changed other rows");

    FakeDisplay small("B", 128, 64, true);
    DisplayRenderTarget second(small);
    M1Shield.addDisplay(second, 5, 6, -1);
    menu->refresh();
    walk(menu, FAKE_PIN_DOWN, 3);
    takeCalls();
    press(FAKE_PIN_DOWN);
    step = takeCalls();
    checkText(printedOn(step, 'A', 36), "  |Four|> |Five", "with a second display, whose page holds five rows, a step from the fifth item to the sixth draws two rows where it stays on the page");
    checkText(printedOn(step, 'B', 10), ">|Five| |Six| |Seven", "and the whole page where it turns the page");
    M1Shield.getRenderManager().removeRenderTarget(&second);
}

// Stick readings for one pass of M1Shield.loop(), as the kernel takes them:
// 0 to 255, here scaled up to the 0 to 1023 the pins read
static void stickPass(uint8_t x, uint8_t y)
{
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_X] = x * 4;
    fakeBoard().analogInput[FAKE_PIN_JOYSTICK_Y] = y * 4;
    fakeAdvance(10);
    M1Shield.loop();
}

// One push of the stick that is a little off an axis reaches the diagonal
// beside the straight direction on its way out, or leaves it on its way back
static void testMenuStickPush()
{
    printf("a push of the stick a little off an axis\n");

    static const char *const ITEMS[] = {"Zero", "One", "Two", "Three", "Four", "Five"};

    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Menu");
    menu->setMenuItems(ITEMS, 6);
    menu->select(3);
    M1Shield.setScreen(menu);
    M1Shield.activateJoystick();
    stickPass(128, 128);
    fakeAdvance(100);

    // Up, then up and left, then up again as x comes back first, then the
    // center: three directions the kernel sends in one push
    stickPass(127, 60);
    stickPass(60, 40);
    stickPass(115, 60);
    stickPass(128, 128);
    checkText(std::to_string(menu->selected()), "2", "a push up that leans left on its way out and back steps the menu once");

    fakeAdvance(100);
    stickPass(127, 60);
    stickPass(60, 40);
    stickPass(128, 128);
    checkText(std::to_string(menu->selected()), "1", "a new push after the stick was at the center steps again");

    fakeAdvance(100);
    stickPass(60, 40);
    stickPass(128, 128);
    checkText(std::to_string(menu->selected()), "0", "and so does a push straight into the diagonal after one that went up");

    // Held down for 450 ms: the push and the first repeat, 400 ms after it
    fakeAdvance(100);
    stickPass(127, 200);
    for (unsigned waited = 10; waited <= 450; waited += 10)
    {
        stickPass(127, 200);
    }
    stickPass(128, 128);
    checkText(std::to_string(menu->selected()), "2", "a push held down steps on with its repeat");

    // Right, then right and down, then right again, on a row of buttons
    static const char *const BUTTONS[] = {"Zero", "One", "Two", "Three"};
    ButtonProbe *buttons = new ButtonProbe("Buttons");
    buttons->setButtonItems(BUTTONS, 4);
    M1Shield.setScreen(buttons);
    stickPass(128, 128);
    fakeAdvance(100);
    stickPass(200, 127);
    stickPass(215, 200);
    stickPass(200, 140);
    stickPass(128, 128);
    checkText(std::to_string(buttons->selected()), "1", "a push right that leans down on its way steps a row of buttons once");

    M1Shield.deactivateJoystick();
    M1Shield.setScreen(new BlankScreen());
}

static void testMenuValues()
{
    printf("the values and the empty rows of a menu\n");

    static const char *const ITEMS[] = {"Zero", "Network", "Two"};
    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Values");
    menu->showValues = true;
    menu->setMenuItems(ITEMS, 3);
    M1Shield.setScreen(menu);
    takeCalls();
    menu->refreshMenu();
    std::string calls = takeCalls();
    CHECK(calls.find("A setTextColor FFFF\nA setCursor 6 68\nA print \"  \"\nA setCursor 30 68\nA print \"Network\"\nA setTextColor C618\nA setCursor 290 68\nA print \"On\"") != std::string::npos,
          "the value of a row that is neither selected nor disabled is light gray beside a white label, as a value is on a button");
    CHECK(calls.find("A setTextColor C618\nA setCursor 266 94\nA print \"Auto\"") != std::string::npos, "a value from flash as well");
    CHECK(calls.find("A fillRect 1 114 318 26 0000\n") != std::string::npos && calls.find("A fillRect 1 140 318 26 0000\n") != std::string::npos && calls.find("A fillRect 1 166 318 26 0000\n") != std::string::npos,
          "the three rows after the last item have the background of the area, not that of a row");

    menu->select(1);
    calls = takeCalls();
    CHECK(calls.find("A print \"Network\"\nA setTextColor 0000\nA setCursor 290 68\nA print \"On\"") != std::string::npos, "the value of the selected row is black on yellow, as its label");
    menu->select(0);
    menu->disabled = 1u << 1;
    menu->refreshMenu();
    CHECK(takeCalls().find("A print \"Network\"\nA setTextColor 7BEF\nA setCursor 290 68\nA print \"On\"") != std::string::npos, "and that of a disabled row gray, as its label");

    startShield("A", 240, 240);
    MenuProbe *narrow = new MenuProbe("Narrow");
    narrow->showValues = true;
    narrow->value = "192.168.100.200";
    narrow->setMenuItems(ITEMS, 3);
    M1Shield.setScreen(narrow);
    takeCalls();
    narrow->refreshMenu();
    calls = takeCalls();
    CHECK(calls.find("A setCursor 30 68\nA print \"Network\"\nA setTextColor C618\nA setCursor 126 68\nA print \"192.16...\"") != std::string::npos,
          "on 240x240 a value of 15 characters is cut so that the label beside it stays whole, as it takes less than half the row");
}

// The color the last setTextColor before a text gave it, in a string of calls
static std::string colorOf(const std::string &calls, const std::string &text)
{
    const size_t printed = calls.find("print \"" + text + "\"");
    const size_t set = (printed == std::string::npos) ? std::string::npos : calls.rfind("setTextColor ", printed);
    return (set == std::string::npos) ? "" : calls.substr(set + 13, 4);
}

static void testDisabledLook()
{
    printf("what tells a disabled item apart\n");

    static const char *const ITEMS[] = {"Zero", "One", "Two"};
    startShield("A", 128, 64, true);
    MenuProbe *mono = new MenuProbe("Mono");
    mono->disabled = 1u << 1;
    mono->setMenuItems(ITEMS, 3);
    M1Shield.setScreen(mono);
    takeCalls();
    mono->refreshMenu();
    checkText(printedOn(takeCalls(), 'A', 10), ">|Zero|-|One| |Two", "on a 1-bit panel a disabled row has - in its selector column, where an enabled one has a blank");

    startShield("A", 320, 240);
    MenuProbe *color = new MenuProbe("Color");
    color->disabled = 1u << 1;
    color->setMenuItems(ITEMS, 3);
    M1Shield.setScreen(color);
    takeCalls();
    color->refreshMenu();
    checkText(printedOn(takeCalls(), 'A', 36), "> |Zero|  |One|  |Two", "on a color panel, where the row is grayed out, the column stays blank");

    static const char *const BUTTONS[] = {"Zero", "One", "Two"};
    ButtonProbe *buttons = new ButtonProbe("Buttons");
    buttons->showValues = true;
    buttons->disabled = 1u << 1;
    buttons->setButtonItems(BUTTONS, 3);
    M1Shield.setScreen(buttons);
    const std::string calls = takeCalls();
    CHECK(colorOf(calls, "On") == "7BEF" && colorOf(calls, "One") == "7BEF", "the value of a disabled button has the gray of its label");
    CHECK(colorOf(calls, "Auto") == "C618", "and that of a button that is neither selected nor disabled stays the lighter gray");
}

static void testButtonSelection()
{
    printf("the selection in a row of buttons\n");

    static const char *const BUTTONS[] = {"Zero", "One", "Two", "Three", "Four"};

    startShield("A", 320, 240);
    ButtonProbe *buttons = new ButtonProbe("Buttons");
    buttons->disabled = (1u << 0) | (1u << 3);
    buttons->setButtonItems(BUTTONS, 5);
    M1Shield.setScreen(buttons);
    checkText(std::to_string(buttons->selected()), "1", "open() settles the selection on the first button that can be selected");
    takeCalls();
    buttons->refresh();
    checkText(takeTexts(), "Buttons|Buttons|Zero|One|Two", "a bar of 320 pixels shows three of the five buttons");

    checkText(walk(buttons, FAKE_PIN_RIGHT, 4), "2 4 1 2 ", "RIGHT steps over a disabled button and wraps from the last to the first that can be selected");
    checkText(walk(buttons, FAKE_PIN_LEFT, 2), "1 4 ", "LEFT does the same the other way");
    takeCalls();
    checkText(walk(buttons, FAKE_PIN_LEFT, 1), "2 ", "a step lands on the button before");
    checkText(takeTexts(), "Two|Three|Four", "and draws the bar again, which shows the buttons around the selected one");
    takeEvents();

    press(FAKE_PIN_SELECT);
    press(FAKE_PIN_UP);
    press(FAKE_PIN_DOWN);
    checkText(takeEvents(), "button 2; button 2; button 2", "SELECT, UP and DOWN activate the selected button");
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "button -1", "MENU without a back screen asks the subclass with ITEM_INDEX_BACK");

    takeCalls();
    buttons->select(3);
    checkText(std::to_string(buttons->selected()), "4", "the selection setter takes a disabled button for the next one that can be selected, as the setter of the menu does");
    const std::string drawn = takeCalls();
    CHECK(drawn.find("A display\n") != std::string::npos && drawn.find("A display\n") == drawn.rfind("A display\n"), "and draws the bar once on an open screen");
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "button 4", "SELECT activates that button");
    buttons->select(1);
    buttons->select(9);
    checkText(std::to_string(buttons->selected()), "4", "an index past the end stands for the last button");

    buttons->clearButtonItems();
    takeCalls();
    press(FAKE_PIN_RIGHT);
    press(FAKE_PIN_SELECT);
    checkText(takeEvents(), "", "without buttons RIGHT and SELECT activate nothing");
    CHECK(takeCalls().empty(), "and draw nothing");
    press(FAKE_PIN_MENU);
    checkText(takeEvents(), "button -1", "MENU still asks the subclass");

    ButtonProbe *preset = new ButtonProbe("Preset");
    preset->setButtonItems(BUTTONS, 5);
    preset->select(4);
    M1Shield.setScreen(preset);
    checkText(std::to_string(preset->selected()), "4", "a selection made before the screen opens is kept when its button can be selected");
    checkText(takeTexts(), "Preset|Buttons|Two|Three|Four", "and the bar opens on the buttons around it");

    static const char *const SIX[] = {"Audio", "Video", "System", "Debug", "Network", "Reset"};
    ButtonProbe *trailing = new ButtonProbe("Trailing");
    trailing->disabled = 1u << 5;
    trailing->setButtonItems(SIX, 6);
    M1Shield.setScreen(trailing);
    walk(trailing, FAKE_PIN_RIGHT, 3);
    takeCalls();
    walk(trailing, FAKE_PIN_RIGHT, 1);
    checkText(takeTexts(), "Debug|Network|Reset", "with the last button that can be selected, a bar of three shows the disabled one behind it");
    startShield("A", 128, 64, true);
    ButtonProbe *narrow = new ButtonProbe("Narrow");
    narrow->disabled = 1u << 5;
    narrow->setButtonItems(SIX, 6);
    M1Shield.setScreen(narrow);
    walk(narrow, FAKE_PIN_RIGHT, 4);
    takeCalls();
    narrow->refresh();
    const std::string bar = takeCalls();
    CHECK(bar.find("A print \"Network\"") != std::string::npos && bar.find("drawFastVLine 127 ") == std::string::npos && bar.find("drawFastVLine 0 ") != std::string::npos,
          "a bar of one with that button has the mark for the buttons before it and none for the disabled one after it, which RIGHT never reaches");
    startShield("A", 320, 240);

    ButtonProbe *values = new ButtonProbe("Values");
    values->showValues = true;
    values->setButtonItems(BUTTONS, 3);
    M1Shield.setScreen(values);
    checkText(takeTexts(), "Values|Buttons|Zero|One|On|Two|Auto", "a value from RAM and one from flash are drawn on the buttons of their items, below the labels");
}

// A browser that says where its selection stands
class BrowserProbe : public FileBrowser
{
public:
    BrowserProbe(const char *path, bool restricted) : FileBrowser(path, "", restricted) {}
    BrowserProbe(const char *path, const char *file, bool restricted) : FileBrowser(path, file, restricted) {}
    uint8_t selected() const { return _getSelectedMenuItemIndex(); }
};

// Make a browser the current screen and forget what that drew
static BrowserProbe *openBrowser(const char *path, bool restricted = true)
{
    BrowserProbe *browser = new BrowserProbe(path, restricted);
    M1Shield.setScreen(browser);
    takeCalls();
    return browser;
}

// The folder a browser stands in
static std::string folderOf(FileBrowser *browser)
{
    return browser->getCurrentDirectory().c_str();
}

// The folder a browser stands in and the index of its selected entry, as "/GAMES #1"
static std::string where(BrowserProbe *browser)
{
    return folderOf(browser) + " #" + std::to_string(browser->selected());
}

// Whether a call entered a folder and where the browser stands after it, as "yes /GAMES/ARCADE". The call is
// an argument, so it has run before the folder is read; in one expression with folderOf() the order is open
static std::string entered(bool went, FileBrowser *browser)
{
    return std::string(went ? "yes " : "no ") + folderOf(browser);
}

// Ask a browser for a folder and say whether it went there and where it stands then, as "yes /GAMES/ARCADE"
static std::string goTo(FileBrowser *browser, const char *path)
{
    return entered(browser->navigateToDirectory(path), browser);
}

// A redraw of the bar paints each button once, in its own cell, and clears
// only the part of the bar no cell covers: the whole bar painted first would
// blank every button for a moment on a panel that shows what is drawn at once
static void testButtonBarFills()
{
    printf("the fills of a row of buttons\n");

    static const char *const BUTTONS[] = {"Zero", "One", "Two", "Three", "Four"};
    startShield("A", 320, 240);
    ButtonProbe *buttons = new ButtonProbe("Buttons");
    buttons->setButtonItems(BUTTONS, 5);
    M1Shield.setScreen(buttons);
    takeCalls();
    press(FAKE_PIN_RIGHT);
    std::string calls = takeCalls();
    CHECK(calls.find("A fillRect 0 202 320 26 ") == std::string::npos, "a step of the selection does not paint the whole bar first");
    CHECK(countOf(calls, "A fillRect 106 202 106 26 FFE0\n") == 1 && countOf(calls, " 202 106 26 ") == 3, "each of the three cells is filled once, the selected one in yellow");
    CHECK(calls.find("A fillRect 318 202 2 26 0000\n") != std::string::npos, "and the 2 pixels right of the third cell are cleared");

    // Two buttons in cells of a third of the bar
    static const char *const TWO[] = {"Zero", "One"};
    buttons->setButtonItems(TWO, 2);
    takeCalls();
    buttons->refreshButtons();
    calls = takeCalls();
    CHECK(calls.find("A fillRect 0 202 320 26 ") == std::string::npos && calls.find("A fillRect 212 202 108 26 0000\n") != std::string::npos,
          "two buttons on 320 pixels leave the 108 pixels right of their cells, which alone are cleared");

    buttons->clearButtonItems();
    takeCalls();
    buttons->refreshButtons();
    CHECK(takeCalls().find("A fillRect 0 202 320 26 0000\n") != std::string::npos, "a bar without buttons is cleared whole");

    M1Shield.setScreen(new BlankScreen());
}

static void testBrowserRoot()
{
    printf("a file browser that is confined to a folder\n");

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES");
    checkText(where(browser), "/GAMES #0", "it opens in its root, on the first entry");
    checkText(shown(browser), "File Browser|> |ADVENT|DIR|  |ARCADE|DIR|  |DANCING.BAS|36B|  |ZORK.TXT|1K",
              "the root lists its folders and then its files, each in the order of their names and without the hidden file, and has no entry for the folder above");
    checkText(hints(browser), "[^v] Move|[S] Open", "its footer names the buttons that move and that open");

    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES/ARCADE #0", "SELECT on a folder enters it, with the first entry selected");
    checkText(shown(browser), "/GAMES/ARCADE|> |..|UP|  |INVADERS.CMD|600B|  |README.TXT|15B",
              "a folder below the root is named by its path in the header and starts with the entry for the folder above");
    checkText(hints(browser), "[M] Up|[^v] Move|[S] Open", "without a back screen its footer names MENU, which goes to the folder above");

    press(FAKE_PIN_MENU);
    checkText(where(browser), "/GAMES #1", "MENU without a back screen goes to the folder above, and the folder that was left is the selected entry");
    CHECK(M1Shield.getScreen() == browser, "and the browser stays the current screen");
    checkText(hints(browser), "[^v] Move|[S] Open", "at the root its footer has no hint for MENU");
    press(FAKE_PIN_MENU);
    checkText(where(browser), "/GAMES #1", "MENU without a back screen stops at the root");

    press(FAKE_PIN_SELECT);
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES #1", "SELECT on the entry for the folder above goes there, and the folder that was left is the selected entry");

    press(FAKE_PIN_UP);
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES/ADVENT #0", "an empty folder is entered like any other");
    checkText(shown(browser), "/GAMES/ADVENT|> |..|UP|  |Folder is empty", "it has the entry for the folder above and a row that says it is empty");
    checkText(hints(browser), "[M] Up|[S] Open", "with nothing to move to, its footer names MENU, which goes up, and SELECT");
    press(FAKE_PIN_DOWN);
    checkText(where(browser), "/GAMES/ADVENT #0", "the row that says the folder is empty cannot be selected");
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES #0", "SELECT on the entry for the folder above goes back up, onto the empty folder");

    // Asked one after the other: the answer says whether the browser went
    // there, and the folder it stands in afterwards
    struct Move
    {
        const char *path;
        const char *answer;
        const char *what;
    };
    static const Move MOVES[] = {
        {"/DOCS", "no /GAMES", "a folder beside the root is not entered"},
        {"..", "no /GAMES", "the folder above the root is not entered"},
        {"/", "no /GAMES", "the top folder is not entered"},
        {"/GAMESAVE", "no /GAMES", "a folder whose name only starts like the root is not entered"},
        {"/GAMES.OLD", "no /GAMES", "nor is one whose name is the root's with an extension"},
        {"/GAMES/../DOCS", "no /GAMES", "a path that climbs out of the root is not followed"},
        {"ARCADE/../..", "no /GAMES", "nor is a relative path that does"},
        {"/games/ARCADE", "yes /GAMES/ARCADE", "a folder within the root that is named in small letters is entered, in the capitals the card has"},
        {"..", "yes /GAMES", "from there the folder above is the root, which is entered"},
        {"/GAMES/NOPE", "no /GAMES", "a folder the card does not have is not entered"},
        {"/GAMES/ZORK.TXT", "no /GAMES", "a file is not entered"},
        {"/GAMES/ARCADE", "yes /GAMES/ARCADE", "a folder within the root is entered"},
        {"..", "yes /GAMES", "from there the folder above is the root, which is entered"},
        {"ARCADE/..", "yes /GAMES", "a relative path that comes back to the root is followed"},
    };
    for (const Move &move : MOVES)
    {
        const std::string message = std::string("navigateToDirectory(\"") + move.path + "\"): " + move.what;
        checkText(goTo(browser, move.path), move.answer, message.c_str());
    }

    browser->navigateToDirectory("/DOCS");
    checkText(hints(browser), "Outside root folder", "a folder outside the root is refused with a notification in place of the footer");

    browser = openBrowser("/GAMES.OLD");
    checkText(shown(browser), "File Browser|> |PONG.CMD|4B",
              "a root whose name has a dot in it is the folder of that name when the card has one: it lists that folder, without an entry for the folder above");
    checkText(goTo(browser, ".."), "no /GAMES.OLD", "the folder above it is not entered");
    checkText(goTo(browser, "/GAMES"), "no /GAMES.OLD", "nor is the folder its name starts with");

    browser = openBrowser("/GAMES/ZORK.TXT");
    checkText(where(browser), "/GAMES #3", "a root that names a file confines the browser to the folder of the file, with the file selected");
    checkText(goTo(browser, ".."), "no /GAMES", "the folder above that is not entered");

    fakeCard().inserted = false;
    browser = openBrowser("/GAMES/ZORK.TXT");
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES #3", "a root that names a file, listed only when SELECT tries again after a missing card, selects the file then");

    fakeCard().inserted = false;
    browser = openBrowser("/README.TXT", false);
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/ #4", "so does the file of an unconfined browser");
    browser->navigateToDirectory("/GAMES/ARCADE");
    fakeCard().inserted = false;
    browser->reloadDirectory();
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES/ARCADE #0", "the file is selected once: a folder that has a file of that name and is listed again after a missing card keeps the first entry selected");

    // The first listing that succeeds may be made by a move, which does not
    // select the file: it is used up all the same
    fakeCard().inserted = false;
    browser = new BrowserProbe("/GAMES/ARCADE", "README.TXT", false);
    M1Shield.setScreen(browser);
    fakeCard().inserted = true;
    press(FAKE_PIN_MENU);
    checkText(folderOf(browser), "/GAMES", "an unconfined browser that opened without a card goes up a folder with MENU once the card is in");
    browser->navigateToDirectory("/");
    fakeCard().inserted = false;
    browser->reloadDirectory();
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/ #0", "the file it was given is used up by that first listing: a folder with a file of that name, listed again after a missing card, keeps the first entry selected");

    browser = openBrowser("/NOPE");
    checkText(shown(browser), "File Browser|Cannot open folder", "with a root the card does not have the browser is open and says that the folder cannot be opened");
    checkText(hints(browser), "[S] Retry", "its footer offers SELECT to try again");
    checkText(goTo(browser, "/NOPE/SUB"), "no /NOPE", "the root stays the root, and a folder below it is not entered");
    checkText(goTo(browser, "/"), "no /NOPE", "nor is the top folder");
    CHECK(!browser->reloadDirectory(), "reloadDirectory() returns false while the card does not have the root");
    fakeCard().addFolder("/NOPE");
    fakeCard().addFile("/NOPE/FOUND.TXT", "found");
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "File Browser|> |FOUND.TXT|5B", "once the card has the folder, SELECT lists it");
    CHECK(browser->reloadDirectory(), "and reloadDirectory() returns true while the card has it");
    loadCard();

    browser = openBrowser("/NOPE.DIR");
    checkText(shown(browser), "File Browser|Invalid root folder", "a missing root with a dot in its name is an invalid root");
    checkText(hints(browser), "[S] Retry", "its footer offers SELECT to try again, as for a missing root without a dot");
    fakeCard().addFolder("/NOPE.DIR");
    fakeCard().addFile("/NOPE.DIR/FOUND.TXT", "found");
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "File Browser|> |FOUND.TXT|5B", "once the card has the folder, SELECT lists it as the root");
    loadCard();

    browser = openBrowser("/GAMES/..");
    checkText(folderOf(browser), "", "a root with a .. in it is no root: the browser stands in no folder");
    checkText(goTo(browser, "/GAMES"), "no ", "and goes to none, not to a folder of the path");
    checkText(goTo(browser, "/"), "no ", "nor to the top folder");
    checkText(shown(browser), "File Browser|Invalid root folder", "it says that its root is invalid");

    fakeCard().inserted = false;
    browser = openBrowser("/GAMES");
    checkText(shown(browser), "File Browser|No SD card", "without a card the browser says so");
    checkText(hints(browser), "[S] Retry", "and offers SELECT to try again");

    startShield("A", 128, 64, true);
    BrowserProbe *small = openBrowser("/GAMES");
    small->refresh();
    std::string calls = takeCalls();
    CHECK(calls.find("A setCursor 34 32\nA print \"No SD card\"") != std::string::npos && calls.find("A setCursor 40 42\nA print \"[S]Retry\"") != std::string::npos,
          "on a panel without a footer the hint that leaves the error stands one line under the message, in its compact form");
    CHECK(countOf(calls, "[S]Retry") == 1, "and is drawn once in a frame");
    small->setBackScreen([](void *) -> Screen * { return nullptr; });
    checkText(printedOn(takeCalls(), 'A', 10), "[M]Back [S]Retry", "a back screen set while the error shows puts its hint on the line at once");
    small->refreshMenu();
    checkText(printedOn(takeCalls(), 'A', 10), "No SD card|[M]Back [S]Retry", "and content drawn again alone has the line as well");

    // The line follows while a notification shows, which stays over the
    // bottom rows, and keeps its hints when the notification goes
    small = openBrowser("/GAMES");
    small->refresh();
    small->notify("Insert a card", 60000);
    takeCalls();
    small->setBackScreen([](void *) -> Screen * { return nullptr; });
    checkText(printedOn(takeCalls(), 'A', 10), "[M]Back [S]Retry|Insert a card", "a back screen set while a notification shows puts its hint on the line, and the notification is drawn again over it");
    small->dismissNotification();
    checkText(printedOn(takeCalls(), 'A', 10), "No SD card|[M]Back [S]Retry", "and the line keeps it once the notification is gone");

    // A second display that the pass draws before the primary one takes the
    // change of the hints first; the line on the primary follows all the same
    small = openBrowser("/GAMES");
    FakeDisplay wide("B", 320, 240, false);
    DisplayRenderTarget wideTarget(wide);
    M1Shield.addDisplay(wideTarget, 5, 6, -1);
    small->refresh();
    takeCalls();
    small->setBackScreen([](void *) -> Screen * { return nullptr; });
    const std::string both = takeCalls();
    checkText(printedOn(both, 'A', 10), "[M]Back [S]Retry", "with a second display drawn first, the line on the primary display follows a back screen set as well");
    CHECK(both.find("B print \"[M] Back\"") != std::string::npos, "and the footer of the second display names it");
    M1Shield.getRenderManager().removeRenderTarget(&wideTarget);
    startShield("A", 320, 240);
    browser = openBrowser("/GAMES");
    browser->refresh();
    checkText(printedOn(takeCalls(), 'A', 36), "No SD card|[S] Retry", "where a footer shows the hints, no line stands under the message");
    CHECK(!browser->reloadDirectory(), "reloadDirectory() returns false without a card");
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES #0", "SELECT lists the root once a card is in, on the first entry");

    browser = openBrowser("/GAMES", false);
    checkText(shown(browser), "/GAMES|> |..|UP|  |ADVENT|DIR|  |ARCADE|DIR|  |DANCING.BAS|36B|  |ZORK.TXT|1K",
              "a browser that is not confined starts in its folder, which is named by its path and has an entry for the folder above");
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/ #1", "it goes up to the top folder and selects the folder it left");
    checkText(shown(browser), "File Browser|  |DOCS|DIR|> |GAMES|DIR|  |GAMES.OLD|DIR|  |GAMESAVE|DIR|  |README.TXT|15B", "the top folder has no entry for a folder above it");

    browser = openBrowser("/GAMES", false);
    press(FAKE_PIN_MENU);
    checkText(where(browser), "/ #1", "MENU in a browser that is not confined goes up to the top folder too, onto the folder it left");
    checkText(hints(browser), "[^v] Move|[S] Open", "where no folder is above, its footer has no hint for MENU");
    press(FAKE_PIN_MENU);
    checkText(where(browser), "/ #1", "and MENU stops there");

    browser = openBrowser("/GAMES/..", false);
    checkText(where(browser), "/ #0", "a browser that is not confined takes a .. at the end of its path for the folder above: it lists the top folder, not /GAMES with the entry for the folder above selected");

    const std::string longPath = "/GAMES/" + std::string(130, 'A');
    browser = openBrowser("/GAMES", false);
    checkText(goTo(browser, longPath.c_str()), "no /GAMES", "a browser that is not confined refuses a path too long to represent, and stays where it is");
    checkText(hints(browser), "Cannot open folder", "with a notification that the folder cannot be opened");
    checkText(goTo(browser, longPath.c_str() + 7), "no /GAMES", "so it does for a relative path that is too long");

    browser = openBrowser("/GAMES");
    checkText(goTo(browser, longPath.c_str()), "no /GAMES", "a confined browser refuses it as well");
    checkText(hints(browser), "Cannot open folder", "and says that the folder cannot be opened, not that it lies outside the root");

    browser = openBrowser("/games");
    checkText(folderOf(browser), "/GAMES", "a root given in small letters is the folder in the capitals the card has");
    checkText(goTo(browser, "/GAMES/ARCADE"), "yes /GAMES/ARCADE", "so a folder within it, named as the card names it, is entered");

    browser = openBrowser("/GAMES");
    browser->navigateToDirectory("ARCADE");
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    CHECK(dynamic_cast<BinaryFileViewer *>(M1Shield.getScreen()) != nullptr, "SELECT on a file without a text extension opens it in the hex viewer");
    press(FAKE_PIN_MENU);
    FileBrowser *back = dynamic_cast<FileBrowser *>(M1Shield.getScreen());
    CHECK(back != nullptr, "MENU there leads back to a file browser");
    if (back == nullptr)
    {
        return;
    }
    checkText(folderOf(back), "/GAMES/ARCADE", "which stands in the folder of the file");
    checkText(shown(back), "/GAMES/ARCADE|  |..|UP|> |INVADERS.CMD|600B|  |README.TXT|15B", "with the file that was viewed selected");
    checkText(goTo(back, "/DOCS"), "no /GAMES/ARCADE", "that browser is confined as the one before it was: a folder outside the root is not entered");
    checkText(goTo(back, "../.."), "no /GAMES/ARCADE", "nor is the folder above the root");
    checkText(goTo(back, ".."), "yes /GAMES", "the root is");

    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    CHECK(dynamic_cast<TextFileViewer *>(M1Shield.getScreen()) != nullptr, "a file with a text extension opens in the text viewer");
}

// A browser that is not confined and is given the path of a file: it starts
// in the folder of the file, with the file selected
static void testBrowserFilePath()
{
    printf("a file browser that is not confined, given the path of a file\n");

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES/ZORK.TXT", false);
    checkText(where(browser), "/GAMES #4", "a path with a folder starts in that folder, on the file behind the last slash, after the entry for the folder above");
    browser = openBrowser("/README.TXT", false);
    checkText(where(browser), "/ #4", "a path whose only slash is the first starts in the top folder, on the file");
    browser = openBrowser("README.TXT", false);
    checkText(where(browser), "/ #4", "a path without a slash is a file in the top folder");
}

// A browser on a card that is pulled, or pulled and put back, while the
// browser remembers its mount
static void testBrowserCard()
{
    printf("a file browser and a card that is pulled\n");

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES", false);
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    fakeCard().swap();
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES/ARCADE #0", "after the card was pulled and put back, SELECT on a folder enters it: the card is mounted again");

    browser = openBrowser("/GAMES", false);
    fakeCard().swap();
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/ #1", "going up to the top folder after a swap lists it, with the folder that was left selected: the top folder opens and peeks without the card, and a listing that comes back empty on a remembered mount reads the card again");
    checkText(shown(browser), "File Browser|  |DOCS|DIR|> |GAMES|DIR|  |GAMES.OLD|DIR|  |GAMESAVE|DIR|  |README.TXT|15B", "and shows all of it");

    browser = openBrowser("/GAMES", false);
    const unsigned begins = fakeCard().begins;
    browser->navigateToDirectory("ADVENT");
    checkText(shown(browser), "/GAMES/ADVENT|> |..|UP|  |Folder is empty", "an empty folder on a remembered mount is listed as empty");
    checkText(std::to_string(fakeCard().begins - begins), "1", "once the card was mounted again and the folder read once more");

    browser = openBrowser("/GAMES", false);
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    fakeCard().inserted = false;
    press(FAKE_PIN_SELECT);
    checkText(hints(browser), "No SD card", "with the card pulled, SELECT on a folder says that there is no card");
    checkText(where(browser), "/GAMES #2", "and the browser stays where it was");
    fakeCard().inserted = true;

    browser = openBrowser("/GAMES", false);
    fakeCard().inserted = false;
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "/GAMES|No SD card",
              "going up to the top folder of a FAT16 card that was pulled says that there is no card: the top folder opens and peeks without the card, and the mount that its empty listing asks for fails");
    checkText(folderOf(browser), "/GAMES", "and the browser stays in the folder it was in");
    checkText(hints(browser), "[M] Up|[S] Retry", "and offers SELECT to try again");
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES #0", "with the card put back, SELECT lists that folder again");

    fakeCard().fat32 = true;
    browser = openBrowser("/GAMES", false);
    fakeCard().inserted = false;
    const size_t held = fakeCard().handlesHeld();
    press(FAKE_PIN_SELECT);
    checkText(std::to_string(fakeCard().handlesHeld() - held), "0", "going up to the top folder of a FAT32 card that was pulled frees what the SD library allocated for it, which does not open");
    fakeCard().inserted = true;
    fakeCard().fat32 = false;
}

// A top folder with nothing in it, at the top of the card or at the root of
// a confined browser: no row leads anywhere, so SELECT reads the card again
static void testBrowserEmptyTop()
{
    printf("a file browser whose top folder is empty\n");

    startShield("A", 320, 240);
    fakeCard().erase();
    fakeCard().inserted = true;

    BrowserProbe *browser = openBrowser("/", false);
    checkText(shown(browser), "File Browser|  |Folder is empty", "the top of an empty card has the row that says so, and no entry for a folder above");
    checkText(hints(browser), "[S] Retry", "without a back screen its footer offers SELECT to read the card again");
    unsigned begins = fakeCard().begins;
    press(FAKE_PIN_SELECT);
    checkText(std::to_string(fakeCard().begins - begins), "1", "SELECT mounts the card again");
    checkText(shown(browser), "File Browser|  |Folder is empty", "and a card that is still empty is listed as empty");
    checkText(hints(browser), "[S] Retry", "with SELECT still offered");
    fakeCard().addFile("/NEW.TXT", "new");
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "File Browser|> |NEW.TXT|3B", "once the card has a file, SELECT lists it");
    checkText(hints(browser), "[S] Open", "and SELECT opens the file from then on");

    fakeCard().erase();
    takeCalls();
    browser = new BrowserProbe("/", false);
    M1Shield.setScreen(browser);
    checkText(takeTextsOf(FOOTER_TOP, 240), "[S] Retry", "the frames that open the browser on an empty card draw the footer with SELECT");
    fakeCard().inserted = false;
    browser = openBrowser("/", false);
    fakeCard().inserted = true;
    press(FAKE_PIN_SELECT);
    checkText(takeTextsOf(FOOTER_TOP, 240), "[S] Retry", "and so does the frame of a SELECT that lists the empty card in place of a missing one");

    browser = openBrowser("/", false);
    browser->setBackScreen([](void *) -> Screen * { return nullptr; });
    checkText(hints(browser), "[M] Back|[S] Retry", "with a back screen the footer names MENU, which leads there, and SELECT, which reads the card again");

    loadCard();
    browser = openBrowser("/GAMES/ADVENT");
    checkText(shown(browser), "File Browser|  |Folder is empty", "the empty root of a confined browser has no entry for a folder above either");
    checkText(hints(browser), "[S] Retry", "and offers SELECT to read the card again");
    fakeCard().addFile("/GAMES/ADVENT/CAVE.DAT", "cave");
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "File Browser|> |CAVE.DAT|4B", "which lists the file the folder has by then");

    loadCard();
    browser = openBrowser("/GAMES/ADVENT", false);
    checkText(shown(browser), "/GAMES/ADVENT|> |..|UP|  |Folder is empty", "an empty folder below the top has the entry for the folder above");
    checkText(hints(browser), "[M] Up|[S] Open", "and its footer offers no retry");
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES #1", "SELECT there opens the entry for the folder above, which selects the folder that was left");

    browser = openBrowser("/GAMES/..");
    checkText(hints(browser), "", "a root that cannot be used offers no retry");
    begins = fakeCard().begins;
    press(FAKE_PIN_SELECT);
    checkText(std::to_string(fakeCard().begins - begins), "0", "and SELECT does not read the card");
}

// Times the card was initialised below the file system, as SDCard.getStatus()
// does, and what it answers then: as the card in the slot, or as a card that
// is in the slot and answers whatever SD.begin() makes of it, or as one that
// answers the first command and gives up later
static unsigned cardInits = 0;
static uint8_t slotAnswer(uint8_t chipSelectPin)
{
    cardInits++;
    return fakeCardAnswer(chipSelectPin);
}
static uint8_t answeringCard(uint8_t chipSelectPin)
{
    (void)chipSelectPin;
    cardInits++;
    return 0;
}
static uint8_t givingUpCard(uint8_t chipSelectPin)
{
    (void)chipSelectPin;
    cardInits++;
    return 0x08; // SD_CARD_ERROR_ACMD41 of the SD library: the card does not leave its idle state
}

// A browser that mounts the card from nothing tells an empty slot from a
// card that is there and cannot be used
static void testBrowserCardStates()
{
    printf("a file browser that mounts the card from nothing\n");

    static QuietLogger logger; // Keeps debug lines, so a line that asked the card would be written
    startShield("A", 320, 240);
    loadCard();
    sd2CardAnswer() = slotAnswer;

    fakeCard().inserted = false;
    SDCard.remount();
    cardInits = 0;
    unsigned begins = fakeCard().begins;
    unsigned long started = millis();
    BrowserProbe *browser = new BrowserProbe("/GAMES", true);
    browser->setLogger(logger);
    M1Shield.setScreen(browser);
    checkText(shown(browser), "File Browser|No SD card", "an empty slot says that there is no card");
    checkText(hints(browser), "[S] Retry", "and offers SELECT to try again");
    checkText(std::to_string(cardInits) + " " + std::to_string(fakeCard().begins - begins), "1 0", "the card was initialised once to find that out, and SD.begin() was not called");
    CHECK(millis() - started >= 2000 && millis() - started < 4000, "so the empty slot cost its time-out once");
    started = millis();
    press(FAKE_PIN_SELECT);
    checkText(std::to_string(cardInits) + " " + std::to_string(fakeCard().begins - begins), "2 0", "SELECT initialises the card once more, and asks nothing more for a logger that keeps debug lines");
    CHECK(millis() - started >= 2000 && millis() - started < 4000, "and costs the time-out once as well");

    sd2CardAnswer() = answeringCard;
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "File Browser|Card not FAT16/32", "a card that answers and that SD.begin() cannot mount has no FAT volume, as an exFAT or an unformatted card");
    checkText(hints(browser), "[S] Retry", "and SELECT tries again");

    sd2CardAnswer() = givingUpCard;
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "File Browser|SD card not working", "a card that gives up in its initialisation does not work");
    checkText(hints(browser), "[S] Retry", "and SELECT tries again");

    sd2CardAnswer() = slotAnswer;
    fakeCard().inserted = true;
    cardInits = 0;
    begins = fakeCard().begins;
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "File Browser|> |ADVENT|DIR|  |ARCADE|DIR|  |DANCING.BAS|36B|  |ZORK.TXT|1K", "a good card is listed");
    checkText(std::to_string(cardInits) + " " + std::to_string(fakeCard().begins - begins), "1 1", "once the card was initialised for its status, and mounted");

    cardInits = 0;
    begins = fakeCard().begins;
    CHECK(browser->reloadDirectory(), "reloadDirectory() lists the folder again");
    checkText(std::to_string(cardInits) + " " + std::to_string(fakeCard().begins - begins), "0 1", "a mount that is remembered is made again without asking the card for its status");
    fakeCard().inserted = false;
    browser->reloadDirectory();
    checkText(shown(browser), "File Browser|No SD card", "a card that is gone from a remembered mount says that there is no card");
    checkText(std::to_string(cardInits), "0", "without asking the card more");

    fakeCard().inserted = true;
    loadCard();
}

// What a browser keeps across a file view: it is rebuilt when MENU leads back
static void testBrowserBack()
{
    printf("a file browser back from a file view\n");

    static const char *const LABELS[] = {"Pick", "Open"};
    static QuietLogger logger;

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES");
    browser->setTitle("Games");
    browser->setLogger(logger);
    browser->setButtonItems(LABELS, 2);
    press(FAKE_PIN_UP);
    press(FAKE_PIN_SELECT);
    press(FAKE_PIN_MENU);
    FileBrowser *back = dynamic_cast<FileBrowser *>(M1Shield.getScreen());
    CHECK(back != nullptr && back != browser, "MENU in the viewer leads back to a browser built anew");
    if (back == nullptr)
    {
        return;
    }
    checkText(shown(back).substr(0, 6), "Games|", "it has the title of the browser the file was opened from");
    checkText(hints(back), "Pick|Open", "and its button labels");
    CHECK(back->getLogger() == &logger, "and its logger");
}

// A text viewer on a page whose line 10 is wider than the panel
static void testViewerScroll()
{
    printf("a text viewer that scrolls sideways\n");

    startShield("A", 320, 240);
    loadCard();

    TextFileViewer *viewer = new TextFileViewer("/GAMES/ZORK.TXT");
    M1Shield.setScreen(viewer);
    takeCalls();

    CHECK(!viewer->scrollLeft(), "scrollLeft() at the first column does not move the view and returns false");
    CHECK(viewer->scrollRight(), "scrollRight() moves the view and returns true while a line of the page reaches beyond it");
    CHECK(viewer->scrollLeft(), "scrollLeft() off the first column moves the view back and returns true");
    CHECK(!viewer->scrollLeft(), "and returns false once that has brought it to the first column");

    unsigned steps = 0;
    while (steps < 100 && viewer->scrollRight())
    {
        steps++;
    }
    CHECK(steps > 1 && steps < 100, "scrollRight() returns false once the longest line of the page ends within the view");

    fakeCard().inserted = false;
    CHECK(!viewer->scrollLeft(), "scrollLeft() returns false when the page cannot be read from the card");
    fakeCard().inserted = true;
    CHECK(viewer->scrollLeft(), "and true once the card is back");
}

// A logger that keeps its warnings and, apart from them, its errors, one to a line
class WarnLines : public QuietLogger
{
public:
    std::string lines;
    std::string errors;

    bool has(const char *text) const { return lines.find(text) != std::string::npos; }
    bool hasError(const char *text) const { return errors.find(text) != std::string::npos; }
    void clear()
    {
        lines.clear();
        errors.clear();
    }

protected:
    void _logFormatted(Level level, const char *message) override
    {
        if (level == LOGGER_LEVEL_WARN)
        {
            lines += std::string(message) + "\n";
        }
        else if (level == LOGGER_LEVEL_ERROR)
        {
            errors += std::string(message) + "\n";
        }
    }
};

// Open the third entry of /GAMES, DANCING.BAS, and say whether the text viewer took it
static bool opensAsText()
{
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    return dynamic_cast<TextFileViewer *>(M1Shield.getScreen()) != nullptr;
}

// A browser of /EXT that logs its warnings and adds bas to its list of text
// extensions, log and txt, while the next copy of a String finds no memory;
// whether its entry at an index then opens in the text viewer
static bool opensAfterFailedGrow(WarnLines &logger, uint8_t index, bool &added)
{
    BrowserProbe *browser = openBrowser("/EXT");
    browser->setLogger(logger);
    logger.clear();
    String::failingCopies() = 1;
    added = browser->addTextExtension("bas");
    String::failingCopies() = 0;
    for (uint8_t i = 0; i < index; i++)
    {
        press(FAKE_PIN_DOWN);
    }
    press(FAKE_PIN_SELECT);
    return dynamic_cast<TextFileViewer *>(M1Shield.getScreen()) != nullptr;
}

// A browser of /GAMES, as the current screen, that logs its warnings
static BrowserProbe *openWarningBrowser(WarnLines &logger)
{
    BrowserProbe *browser = openBrowser("/GAMES");
    browser->setLogger(logger);
    logger.clear();
    return browser;
}

// The text extensions of a browser: given with a dot, too long to match, or not stored
static void testBrowserTextExtensions()
{
    printf("the text extensions of a file browser\n");

    static WarnLines logger;
    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openWarningBrowser(logger);
    browser->addTextExtension(".BAS");
    CHECK(logger.lines.empty(), "an extension given with its dot is added without a word");
    CHECK(opensAsText(), "and DANCING.BAS opens in the text viewer: one leading dot is not part of the extension");

    browser = openWarningBrowser(logger);
    browser->addTextExtension("json");
    CHECK(logger.has("addTextExtension(): 'json' has more than 3 characters; no 8.3 name ends in it"), "an extension of more than 3 characters is added with a warning that no file name can end in it");
    browser->addTextExtension("cmd");
    CHECK(!logger.has("'cmd'"), "one of 3 characters without one");

    browser = openWarningBrowser(logger);
    const String extensions[] = {String(".bas"), String("TXT"), String(".conf")};
    browser->setTextExtensions(extensions, 3);
    CHECK(logger.lines == "FileBrowser[File Browser]: setTextExtensions(): 'conf' has more than 3 characters; no 8.3 name ends in it\n", "setTextExtensions() takes the dot off as well, and warns of the one entry that is too long");
    CHECK(opensAsText(), "the .bas it was given opens DANCING.BAS in the text viewer");

    browser = openWarningBrowser(logger);
    browser->addTextExtension(String::invalid());
    CHECK(logger.hasError("addTextExtension(): '' cannot be stored; not added"), "an extension whose copy failed is not added, with an error");
    const String broken[] = {String("bas"), String::invalid()};
    browser->setTextExtensions(broken, 2);
    CHECK(logger.hasError("setTextExtensions(): 1 of 2 extensions cannot be stored"), "setTextExtensions() logs an error for the entries it could not store");
    CHECK(opensAsText(), "and keeps those it could: bas");

    browser = openWarningBrowser(logger);
    browser->clearTextExtensions();
    for (unsigned int i = 0; i < 255; i++)
    {
        browser->addTextExtension(String(i));
    }
    CHECK(logger.lines.empty() && logger.errors.empty(), "255 extensions are taken");
    browser->addTextExtension("bas");
    CHECK(logger.hasError("addTextExtension(): 'bas' cannot be stored; not added"), "a 256th is refused with an error");
    CHECK(!opensAsText(), "and does not count: DANCING.BAS opens in the hex viewer");
}

// A value that turns into a C string and into nothing else, and one that
// turns into a text in flash: a browser takes either only through a form of
// its own, not through a String made from it
struct CharText
{
    operator const char *() const { return "bas"; }
};
struct FlashText
{
    operator const __FlashStringHelper *() const { return F("bas"); }
};

// Whether a call of a text method of FileBrowser with a T compiles; B puts
// the lookup off until the call is asked about
template <typename T, typename B = FileBrowser>
static auto addsFrom(int) -> decltype(std::declval<B &>().addTextExtension(std::declval<T>()), true) { return true; }
template <typename T>
static bool addsFrom(...) { return false; }
template <typename T, typename B = FileBrowser>
static auto addsFromF(int) -> decltype(std::declval<B &>().addTextExtensionF(std::declval<T>()), true) { return true; }
template <typename T>
static bool addsFromF(...) { return false; }
template <typename T, typename B = FileBrowser>
static auto entersFrom(int) -> decltype(std::declval<B &>().navigateToDirectory(std::declval<T>()), true) { return true; }
template <typename T>
static bool entersFrom(...) { return false; }
template <typename T, typename B = FileBrowser>
static auto entersFromF(int) -> decltype(std::declval<B &>().navigateToDirectoryF(std::declval<T>()), true) { return true; }
template <typename T>
static bool entersFromF(...) { return false; }

// The C string and flash forms of the constructor, addTextExtension() and
// navigateToDirectory(), beside the String forms
static void testBrowserTextForms()
{
    printf("the C string and flash forms of the text methods of a file browser\n");

    CHECK((std::is_constructible<FileBrowser, CharText>::value && std::is_constructible<FileBrowser, FlashText>::value), "the constructor has a form for a C string and one for a text in flash");
    CHECK((std::is_constructible<FileBrowser, std::nullptr_t>::value && std::is_constructible<FileBrowser, std::nullptr_t, std::nullptr_t>::value), "FileBrowser(nullptr) and FileBrowser(nullptr, nullptr) compile, which the String form cannot take: a String made from nullptr is ambiguous");
    CHECK((std::is_constructible<FileBrowser, const char(&)[7], const char(&)[1], bool>::value && std::is_constructible<FileBrowser, const __FlashStringHelper *, const char(&)[9]>::value && std::is_constructible<FileBrowser>::value),
          "so do a call with literals, one that mixes a text in flash with a literal, and FileBrowser()");
    CHECK(addsFrom<CharText>(0) && addsFromF<FlashText>(0), "addTextExtension() takes a C string, and addTextExtensionF() a text in flash");
    CHECK(entersFrom<CharText>(0) && entersFromF<FlashText>(0), "navigateToDirectory() takes a C string, and navigateToDirectoryF() a text in flash");
    CHECK(addsFrom<std::nullptr_t>(0) && addsFrom<const char(&)[4]>(0) && entersFrom<std::nullptr_t>(0) && entersFrom<const char(&)[4]>(0), "a call of either with nullptr or with a literal compiles");

    static WarnLines logger;
    startShield("A", 320, 240);
    loadCard();
    FileBrowser *fromString = new FileBrowser(String("/GAMES"), String("ZORK.TXT"), true);
    M1Shield.setScreen(fromString);
    const std::string listed = shown(fromString);
    FileBrowser *fromChars = new FileBrowser("/GAMES", "ZORK.TXT", true);
    M1Shield.setScreen(fromChars);
    const std::string listedFromChars = shown(fromChars);
    FileBrowser *fromFlash = new FileBrowser(F("/GAMES"), F("ZORK.TXT"), true);
    M1Shield.setScreen(fromFlash);
    CHECK(listed.find("> |ZORK.TXT") != std::string::npos && listedFromChars == listed && shown(fromFlash) == listed && folderOf(fromFlash) == "/GAMES",
          "a browser made from C strings or from texts in flash lists the folder and selects the file as one made from Strings");

    fromString = new FileBrowser(String("/GAMES/ZORK.TXT"));
    M1Shield.setScreen(fromString);
    const std::string fromPath = shown(fromString);
    fromChars = new FileBrowser("/GAMES/ZORK.TXT", nullptr);
    M1Shield.setScreen(fromChars);
    const std::string fromPathOfChars = shown(fromChars);
    fromFlash = new FileBrowser(F("/GAMES/ZORK.TXT"));
    M1Shield.setScreen(fromFlash);
    CHECK(fromPath.find("> |ZORK.TXT") != std::string::npos && fromPathOfChars == fromPath && shown(fromFlash) == fromPath, "without a file to select, each takes a path whose last part has a dot for a file");

    FileBrowser *fromNothing = new FileBrowser(nullptr);
    M1Shield.setScreen(fromNothing);
    const std::string fromNullptr = shown(fromNothing);
    const std::string folderOfNullptr = folderOf(fromNothing);
    fromChars = new FileBrowser((const char *)nullptr);
    M1Shield.setScreen(fromChars);
    CHECK(folderOfNullptr == "/" && shown(fromChars) == fromNullptr, "nullptr starts at the top of the card, as a null C string does");
    fromNothing = new FileBrowser(nullptr, nullptr, true);
    M1Shield.setScreen(fromNothing);
    CHECK(shown(fromNothing).find("Invalid root folder") != std::string::npos, "and confined to it, it has no root it can use");
    fromFlash = new FileBrowser(static_cast<const __FlashStringHelper *>(nullptr));
    M1Shield.setScreen(fromFlash);
    CHECK(folderOf(fromFlash) == "/" && shown(fromFlash) == fromNullptr, "so does a null text in flash, which has no text on the board either");

    BrowserProbe *browser = openWarningBrowser(logger);
    browser->addTextExtension("bas");
    CHECK(logger.lines.empty() && opensAsText(), "addTextExtension() of a C string opens DANCING.BAS in the text viewer");
    browser = openWarningBrowser(logger);
    browser->addTextExtensionF(F(".BAS"));
    CHECK(logger.lines.empty() && opensAsText(), "so does addTextExtensionF() of a text in flash, with the dot taken off and in lower case");
    browser = openWarningBrowser(logger);
    browser->addTextExtensionF(F("json"));
    CHECK(logger.lines == "FileBrowser[File Browser]: addTextExtension(): 'json' has more than 3 characters; no 8.3 name ends in it\n", "and it warns of an extension that is too long, as the String form does");
    browser = openWarningBrowser(logger);
    browser->addTextExtension(nullptr);
    CHECK(logger.hasError("addTextExtension(): '' cannot be stored; not added") && !opensAsText(), "nullptr is not added, as a String without text is not");
    browser = openWarningBrowser(logger);
    browser->addTextExtensionF(static_cast<const __FlashStringHelper *>(nullptr));
    CHECK(logger.hasError("addTextExtension(): '' cannot be stored; not added") && !opensAsText(), "nor is a null text in flash");

    browser = openBrowser("/GAMES", false);
    checkText(entered(browser->navigateToDirectory("ARCADE"), browser), "yes /GAMES/ARCADE", "navigateToDirectory() of a C string enters a folder");
    checkText(entered(browser->navigateToDirectoryF(F("/DOCS")), browser), "yes /DOCS", "and navigateToDirectoryF() of a text in flash");
    browser = openBrowser("/GAMES");
    checkText(entered(browser->navigateToDirectoryF(F("/DOCS")), browser), "no /GAMES", "which a restricted browser refuses outside its root, as the String form does");
    checkText(entered(browser->navigateToDirectory(nullptr), browser), "no /GAMES", "nullptr enters nothing");
    checkText(entered(browser->navigateToDirectoryF(static_cast<const __FlashStringHelper *>(nullptr)), browser), "no /GAMES",
              "and neither does a null text in flash, as on the board, where a String made from it has no text");
    loadCard();
}

// Whether a method of FileBrowser returns bool, with a T for its argument
template <typename T, typename B = FileBrowser>
static bool addReturnsBool() { return std::is_same<decltype(std::declval<B &>().addTextExtension(std::declval<T>())), bool>::value; }
template <typename T, typename B = FileBrowser>
static bool addFReturnsBool() { return std::is_same<decltype(std::declval<B &>().addTextExtensionF(std::declval<T>())), bool>::value; }

// What the setters of the text extensions say of the list they leave
static void testBrowserExtensionResults()
{
    printf("what the setters of the text extensions of a file browser return\n");

    CHECK(addReturnsBool<String>() && addReturnsBool<const char *>() && addFReturnsBool<const __FlashStringHelper *>(), "addTextExtension() in each form says whether the extension is in the list");
    CHECK((std::is_same<decltype(std::declval<FileBrowser &>().setTextExtensions(nullptr, 0)), bool>::value && std::is_same<decltype(std::declval<FileBrowser &>().resetTextExtensions()), bool>::value),
          "setTextExtensions() and resetTextExtensions() say whether the list holds what they were to put in it");

    static WarnLines logger;
    startShield("A", 320, 240);
    loadCard();
    BrowserProbe *browser = openWarningBrowser(logger);
    CHECK(browser->addTextExtension("bas") && browser->addTextExtension(String("BAS")) && browser->addTextExtensionF(F(".bas")), "addTextExtension() returns true for a new extension and for one the list has");
    CHECK(!browser->addTextExtension(String::invalid()), "and false for one whose copy failed");
    browser->clearTextExtensions();
    bool taken = true;
    for (unsigned int i = 0; i < 255; i++)
    {
        taken = browser->addTextExtension(String(i)) && taken;
    }
    CHECK(taken && !browser->addTextExtension("bas") && !browser->addTextExtensionF(F("bas")), "255 are taken, and a 256th returns false");

    const String extensions[] = {String("bas"), String("txt")};
    CHECK(browser->setTextExtensions(extensions, 2) && browser->setTextExtensions(extensions, 0), "setTextExtensions() returns true when it stores every entry, none for a count of 0");
    const String broken[] = {String("bas"), String::invalid()};
    CHECK(!browser->setTextExtensions(broken, 2) && !browser->setTextExtensions(nullptr, 2), "and false when it stores fewer, or is given no array");
    CHECK(browser->resetTextExtensions(), "resetTextExtensions() returns true when the built-in list is back");

    // The list grows by one place for a third extension: a copy there that
    // found no memory would lose an extension the list has
    fakeCard().addFolder("/EXT");
    fakeCard().addFile("/EXT/A.LOG", "log\n");
    fakeCard().addFile("/EXT/B.TXT", "txt\n");
    fakeCard().addFile("/EXT/C.BAS", "bas\n");
    bool added = true;
    CHECK(opensAfterFailedGrow(logger, 0, added) && opensAfterFailedGrow(logger, 1, added),
          "a list that grows when a copy finds no memory keeps every extension it had: A.LOG and B.TXT open in the text viewer");
    CHECK(!added && !opensAfterFailedGrow(logger, 2, added) && logger.hasError("addTextExtension(): 'bas' cannot be stored; not added"),
          "and the extension that found no memory is not added, with the error that says so: C.BAS opens in the hex viewer");
    loadCard();
}

// A browser of a path whose copy or addition finds no memory, with the
// copies that succeed first: the next failing one fails, and none after it
static void failCopies(unsigned before, unsigned failing)
{
    String::copiesBeforeFailing() = before;
    String::failingCopies() = failing;
}

// A path that a browser could not copy or extend for want of memory says
// "Out of memory", not that the folder cannot be opened or lies outside
// the root, and the browser stays where it was
static void testBrowserPathNoMemory()
{
    printf("a path a file browser could not copy\n");

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES", false);
    failCopies(0, 1);
    checkText(goTo(browser, "/DOCS"), "no /GAMES", "a folder named by a path whose copy failed is not entered");
    failCopies(0, 0);
    checkText(hints(browser), "Out of memory", "and the notification says Out of memory, not Cannot open folder");

    browser = openBrowser("/GAMES/ARCADE", false);
    failCopies(0, 1);
    press(FAKE_PIN_MENU);
    failCopies(0, 0);
    checkText(folderOf(browser), "/GAMES/ARCADE", "MENU whose copy of the folder above failed leaves a browser that is not confined where it is");
    checkText(hints(browser), "Out of memory", "with Out of memory, not Cannot open folder");

    browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    failCopies(0, 1);
    press(FAKE_PIN_MENU);
    failCopies(0, 0);
    checkText(folderOf(browser), "/GAMES/ARCADE", "so it does in a confined browser");
    checkText(hints(browser), "Out of memory", "with Out of memory, not Outside root folder");

    browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    failCopies(1, 2);
    press(FAKE_PIN_SELECT);
    failCopies(0, 0);
    checkText(where(browser), "/GAMES #1", "a folder entry whose path could not grow by its name is not entered, and the folder is not listed again in its place");
    checkText(hints(browser), "Out of memory", "with Out of memory");

    browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    failCopies(1, 2);
    press(FAKE_PIN_SELECT);
    failCopies(0, 0);
    const bool stayed = M1Shield.getScreen() == browser;
    CHECK(stayed, "a file entry whose path could not grow by its name opens no viewer of the folder");
    checkText(stayed ? hints(browser) : "", "Out of memory", "and says Out of memory");

    // The copy of the folder an entry's path is built on that fails, before
    // the name is added
    browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    failCopies(0, 1);
    press(FAKE_PIN_SELECT);
    failCopies(0, 0);
    checkText(where(browser), "/GAMES #1", "a folder entry whose folder could not be copied is not entered, and the folder is not listed again in its place");
    checkText(hints(browser), "Out of memory", "with Out of memory");

    browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    failCopies(0, 1);
    press(FAKE_PIN_SELECT);
    failCopies(0, 0);
    const bool stays = M1Shield.getScreen() == browser;
    CHECK(stays, "a file entry whose folder could not be copied opens no viewer of a file at the top of the card");
    checkText(stays ? hints(browser) : "", "Out of memory", "and says Out of memory");

    // The copies of the constructor before the root: the path, the file to
    // select and the file kept to select
    failCopies(3, 1);
    browser = openBrowser("/GAMES");
    failCopies(0, 0);
    checkText(shown(browser), "File Browser|Out of memory", "a confined browser whose root could not be copied says Out of memory, not Invalid root folder");
    checkText(hints(browser), "", "with no retry, as the root does not come back");

    M1Shield.setScreen(new BlankScreen());
    loadCard();
}

// How often the calls a test took print a text
static std::string printsOf(const std::string &calls, const char *text)
{
    return std::to_string(countOf(calls, std::string(" print \"") + text + "\"\n"));
}

// A listing that is drawn with the row it selects, once
static void testBrowserDrawsOnce()
{
    printf("a file browser that draws a listing once\n");

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    takeCalls();
    press(FAKE_PIN_SELECT);
    const std::string up = takeCalls();
    checkText(where(browser), "/GAMES #1", "the entry for the folder above leads up, onto the folder that was left");
    checkText(printsOf(up, "ZORK.TXT"), "1", "and the listing is drawn once, with that folder selected");

    takeCalls();
    browser = new BrowserProbe("/GAMES/ZORK.TXT", true);
    M1Shield.setScreen(browser);
    const std::string opening = takeCalls();
    checkText(where(browser), "/GAMES #3", "a browser given a file opens on it");
    checkText(printsOf(opening, "DANCING.BAS"), "1", "and draws its listing once, with the file selected");

    press(FAKE_PIN_SELECT);
    takeCalls();
    press(FAKE_PIN_MENU);
    const std::string back = takeCalls();
    FileBrowser *again = dynamic_cast<FileBrowser *>(M1Shield.getScreen());
    CHECK(again != nullptr && again->getCurrentDirectory() == "/GAMES", "MENU in the viewer of that file leads back to a browser of its folder");
    checkText(printsOf(back, "DANCING.BAS"), "1", "which draws its listing once as well, with the file selected");
    loadCard();
}

// A button held through a change of folder
static void testBrowserHeld()
{
    printf("a file browser and a button held on a folder\n");

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    fakeBoard().input[FAKE_PIN_RIGHT] = LOW;
    idle(2000);
    fakeBoard().input[FAKE_PIN_RIGHT] = HIGH;
    idle(100);
    checkText(where(browser), "/GAMES/ARCADE #0", "RIGHT held on a folder enters it once: the repeat does not go on to the entry for the folder above");
    press(FAKE_PIN_RIGHT);
    checkText(where(browser), "/GAMES #1", "pressed anew, it acts again");

    fakeBoard().input[FAKE_PIN_RIGHT] = LOW;
    idle(2000);
    fakeBoard().input[FAKE_PIN_RIGHT] = HIGH;
    idle(100);
    checkText(where(browser), "/GAMES/ARCADE #0", "held on the folder again, it enters it once more and stays");

    fakeCard().inserted = false;
    browser = openBrowser("/GAMES");
    fakeCard().inserted = true;
    M1Shield.activateJoystick();
    press(FAKE_PIN_JOYSTICK_BUTTON);
    M1Shield.deactivateJoystick();
    checkText(shown(browser).substr(0, 26), "File Browser|> |ADVENT|DIR", "the press of the stick reads the card again, as SELECT does, where the browser could not read it");
    loadCard();
}

// The footer of a browser without a back screen follows the folder it
// stands in, in the frames of the presses themselves
static void testBrowserFooterFollowsFolder()
{
    printf("the footer of a file browser that moves from folder to folder\n");

    startShield("A", 320, 240);
    loadCard();

    BrowserProbe *browser = openBrowser("/GAMES");
    press(FAKE_PIN_DOWN);
    takeCalls();
    press(FAKE_PIN_SELECT);
    checkText(where(browser), "/GAMES/ARCADE #0", "SELECT on ARCADE enters it");
    checkText(takeTextsOf(FOOTER_TOP, 240), "[M] Up|[^v] Move|[S] Open", "and the frame of the press draws the footer with [M] Up, as MENU now goes up");
    press(FAKE_PIN_DOWN);
    checkText(takeTextsOf(FOOTER_TOP, 240), "", "a step inside the folder leaves the footer as it is");
    browser->refresh();
    takeCalls();
    press(FAKE_PIN_DOWN);
    checkText(takeTextsOf(FOOTER_TOP, 240), "", "and so does a step after the browser was drawn in full");
    press(FAKE_PIN_MENU);
    checkText(where(browser), "/GAMES #1", "MENU goes up to the root, onto the folder it left");
    checkText(takeTextsOf(FOOTER_TOP, 240), "[^v] Move|[S] Open", "and the frame of the press draws the footer without [M] Up");
}

// A browser of /GAMES that lists its folders and only the files that end in .txt, and comes back as itself from a file viewer
class TextOnlyBrowser : public FileBrowser
{
private:
    static FileBrowser *create() { return new (std::nothrow) TextOnlyBrowser(); }

protected:
    bool _isValidFile(const String &filename) override
    {
        String name = filename;
        name.toLowerCase();
        return name.endsWith(".txt");
    }

public:
    TextOnlyBrowser() : FileBrowser("/GAMES") { _setBrowserFactory(create); }
};

// A subclass that narrows the listing with _isValidFile() and is built again by its _setBrowserFactory()
static void testBrowserFilter()
{
    printf("a file browser subclass that filters its files\n");

    startShield("A", 320, 240);
    loadCard();

    TextOnlyBrowser *browser = new (std::nothrow) TextOnlyBrowser();
    CHECK(M1Shield.setScreen(browser), "the filtering browser becomes the current screen");
    checkText(shown(browser), "/GAMES|> |..|UP|  |ADVENT|DIR|  |ARCADE|DIR|  |ZORK.TXT|1K",
              "_isValidFile() leaves DANCING.BAS out of the listing, and the folders and the entry for the folder above are listed all the same");

    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    checkText(shown(browser), "/GAMES/ARCADE|> |..|UP|  |README.TXT|15B", "the filter holds in a folder that is entered: INVADERS.CMD is left out");

    press(FAKE_PIN_DOWN);
    press(FAKE_PIN_SELECT);
    CHECK(dynamic_cast<TextFileViewer *>(M1Shield.getScreen()) != nullptr, "SELECT on a listed file opens it in its viewer");
    press(FAKE_PIN_MENU);
    TextOnlyBrowser *back = dynamic_cast<TextOnlyBrowser *>(M1Shield.getScreen());
    CHECK(back != nullptr, "MENU in the viewer leads back to a browser that the factory built: one of the subclass");
    if (back == nullptr)
    {
        return;
    }
    checkText(shown(back), "/GAMES/ARCADE|  |..|UP|> |README.TXT|15B", "it stands in the folder of the file, with the file selected, and still leaves INVADERS.CMD out");
    checkText(goTo(back, ".."), "yes /GAMES", "it goes up to the folder above");
    checkText(shown(back), "/GAMES|  |..|UP|  |ADVENT|DIR|> |ARCADE|DIR|  |ZORK.TXT|1K", "and filters there too: DANCING.BAS is left out");
}

// A browser that leaves every file out of its listing and lists the folders alone
class FoldersOnlyBrowser : public FileBrowser
{
protected:
    bool _isValidFile(const String &) override { return false; }

public:
    FoldersOnlyBrowser(const char *path, bool restricted) : FileBrowser(path, "", restricted) {}
};

// Make a browser that lists no file the current screen and forget what that drew
static FoldersOnlyBrowser *openFoldersOnly(const char *path, bool restricted = true)
{
    FoldersOnlyBrowser *browser = new FoldersOnlyBrowser(path, restricted);
    M1Shield.setScreen(browser);
    takeCalls();
    return browser;
}

// A filter that leaves out every file of a folder that has files and no
// folder: the row says that no file matches, not that the folder is empty
static void testBrowserNoMatch()
{
    printf("a file browser whose filter leaves out every file of a folder\n");

    startShield("A", 320, 240);
    loadCard();

    FoldersOnlyBrowser *browser = openFoldersOnly("/GAMES/ARCADE");
    checkText(shown(browser), "File Browser|  |No matching files", "a root with files only, all left out, has a row that says that no file matches");
    browser = openFoldersOnly("/GAMES/ARCADE", false);
    checkText(shown(browser), "/GAMES/ARCADE|> |..|UP|  |No matching files", "so does such a folder below the entry for the folder above");
    browser = openFoldersOnly("/GAMES/ADVENT", false);
    checkText(shown(browser), "/GAMES/ADVENT|> |..|UP|  |Folder is empty", "a folder without entries is still empty, filter or not");
    browser = openFoldersOnly("/GAMES");
    checkText(shown(browser), "File Browser|> |ADVENT|DIR|  |ARCADE|DIR", "a folder with folders lists them, and no row says that files are missing");

    fakeCard().addFolder("/SECRET");
    fakeCard().addFile("/SECRET/.KEY", "hidden");
    browser = openFoldersOnly("/SECRET");
    checkText(shown(browser), "File Browser|  |Folder is empty", "a folder whose only file is hidden is empty: the filter is not asked about a hidden file");

    browser = openFoldersOnly("/GAMES/ARCADE");
    fakeCard().remove("/GAMES/ARCADE/README.TXT");
    fakeCard().remove("/GAMES/ARCADE/INVADERS.CMD");
    browser->reloadDirectory();
    checkText(shown(browser), "File Browser|  |Folder is empty", "the folder listed again once its files are gone is empty, not without a match");
    loadCard();
}

// Whether a text holds another one
static bool holds(const std::string &text, const char *part)
{
    return text.find(part) != std::string::npos;
}

// Where the cursor stood for the first print of a text among calls, as "x y"
static std::string cursorOf(const std::string &calls, const std::string &text)
{
    const size_t print = calls.find(" print \"" + text + "\"");
    const size_t cursor = calls.rfind(" setCursor ", print);
    if (print == std::string::npos || cursor == std::string::npos)
    {
        return "(not drawn)";
    }
    const size_t end = calls.find('\n', cursor);
    return calls.substr(cursor + 11, end - cursor - 11);
}

// An empty top folder on a display without a footer: its hints stand on the
// line under the row that says the folder is empty, where no footer shows them
static void testBrowserEmptyTopSmall()
{
    printf("a file browser whose top folder is empty, on a display without a footer\n");

    static const struct
    {
        uint16_t width;
        uint16_t height;
        bool monochrome;
    } PANELS[] = {{128, 64, true}, {160, 128, false}};
    for (const auto &panel : PANELS)
    {
        const std::string size = std::to_string(panel.width) + "x" + std::to_string(panel.height);
        startShield("A", panel.width, panel.height, panel.monochrome);
        fakeCard().erase();
        fakeCard().inserted = true;

        BrowserProbe *browser = openBrowser("/", false);
        browser->refresh();
        const std::string calls = takeCalls();
        CHECK(holds(calls, "print \"Folder is empty\"") && holds(calls, "print \"[S]Retry\""), (size + ": the top of an empty card has the row that says so, and under it the compact hint of SELECT, which reads the card again").c_str());
        int rowX = 0, rowY = 0, hintX = 0, hintY = 0;
        sscanf(cursorOf(calls, "Folder is empty").c_str(), "%d %d", &rowX, &rowY);
        sscanf(cursorOf(calls, "[S]Retry").c_str(), "%d %d", &hintX, &hintY);
        CHECK(hintX == rowX && hintY == rowY + 10, (size + ": the hint stands in the column of the row's text, one row of 10 pixels below it").c_str());

        browser = new BrowserProbe("/", false);
        browser->setBackScreen([](void *) -> Screen * { return nullptr; });
        M1Shield.setScreen(browser);
        takeCalls();
        browser->refresh();
        CHECK(holds(takeCalls(), "print \"[M]Back [S]Retry\""), (size + ": with a back screen the line names MENU as well").c_str());

        browser = openBrowser("/", false);
        browser->refresh();
        takeCalls();
        browser->setBackScreen([](void *) -> Screen * { return nullptr; });
        const std::string set = takeCalls();
        const size_t cleared = set.find("A fillRect " + std::to_string(hintX) + " " + std::to_string(hintY) + " ");
        CHECK(cleared != std::string::npos && set.find("print \"[M]Back [S]Retry\"", cleared) != std::string::npos, (size + ": a back screen set while the folder shows puts MENU on the line at once, over the line cleared").c_str());
        browser->refresh();
        CHECK(countOf(takeCalls(), "[M]Back [S]Retry") == 1, (size + ": and a frame drawn afterwards draws the line once").c_str());

        loadCard();
        browser = openBrowser("/GAMES/ADVENT", false);
        browser->refresh();
        const std::string below = takeCalls();
        CHECK(holds(below, "print \"Folder is empty\"") && !holds(below, "Retry") && !holds(below, "[S]"), (size + ": an empty folder below the top, with its entry for the folder above, has no line of hints").c_str());
    }

    // A small display beside a large one: its line follows a back screen set
    // while the empty top folder shows
    startShield("A", 320, 240);
    fakeCard().erase();
    fakeCard().inserted = true;
    FakeDisplay mirror("B", 128, 64, true);
    DisplayRenderTarget mirrorTarget(mirror);
    M1Shield.addDisplay(mirrorTarget, 5, 6, -1);
    BrowserProbe *wide = openBrowser("/", false);
    wide->refresh();
    takeCalls();
    wide->setBackScreen([](void *) -> Screen * { return nullptr; });
    CHECK(holds(takeCalls(), "B print \"[M]Back [S]Retry\""), "a 128x64 display beside a 320x240 one puts MENU on the line of an empty top folder at once");
    M1Shield.getRenderManager().removeRenderTarget(&mirrorTarget);

    startShield("A", 128, 64, true);
    loadCard();
    FoldersOnlyBrowser *filtered = openFoldersOnly("/GAMES/ARCADE");
    filtered->refresh();
    const std::string noMatch = takeCalls();
    CHECK(holds(noMatch, "print \"No matching files\"") && holds(noMatch, "print \"[S]Retry\""), "128x64: a top folder whose files the filter left out has the hint of SELECT under its row as well");

    startShield("A", 320, 240);
    fakeCard().erase();
    fakeCard().inserted = true;
    BrowserProbe *large = openBrowser("/", false);
    checkText(shown(large), "File Browser|  |Folder is empty", "320x240: the content has the row alone, as the footer shows the hints");
    loadCard();
}

// A browser of /BIG, confined to it, that leaves F000.TXT out of its listing
class SkipFirstBrowser : public FileBrowser
{
protected:
    bool _isValidFile(const String &filename) override { return strcmp(filename.c_str(), "F000.TXT") != 0; }

public:
    SkipFirstBrowser() : FileBrowser("/BIG", "", true) {}
};

// A folder with more entries than a listing holds, 255 rows: the rows that
// fit are listed, and a notification says how many of how many there are,
// or that not all are shown where the number there is to list is not known
static void testBrowserCutShort()
{
    printf("a file browser whose listing is cut short\n");

    startShield("A", 320, 240);
    loadCard();
    fakeCard().addFolder("/BIG");
    for (unsigned i = 0; i < 300; i++)
    {
        char path[16];
        snprintf(path, sizeof(path), "/BIG/F%03u.TXT", i);
        fakeCard().addFile(path, "x");
    }

    BrowserProbe *browser = openBrowser("/BIG");
    checkText(hints(browser), "Showing 255 of 300", "a confined browser at its root notifies how many of the files of the folder it shows");
    checkText(shown(browser).substr(0, 31), "File Browser|1/255|> |F000.TXT|", "and lists those that fit, 255 rows");
    browser = openBrowser("/BIG", false);
    checkText(hints(browser), "Showing 254 of 300", "an unconfined browser counts the entry for the folder above neither among the files it shows nor among those there are");

    SkipFirstBrowser *filtered = new SkipFirstBrowser();
    M1Shield.setScreen(filtered);
    checkText(hints(filtered), "Not all files shown", "a browser whose filter left a file out has no number of files to list, and notifies that not all are shown");
    loadCard();
}

void testScreenLists()
{
    testMenuSelection();
    testDeletedOpen();
    testMenuOwnItems();
    testMenuStringItems();
    testMenuPreselect();
    testNullptrForms();
    testMenuStepRows();
    testMenuStickPush();
    testMenuValues();
    testDisabledLook();
    testButtonSelection();
    testButtonBarFills();
    testBrowserRoot();
    testBrowserFilePath();
    testBrowserCard();
    testBrowserEmptyTop();
    testBrowserEmptyTopSmall();
    testBrowserCardStates();
    testBrowserBack();
    testBrowserTextForms();
    testBrowserExtensionResults();
    testBrowserPathNoMemory();
    testBrowserHeld();
    testBrowserFooterFollowsFolder();
    testBrowserDrawsOnce();
    testViewerScroll();
    testBrowserTextExtensions();
    testBrowserFilter();
    testBrowserNoMatch();
    testBrowserCutShort();
}
