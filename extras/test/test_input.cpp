/*
 * test_input.cpp - Native tests for the input kernel behind M1Shield
 *
 * M1Shield reads pins and a clock; what the readings amount to is decided in
 * InputKernel, which takes them as plain values, so it is tested here without
 * the fake shield of test_screens. The tests play inputs into it pass by pass,
 * as M1Shield.loop() does, and pin what a screen is sent and when.
 *
 * Run with: make -C extras/test
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "InputKernel.h"
#include "check.h"
#include <cstdio>
#include <cstring>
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
// start>:<buttons pressed and direction sent, joined by +>". A button that is
// sent again because it is held has a * behind its name.
struct Rig
{
    InputState state;
    uint16_t start, now;
    uint8_t down, x, y;
    bool joystick;
    std::string log;
    uint32_t dispatched; // Passes that told the screen
    uint32_t empty;      // Those among them with no button and no direction
    uint32_t presses;    // Presses of buttons that were reported
    uint32_t repeats;    // Times a held button was sent again

    explicit Rig(uint16_t startAt = 1000) : state(), start(startAt), now(startAt), down(0), x(127), y(127), joystick(false), dispatched(0), empty(0), presses(0), repeats(0) {}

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
                presses++;
            }
            if (events.repeated & (1u << button))
            {
                what += std::string(what.empty() ? "" : "+") + BUTTON_NAMES[button] + "*";
                repeats++;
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
            CHECK(false, ("script word \"" + text + "\" is not known").c_str());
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

// The times at which a script on a fresh shield reports something, as "0 400 520"
static std::string times(const std::string &script)
{
    Rig rig;
    rig.play(script);

    std::string result;
    for (size_t at = 0; at < rig.log.size();)
    {
        size_t end = rig.log.find(' ', at);
        end = (end == std::string::npos) ? rig.log.size() : end;
        result += std::string(result.empty() ? "" : " ") + rig.log.substr(at, rig.log.find(':', at) - at);
        at = end + 1;
    }
    return result;
}

// was...Pressed() asked for one button every 10 ms for a while, as a dialog
// does that keeps M1Shield.loop() waiting; how often the answer was yes
static unsigned asked(Rig &rig, InputButton button, unsigned ms)
{
    unsigned presses = 0;
    for (unsigned t = 0; t < ms; t += 10)
    {
        presses += inputButtonStep(rig.state, button, (rig.down & (1u << button)) != 0, rig.now) ? 1 : 0;
        rig.now = (uint16_t)(rig.now + 10);
    }
    return presses;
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
    CHECK(sizeof(InputState) == 32, "their state and that of the stick take 32 bytes, without padding on a host either");

    bool alone = true;
    bool once = true;
    bool silent = true;
    for (uint8_t button = INPUT_BUTTON_MENU; button < INPUT_BUTTON_COUNT; button++)
    {
        Rig rig;
        rig.down = (uint8_t)(1u << button);
        InputEvents first = rig.pass();
        rig.play("2000");

        alone = alone && first.pressed == rig.down && first.repeated == 0 && first.direction == CENTER && first.dispatch && first.offsetX == 0 && first.offsetY == 0;
        once = once && rig.presses == 1;
        silent = silent && (button >= INPUT_BUTTON_LEFT || rig.dispatched == 1);
    }
    CHECK(alone, "each button reports itself and nothing else on the pass that sees it go down");
    CHECK(once, "and no further press while it is held for two seconds");
    CHECK(silent, "MENU and SELECT are sent that once and nothing more");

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
    printf("the 40 ms after a press\n");

    CHECK(plays("+MENU 1 -MENU 40 +MENU 1 -MENU 400", "0:MENU 41:MENU"), "a tap of 1 ms holds the button for 40 ms; once a pass has seen it up after that, a press is a new one");
    CHECK(plays("+MENU 1 -MENU 38 +MENU 600", "0:MENU"), "a press 39 ms after the first is taken for the same press, however long it is held");
    CHECK(plays("+MENU 20 -MENU 20 +MENU 600", "0:MENU"), "so is one at 40 ms, when no pass saw the button up after the window");
    CHECK(plays("+SELECT 1 -SELECT 1 +SELECT 1 -SELECT 1 +SELECT 1 -SELECT 1 +SELECT 1 -SELECT 1 +SELECT 600", "0:SELECT"), "contacts that bounce as the button goes down are one press");
    CHECK(plays("+DOWN 1 -DOWN 3 +DOWN 2 -DOWN 5 +DOWN 1 -DOWN 8 +DOWN 300", "0:DOWN"), "on a direction button as well");
    CHECK(plays("+DOWN 60 -DOWN 90 +DOWN 60 -DOWN 190 +DOWN 60 -DOWN 400", "0:DOWN 150:DOWN 400:DOWN"), "a second tap 150 ms after the first is reported, and so is a third 250 ms after that");
    CHECK(plays("+UP 100 -UP 1 +UP 1 -UP 1 +UP 1 -UP 1 +UP 1 -UP 600", "0:UP"), "contacts that bounce as the button comes up are not a press");
    CHECK(plays("+MENU 10 -MENU +SELECT 10 -SELECT 30 +MENU +SELECT 100", "0:MENU 10:SELECT 50:MENU"), "every button has a window of its own");
}

// Eight taps of a button, a new one every `period` ms, each held for `held` ms
static std::string taps(const std::string &button, unsigned period, unsigned held)
{
    std::string script;
    for (int i = 0; i < 8; i++)
    {
        script += "+" + button + " " + std::to_string(held) + " -" + button + " " + std::to_string(period - held) + " ";
    }
    return script;
}

static void testTapRhythm()
{
    printf("tap rhythms\n");

    const char *fast = "0:LEFT 60:LEFT 120:LEFT 180:LEFT 240:LEFT 300:LEFT 360:LEFT 420:LEFT";
    CHECK(plays(taps("LEFT", 60, 10), fast), "short taps 60 ms apart are all reported");
    CHECK(plays(taps("LEFT", 60, 20), fast), "so are taps let go for only 40 ms in between");
    CHECK(plays(taps("MENU", 60, 21), "0:MENU"), "let go for 39 ms in between, eight taps are one press");
    CHECK(plays(taps("LEFT", 125, 60), "0:LEFT 125:LEFT 250:LEFT 375:LEFT 500:LEFT 625:LEFT 750:LEFT 875:LEFT"), "taps 125 ms apart are all reported");
    CHECK(plays(taps("LEFT", 200, 60), "0:LEFT 200:LEFT 400:LEFT 600:LEFT 800:LEFT 1000:LEFT 1200:LEFT 1400:LEFT"), "and taps 200 ms apart");

    const char *all = "0:LEFT 251:LEFT 502:LEFT 753:LEFT 1004:LEFT 1255:LEFT 1506:LEFT 1757:LEFT";
    CHECK(plays(taps("LEFT", 251, 60), all), "short taps 251 ms apart are all reported");
    CHECK(plays(taps("LEFT", 251, 125), all), "so are taps held for half of the 251 ms");
    CHECK(plays(taps("LEFT", 251, 200), all), "and taps let go for only 51 ms in between");
    CHECK(plays(taps("LEFT", 400, 300), "0:LEFT 400:LEFT 800:LEFT 1200:LEFT 1600:LEFT 2000:LEFT 2400:LEFT 2800:LEFT"), "slow taps held for 300 ms are all reported, and none of them repeats");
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

// A value outside InputButton is no button, and nothing is written for it
static void testButtonOutOfRange()
{
    printf("a button outside the range\n");

    // Room behind the state, so that a write past its end lands where the check sees it
    struct Guarded
    {
        InputState state;
        uint8_t after[512];
    };
    static const Guarded untouched = Guarded();

    Guarded count = Guarded();
    CHECK(!inputButtonStep(count.state, (InputButton)INPUT_BUTTON_COUNT, true, 1000) && memcmp(&count, &untouched, sizeof(untouched)) == 0,
          "INPUT_BUTTON_COUNT is no press and leaves the state as it was");
    Guarded far = Guarded();
    CHECK(!inputButtonStep(far.state, (InputButton)200, true, 1000) && memcmp(&far, &untouched, sizeof(untouched)) == 0,
          "neither is 200, and nothing past the state is written");
}

static void testLongHold()
{
    printf("long holds and the 16-bit clock\n");

    // 65636 ms: 100 ms more than 16 bits of milliseconds hold
    Rig rig;
    CHECK(rig.play("+MENU 65636") == "0:MENU" && rig.dispatched == 1, "a button held for 65.6 s is one press");
    CHECK(rig.play("-MENU 60 +MENU 10") == "0:MENU 160:MENU", "and a press 60 ms after it was let go is a new one"); // 65696 ms, as 16 bits show it

    CHECK(plays("+MENU 1 -MENU 39 +MENU 100", "0:MENU", 65520) && plays("+MENU 1 -MENU 40 +MENU 100", "0:MENU 41:MENU", 65520), "the window is the same 40 ms when the clock wraps inside it");
    CHECK(plays("on >right 1000", "0:right 400:right 520:right 640:right 760:right 880:right", 65000), "a direction repeats on time when the clock wraps");
    CHECK(plays("+DOWN 1000", "0:DOWN 400:DOWN* 520:DOWN* 640:DOWN* 760:DOWN* 880:DOWN*", 65000) && plays("+DOWN 1000", "0:DOWN 400:DOWN* 520:DOWN* 640:DOWN* 760:DOWN* 880:DOWN*", 65400),
          "so does a held direction button, whether the clock wraps before its first repeat or between two");

    Rig held;
    held.play("+DOWN 65636");
    CHECK(held.presses == 1 && held.repeats == 544, "held for 65.6 s, it is one press and a repeat every 120 ms from 400 ms on");
    held.play("-DOWN 60 +DOWN 450");
    CHECK(held.presses == 2 && held.repeats == 545, "and its next press is sent and repeats after 400 ms");
    CHECK(plays("+DOWN 100 drop 65636", "0:DOWN"), "a dropped button that stays down for 65.6 s stays silent");
}

static void testSparsePasses()
{
    printf("passes that are far apart\n");

    CHECK(plays("+RIGHT 3x100 -RIGHT 1x100 +RIGHT 1x100", "0:RIGHT 400:RIGHT"), "a button seen up on one pass, 300 ms after its press, is pressed anew on the next");
    CHECK(plays("+UP 1x1000 -UP 1x1000 +UP 1x1000 -UP 1x1000 +UP 1x1000", "0:UP 2000:UP 4000:UP"), "with a second between passes, every pass that finds the button down again is a press");
    CHECK(plays("on >up 6x150", "0:up 450:up 600:up 750:up"), "a repeat goes out on the first pass at or after its time, and the next one counts from that pass");
}

// Whether a state is all zero, field by field
static bool isUntouched(const InputState &state)
{
    bool zero = state.directionSent == 0 && state.pressed == 0 && state.repeatArmed == 0 && state.repeatRunning == 0 && state.direction == 0 && state.repeat == 0;
    for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
    {
        zero = zero && state.holdUntil[button] == 0 && (button < INPUT_BUTTON_LEFT || state.repeatSent[button - INPUT_BUTTON_LEFT] == 0);
    }
    return zero;
}

static void testUntouchedShield()
{
    printf("a shield that nobody touches\n");

    // Passes spread over the whole 16-bit clock, with the joystick off and
    // the stick anywhere, and with it on and the stick at the edge of the
    // dead zone
    InputState state = InputState();
    bool silent = true;
    for (uint32_t now = 0; now <= 0xFFFF; now += 257)
    {
        InputEvents off = inputPoll(state, 0, false, 0, 255, (uint16_t)now);
        InputEvents on = inputPoll(state, 0, true, 100, 155, (uint16_t)now);

        silent = silent && !off.dispatch && off.pressed == 0 && off.repeated == 0 && off.direction == CENTER && off.offsetX == 0 && off.offsetY == 0;
        silent = silent && !on.dispatch && on.pressed == 0 && on.repeated == 0 && on.direction == CENTER;
    }
    CHECK(silent, "with no button down and the stick at rest no pass has anything for the screen, whatever the clock reads");
    CHECK(isUntouched(state), "and the state stays all zero, which is the state of a shield that nobody touches");

    InputEvents stray = inputPoll(state, 0x80, true, 127, 127, 5000);
    CHECK(!stray.dispatch && stray.pressed == 0 && stray.repeated == 0 && isUntouched(state), "the eighth bit of the buttons stands for no button: it is no press and leaves the state as it is");

    InputState withStick = InputState();
    InputState withoutStick = InputState();
    InputEvents all = inputPoll(withStick, 0xFF, true, 127, 127, 5000);
    InputEvents six = inputPoll(withoutStick, 0xFF, false, 127, 127, 5000);
    CHECK(all.pressed == 0x7F && all.repeated == 0 && all.dispatch, "with every bit set and the joystick active the seven buttons are pressed, and no eighth");
    CHECK(six.pressed == 0x7E && six.dispatch, "with the joystick not active that is the six buttons beside the one of the stick");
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
    CHECK(plays("on >left 500 >right 100", "0:left 400:left 550:right"), "going from one side straight to the other sends that 50 ms later, as after a return to the center");

    Rig idle;
    idle.play("on 3000");
    CHECK(idle.dispatched == 0, "a stick at the center sends nothing");
}

static void testStickHysteresis()
{
    printf("a stick near the edge of the center\n");

    CHECK(plays("on >left 100 >105,127 400", "0:left 400:left"), "a held left lasts while the reading stays below 110, though 105 is the center for a stick that comes from there");
    CHECK(plays("on >right 100 >150,127 400", "0:right 400:right"), "a held right lasts while it stays above 145");
    CHECK(plays("on >up 100 >127,109 400", "0:up 400:up") && plays("on >down 100 >127,146 400", "0:down 400:down"), "and so do up and down on the other axis");
    CHECK(plays("on >left 100 >110,127 100 >left 100", "0:left 200:left") && plays("on >right 100 >145,127 100 >right 100", "0:right 200:right"), "a reading of 110 or of 145 is the center for a held direction");
    CHECK(plays("on >up-left 100 >105,105 400", "0:up-left 400:up-left"), "a diagonal holds both of its axes so");
    CHECK(plays("on >left 100 >105,90 300", "0:left 100:up-left"), "an axis the stick is not held on still needs a reading below 100 or above 155");
    CHECK(plays("on >105,127 500", ""), "from the center, 105 stays the center");

    Rig wavering;
    wavering.play("on");
    for (int i = 0; i < 15; i++)
    {
        wavering.play(">98,127 10 >104,127 10");
    }
    CHECK(wavering.log == "0:left", "a reading that wavers between 98 and 104 for 300 ms sends left once");

    CHECK(plays("on >left 100 >center 5 >right 20 >center 500", "0:left"), "the stick springing past the center to the right for 20 ms after left is let go sends nothing");
    CHECK(plays("on >left 100 >center 20 >right 100", "0:left 150:right"), "a right that stays is sent once 50 ms have passed since the stick came back to the center");
    CHECK(plays("on >left 100 >center 50 >right 100", "0:left 150:right"), "and at once after that");
    CHECK(plays("on >left 100 >center 5 >up 100", "0:left 105:up"), "a direction that is not on the other side is sent at once");
    CHECK(plays("on >left 100 >center 5 >left 450", "0:left 105:left 505:left"), "and so is the same direction again");
    CHECK(plays("on >up-left 100 >center 5 >down 10 >right 10 >down-left 10 >center 500", "0:up-left"), "after a diagonal every direction on the other side of either of its axes is held back");
    CHECK(plays("on >left 100 >right 20 >center 500", "0:left"), "a turn straight from left to right between two passes is a return to the center: the right is held back as well");
    CHECK(plays("on >left 100 >center 5 >right 20 >center 65511 >right 100", "0:left 100:right"), "a right exactly 65536 ms after the return to the center, where the 16-bit clock reads the same, is sent at once");
}

// The stick advanced on its own, as M1Shield.wasJoystickMoved() does
static void testStickStep()
{
    printf("the stick taken on its own\n");

    InputState state = {};
    CHECK(inputStickStep(state, 255, 127, 1000, false) == RIGHT, "a direction the stick enters is taken");
    bool quiet = true;
    for (uint16_t now = 1001; now < 2000; now++)
    {
        quiet = quiet && inputStickStep(state, 255, 127, now, false) == CENTER;
    }
    CHECK(quiet, "and not taken again while it is held, nor repeated");
    CHECK(inputPoll(state, 0, true, 255, 127, 2000).direction == CENTER, "a pass does not send a direction that was taken either");
    inputStickStep(state, 127, 127, 2001, false);
    CHECK(inputStickStep(state, 0, 127, 2100, false) == LEFT, "after the center the stick is taken again");
    CHECK(inputStickStep(state, 105, 127, 2150, false) == CENTER && inputStickStep(state, 98, 127, 2151, false) == CENTER, "with the hysteresis of a pass: 105 does not let go of a held left, so 98 after it is no new direction");
    CHECK(inputStickStep(state, 112, 127, 2200, false) == CENTER && inputStickStep(state, 98, 127, 2201, false) == LEFT, "112 does, and 98 after it is taken");

    InputState held = {};
    inputPoll(held, 0, true, 255, 127, 1000);
    CHECK(inputStickStep(held, 255, 127, 1500, false) == CENTER, "a direction a pass has sent is not taken while the stick stays in it, though its repeat is due");

    InputState stepped = {};
    InputState polled = {};
    bool same = true;
    static const uint8_t READINGS[] = {127, 255, 255, 127, 0, 0, 105, 127, 255};
    for (uint16_t now = 0; now < 3600; now++)
    {
        const uint8_t x = READINGS[now / 400];
        same = same && inputStickStep(stepped, x, 127, now, true) == inputPoll(polled, 0, true, x, 127, now).direction;
    }
    CHECK(same, "with repeats it sends what a pass sends, entries and repeats alike");
}

// The stick advanced on its own for a side, as ContentScreen::_pollStickSide()
// reads it while a confirmation or a console page waits
static void testStickAside()
{
    printf("the stick taken on its own for a side\n");

    InputState state = {};
    CHECK(inputStickStep(state, 127, 0, 1000, false, true) == CENTER, "straight up is followed, not sent");
    bool quiet = true;
    for (uint16_t now = 1001; now < 2000; now++)
    {
        quiet = quiet && inputStickStep(state, 127, 0, now, false, true) == CENTER;
    }
    CHECK(quiet, "nor sent or repeated while it is held");
    CHECK(inputStickStep(state, 0, 0, 2000, false, true) == UP_LEFT, "the lean from it into up-left is sent, at once");
    CHECK(inputStickStep(state, 0, 127, 2001, false, true) == CENTER && inputStickStep(state, 0, 0, 2002, false, true) == CENTER, "and taken: sliding on to left and back sends nothing more");
    inputStickStep(state, 127, 127, 2003, false, true);
    CHECK(inputStickStep(state, 127, 255, 2100, false, true) == CENTER && inputStickStep(state, 255, 255, 2101, false, true) == DOWN_RIGHT, "after the center, straight down is followed and the lean into down-right is sent");
    inputStickStep(state, 127, 127, 2102, false, true);
    CHECK(inputStickStep(state, 127, 0, 2200, false, true) == CENTER && inputStickStep(state, 0, 105, 2201, false, true) == UP_LEFT, "with the hysteresis of a pass: 105 still holds up, so the lean reads as up-left");

    InputState side = {};
    CHECK(inputStickStep(side, 0, 127, 1000, false, true) == LEFT, "a direction with a side is sent at once and taken");
    CHECK(inputStickStep(side, 0, 0, 1001, false, true) == CENTER, "and a turn from it sends nothing");

    InputState dropped = {};
    inputPoll(dropped, 0, true, 127, 0, 1000);
    inputDropHeld(dropped);
    CHECK(inputStickStep(dropped, 127, 0, 1100, false, true) == CENTER && inputStickStep(dropped, 0, 0, 1101, false, true) == CENTER, "straight up dropped as a wait began stays silent, however the stick leans");

    InputState polled = {};
    inputStickStep(polled, 127, 0, 1000, false, true);
    CHECK(inputPoll(polled, 0, true, 127, 0, 1500).direction == CENTER && inputPoll(polled, 0, true, 0, 0, 1501).direction == CENTER, "a pass takes a followed direction as taken: it neither repeats it nor sends a lean from it");
    InputState plain = {};
    inputStickStep(plain, 127, 0, 1000, false, true);
    CHECK(inputStickStep(plain, 0, 0, 1001, false) == CENTER && inputStickStep(plain, 0, 0, 1002, false, true) == CENTER, "so does a step that is not for a side, as wasJoystickMoved() takes, and the direction stays taken");

    InputState snap = {};
    inputStickStep(snap, 127, 0, 1000, false, true);
    CHECK(inputStickStep(snap, 0, 255, 1001, false, true) == CENTER && inputStickStep(snap, 0, 255, 1040, false, true) == CENTER, "up followed by a snap to down-left: within the rebound the other side counts as the center");
    CHECK(inputStickStep(snap, 0, 255, 1052, false, true) == DOWN_LEFT, "held there past the rebound, down-left is a push of its own and is sent");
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
    CHECK(plays("on +UP 100 >down 100 drop +MENU 500 -UP 300 +UP 100", "0:UP 100:down 200:MENU 1000:UP"), "a held button stays one press across the drop, and buttons pressed after it are reported");
}

static void testHeldButton()
{
    printf("a held direction button\n");

    bool timing = true;
    for (uint8_t button = INPUT_BUTTON_LEFT; button <= INPUT_BUTTON_DOWN; button++)
    {
        const std::string name = BUTTON_NAMES[button];
        timing = timing && plays("+" + name + " 1000 -" + name + " 1000",
                                 "0:" + name + " 400:" + name + "* 520:" + name + "* 640:" + name + "* 760:" + name + "* 880:" + name + "*");
    }
    CHECK(timing, "each of the four is sent on its press, again after 400 ms and then every 120 ms, and stops when it is let go");
    CHECK(times("+DOWN 3000") == times("on >down 3000") && times("+DOWN 3000").size() > 100, "that is the delay and the rate of the stick");

    Rig twoSeconds;
    twoSeconds.play("+DOWN 2000 -DOWN 1000");
    CHECK(twoSeconds.dispatched == 15 && twoSeconds.presses == 1 && twoSeconds.repeats == 14, "held for two seconds, it is sent 15 times: its press and 14 repeats");

    CHECK(plays("+DOWN 399 -DOWN 600", "0:DOWN"), "let go a millisecond before its first repeat, it is not sent again");
    CHECK(plays("+DOWN 450 -DOWN 50 +DOWN 450", "0:DOWN 400:DOWN* 500:DOWN 900:DOWN*"), "a new press waits the 400 ms again");
    CHECK(plays("+UP 200 -UP 5 +UP 600", "0:UP 400:UP* 520:UP* 640:UP* 760:UP*"), "contacts that open for 5 ms during the hold neither restart nor delay the repeat");
    CHECK(plays("+UP 398 -UP 4 +UP 300", "0:UP 402:UP* 522:UP* 642:UP*"), "a repeat that is due while the button reads up goes out when it reads down again");
    CHECK(plays("+DOWN 8x150", "0:DOWN 450:DOWN* 600:DOWN* 750:DOWN* 900:DOWN* 1050:DOWN*"), "a repeat goes out on the first pass at or after its time, and the next one counts from that pass");

    Rig single;
    single.play("on +JOY +MENU +SELECT 3000");
    CHECK(single.log == "0:JOY+MENU+SELECT" && single.dispatched == 1, "MENU, SELECT and the button of the stick held for three seconds are sent once");
}

static void testButtonsHeldTogether()
{
    printf("held buttons together\n");

    CHECK(plays("+UP 100 +DOWN 600", "0:UP 100:DOWN 400:UP* 500:DOWN* 520:UP* 620:DOWN* 640:UP*"), "each of two held direction buttons repeats from its own press");
    CHECK(plays("+LEFT +RIGHT 600", "0:LEFT+RIGHT 400:LEFT*+RIGHT* 520:LEFT*+RIGHT*"), "two that went down together repeat in the same passes");
    CHECK(plays("+LEFT +RIGHT +UP +DOWN 500", "0:LEFT+RIGHT+UP+DOWN 400:LEFT*+RIGHT*+UP*+DOWN*"), "so do all four");
    CHECK(plays("+UP +DOWN 450 -UP 300", "0:UP+DOWN 400:UP*+DOWN* 520:DOWN* 640:DOWN*"), "letting go of one leaves the other repeating");
    CHECK(plays("+DOWN 400 +UP 500", "0:DOWN 400:UP+DOWN* 520:DOWN* 640:DOWN* 760:DOWN* 800:UP* 880:DOWN*"), "a press on the pass of a repeat goes out with it");
    CHECK(plays("+MENU +DOWN 450 +SELECT 100", "0:MENU+DOWN 400:DOWN* 450:SELECT 520:DOWN*"), "MENU and SELECT are sent once beside it and do not delay the repeat");
    CHECK(plays("on >right 100 +DOWN 450", "0:right 100:DOWN 400:right 500:DOWN* 520:right"), "a held button and a held stick repeat side by side");
}

static void testDroppedButton()
{
    printf("a button that is held while a screen opens\n");

    CHECK(plays("+DOWN 450 drop 3000", "0:DOWN 400:DOWN*"), "a held button that was dropped does not repeat");
    CHECK(plays("+DOWN 100 drop 3000", "0:DOWN"), "nor does one that was dropped before its first repeat");
    CHECK(plays("+DOWN 100 drop 500 -DOWN 39 +DOWN 1000", "0:DOWN"), "let go for 39 ms, it is still the same press and stays silent");
    CHECK(plays("+DOWN 100 drop 500 -DOWN 40 +DOWN 450", "0:DOWN 640:DOWN 1040:DOWN*"), "let go for 40 ms, its next press is sent and repeats as ever");
    CHECK(plays("+LEFT +RIGHT 450 drop 1000 -LEFT 50 +LEFT 450", "0:LEFT+RIGHT 400:LEFT*+RIGHT* 1500:LEFT 1900:LEFT*"), "every button held at that moment is dropped, and each comes back by itself");
    CHECK(plays("+UP 100 drop +DOWN 500", "0:UP 100:DOWN 500:DOWN*"), "a button pressed after the drop repeats");
    CHECK(plays("drop 100 +DOWN 450", "100:DOWN 500:DOWN*"), "dropping with nothing held changes nothing");
    CHECK(plays("on >right +DOWN 450 drop 2000", "0:DOWN+right 400:DOWN*+right"), "the stick and the buttons are dropped together");

    Rig rig;
    rig.play("+SELECT +DOWN 100 drop 3000");
    CHECK(rig.presses == 2 && rig.dispatched == 1, "a button that stays down across the drop is not pressed anew");
}

static void testAskedDirectly()
{
    printf("a held button that is asked for on its own\n");

    InputState state = InputState();
    unsigned presses = 0;
    for (uint16_t ms = 0; ms < 3000; ms++)
    {
        presses += inputButtonStep(state, INPUT_BUTTON_DOWN, true, (uint16_t)(1000 + ms)) ? 1 : 0;
    }
    CHECK(presses == 1, "a direction button held for three seconds is one press to whoever asks for it on its own");

    Rig held;
    held.play("+DOWN 500");
    CHECK(held.log == "0:DOWN 400:DOWN*" && asked(held, INPUT_BUTTON_DOWN, 1000) == 0, "a hold that repeats in the pass is not a press when it is asked for on its own");

    Rig first;
    first.play("+RIGHT");
    CHECK(asked(first, INPUT_BUTTON_RIGHT, 10) == 1 && first.play("3000").empty() && first.dispatched == 0, "a press that was taken on its own is not sent by the pass, and does not repeat there however long the button stays down");

    // RIGHT opens a dialog, is let go, and its next press answers the dialog
    Rig dialog;
    dialog.play("+RIGHT 100 -RIGHT");
    unsigned answers = asked(dialog, INPUT_BUTTON_RIGHT, 300);
    dialog.play("+RIGHT");
    answers += asked(dialog, INPUT_BUTTON_RIGHT, 10);
    CHECK(answers == 1 && dialog.play("3000") == "0:RIGHT", "nor does the press that answers a dialog which the same button opened");
    CHECK(dialog.play("-RIGHT 50 +RIGHT 450") == "0:RIGHT 3460:RIGHT 3860:RIGHT*", "the press after that is sent and repeats");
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
    testButtonOutOfRange();
    testLongHold();
    testSparsePasses();
    testUntouchedShield();
    testStickOffsets();
    testDirectionRepeat();
    testStickHysteresis();
    testStickStep();
    testStickAside();
    testOffCenterDispatch();
    testDroppedStick();
    testHeldButton();
    testButtonsHeldTogether();
    testDroppedButton();
    testAskedDirectly();
    testButtonAndStick();
    testJoystickSwitchedOff();

    return checkSummary();
}
