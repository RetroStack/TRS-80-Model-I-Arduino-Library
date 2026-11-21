/*
 * test_input.cpp - Native tests for the input kernel behind M1Shield
 *
 * M1Shield reads pins and a clock and cannot run on the host. What the
 * readings amount to is decided in InputKernel, which takes them as plain
 * values. The tests play inputs into it pass by pass, as M1Shield.loop() does,
 * and pin what a screen is sent and when.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "InputKernel.h"
#include "check.h"
#include <cstdio>
#include <string>

static const char *const BUTTON_NAMES[INPUT_BUTTON_COUNT] = {"JOY", "MENU", "SELECT", "LEFT", "RIGHT", "UP", "DOWN"};
static const char *const DIRECTION_NAMES[9] = {"center", "left", "right", "up", "down", "up-left", "up-right", "down-left", "down-right"};
static const uint8_t DIRECTION_READINGS[9][2] = {{127, 127}, {0, 127}, {255, 127}, {127, 0}, {127, 255}, {0, 0}, {255, 0}, {0, 255}, {255, 255}};
static const uint8_t MENU_BIT = 1u << INPUT_BUTTON_MENU, SELECT_BIT = 1u << INPUT_BUTTON_SELECT;

// A shield as the kernel sees it: what its inputs read, the time, and the
// state the kernel keeps. play() runs a script of words:
//   +MENU -MENU   press or let go of a button
//   >right >3,90  push the stick all the way in a direction, or to two readings
//   on off        switch the joystick on or off
//   drop          what is held now is to send nothing more, as when a screen opens
//   250           one pass per millisecond for 250 ms
//   3x100         three passes, 100 ms apart
// Every pass that reports something is written down as "<ms since the
// start>:<buttons pressed and direction sent, joined by +>".
struct Rig
{
    InputState state;
    uint16_t start, now;
    uint8_t down, x, y;
    bool joystick;
    std::string log;
    uint32_t dispatched; // Passes that told the screen
    uint32_t empty;      // Those among them with no button and no direction

    explicit Rig(uint16_t startAt = 1000) : state(), start(startAt), now(startAt), down(0), x(127), y(127), joystick(false), dispatched(0), empty(0) {}

    // One pass, then the clock moves on
    InputEvents pass(uint16_t thenMs = 1)
    {
        InputEvents events = inputPoll(state, down, joystick, x, y, now);
        std::string what;

        for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
        {
            if (events.pressed & (1u << button))
            {
                what += std::string(what.empty() ? "" : "+") + BUTTON_NAMES[button];
            }
        }
        if (events.direction != CENTER)
        {
            what += std::string(what.empty() ? "" : "+") + DIRECTION_NAMES[events.direction];
        }

        dispatched += events.dispatch ? 1 : 0;
        empty += (events.dispatch && what.empty()) ? 1 : 0;
        if (events.dispatch && !what.empty())
        {
            log += std::string(log.empty() ? "" : " ") + std::to_string((uint16_t)(now - start)) + ":" + what;
        }

        now = (uint16_t)(now + thenMs);
        return events;
    }

    void word(const std::string &text)
    {
        unsigned first = 0, second = 1;
        uint8_t button = 0, direction = 0;
        while (button < INPUT_BUTTON_COUNT && text.compare(1, std::string::npos, BUTTON_NAMES[button]) != 0)
        {
            button++;
        }
        while (direction < 9 && text.compare(1, std::string::npos, DIRECTION_NAMES[direction]) != 0)
        {
            direction++;
        }

        if (text == "on" || text == "off")
        {
            joystick = (text == "on");
        }
        else if (text == "drop")
        {
            inputDropHeld(state);
        }
        else if ((text[0] == '+' || text[0] == '-') && button < INPUT_BUTTON_COUNT)
        {
            down = (uint8_t)((text[0] == '+') ? (down | (1u << button)) : (down & ~(1u << button)));
        }
        else if (text[0] == '>' && (direction < 9 || sscanf(text.c_str(), ">%u,%u", &first, &second) == 2))
        {
            x = (direction < 9) ? DIRECTION_READINGS[direction][0] : (uint8_t)first;
            y = (direction < 9) ? DIRECTION_READINGS[direction][1] : (uint8_t)second;
        }
        else if (text[0] != '>' && sscanf(text.c_str(), "%ux%u", &first, &second) >= 1)
        {
            for (unsigned i = 0; i < first; i++)
            {
                pass((uint16_t)second);
            }
        }
        else
        {
            printf("  FAIL script word \"%s\" is not known\n", text.c_str());
            checkFailures()++;
        }
    }

    const std::string &play(const std::string &script)
    {
        for (size_t at = 0; at < script.size();)
        {
            size_t end = script.find(' ', at);
            end = (end == std::string::npos) ? script.size() : end;
            if (end > at)
            {
                word(script.substr(at, end - at));
            }
            at = end + 1;
        }
        return log;
    }
};

// Whether a script on a fresh shield reports what is expected; shows what it reported when not
static bool plays(const std::string &script, const std::string &expected, uint16_t startAt = 1000)
{
    Rig rig(startAt);
    if (rig.play(script) != expected)
    {
        printf("       got \"%s\"\n", rig.log.c_str());
    }
    return rig.log == expected;
}

static void testJoystickDirection()
{
    printf("direction of the stick\n");

    CHECK(CENTER == 0 && LEFT == 1 && RIGHT == 2 && UP == 3 && DOWN == 4 && UP_LEFT == 5 && UP_RIGHT == 6 && DOWN_LEFT == 7 && DOWN_RIGHT == 8, "the directions keep their numbers");

    CHECK(inputJoystickDirection(127, 127) == CENTER && inputJoystickDirection(128, 128) == CENTER, "a stick at rest is centered");
    CHECK(inputJoystickDirection(99, 127) == LEFT && inputJoystickDirection(100, 127) == CENTER && inputJoystickDirection(155, 127) == CENTER && inputJoystickDirection(156, 127) == RIGHT, "left begins below 100, right above 155");
    CHECK(inputJoystickDirection(127, 99) == UP && inputJoystickDirection(127, 100) == CENTER && inputJoystickDirection(127, 155) == CENTER && inputJoystickDirection(127, 156) == DOWN, "up begins below 100, down above 155");
    CHECK(inputJoystickDirection(99, 99) == UP_LEFT && inputJoystickDirection(156, 156) == DOWN_RIGHT, "a diagonal begins where both axes leave the center");

    // Every pair of readings, against the nine regions written as a table
    static const JoystickDirection REGION[3][3] = {{UP_LEFT, UP, UP_RIGHT}, {LEFT, CENTER, RIGHT}, {DOWN_LEFT, DOWN, DOWN_RIGHT}};
    uint32_t wrong = 0;
    for (uint16_t x = 0; x < 256; x++)
    {
        for (uint16_t y = 0; y < 256; y++)
        {
            uint8_t column = (uint8_t)((x < 100) ? 0 : ((x > 155) ? 2 : 1));
            uint8_t row = (uint8_t)((y < 100) ? 0 : ((y > 155) ? 2 : 1));
            wrong += (inputJoystickDirection((uint8_t)x, (uint8_t)y) != REGION[row][column]) ? 1 : 0;
        }
    }
    CHECK(wrong == 0, "all 65536 pairs of readings fall in their region");
}

static void testButtonPress()
{
    printf("a press is reported once\n");

    CHECK(INPUT_BUTTON_COUNT == 7, "there are seven buttons");
    CHECK(sizeof(InputState) <= 20, "their state and that of the stick take 19 bytes, which a host pads to 20");

    bool alone = true;
    bool once = true;
    for (uint8_t button = INPUT_BUTTON_MENU; button < INPUT_BUTTON_COUNT; button++)
    {
        Rig rig;
        rig.down = (uint8_t)(1u << button);
        InputEvents first = rig.pass();
        rig.play("2000");

        alone = alone && first.pressed == rig.down && first.direction == CENTER && first.dispatch && first.offsetX == 0 && first.offsetY == 0;
        once = once && rig.dispatched == 1;
    }
    CHECK(alone, "each button reports itself and nothing else on the pass that sees it go down");
    CHECK(once, "and nothing more while it is held for two seconds");

    Rig two;
    CHECK(two.play("+LEFT +SELECT 100") == "0:SELECT+LEFT" && two.dispatched == 1, "two buttons that go down together are reported in one pass");
    CHECK(plays("+MENU 10 +UP 100", "0:MENU 10:UP"), "a second button is reported while the first is still held");

    Rig stickButton;
    stickButton.play("+JOY 500");
    CHECK(stickButton.dispatched == 0, "the button of the stick is not polled while the joystick is not active");
    CHECK(stickButton.play("on 500") == "500:JOY" && stickButton.dispatched == 1, "still down when the joystick becomes active, it is reported then");
}

static void testPressWindow()
{
    printf("the 250 ms after a press\n");

    CHECK(plays("+MENU 1 -MENU 250 +MENU 1 -MENU 400", "0:MENU 251:MENU"), "a tap of 1 ms holds the button for 250 ms; once a pass has seen it up after that, a press is a new one");
    CHECK(plays("+MENU 1 -MENU 248 +MENU 600", "0:MENU"), "a press 249 ms after the first is taken for the same press, however long it is held");
    CHECK(plays("+MENU 100 -MENU 150 +MENU 600", "0:MENU"), "so is one at 250 ms, when no pass saw the button up after the window");
    CHECK(plays("+SELECT 1 -SELECT 1 +SELECT 1 -SELECT 1 +SELECT 1 -SELECT 1 +SELECT 1 -SELECT 1 +SELECT 600", "0:SELECT"), "contacts that bounce as the button goes down are one press");
    CHECK(plays("+DOWN 60 -DOWN 90 +DOWN 60 -DOWN 190 +DOWN 60 -DOWN 400", "0:DOWN 400:DOWN"), "a second tap 150 ms after the first is lost, a third at 400 ms is reported");
    CHECK(plays("+UP 100 -UP 1 +UP 1 -UP 1 +UP 1 -UP 1 +UP 1 -UP 600", "0:UP"), "contacts that bounce as the button comes up within the window are not a press");
    CHECK(plays("+MENU 10 -MENU +SELECT 10 -SELECT 240 +MENU +SELECT 100", "0:MENU 10:SELECT 260:MENU"), "every button has a window of its own");
}

// Eight taps of a button, a new one every `period` ms, each held for `held` ms
static std::string taps(unsigned period, unsigned held)
{
    std::string script;
    for (int i = 0; i < 8; i++)
    {
        script += "+LEFT " + std::to_string(held) + " -LEFT " + std::to_string(period - held) + " ";
    }
    return script;
}

static void testTapRhythm()
{
    printf("tap rhythms\n");

    const char *all = "0:LEFT 251:LEFT 502:LEFT 753:LEFT 1004:LEFT 1255:LEFT 1506:LEFT 1757:LEFT";
    CHECK(plays(taps(251, 60), all), "short taps 251 ms apart are all reported");
    CHECK(plays(taps(251, 125), all), "so are taps held for half of the 251 ms");
    CHECK(plays(taps(251, 200), all), "and taps let go for only 51 ms in between");
    CHECK(plays(taps(400, 300), "0:LEFT 400:LEFT 800:LEFT 1200:LEFT 1600:LEFT 2000:LEFT 2400:LEFT 2800:LEFT"), "slow taps held beyond the window are all reported");
    CHECK(plays(taps(200, 60), "0:LEFT 400:LEFT 800:LEFT 1200:LEFT"), "of taps 200 ms apart every second one is lost");
    CHECK(plays(taps(125, 60), "0:LEFT 375:LEFT 750:LEFT"), "of taps 125 ms apart only every third is reported");
}

static void testReleaseBounce()
{
    printf("contacts that bounce as a button comes up\n");

    // Held for a while, then the contacts open and close four times before they open for good
    bool once = true;
    for (unsigned held : {250u, 300u, 1000u, 5000u, 65636u})
    {
        once = once && plays("+SELECT " + std::to_string(held) + " -SELECT 1 +SELECT 1 -SELECT 2 +SELECT 1 -SELECT 5 +SELECT 2 -SELECT 9 +SELECT 1 -SELECT 600", "0:SELECT");
    }
    CHECK(once, "however long the button was held, the bounce is not a second press");

    CHECK(plays("+SELECT 300 -SELECT 39 +SELECT 100", "0:SELECT"), "a button that reads up for 39 ms after a hold and is down again is still the same press");
    CHECK(plays("+SELECT 300 -SELECT 40 +SELECT 100", "0:SELECT 340:SELECT"), "one that reads up for 40 ms has been let go, and its next press is a new one");
    CHECK(plays("+SELECT 300 -SELECT 20 +SELECT 1 -SELECT 39 +SELECT 100", "0:SELECT"), "each contact starts the 40 ms again");
    CHECK(plays("+SELECT 9x30 -SELECT 1x30 +SELECT 1x30", "0:SELECT") && plays("+SELECT 9x30 -SELECT 2x30 +SELECT 1x30", "0:SELECT 330:SELECT"),
          "with 30 ms between passes, it takes two passes in a row that find the button up to let it go");
}

static void testButtonStep()
{
    printf("one button on its own\n");

    InputState state = InputState();
    CHECK(!inputButtonStep(state, INPUT_BUTTON_MENU, false, 1000), "a button that is up is not a press");
    CHECK(inputButtonStep(state, INPUT_BUTTON_MENU, true, 1001), "the first reading that finds it down is");
    CHECK(!inputButtonStep(state, INPUT_BUTTON_MENU, true, 1002) && !inputButtonStep(state, INPUT_BUTTON_MENU, true, 1800), "later readings of the held button are not");
    CHECK(!inputButtonStep(state, INPUT_BUTTON_MENU, false, 1801), "nor is the reading that finds it up again");
    CHECK(!inputButtonStep(state, INPUT_BUTTON_MENU, true, 1802), "or one that finds it down a millisecond later");
    CHECK(!inputButtonStep(state, INPUT_BUTTON_MENU, false, 1842) && inputButtonStep(state, INPUT_BUTTON_MENU, true, 1843), "found up 40 ms after that, it is let go and its next reading down is a press again");

    // The single button and the pass over all of them work on the same state
    Rig shared;
    shared.play("+MENU +SELECT");
    CHECK(inputButtonStep(shared.state, INPUT_BUTTON_MENU, true, shared.now), "asked for on its own first, a press is reported there");
    CHECK(shared.play("100") == "0:SELECT", "and the pass reports only the button nobody asked for");

    Rig taken;
    taken.play("+UP 5");
    CHECK(!inputButtonStep(taken.state, INPUT_BUTTON_UP, true, taken.now), "a press the pass has reported is not reported again on its own");
}

static void testLongHold()
{
    printf("long holds and the 16-bit clock\n");

    // 65636 ms: 100 ms more than 16 bits of milliseconds hold
    Rig rig;
    CHECK(rig.play("+MENU 65636") == "0:MENU" && rig.dispatched == 1, "a button held for 65.6 s is one press");
    CHECK(rig.play("-MENU 60 +MENU 10") == "0:MENU 160:MENU", "and a press 60 ms after it was let go is a new one"); // 65696 ms, as 16 bits show it

    CHECK(plays("+MENU 1 -MENU 249 +MENU 100", "0:MENU", 65400) && plays("+MENU 1 -MENU 250 +MENU 100", "0:MENU 251:MENU", 65400), "the window is the same 250 ms when the clock wraps inside it");
    CHECK(plays("on >right 1000", "0:right 400:right 520:right 640:right 760:right 880:right", 65000), "a direction repeats on time when the clock wraps");
}

static void testSparsePasses()
{
    printf("passes that are far apart\n");

    CHECK(plays("+RIGHT 3x100 -RIGHT 1x100 +RIGHT 1x100", "0:RIGHT 400:RIGHT"), "a button seen up on one pass, 300 ms after its press, is pressed anew on the next");
    CHECK(plays("+UP 1x1000 -UP 1x1000 +UP 1x1000 -UP 1x1000 +UP 1x1000", "0:UP 2000:UP 4000:UP"), "with a second between passes, every pass that finds the button down again is a press");
    CHECK(plays("on >up 6x150", "0:up 450:up 600:up 750:up"), "a repeat goes out on the first pass at or after its time, and the next one counts from that pass");
}

static void testStickOffsets()
{
    printf("offsets of the stick\n");

    Rig rig;
    rig.play("on >0,255");
    InputEvents corner = rig.pass();
    CHECK(corner.offsetX == -127 && corner.offsetY == 127, "the offsets are the readings less 127, and 255 stops at +127");

    rig.play(">200,50");
    InputEvents inner = rig.pass();
    CHECK(inner.offsetX == 73 && inner.offsetY == -77, "a reading of 200 is +73, one of 50 is -77");

    rig.play(">center 300 >130,120 +MENU");
    InputEvents rest = rig.pass();
    CHECK(rest.pressed == MENU_BIT && rest.direction == CENTER && rest.offsetX == 3 && rest.offsetY == -7, "a button pressed while the stick rests off 127 inside the dead zone carries that offset");

    Rig off;
    off.play(">255,0 +SELECT");
    InputEvents inactive = off.pass();
    CHECK(inactive.pressed == SELECT_BIT && inactive.offsetX == 0 && inactive.offsetY == 0, "while the joystick is not active the offsets are 0 wherever the stick is");
}

static void testDirectionRepeat()
{
    printf("a held direction\n");

    bool timing = true;
    for (uint8_t direction = LEFT; direction <= DOWN_RIGHT; direction++)
    {
        const std::string name = DIRECTION_NAMES[direction];
        timing = timing && plays("on >" + name + " 1000 >center 1000",
                                 "0:" + name + " 400:" + name + " 520:" + name + " 640:" + name + " 760:" + name + " 880:" + name);
    }
    CHECK(timing, "each of the eight is sent at once, again after 400 ms and then every 120 ms, and stops at the center");

    CHECK(plays("on >right 450 >center 1 >right 450", "0:right 400:right 451:right 851:right"), "one pass at the center makes the direction a new one, with the long wait first");
    CHECK(plays("on >right 200 >up-right 600", "0:right 200:up-right 600:up-right 720:up-right"), "turning to another direction without the center sends that at once and waits 400 ms again");
    CHECK(plays("on >left 500 >right 100", "0:left 400:left 500:right"), "so does going from one side straight to the other");

    Rig idle;
    idle.play("on 3000");
    CHECK(idle.dispatched == 0, "a stick at the center sends nothing");
}

static void testOffCenterDispatch()
{
    printf("what the screen is told while the stick is off center\n");

    Rig rig;
    CHECK(rig.play("on >right 1000") == "0:right 400:right 520:right 640:right 760:right 880:right", "a stick held right for a second sends right six times");
    CHECK(rig.dispatched == 6 && rig.empty == 0, "and the screen is not called on the 994 passes in between");

    rig.pass(); // The repeat that is due at 1000 ms
    InputEvents between = rig.pass();
    CHECK(!between.dispatch && between.pressed == 0 && between.direction == CENTER, "a pass with no button and no direction is not for the screen");

    Rig resting;
    resting.play("on >98,127 5000");
    CHECK(resting.dispatched == 40 && resting.empty == 0, "a stick that rests just outside the dead zone for five seconds calls the screen 40 times, not 5000");

    Rig off;
    off.play(">right 1000");
    CHECK(off.dispatched == 0, "while the joystick is not active, a stick held right sends nothing");
}

static void testDroppedStick()
{
    printf("a stick that is held while a screen opens\n");

    CHECK(plays("on >right 450 drop 3000", "0:right 400:right"), "a held direction that was dropped does not repeat");
    CHECK(plays("on >right 100 drop 100 >up-right 500 >left 500 >down 500", "0:right"), "nor is another direction sent that the stick turns to without the center");
    CHECK(plays("on >right 100 drop 500 >center 1 >right 450", "0:right 601:right 1001:right"), "one pass at the center, and a direction is sent at once and repeats as ever");
    CHECK(plays("on >right 100 drop off 500 on 500", "0:right"), "switching the joystick off and on does not bring a dropped direction back");
    CHECK(plays("on drop 100 >right 450", "100:right 500:right"), "dropping with the stick at the center changes nothing");
    CHECK(plays("on +UP 100 >down 100 drop +MENU 500 -UP 300 +UP 100", "0:UP 100:down 200:MENU 1000:UP"), "buttons are not dropped: a held one stays one press and others are reported");
}

static void testButtonAndStick()
{
    printf("buttons and stick together\n");

    Rig rig;
    rig.play("on >left +MENU");
    InputEvents together = rig.pass();
    CHECK(together.pressed == MENU_BIT && together.direction == LEFT && together.offsetX == -127 && together.offsetY == 0, "a button and a direction that begin on the same pass are sent together");
    CHECK(rig.play("99 +JOY 100 +SELECT 300") == "0:MENU+left 100:JOY 200:SELECT 400:left", "buttons pressed while a direction is held neither send it again nor delay its repeat");

    CHECK(plays("on >down 400 +UP 100", "0:down 400:UP+down"), "a press on the pass of a repeat goes out with it");
}

static void testJoystickSwitchedOff()
{
    printf("the joystick switched off and on\n");

    Rig rig;
    rig.play("on >right 100 off 100");
    CHECK(rig.dispatched == 1, "nothing is sent while the joystick is off");
    CHECK(rig.play("on 300") == "0:right 400:right", "still held when it is switched on again 100 ms later, the direction repeats 400 ms after it was first sent");

    CHECK(plays("on >right 100 off 900 on 200", "0:right 1000:right 1120:right"), "switched on after the repeat was due, it repeats at once and goes on every 120 ms");
    CHECK(plays("on >right 100 off >center 100 >right 100 on 200", "0:right 400:right"), "a stick that went through the center while the joystick was off is not seen to have moved");
}

int main()
{
    testJoystickDirection();
    testButtonPress();
    testPressWindow();
    testTapRhythm();
    testReleaseBounce();
    testButtonStep();
    testLongHold();
    testSparsePasses();
    testStickOffsets();
    testDirectionRepeat();
    testOffCenterDispatch();
    testDroppedStick();
    testButtonAndStick();
    testJoystickSwitchedOff();

    return checkSummary();
}
