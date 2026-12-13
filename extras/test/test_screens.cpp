/*
 * test_screens.cpp - Native tests for the screen layer: M1Shield and the screens on a board the test plays
 *
 * M1Shield.cpp and the screen classes are compiled as they are, against stubs
 * that stand in for the Arduino core, Adafruit_GFX and the SD library, and
 * run on the board of stub/FakeShield.h: a clock and pins the test sets, and
 * displays that record every call made to them. The checks pin what the code
 * does today, so that a change to it shows up as the one check it changes.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "test_screens.h"
#include "DisplayProviderTFT.h"
#include "DisplayRenderTarget.h"
#include "FileBrowser.h"
#include "LoggerScreen.h"
#include "Model1.h"
#include "Model1LowLevel.h"
#include <SD.h>
#include <cstring>
#include <new>
#include <utility>

static void testDrawLog()
{
    printf("what a display records\n");

    gfxCalls().clear();
    Adafruit_GFX panel(320, 240, "A"), second(128, 64, "B"), unnamed;

    panel.fillScreen(0x0000);
    panel.fillRect(1, 2, 3, 4, 0x07E0);
    panel.drawRect(0, 35, 320, 172, 0xFFFF);
    panel.drawPixel(5, 6, 0x001F);
    panel.drawLine(0, 0, 9, 9, 0xF800);
    panel.drawFastHLine(0, 229, 320, 0xFFFF);
    panel.drawFastVLine(99, 208, 26, 0x4208);
    checkText(takeCalls(), "A fillScreen 0000\nA fillRect 1 2 3 4 07E0\nA drawRect 0 35 320 172 FFFF\nA drawPixel 5 6 001F\nA drawLine 0 0 9 9 F800\n"
                           "A drawFastHLine 0 229 320 FFFF\nA drawFastVLine 99 208 26 4208\n",
              "a shape is one line: the name of the display, the call and its arguments, a color in hex");

    panel.fillRect((uint16_t)65535, 0, 1, 1, 1);
    checkText(takeCalls(), "A fillRect -1 0 1 1 0001\n", "a coordinate is recorded as the int16_t the driver takes: 65535 is -1");

    panel.startWrite();
    panel.setTextColor(0xFFFF);
    panel.setTextColor(0x0000, 0xFFE0);
    panel.setTextSize(2);
    panel.setTextWrap(false);
    panel.setCursor(10, 20);
    panel.endWrite();
    checkText(takeCalls(), "A startWrite\nA setTextColor FFFF\nA setTextColor 0000 FFE0\nA setTextSize 2\nA setTextWrap 0\nA setCursor 10 20\nA endWrite\n",
              "a transaction and each setting of the text are a line each");

    panel.print("File");
    panel.write(' ');
    panel.print(F("Browser"));
    panel.setCursor(0, 0);
    panel.print('>');
    checkText(takeCalls(), "A print \"File Browser\"\nA setCursor 0 0\nA print \">\"\n", "text is one line for the characters written one after the other, and a call in between ends it");

    panel.print("a\"b\\c\n");
    checkText(takeCalls(), "A print \"a\\\"b\\\\c\\x0A\"\n", "a quote, a backslash and a character that is not printable are escaped");

    panel.print("ab");
    second.print("cd");
    panel.print("ef");
    unnamed.fillScreen(1);
    unnamed.print("gh");
    checkText(takeTexts(), "ab|cd|ef", "the displays record into one list in the order of the calls, and one without a name records nothing");
    CHECK(panel.width() == 320 && panel.height() == 240 && second.width() == 128, "a display knows its size");
}

static void testBoard()
{
    printf("the clock, the tape and the pins\n");

    FakeBoard &board = fakeBoard();
    fakeBoardReset();

    const unsigned long start = millis();
    delay(25);
    fakeAdvance(75);
    CHECK(millis() == start + 100, "time passes in delay() and when the test advances the clock, and at no other time");

    fakeTape(60, FAKE_PIN_SELECT, HIGH);
    fakeTape(30, FAKE_PIN_SELECT, LOW);
    CHECK(digitalRead(FAKE_PIN_SELECT) == HIGH, "a pin reads HIGH while nothing pulls it down");
    delay(29);
    CHECK(digitalRead(FAKE_PIN_SELECT) == HIGH, "an input on the tape is not there before its time");
    delay(1);
    CHECK(digitalRead(FAKE_PIN_SELECT) == LOW, "it arrives inside the delay() that reaches its time");
    delay(30);
    CHECK(digitalRead(FAKE_PIN_SELECT) == HIGH, "the tape plays in the order of its times, not in the order it was written");

    pinMode(13, OUTPUT);
    digitalWrite(13, HIGH);
    analogWrite(10, 200);
    board.analogInput[FAKE_PIN_JOYSTICK_X] = 1023;
    CHECK(board.mode[13] == OUTPUT && board.output[13] == HIGH && board.analogOutput[10] == 200 && analogRead(FAKE_PIN_JOYSTICK_X) == 1023 && analogRead(FAKE_PIN_JOYSTICK_Y) == 512,
          "the board keeps what was written to a pin and answers what the test set; an analog pin rests at mid-scale");

    *portOutputRegister(digitalPinToPort(13)) &= (uint8_t)~digitalPinToBitMask(13);
    CHECK(board.output[13] == LOW && digitalPinToTimer(11) == TIMER1A && digitalPinToTimer(10) == TIMER2A && digitalPinToTimer(5) == NOT_ON_TIMER,
          "a write to the output register of a pin's port lands on that pin, and the LED pins are outputs of the timers they have on the Mega 2560");

    fakeTape(10, FAKE_PIN_MENU, LOW);
    fakeBoardReset();
    delay(20);
    CHECK(board.mode[13] == INPUT && board.analogOutput[10] == -1 && analogRead(FAKE_PIN_JOYSTICK_X) == 512 && digitalRead(FAKE_PIN_MENU) == HIGH && millis() == start + 180,
          "a reset leaves pins that nobody touches and an empty tape, and the clock runs on");
}

static void testCardReads()
{
    printf("the card reads only inside an entry\n");

    loadCard();
    SD.begin(49);
    File folder = SD.open("/GAMES");
    File first = folder.openNextFile();
    uint8_t buffer[16];
    memset(buffer, 0xA5, sizeof(buffer));
    const int count = folder.read(buffer, sizeof(buffer));
    bool untouched = true;
    for (uint8_t byte : buffer)
    {
        untouched = untouched && byte == 0xA5;
    }
    CHECK(first && count == 0 && untouched, "a folder that openNextFile() has moved into has no bytes to read, and the buffer is left alone");
    CHECK(folder.available() == 0, "and none available");
    first.close();
    folder.close();
}

// Whether a shield S converts a color through a const reference, as it
// answers its other questions about the display being drawn
template <typename S>
static auto convertsColorWhenConst(int) -> decltype(std::declval<const S &>().convertColor(0), true) { return true; }
template <typename S>
static bool convertsColorWhenConst(...) { return false; }

static void testShield()
{
    printf("M1Shield on the board\n");

    FakeBoard &board = fakeBoard();

    // The SD card shares SCK and MOSI with the panel: begin() deselects it
    // before begin(provider) creates a panel, which it does after begin()
    fakeBoardReset();
    M1Shield.begin();
    CHECK(board.mode[49] == OUTPUT && board.output[49] == HIGH, "begin() deselects the SD card: its chip select pin 49 is an output at HIGH before any panel traffic");

    FakeDisplay &panel = startShield("A", 320, 240);

    const unsigned long start = millis();
    CHECK(M1Shield.begin(panel), "begin(provider) succeeds with a panel that can be created");
    checkText(takeCalls(), "A create 9 8 38\nA setTextWrap 0\nA fillScreen 0000\nA display\n", "it creates the panel on pins 9, 8 and 38, switches its text wrap off and starts it blank");
    CHECK(millis() == start + 100 && board.mode[38] == OUTPUT && board.output[38] == HIGH, "the panel was reset first: its reset pin low and then high, 50 ms each");
    CHECK(M1Shield.isDisplayInitialized() && M1Shield.getScreenWidth() == 320 && M1Shield.getScreenHeight() == 240 && &M1Shield.getGFX() == &panel.getGFX() && &M1Shield.getDisplayProvider() == &panel,
          "the panel is what M1Shield draws on and answers for");
    CHECK(convertsColorWhenConst<M1ShieldClass>(0), "convertColor() can be asked of a const shield, as isMonochrome() and the other questions about the display can");
    CHECK(board.mode[FAKE_PIN_MENU] == INPUT_PULLUP && board.mode[FAKE_PIN_SELECT] == INPUT_PULLUP && board.mode[FAKE_PIN_LEFT] == INPUT_PULLUP && board.mode[FAKE_PIN_RIGHT] == INPUT_PULLUP &&
              board.mode[FAKE_PIN_UP] == INPUT_PULLUP && board.mode[FAKE_PIN_DOWN] == INPUT_PULLUP && board.mode[FAKE_PIN_JOYSTICK_BUTTON] == INPUT_PULLUP,
          "the seven buttons are inputs with a pull-up");
    CHECK(board.analogOutput[10] == 255 && board.analogOutput[11] == 255 && board.analogOutput[12] == 255 && board.mode[13] == OUTPUT && board.output[13] == HIGH,
          "the LED is off, which is 255 on each of its pins, and the activity LED is off, which is HIGH");

    M1Shield.setLEDColor(COLOR_RED);
    CHECK(board.analogOutput[12] == 0 && board.analogOutput[11] == 255 && board.analogOutput[10] == 255, "without a refresh timer every channel of the LED is driven by PWM: red at full is 0 on pin 12");
    Model1.begin(1);
    board.output[11] = HIGH;
    board.output[12] = HIGH;
    M1Shield.setLEDColor(COLOR_YELLOW, 200);
    CHECK(board.output[12] == LOW && board.output[11] == LOW && board.analogOutput[12] == 0 && board.analogOutput[11] == 255 && board.analogOutput[10] == 255,
          "with refresh on timer 1, red and green are switched through their port, low for lit, and no PWM is written to them; blue keeps its PWM");
    Model1.begin(-1);

    Model1LowLevel::configWriteTEST(OUTPUT);
    PINL = 0;
    M1Shield.loop();
    const bool litWhileActive = (board.output[13] == LOW);
    PINL = PIN_TEST_ON;
    M1Shield.loop();
    const bool darkWhileHigh = (board.output[13] == HIGH);
    Model1LowLevel::configWriteTEST(INPUT);
    PINL = 0;
    M1Shield.loop();
    CHECK(litWhileActive && darkWhileHigh && board.output[13] == HIGH, "the activity LED is lit while TEST* is an output that reads low, and at no other time");

    board.input[FAKE_PIN_MENU] = LOW;
    const bool pressedOnce = M1Shield.isMenuPressed() && M1Shield.wasMenuPressed() && !M1Shield.wasMenuPressed() && M1Shield.isMenuPressed();
    CHECK(pressedOnce && !M1Shield.isSelectPressed() && !M1Shield.wasSelectPressed(), "a button that is held down is pressed for as long as it is and was pressed once");
    const bool centered = M1Shield.isJoystickCentered() && M1Shield.getJoystickX() == 128 && M1Shield.getJoystickY() == 128;
    board.analogInput[FAKE_PIN_JOYSTICK_X] = 1023;
    board.analogInput[FAKE_PIN_JOYSTICK_Y] = 300;
    CHECK(centered && M1Shield.getJoystickX() == 255 && M1Shield.getJoystickY() == 75 && M1Shield.getJoystickDirection() == UP_RIGHT && !M1Shield.isJoystickCentered(),
          "the stick is its two analog readings, each scaled from 0 to 1023 down to 0 to 255");

    const unsigned begins = fakeCard().begins;
    const bool found = M1Shield.isSDCardInserted();
    fakeCard().inserted = false;
    const bool missed = !M1Shield.isSDCardInserted();
    fakeCard().inserted = true;
    CHECK(found && missed && M1Shield.isSDCardInserted() && fakeCard().begins == begins + 3 && M1Shield.getSDCardSelectPin() == 49,
          "isSDCardInserted() mounts the card anew each time it is asked, so a card that was taken out is missed at once");

    panel.creates = false;
    takeCalls();
    CHECK(!M1Shield.begin(panel) && !M1Shield.isDisplayInitialized() && M1Shield.getScreenWidth() == 0, "begin(provider) fails with a panel that cannot be created, and M1Shield has no display then");
    takeCalls();
    M1Shield.getGFX().fillScreen(0xFFFF);
    M1Shield.getGFX().print("lost");
    CHECK(!M1Shield.display() && takeCalls().empty(), "what is drawn without a display goes nowhere, and there is nothing to push");
    panel.creates = true;
}

// What setLEDColor(color, intensity) writes to the LED: each channel the color
// lights at the intensity, the others dark, red, green and blue on pins 12,
// 11 and 10. Without a refresh timer every channel is PWM, 255 less the
// level. With refresh on timer 1, red and green are switched through their
// port, low for lit, and blue keeps its PWM.
static void testLEDColors()
{
    printf("LED colors\n");

    static const char *const NAMES[8] = {"COLOR_OFF", "COLOR_RED", "COLOR_GREEN", "COLOR_BLUE", "COLOR_YELLOW", "COLOR_MAGENTA", "COLOR_CYAN", "COLOR_WHITE"};
    static const bool RED[8] = {false, true, false, false, true, true, false, true};
    static const bool GREEN[8] = {false, false, true, false, true, false, true, true};
    static const bool BLUE[8] = {false, false, false, true, false, true, true, true};
    static const uint8_t INTENSITIES[2] = {255, 200};

    FakeBoard &board = fakeBoard();
    char message[160];

    for (uint8_t color = 0; color < 8; color++)
    {
        for (uint8_t intensity : INTENSITIES)
        {
            const int lit = 255 - intensity;

            Model1.begin(-1);
            board.analogOutput[10] = board.analogOutput[11] = board.analogOutput[12] = -1;
            M1Shield.setLEDColor((LEDColor)color, intensity);
            const bool pwm = board.analogOutput[12] == (RED[color] ? lit : 255) && board.analogOutput[11] == (GREEN[color] ? lit : 255) &&
                             board.analogOutput[10] == (BLUE[color] ? lit : 255);

            // Each port pin starts at the level it is not to end at, so that
            // only a write leaves it right
            Model1.begin(1);
            board.analogOutput[10] = board.analogOutput[11] = board.analogOutput[12] = -1;
            board.output[12] = RED[color] ? HIGH : LOW;
            board.output[11] = GREEN[color] ? HIGH : LOW;
            M1Shield.setLEDColor((LEDColor)color, intensity);
            const bool port = board.output[12] == (RED[color] ? LOW : HIGH) && board.output[11] == (GREEN[color] ? LOW : HIGH) &&
                              board.analogOutput[12] == -1 && board.analogOutput[11] == -1 && board.analogOutput[10] == (BLUE[color] ? lit : 255);

            snprintf(message, sizeof(message), "%s at %u lights its channels at that level and leaves the others dark, through PWM and through the port of the refresh timer",
                     NAMES[color], intensity);
            CHECK(pwm && port, message);
        }
    }

    Model1.begin(-1);
}

// CR1 and CR2 are joined through the relay of the Model I: never both outputs
static void testRelayPins()
{
    printf("the relay pins CR1 and CR2\n");

    // M1Shield keeps the logger it is given, so this one lives for the run
    // and is muted at the end of the test
    FakeBoard &board = fakeBoard();
    static KeptLines &log = *new KeptLines;
    M1Shield.setLogger(log);
    const uint8_t CR1 = 43;
    const uint8_t CR2 = 42;

    fakeBoardReset();
    M1Shield.setCR1Mode(true);
    CHECK(board.mode[CR1] == OUTPUT && log.lines.empty(), "CR1 becomes an output while CR2 is an input");

    M1Shield.setCR2Mode(true);
    CHECK(board.mode[CR2] == INPUT && board.mode[CR1] == OUTPUT, "CR2 does not become an output while CR1 is one, and CR1 stays as it is");
    CHECK(log.lines == "3 M1Shield: setCR2Mode(): CR2 not made an output; CR1 is one, and the relay of the Model I can join them\n",
          "the refusal is one error in the log that names both pins");

    log.lines.clear();
    M1Shield.setCR1Mode(false);
    M1Shield.setCR2Mode(true);
    CHECK(board.mode[CR1] == INPUT && board.mode[CR2] == OUTPUT && log.lines.empty(), "once CR1 is an input again, CR2 becomes an output");

    M1Shield.setCR1Mode(true);
    CHECK(board.mode[CR1] == INPUT && board.mode[CR2] == OUTPUT, "and CR1 does not become one while CR2 is");
    CHECK(log.lines == "3 M1Shield: setCR1Mode(): CR1 not made an output; CR2 is one, and the relay of the Model I can join them\n",
          "with one error that says so");

    log.lines.clear();
    M1Shield.setCR2Mode(true);
    M1Shield.setCR2Mode(false);
    M1Shield.setCR1Mode(false);
    CHECK(board.mode[CR2] == INPUT && board.mode[CR1] == INPUT && log.lines.empty(), "a pin that is an output already may be set again, and either pin may always become an input");

    fakeBoardReset();
    M1Shield.setCR1Mode(true);
    CHECK(board.mode[CR1] == OUTPUT && log.lines.empty(), "after a reset both are inputs, and either may become an output");
    M1Shield.setCR1Mode(false);
    log.mute();
}

// The lines of a change of screens name the function that made it, and a
// screen without a title as "Unknown"
static void testScreenSwitchLines()
{
    printf("the log lines of a change of screens\n");

    static KeptLines &log = *new KeptLines;
    startShield("A", 320, 240);
    M1Shield.setLogger(log);

    ProbeScreen *first = new ProbeScreen("First");
    M1Shield.setScreen(first);
    CHECK(log.lines == "1 M1Shield: setScreen(): opening screen 'First'\n", "a screen given to setScreen() is opened in a line of setScreen()");

    log.lines.clear();
    ProbeScreen *second = new ProbeScreen("Second");
    second->opens = false;
    first->onAction = [second](ActionTaken) -> Screen * { return second; };
    press(FAKE_PIN_SELECT);
    CHECK(log.lines == "1 M1Shield: loop(): opening screen 'Second'\n"
                       "3 M1Shield: loop(): open() of screen 'Second' returned false; it stays the current screen, drawn as it is\n",
          "one that actionTaken() returns is opened, and refused, in lines of loop(), which makes the switch");

    log.lines.clear();
    M1Shield.setScreen(new BlankScreen());
    CHECK(log.lines == "1 M1Shield: setScreen(): opening screen 'Unknown'\n", "a screen without a title is 'Unknown', as in its own lines");

    ProbeScreen *asking = new ProbeScreen("Asking");
    M1Shield.setScreen(asking);
    asking->onAction = [](ActionTaken) -> Screen *
    {
        M1Shield.setScreen(new ProbeScreen("Overtaken"));
        return new ProbeScreen("Returned");
    };
    log.lines.clear();
    press(FAKE_PIN_SELECT);
    CHECK(log.lines == "1 M1Shield: setScreen(): screen 'Overtaken' is deleted unopened; 'Returned' was asked for after it\n"
                       "1 M1Shield: loop(): opening screen 'Returned'\n",
          "a screen that a later request overtakes is named in a line before the one that takes over is opened");
    M1Shield.setScreen(new BlankScreen());
    takeEvents();
    log.mute();
}

// A push that fails inside a render pass is logged once in the life of the
// sketch; outside a pass each failure is, with the target that failed. No
// display at all is logged once, as getGFX() logs it: this test is the first
// to call either without a display while a logger is set.
static void testFailedPushLines()
{
    printf("a push that fails\n");

    static KeptLines &log = *new KeptLines;
    FakeDisplay &panel = startShield("A", 320, 240);
    M1Shield.setLogger(log);
    panel.displays = false;

    M1Shield.renderAll([] { M1Shield.display(); });
    CHECK(log.errors() == "3 M1Shield: display(): cannot update render target 'A' in a render pass; further failures in a render pass are not logged\n",
          "a push that fails inside renderAll() logs one error that names the target");
    log.lines.clear();
    M1Shield.renderAll([] { M1Shield.display(); });
    M1Shield.renderAll([] { M1Shield.display(); });
    CHECK(log.errors().empty(), "and the ones after it log nothing, so that a logger that draws cannot fill the log");
    CHECK(!M1Shield.display() && log.errors() == "3 M1Shield: display(): cannot update render target 'A'\n", "outside a pass each failure is logged, with the name of the target");
    panel.displays = true;
    log.lines.clear();

    FakeDisplay second("B", 128, 64, true);
    DisplayRenderTarget target(second);
    M1Shield.getRenderManager().addRenderTarget(&target);
    second.displays = false;
    takeCalls();
    CHECK(!M1Shield.display() && log.errors() == "3 M1Shield: display(): cannot update render target 'B'\n", "with two targets the line names the one that failed");
    checkText(takeCalls(), "A display\nB display\n", "and both targets were pushed");
    panel.displays = false;
    log.lines.clear();
    CHECK(!M1Shield.display() && log.errors() == "3 M1Shield: display(): cannot update render target 'A'\n", "when both fail it names the first");
    checkText(takeCalls(), "A display\nB display\n", "and still pushes the second");
    M1Shield.getRenderManager().removeRenderTarget(&target);
    panel.displays = true;
    log.lines.clear();

    panel.creates = false;
    M1Shield.begin(panel);
    log.lines.clear();
    const bool refused = !M1Shield.display() && !M1Shield.display() && !M1Shield.display();
    CHECK(refused && log.errors() == "3 M1Shield: display(): no display; a stand-in that draws nothing is used until begin(provider) has succeeded\n",
          "without a render target display() returns false and logs one error for three calls");
    log.lines.clear();
    M1Shield.getGFX();
    CHECK(log.errors().empty(), "which is the one error of a missing display: getGFX() logs none after it");
    panel.creates = true;
    M1Shield.begin(panel);
    log.mute();
}

// The panel of begin(provider) taken out of the registry: the display
// accessors answer for it, and display() pushes it as they draw on it
static void testPushOutOfRegistry()
{
    printf("a push of the panel taken out of the registry\n");

    static KeptLines &log = *new KeptLines;
    FakeDisplay &panel = startShield("A", 320, 240);
    M1Shield.setLogger(log);
    M1Shield.getRenderManager().clearRenderTargets();
    log.lines.clear();
    takeCalls();
    CHECK(M1Shield.isDisplayInitialized() && M1Shield.getScreenWidth() == 320, "with the registry empty the accessors answer for the panel of begin(provider)");
    M1Shield.getGFX().fillRect(0, 0, 4, 4, 0xFFFF);
    CHECK(M1Shield.display(), "display() pushes that panel and returns true");
    const std::string calls = takeCalls();
    CHECK(calls.find("A fillRect 0 0 4 4 ") == 0 && countOf(calls, "A display\n") == 1, "the panel getGFX() drew on is pushed once");
    CHECK(log.errors().empty(), "and no error claims that there is no display");
    panel.displays = false;
    CHECK(!M1Shield.display(), "a push of it that fails returns false");
    panel.displays = true;

    M1Shield.begin(panel);
    log.mute();
}

// The end of the error lines of a begin(provider) that failed: the log of a
// display that does not come up is the one that is pasted, so it says which
// copy of the library wrote it
static std::string librarySuffix()
{
    return "; library " + std::to_string(M1_VERSION_MAJOR) + "." + std::to_string(M1_VERSION_MINOR) + "." + std::to_string(M1_VERSION_REVISION);
}

// A panel that begin(provider) or addDisplay() brings up is cleared to the
// background of the screens and pushed at once: until the first screen draws
// it would show what its memory holds, noise after power-up or the picture
// of the run before a reset. A panel that is not added is not touched.
static void testPanelStartsBlank()
{
    printf("a panel starts blank\n");

    FakeDisplay &panel = startShield("A", 320, 240);
    CHECK(M1Shield.begin(panel), "begin(provider) brings the panel up");
    checkText(takeCalls(), "A create 9 8 38\nA setTextWrap 0\nA fillScreen 0000\nA display\n", "and fills the whole panel in the background and pushes it");

    FakeDisplay small("B", 128, 64, true);
    DisplayRenderTarget second(small);
    CHECK(M1Shield.addDisplay(second, 5, 6, -1), "addDisplay() brings a second panel up");
    checkText(takeCalls(), "B create 5 6 -1\nB setTextWrap 0\nB fillScreen 0000\nB display\n", "and starts it blank as well, unlit on a 1-bit panel");
    M1Shield.getRenderManager().removeRenderTarget(&second);

    FakeDisplay broken("C", 128, 64, true);
    DisplayRenderTarget third(broken);
    broken.creates = false;
    takeCalls();
    CHECK(!M1Shield.addDisplay(third, 5, 6, -1), "a panel that cannot be created is not added");
    CHECK(takeCalls().find("fillScreen") == std::string::npos, "and nothing is filled or pushed");
    takeCalls();
}

// The line of a display that came up names the library version, so that a
// pasted log tells which copy of the library wrote it
static void testInitializedLine()
{
    printf("the line of a display that came up\n");

    static KeptLines &log = *new KeptLines;
    M1Shield.setLogger(log);
    startShield("A", 320, 240);
    const std::string version = std::to_string(M1_VERSION_MAJOR) + "." + std::to_string(M1_VERSION_MINOR) + "." + std::to_string(M1_VERSION_REVISION);
    CHECK(log.lines.find("1 M1Shield: begin(): display 'A' initialized (320x240), library " + version + "\n") != std::string::npos,
          "begin(provider) logs the name and size of the panel and the version of the library");
    log.mute();
}

// addDisplay() takes the pins of the Serial port and of the I2C bus only while they are switched off
static void testAddDisplayBusPins()
{
    printf("addDisplay() on the pins of Serial and I2C\n");

    static KeptLines &log = *new KeptLines;
    startShield("A", 320, 240);
    M1Shield.setLogger(log);
    RenderManager &targets = M1Shield.getRenderManager();
    FakeDisplay panel("B", 128, 64, true);
    DisplayRenderTarget second(panel);

    UCSR0B = 0;
    TWCR = 0;
    CHECK(M1Shield.addDisplay(second, 0, 1, -1) && targets.getRenderTargetCount() == 2 && log.errors().empty(), "pins 0 and 1 take a panel while the Serial port is off");
    targets.removeRenderTarget(&second);
    CHECK(M1Shield.addDisplay(second, 20, 21, -1) && targets.getRenderTargetCount() == 2 && log.errors().empty(), "and pins 20 and 21 while the I2C bus is off");
    targets.removeRenderTarget(&second);
    takeCalls();

    UCSR0B = (1 << TXEN0);
    CHECK(!M1Shield.addDisplay(second, 0, 6, -1) && targets.getRenderTargetCount() == 1 && takeCalls().empty(), "pin 0 is refused while the Serial port transmits, before the panel is touched");
    CHECK(log.errors() == "3 M1Shield: addDisplay(): display 'B' not added; pin 0 is used by the Serial port\n", "with one error that names the pin and the port");
    log.lines.clear();
    UCSR0B = (1 << RXEN0);
    CHECK(!M1Shield.addDisplay(second, 5, 1, -1) && targets.getRenderTargetCount() == 1, "pin 1 is refused while it receives");
    CHECK(log.errors() == "3 M1Shield: addDisplay(): display 'B' not added; pin 1 is used by the Serial port\n", "as data/command pin as well");
    log.lines.clear();
    UCSR0B = 0;

    TWCR = (1 << TWEN);
    CHECK(!M1Shield.addDisplay(second, 20, 6, -1) && targets.getRenderTargetCount() == 1, "pin 20 is refused while the I2C bus is on");
    CHECK(log.errors() == "3 M1Shield: addDisplay(): display 'B' not added; pin 20 is on the I2C bus\n", "with one error that names it");
    log.lines.clear();
    CHECK(!M1Shield.addDisplay(second, -1, -1, 21) && targets.getRenderTargetCount() == 1, "and pin 21 as the reset pin");
    CHECK(log.errors() == "3 M1Shield: addDisplay(): display 'B' not added; pin 21 is on the I2C bus\n", "with its error");
    log.lines.clear();
    CHECK(M1Shield.addDisplay(second, 5, 6, -1) && targets.getRenderTargetCount() == 2 && log.errors().empty(), "pins that neither uses are taken as before");
    targets.removeRenderTarget(&second);

    TWCR = 0;
    log.mute();
}

// addDisplay() takes a pin once in a call, and -1 for any number of lines
static void testAddDisplayPinTwice()
{
    printf("addDisplay() with a pin given twice\n");

    static KeptLines &log = *new KeptLines;
    startShield("A", 320, 240);
    M1Shield.setLogger(log);
    RenderManager &targets = M1Shield.getRenderManager();
    FakeDisplay panel("B", 128, 64, true);
    DisplayRenderTarget second(panel);
    takeCalls();

    CHECK(!M1Shield.addDisplay(second, 5, 5, -1) && targets.getRenderTargetCount() == 1 && takeCalls().empty(), "chip select and data/command on one pin are refused, before the panel is touched");
    CHECK(log.errors() == "3 M1Shield: addDisplay(): display 'B' not added; pin 5 is given twice\n", "with one error that names the pin");
    log.lines.clear();
    CHECK(!M1Shield.addDisplay(second, 5, 6, 5) && targets.getRenderTargetCount() == 1 && takeCalls().empty(), "so is a reset pin that is the chip select");
    CHECK(log.errors() == "3 M1Shield: addDisplay(): display 'B' not added; pin 5 is given twice\n", "with its error");
    log.lines.clear();
    CHECK(!M1Shield.addDisplay(second, 5, 6, 6) && targets.getRenderTargetCount() == 1 && takeCalls().empty(), "and one that is the data/command pin");
    CHECK(log.errors() == "3 M1Shield: addDisplay(): display 'B' not added; pin 6 is given twice\n", "with its error");
    log.lines.clear();

    CHECK(M1Shield.addDisplay(second, -1, -1, 7) && targets.getRenderTargetCount() == 2 && log.errors().empty(), "-1 for chip select and data/command is no pin given twice");
    targets.removeRenderTarget(&second);
    CHECK(M1Shield.addDisplay(second, -1, -1, -1) && targets.getRenderTargetCount() == 2 && log.errors().empty(), "nor is -1 for all three");
    targets.removeRenderTarget(&second);
    log.mute();
}

// A provider owns the one driver it draws through: addDisplay() and
// begin(provider) refuse one that another render target draws through
// already, before the panel is touched, and begin(provider) takes the
// provider of the panel it replaces
static void testProviderShared()
{
    printf("a provider that backs a display already\n");

    static KeptLines &log = *new KeptLines;
    FakeDisplay &panel = startShield("A", 320, 240);
    M1Shield.setLogger(log);
    RenderManager &targets = M1Shield.getRenderManager();
    DisplayRenderTarget second(panel);
    log.lines.clear();
    takeCalls();
    CHECK(!M1Shield.addDisplay(second, 5, 6, -1) && targets.getRenderTargetCount() == 1 && takeCalls().empty(),
          "addDisplay() of a target on the provider of begin(provider) is refused before the panel is touched: no second create");
    checkText(log.errors(), "3 M1Shield: addDisplay(): display 'A' not added; its provider draws another render target already; give each panel a provider of its own\n",
              "with one error that says why, which names no version: begin(provider) has");
    log.lines.clear();

    CHECK(M1Shield.begin(panel) && targets.getRenderTargetCount() == 1 && log.errors().empty(), "begin(provider) again with the provider of the panel it replaces is taken");

    FakeDisplay other("B", 128, 64, true);
    DisplayRenderTarget added(other);
    CHECK(M1Shield.addDisplay(added, 5, 6, -1) && targets.getRenderTargetCount() == 2, "a target on a provider of its own is added");
    takeCalls();
    log.lines.clear();
    CHECK(!M1Shield.begin(other) && targets.getRenderTargetCount() == 1 && takeCalls().find("B create") == std::string::npos,
          "begin(provider) of the provider an added target draws through is refused, and that panel is not created again");
    checkText(log.errors(), "3 M1Shield: begin(): display 'B' not added; its provider draws another render target already; give each panel a provider of its own" + librarySuffix() + "\n",
              "with the same error, which names the version of the library, as every error of begin(provider) does");

    targets.removeRenderTarget(&second);
    targets.removeRenderTarget(&added);
    M1Shield.begin(panel);
    log.mute();
}

// A shield that goes away deletes the screen that was asked for last, also
// one that its current screen asks for while it closes
static void testShieldDeletesScreens()
{
    printf("a shield that goes away\n");

    M1ShieldClass *shield = new M1ShieldClass();
    ProbeScreen *first = new ProbeScreen("First");
    first->onClose = [shield]
    { shield->setScreen(new ProbeScreen("Asked")); };
    shield->setScreen(first);
    takeEvents();

    delete shield;
    checkText(takeEvents(), "First close; First deleted; Asked deleted", "it closes and deletes its screen, and deletes the one the screen asked for as it closed, unopened");
    takeCalls();
}

// The driver of a color TFT, as the providers of the library allocate one
class FakeDriver : public Adafruit_GFX
{
public:
    FakeDriver() : Adafruit_GFX(160, 128, "T") {}
    void drawPixel(int16_t, int16_t, uint16_t) override {}
};

// A color TFT provider on the base of the library's, whose create() can fail
class FakeTFT : public DisplayProviderTFT<FakeDriver>
{
public:
    bool creates = true;

    bool create(int8_t, int8_t, int8_t) override { return _reset(creates ? new (std::nothrow) FakeDriver() : nullptr); }
    const char *getName() const override { return "Fake TFT"; }
    uint16_t getScreenWidth() const override { return 160; }
    uint16_t getScreenHeight() const override { return 128; }
};

// A provider without a driver hands out a surface that draws nothing
static void testMissingDriver()
{
    printf("a provider without a driver\n");

    FakeTFT tft;
    Adafruit_GFX *before = &tft.getGFX();
    CHECK(before != nullptr && before->width() == 0 && before->height() == 0, "before create() it hands out a surface of 0 by 0 pixels, not the driver it does not have");

    CHECK(tft.create(-1, -1, -1) && tft.getGFX().width() == 160, "after a create() that succeeds it hands out the driver");
    tft.creates = false;
    CHECK(!tft.create(-1, -1, -1), "a create() that fails leaves it without a driver");
    Adafruit_GFX *after = &tft.getGFX();
    CHECK(after != nullptr && after->width() == 0 && after == before, "and it hands out the same surface of 0 by 0 pixels again");

    // A target whose panel could not be created, registered all the same
    startShield("A", 320, 240);
    DisplayRenderTarget target(tft);
    M1Shield.getRenderManager().addRenderTarget(&target);
    takeCalls();
    M1Shield.renderAll([]
                       { M1Shield.getGFX().fillScreen(0x07E0); });
    const std::string calls = takeCalls();
    CHECK(calls.find("A fillScreen 07E0") != std::string::npos, "a render pass draws on the panel that works and on nothing behind the one that has no driver");
    M1Shield.getRenderManager().removeRenderTarget(&target);
}

// A console takes no buffer that is not there, and a logger screen no null
// format; a String that could not be allocated is an empty message
static void testNullTextsOnScreens()
{
    printf("a null buffer, a null format and an invalid String on the screens\n");
    const char *noFormat = nullptr;

    startShield("A", 320, 240);
    ConsoleScreen *console = new ConsoleScreen();
    M1Shield.setScreen(console);
    takeCalls();
    CHECK(console->write(static_cast<const uint8_t *>(nullptr), 5) == 0 && takeCalls().empty(), "write() of a console takes nothing from a buffer that is not there, and draws nothing");

    LoggerScreen *logger = new LoggerScreen("Logger");
    logger->setLogBufferSize(8);
    M1Shield.setScreen(logger);
    const uint16_t kept = logger->getLogBufferCount();
    logger->info(noFormat, 0);
    logger->err(noFormat, 0);
    CHECK(logger->getLogBufferCount() == kept, "a logger screen logs nothing for a null format");
    ILogger *adapter = logger->asLogger();
    adapter->warn(noFormat, 0);
    CHECK(logger->getLogBufferCount() == kept, "nor does the logger it hands out");

    takeCalls();
    logger->info(String::invalid());
    adapter->debug(String::invalid());
    const std::string drawn = takeTexts();
    CHECK(logger->getLogBufferCount() == kept + 2 && drawn.find("null") == std::string::npos, "a String that could not be allocated is one line with an empty message, on the screen and through its logger");
    M1Shield.setScreen(new BlankScreen());
}

// Allocations by new (std::nothrow) that are to fail, the next ones made
static unsigned failingAllocations = 0;

// The forms of new (std::nothrow), which fail when a test asks for it. The
// others go to the throwing forms, so that every block is freed by the
// delete that matches the new that made it.
void *operator new(std::size_t size, const std::nothrow_t &) noexcept
{
    if (failingAllocations > 0)
    {
        failingAllocations--;
        return nullptr;
    }
    try
    {
        return ::operator new(size);
    }
    catch (const std::bad_alloc &)
    {
        return nullptr;
    }
}

void *operator new[](std::size_t size, const std::nothrow_t &) noexcept
{
    if (failingAllocations > 0)
    {
        failingAllocations--;
        return nullptr;
    }
    try
    {
        return ::operator new[](size);
    }
    catch (const std::bad_alloc &)
    {
        return nullptr;
    }
}

// A content screen whose error state a test sets
class ErrorProbe : public ProbeScreen
{
public:
    explicit ErrorProbe(const char *probeName) : ProbeScreen(probeName) {}
    void showError(const __FlashStringHelper *message) { _setErrorState(message); }
    void showErrorText(const char *message) { _setErrorState(message); }
};

// The lines that an allocation that failed leads to are logged only while
// 800 bytes lie between the heap and the stack. A line about the failure is
// counted when it is not; one that only follows from it is not counted.
static void testAllocFailureLinesGuarded()
{
    printf("the lines of allocations that failed, short of stack\n");

    static KeptLines &log = *new KeptLines;
    FakeDisplay &panel = startShield("A", 320, 240);
    M1Shield.setLogger(log);
    const std::string skipped = "3 utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: ";

    LoggerScreen *logger = new LoggerScreen();
    const std::string bufferLine = "3 LoggerScreen[Logger]: setLogBufferSize(): cannot allocate a buffer of size 10; no line is kept\n";
    fakeHeapStackGap() = 799;
    failingAllocations = 1;
    logger->setLogBufferSize(10);
    CHECK(logger->getLogBufferSize() == 0 && log.lines.empty(), "a log buffer that finds no memory below 800 bytes of stack is off, and its line is not logged");
    fakeHeapStackGap() = 800;
    failingAllocations = 1;
    logger->setLogBufferSize(10);
    checkText(log.lines, skipped + "1\n" + bufferLine, "at 800 bytes it is logged, behind the count of the line that was not");
    log.lines.clear();
    failingAllocations = 1;
    logger->setLogBufferSize(1);
    checkText(log.lines, "3 LoggerScreen[Logger]: setLogBufferSize(): cannot allocate a buffer of size 1; no line is kept\n", "a buffer of one entry reads right as well");
    log.lines.clear();
    failingAllocations = 1;
    CHECK(logger->asLogger() == nullptr, "asLogger() returns nullptr when its adapter finds no memory");
    checkText(log.lines, "3 LoggerScreen[Logger]: asLogger(): cannot allocate the adapter; it returns nullptr\n", "and its line says so, as the caller has to test for it");
    delete logger;
    log.lines.clear();

    const std::string targetLine = "3 M1Shield: begin(): display 'A' not added; cannot allocate the render target" + librarySuffix() + "\n";
    fakeHeapStackGap() = 799;
    failingAllocations = 1;
    CHECK(!M1Shield.begin(panel) && log.errors().empty(), "a render target that finds no memory below 800 bytes of stack is not added, and its line is not logged");
    fakeHeapStackGap() = 800;
    failingAllocations = 1;
    CHECK(!M1Shield.begin(panel), "nor at 800 bytes");
    checkText(log.errors(), skipped + "1\n" + targetLine, "where it is logged, behind the count of the line that was not");
    failingAllocations = 0;
    M1Shield.begin(panel);
    log.lines.clear();

    // A panel that cannot be created may have found no memory for its
    // driver or its framebuffer
    const std::string panelLine = "3 M1Shield: begin(): display 'A' not added; cannot create the panel" + librarySuffix() + "\n";
    panel.creates = false;
    fakeHeapStackGap() = 799;
    CHECK(!M1Shield.begin(panel) && log.errors().empty(), "below 800 bytes of stack a panel that cannot be created is not added, and its line is not logged");
    fakeHeapStackGap() = 800;
    CHECK(!M1Shield.begin(panel), "nor at 800 bytes");
    checkText(log.errors(), skipped + "1\n" + panelLine, "where it is logged, behind the count of the line that was not");
    panel.creates = true;
    M1Shield.begin(panel);
    log.lines.clear();
    FakeDisplay small("B", 128, 64, true);
    DisplayRenderTarget second(small);
    small.creates = false;
    fakeHeapStackGap() = 799;
    CHECK(!M1Shield.addDisplay(second, 5, 6, -1) && log.errors().empty(), "addDisplay() of a panel that cannot be created logs nothing below 800 bytes either");
    fakeHeapStackGap() = 800;
    M1Shield.addDisplay(second, 5, 6, -1);
    checkText(log.errors(), skipped + "1\n3 M1Shield: addDisplay(): display 'B' not added; cannot create the panel\n", "and at 800 bytes its line follows the count");
    log.lines.clear();
    small.creates = true;
    fakeHeapStackGap() = 799;
    CHECK(M1Shield.addDisplay(second, 5, 6, -1) && !M1Shield.addDisplay(second, 5, 6, -1), "a panel that is created is added, and the same target is refused a second time");
    checkText(log.errors(), "3 M1Shield: addDisplay(): display 'B' not added; it is registered already\n", "a reason that is not about memory is logged below 800 bytes as well, and not counted");
    M1Shield.getRenderManager().removeRenderTarget(&second);
    log.lines.clear();

    // nullptr is what new (std::nothrow) gives a sketch without the memory
    // for its screen
    Screen *current = M1Shield.getScreen();
    fakeHeapStackGap() = 799;
    CHECK(!M1Shield.setScreen(nullptr) && M1Shield.getScreen() == current && log.lines.empty(), "below 800 bytes of stack setScreen(nullptr) is refused, the current screen stays and nothing is logged");
    fakeHeapStackGap() = 800;
    CHECK(!M1Shield.setScreen(nullptr) && M1Shield.getScreen() == current, "at 800 bytes it is refused as well");
    checkText(log.lines, skipped + "1\n3 M1Shield: setScreen(): screen is null; the current screen stays\n", "and logged, behind the count of the line that was not");
    log.lines.clear();

    FileBrowser *browser = new FileBrowser("/GAMES", "", true);
    browser->setLogger(log);
    const String broken[] = {String("bas"), String::invalid()};
    fakeHeapStackGap() = 799;
    browser->addTextExtension(String::invalid());
    browser->setTextExtensions(broken, 2);
    CHECK(log.lines.empty(), "below 800 bytes of stack a text extension whose copy failed, and the entries setTextExtensions() could not store, are not logged");
    browser->clearTextExtensions();
    for (unsigned int i = 0; i < 255; i++)
    {
        browser->addTextExtension(String(i));
    }
    browser->addTextExtension("bas");
    checkText(log.lines, "3 FileBrowser[File Browser]: addTextExtension(): 'bas' cannot be stored; not added\n", "a 256th extension, which no allocation refused, is refused with an error all the same, and not counted");
    log.lines.clear();
    browser->clearTextExtensions();
    fakeHeapStackGap() = 800;
    browser->addTextExtension(String::invalid());
    checkText(log.lines, skipped + "2\n3 FileBrowser[File Browser]: addTextExtension(): '' cannot be stored; not added\n", "at 800 bytes the error is logged, behind the count of the two that were not");
    delete browser;
    log.lines.clear();

    ErrorProbe *probe = new ErrorProbe("E");
    probe->setLogger(log);
    const std::string noMemoryLine = "2 ContentScreen[E]: _setErrorState(): 'Out of memory' is shown in place of the content\n";
    fakeHeapStackGap() = 799;
    probe->showError(uiText(UI_TEXT_NO_MEMORY));
    CHECK(log.lines.empty(), "below 800 bytes of stack an error state that says 'Out of memory' is not logged");
    probe->showError(uiText(UI_TEXT_NO_CARD));
    checkText(log.lines, "2 ContentScreen[E]: _setErrorState(): 'No SD card' is shown in place of the content\n", "one for another reason is");
    log.lines.clear();
    probe->showErrorText("Disk error");
    checkText(log.lines, "2 ContentScreen[E]: _setErrorState(): 'Disk error' is shown in place of the content\n", "and so is a copy of a text in RAM, in the same words");
    log.lines.clear();
    fakeHeapStackGap() = 800;
    probe->showError(uiText(UI_TEXT_NO_MEMORY));
    checkText(log.lines, noMemoryLine, "at 800 bytes 'Out of memory' is logged");
    LoggerScreen *next = new LoggerScreen();
    failingAllocations = 1;
    next->setLogBufferSize(10);
    checkText(log.lines, noMemoryLine + bufferLine, "and the next line about an allocation has no count in front: the one that was skipped below 800 bytes only followed from a failed allocation and is not counted");
    delete next;
    delete probe;
    takeEvents();
    log.lines.clear();

    // A notification that says "Out of memory" follows a failed allocation
    const std::string noMemoryNote = "1 ContentScreen[N]: notify(): 'Out of memory' for 3000 ms\n";
    ErrorProbe *noter = new ErrorProbe("N");
    noter->setLogger(log);
    fakeHeapStackGap() = 799;
    noter->notifyF(uiText(UI_TEXT_NO_MEMORY));
    CHECK(noter->isNotificationActive() && log.lines.empty(), "below 800 bytes of stack a notification that says 'Out of memory' is shown and not logged");
    noter->notifyF(uiText(UI_TEXT_NO_CARD));
    checkText(log.lines, "1 ContentScreen[N]: notify(): 'No SD card' for 3000 ms\n", "one with another text is logged");
    log.lines.clear();
    noter->notify("Out of memory");
    checkText(log.lines, noMemoryNote, "and so is the same text in RAM, which no failed allocation of the library shows");
    log.lines.clear();
    fakeHeapStackGap() = 800;
    noter->notifyF(uiText(UI_TEXT_NO_MEMORY));
    checkText(log.lines, noMemoryNote, "at 800 bytes it is logged, with no count in front: it is not counted when it is skipped");
    delete noter;
    log.lines.clear();

    // A browser that cannot allocate the viewer of a file, nor its way back
    loadCard();
    FileBrowser *files = new FileBrowser("/GAMES", "ZORK.TXT", false);
    files->setLogger(log);
    M1Shield.setScreen(files);
    settle();
    log.lines.clear();
    fakeHeapStackGap() = 799;
    failingAllocations = 2;
    press(FAKE_PIN_SELECT);
    CHECK(failingAllocations == 0 && M1Shield.getScreen() == files && files->isNotificationActive(), "below 800 bytes of stack a browser whose viewer finds no memory stays, and notifies");
    CHECK(log.errors().empty() && log.lines.find("notify()") == std::string::npos, "it logs neither the failed allocation nor the notification");
    log.lines.clear();
    fakeHeapStackGap() = 800;
    files->dismissNotification();
    failingAllocations = 2;
    press(FAKE_PIN_SELECT);
    CHECK(failingAllocations == 0 && M1Shield.getScreen() == files, "at 800 bytes the browser stays as well");
    checkText(log.errors(), skipped + "1\n3 FileBrowser[File Browser]: _getSelectedMenuItemScreen(): cannot allocate the viewer or its way back\n", "and logs the failed allocation behind the count");
    CHECK(log.lines.find("1 ContentScreen[File Browser]: notify(): 'Out of memory' for 3000 ms\n") != std::string::npos, "and the notification");
    M1Shield.setScreen(new BlankScreen());
    takeEvents();

    fakeHeapStackGap() = 8192;
    log.mute();
}

// The texts drawn since the calls were last taken, as one text: the display
// records each character of a log line as a text of its own
static std::string drawnText()
{
    std::string text;
    for (char c : takeTexts())
    {
        if (c != '|')
        {
            text += c;
        }
    }
    return text;
}

// A log line is kept only where its block ends 512 bytes or more below the
// stack, and the buffer is made only where the heap has room for it and 512
// bytes more. The line is judged by where its block landed, not by the room
// asked for before it: a full buffer that is short of that room still keeps
// its newest lines in the blocks its oldest ones leave.
static void testLogBufferHeadroom()
{
    printf("the log buffer leaves the stack its headroom\n");

    static KeptLines &log = *new KeptLines;
    startShield("A", 320, 240);
    M1Shield.setLogger(log);

    LoggerScreen *screen = new LoggerScreen("Log");
    screen->setTimestampEnabled(false);
    screen->setLogBufferSize(4);
    M1Shield.setScreen(screen);
    screen->info("Far from the stack");
    takeCalls();
    log.lines.clear();
    fakeHeapStackGap() = 511;
    screen->info("Near the stack");
    CHECK(screen->getLogBufferCount() == 1, "a line whose block would end within 512 bytes of the stack is not kept");
    CHECK(drawnText().find("Near the stack") != std::string::npos, "it is drawn all the same");
    CHECK(log.lines.empty(), "and nothing is logged about it: the logger of the screen may be the screen");
    fakeHeapStackGap() = 512;
    screen->info("Clear of the stack");
    CHECK(screen->getLogBufferCount() == 2, "at 512 bytes the line is kept");

    fakeHeapStackGap() = 8192;
    fakeHeapRoomLimit() = 512;
    screen->setLogBufferSize(4);
    CHECK(screen->getLogBufferSize() == 0, "a buffer that the heap has no room for, with 512 bytes beside it, stays off");
    checkText(log.lines, "3 LoggerScreen[Log]: setLogBufferSize(): cannot allocate a buffer of size 4; no line is kept\n", "and says so as a buffer without memory does");
    log.lines.clear();

    fakeHeapRoomLimit() = SIZE_MAX;
    screen->setLogBufferSize(2);
    fakeHeapRoomLimit() = 512;
    screen->info("Oldest line");
    screen->info("Middle line");
    screen->info("Newest line");
    takeCalls();
    screen->replayLogBuffer();
    const std::string replayed = drawnText();
    CHECK(screen->getLogBufferCount() == 2 && replayed.find("Middle line") != std::string::npos && replayed.find("Newest line") != std::string::npos && replayed.find("Oldest line") == std::string::npos,
          "a full buffer of 2 keeps its two newest lines where the heap has no room to spare: a line is not asked for room before its block is allocated");

    fakeHeapRoomLimit() = SIZE_MAX;
    screen->setLogBufferSize(4);
    screen->info("Kept again");
    CHECK(screen->getLogBufferSize() == 4 && screen->getLogBufferCount() == 1 && log.lines.empty(), "with room again the buffer is made and keeps its lines");

    M1Shield.setScreen(new BlankScreen());
    log.mute();
}

// attachLogger(): a logger screen made again takes over the adapter of the
// one that is gone, which keeps one detached adapter for that. The slot is
// free only until the first logger screen with an adapter is destroyed, so
// main() runs this test first.
static void testLoggerAdapterReuse()
{
    printf("a logger screen made again takes over the detached adapter\n");
    startShield("A", 320, 240);

    LoggerScreen *first = new LoggerScreen("One");
    M1Shield.setScreen(first);
    ILogger *log = first->asLogger();
    log->setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    M1Shield.setScreen(new BlankScreen());
    takeCalls();
    log->warn("Lost");
    CHECK(log != nullptr && takeCalls().empty(), "the adapter of a screen that is gone draws nothing");

    bool attached = true, same = true, reached = true, filtered = true;
    for (int cycle = 0; cycle < 3; cycle++)
    {
        LoggerScreen *screen = new LoggerScreen("Again");
        M1Shield.setScreen(screen);
        attached = attached && screen->attachLogger(log);
        failingAllocations = 1;
        same = same && screen->asLogger() == log;
        failingAllocations = 0;
        takeCalls();
        log->warn("Cycle %d", cycle);
        log->info("Below");
        const std::string drawn = drawnText();
        reached = reached && drawn.find("[WARN] Cycle " + std::to_string(cycle)) != std::string::npos;
        filtered = filtered && drawn.find("Below") == std::string::npos;
        M1Shield.setScreen(new BlankScreen());
    }
    CHECK(attached, "three times a new screen takes over the adapter of the one before, which is gone");
    CHECK(same, "asLogger() then returns that adapter, and allocates none: an allocation it tried would have failed");
    CHECK(reached, "the lines logged through the pointer kept reach the new screen");
    CHECK(filtered, "and the adapter keeps its minimum level: an info line below it is dropped");

    LoggerScreen *screen = new LoggerScreen("Again");
    M1Shield.setScreen(screen);
    static KeptLines &refusals = *new KeptLines; // The screens keep a reference to it
    screen->setLogger(refusals);
    KeptLines other;
    CHECK(!screen->attachLogger(nullptr) && refusals.lines.empty(), "nullptr is refused without a line: it is what an asLogger() without memory gives, which was logged");
    CHECK(!screen->attachLogger(&other), "a logger of another kind is refused");
    checkText(refusals.lines, "3 LoggerScreen[Again]: attachLogger(): that is not the adapter that waits; call it once setScreen() has deleted its screen\n",
              "with one error that says what it takes");
    refusals.lines.clear();
    CHECK(screen->attachLogger(log) && screen->attachLogger(log) && refusals.lines.empty(), "the detached adapter is taken, and taken again as the adapter this screen has, without a line");

    LoggerScreen *keeper = new LoggerScreen("Own");
    keeper->setLogger(refusals);
    ILogger *own = keeper->asLogger();
    CHECK(own != nullptr && own != log && !keeper->attachLogger(log) && keeper->asLogger() == own, "a screen with an adapter of its own refuses another, and keeps its own");
    checkText(refusals.lines, "3 LoggerScreen[Own]: attachLogger(): this screen has its own adapter; call it before asLogger()\n",
              "with one error that says why");
    refusals.lines.clear();
    CHECK(keeper->attachLogger(own), "and takes its own as the one it has");

    M1Shield.setScreen(new BlankScreen()); // The adapter kept is detached and parked again
    delete keeper;                         // The slot is taken: this adapter is not parked
    LoggerScreen *last = new LoggerScreen("Last");
    M1Shield.setScreen(last);
    last->setLogger(refusals);
    CHECK(!last->attachLogger(own), "an adapter detached while another one waits in the slot cannot be taken over");
    checkText(refusals.lines, "3 LoggerScreen[Last]: attachLogger(): that is not the adapter that waits; call it once setScreen() has deleted its screen\n",
              "and the error says so");
    refusals.lines.clear();
    CHECK(last->attachLogger(log) && last->asLogger() == log, "the one in the slot can");
    refusals.mute();
    M1Shield.setScreen(new BlankScreen());
}

// The adapter of a logger screen formats a line only when the screen shows or
// keeps it, a format in flash as one in RAM
static void testAdapterFormatsKeptLines()
{
    printf("the adapter of a logger screen formats only the lines it shows or keeps\n");
    startShield("A", 320, 240);

    LoggerScreen *screen = new LoggerScreen("Open");
    screen->setTimestampEnabled(false);
    ILogger *adapter = screen->asLogger();
    M1Shield.setScreen(screen);
    takeCalls();
    adapter->info("A %d", 1);
    const std::string fromRam = drawnText();
    adapter->infoF(F("A %d"), 1);
    const std::string fromFlash = drawnText();
    CHECK(fromRam.find("[INFO] A 1") != std::string::npos && fromFlash == fromRam, "on an open screen a format in RAM and the same format in flash draw the same line");
    screen->setLogBufferSize(4);
    adapter->warn("B %d", 2);
    adapter->warnF(F("B %d"), 2);
    CHECK(screen->getLogBufferCount() == 2, "and each is kept once in the buffer");

    LoggerScreen *closed = new LoggerScreen("Closed");
    ILogger *closedAdapter = closed->asLogger();
    closed->setLogBufferSize(4);
    unsigned before = flashFormatCount();
    closedAdapter->info("C %d", 3);
    closedAdapter->infoF(F("C %d"), 3);
    CHECK(closed->getLogBufferCount() == 2 && flashFormatCount() == before + 1, "a closed screen with a buffer keeps both, the line from flash formatted once");

    closed->setLogBufferSize(0);
    before = flashFormatCount();
    closedAdapter->infoF(F("D %d"), 4);
    closedAdapter->info("D %d", 4);
    CHECK(flashFormatCount() == before && closed->getLogBufferCount() == 0, "a closed screen without a buffer does not have a line from flash formatted, which it would lose");

    delete closed;
    before = flashFormatCount();
    closedAdapter->errF(F("E %d"), 5);
    closedAdapter->err("E %d", 5);
    CHECK(flashFormatCount() == before, "nor does the adapter of a screen that is gone");

    adapter->setMinimumLevel(ILogger::LOGGER_LEVEL_WARN);
    before = flashFormatCount();
    adapter->infoF(F("F %d"), 6);
    adapter->mute();
    adapter->errF(F("G %d"), 7);
    adapter->unmute();
    adapter->setMinimumLevel(ILogger::LOGGER_LEVEL_DEBUG);
    CHECK(flashFormatCount() == before && screen->getLogBufferCount() == 2, "a line below the minimum level, or to a muted adapter, is not formatted either");

    M1Shield.setScreen(new BlankScreen());
}

// A content screen that draws the note of a screen without content, in the
// form of _drawContentMessage() a test picks: 'R' a text in RAM, 'F' the
// same text in flash, 'N' nullptr and '0' a null C string
class MessageProbe : public ProbeScreen
{
protected:
    void _drawContent() override
    {
        switch (form)
        {
        case 'R':
            _drawContentMessage("No items");
            break;
        case 'F':
            _drawContentMessage(F("No items"));
            break;
        case 'N':
            _drawContentMessage(nullptr);
            break;
        default:
            _drawContentMessage((const char *)nullptr);
            break;
        }
    }

    // Whether a call of _drawContentMessage() with a T compiles; P puts the
    // lookup off until the class is complete
    template <typename T, typename P = MessageProbe>
    static auto takes(int) -> decltype(std::declval<P &>()._drawContentMessage(std::declval<T>()), true) { return true; }
    template <typename T>
    static bool takes(...) { return false; }

public:
    char form;

    explicit MessageProbe(const char *probeName) : ProbeScreen(probeName), form('R') {}
    template <typename T>
    static bool drawsFrom() { return takes<T>(0); }
};

// The note in place of the content, from each form of _drawContentMessage()
static void testContentMessageForms()
{
    printf("the note of a screen without content, from RAM, from flash or nullptr\n");

    CHECK(MessageProbe::drawsFrom<const __FlashStringHelper *>(), "_drawContentMessage() takes a text in flash");
    CHECK(MessageProbe::drawsFrom<std::nullptr_t>() && MessageProbe::drawsFrom<const char(&)[9]>(), "a call with nullptr and one with a string literal compile beside it");

    startShield("A", 320, 240);
    MessageProbe *probe = new MessageProbe("Probe");
    M1Shield.setScreen(probe);
    takeCalls();
    probe->refresh();
    const std::string fromRam = takeCalls();
    probe->form = 'F';
    probe->refresh();
    const std::string fromFlash = takeCalls();
    CHECK(fromRam.find(" print \"No items\"") != std::string::npos && fromFlash == fromRam, "a text in flash draws what the same text from RAM draws, given as a literal");

    probe->form = '0';
    probe->refresh();
    const std::string fromNull = takeCalls();
    probe->form = 'N';
    probe->refresh();
    const std::string fromNullptr = takeCalls();
    CHECK(fromNull.find(" print \"No items\"") == std::string::npos && fromNull.find(" fillRect ") != std::string::npos && fromNullptr == fromNull,
          "nullptr clears the area and draws no text there, as a null C string does");
    takeEvents();
}

// A browser whose list of text extensions found no memory as it was made
static void testExtensionsWithoutMemory()
{
    printf("a file browser whose text extensions found no memory\n");

    startShield("A", 320, 240);
    failingAllocations = 1;
    FileBrowser *browser = new FileBrowser("/");
    failingAllocations = 1;
    const bool withoutMemory = browser->resetTextExtensions();
    failingAllocations = 0;
    CHECK(!withoutMemory, "resetTextExtensions() returns false while the list finds no memory");
    CHECK(browser->resetTextExtensions(), "and true once it has the memory");
    delete browser;
}

// Whether a screen S can hand its footer back to its hints
template <typename S>
static auto restoresHints(int) -> decltype(std::declval<S &>().restoreFooterHints(), true) { return true; }
template <typename S>
static bool restoresHints(...) { return false; }

// A footer whose labels the sketch set or cleared, handed back to the hints
static void testRestoreFooterHints()
{
    printf("a footer handed back to the hints of its screen\n");

    CHECK(restoresHints<ContentScreen>(0), "a content screen can hand its footer back to its hints");

    static const char *const ITEMS[] = {"Zero", "One", "Two"};
    static const char *const LABELS[] = {"Fast", "Slow"};
    startShield("A", 320, 240);
    MenuProbe *menu = new MenuProbe("Menu");
    menu->setMenuItems(ITEMS, 3);
    M1Shield.setScreen(menu);
    const std::string menuHints = hints(menu);
    menu->setButtonItems(LABELS, 2);
    checkText(hints(menu), "Fast|Slow", "a menu shows the labels the sketch set in place of its hints");
    takeCalls();
    menu->restoreFooterHints();
    CHECK(menuHints == "[^v] Move|[S] Select" && takeTextsOf(FOOTER_TOP, 240) == menuHints, "after restoreFooterHints() it draws its hints again at once");
    checkText(hints(menu), menuHints, "and keeps them");
    menu->clearButtonItems();
    checkText(hints(menu), "", "a footer the sketch cleared shows no hint");
    menu->restoreFooterHints();
    checkText(hints(menu), menuHints, "and shows the hints again after restoreFooterHints()");

    ButtonProbe *buttons = new ButtonProbe("Buttons");
    buttons->setButtonItems(ITEMS, 3);
    M1Shield.setScreen(buttons);
    takeCalls();
    buttons->clearButtonItems();
    const std::string cleared = takeCalls();
    buttons->setButtonItems(ITEMS, 3);
    takeCalls();
    buttons->restoreFooterHints();
    CHECK(takeCalls() == cleared && hints(buttons).empty(), "a button screen, which has no hints, empties its bar, as clearButtonItems() does");
    M1Shield.setScreen(new BlankScreen());
}

// With --trace the draw-call trace of test_screens_trace.cpp, in place of the checks
int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--trace") == 0)
    {
        return traceScreens();
    }

    testLoggerAdapterReuse(); // First, while no logger screen has left its adapter in the slot
    testDrawLog();
    testBoard();
    testCardReads();
    testShield();
    testLEDColors();
    testRelayPins();
    testAddDisplayBusPins();
    testAddDisplayPinTwice();
    testProviderShared();
    testShieldDeletesScreens();
    testMissingDriver();
    testNullTextsOnScreens();
    testAdapterFormatsKeptLines();
    testScreenSwitchLines();
    testFailedPushLines();
    testPushOutOfRegistry();
    testPanelStartsBlank();
    testInitializedLine();
    testAllocFailureLinesGuarded();
    testLogBufferHeadroom();
    testScreenFlow();
    testScreenLists();
    testScreenViewers();
    testContentMessageForms();
    testExtensionsWithoutMemory();
    testRestoreFooterHints();

    return checkSummary();
}
