/*
 * InputKernel.cpp - Buttons and joystick of the shield as a state machine on plain values
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "InputKernel.h"

// Timing constants, in milliseconds
constexpr uint16_t DEBOUNCE_PRESS_TIME = 40;   // After a press, how long the button counts as pressed whatever it reads
constexpr uint16_t DEBOUNCE_RELEASE_TIME = 40; // How long a button has to read up, after it last read down, to be let go
constexpr uint16_t DEBOUNCE_LONGEST_TIME = (DEBOUNCE_PRESS_TIME > DEBOUNCE_RELEASE_TIME) ? DEBOUNCE_PRESS_TIME : DEBOUNCE_RELEASE_TIME;

constexpr uint16_t REPEAT_DELAY = 400; // Hold time before a direction of the stick or a direction button is sent again
constexpr uint16_t REPEAT_RATE = 120;  // Interval between repeats after that

// How far the repeat of a held direction of the stick has come
constexpr uint8_t REPEAT_WAITING = 0; // Sent once; the first repeat is REPEAT_DELAY away
constexpr uint8_t REPEAT_RUNNING = 1; // Repeating every REPEAT_RATE
constexpr uint8_t REPEAT_DROPPED = 2; // Sends nothing more until the stick has been at the center

// The buttons that are sent again while they are held: this one and those after it
constexpr uint8_t REPEAT_FIRST_BUTTON = INPUT_BUTTON_LEFT;

static_assert(INPUT_BUTTON_RIGHT > REPEAT_FIRST_BUTTON && INPUT_BUTTON_UP > REPEAT_FIRST_BUTTON && INPUT_BUTTON_DOWN > REPEAT_FIRST_BUTTON &&
                  INPUT_BUTTON_COUNT == REPEAT_FIRST_BUTTON + 4,
              "the four direction buttons are not the last of InputButton");

// Stick readings
constexpr uint8_t JOYSTICK_CENTER = 127;     // Reading the offsets are relative to
constexpr uint8_t JOYSTICK_CENTER_MIN = 100; // Readings below this are off-center
constexpr uint8_t JOYSTICK_CENTER_MAX = 155; // Readings above this are off-center

// Time left until the moment a button is held to, 0 once it has come. That
// moment is never further ahead than the longest debounce time, so on a 16-bit
// clock one further ahead than that is one that has passed.
static uint16_t timeLeft(uint16_t until, uint16_t now)
{
    const uint16_t left = (uint16_t)(until - now);
    return (left > DEBOUNCE_LONGEST_TIME) ? 0 : left;
}

// Whether what is held is due to be sent again: REPEAT_DELAY after it was
// first sent, and every REPEAT_RATE once it has been sent again
static bool repeatDue(uint16_t sent, bool running, uint16_t now)
{
    return (uint16_t)(now - sent) >= (running ? REPEAT_RATE : REPEAT_DELAY);
}

// Position of the stick on one axis relative to its center
static int8_t joystickOffset(uint8_t reading)
{
    const int16_t offset = (int16_t)((int16_t)reading - (int16_t)JOYSTICK_CENTER);
    return (int8_t)((offset > 127) ? 127 : offset); // A reading of 255 is 128 away
}

// Direction two stick readings amount to
JoystickDirection inputJoystickDirection(uint8_t x, uint8_t y)
{
    // Diagonal directions
    if (x < JOYSTICK_CENTER_MIN && y < JOYSTICK_CENTER_MIN)
        return UP_LEFT;
    if (x > JOYSTICK_CENTER_MAX && y < JOYSTICK_CENTER_MIN)
        return UP_RIGHT;
    if (x < JOYSTICK_CENTER_MIN && y > JOYSTICK_CENTER_MAX)
        return DOWN_LEFT;
    if (x > JOYSTICK_CENTER_MAX && y > JOYSTICK_CENTER_MAX)
        return DOWN_RIGHT;

    // Cardinal directions
    if (x < JOYSTICK_CENTER_MIN)
        return LEFT;
    if (x > JOYSTICK_CENTER_MAX)
        return RIGHT;
    if (y < JOYSTICK_CENTER_MIN)
        return UP;
    if (y > JOYSTICK_CENTER_MAX)
        return DOWN;

    return CENTER;
}

// Advance one button by one reading
//
// The first reading that finds the button down is its press. From then on it
// counts as pressed for DEBOUNCE_PRESS_TIME whatever it reads, which takes
// contacts that bounce as it goes down for the same press. After that it is
// let go once it has read up for DEBOUNCE_RELEASE_TIME since the last reading
// that found it down, so that contacts which bounce as it comes up are not a
// press either. A press is reported once however long the button is held: only
// the pass over all buttons sends a held one again, and only if that pass
// reported its press.
bool inputButtonStep(InputState &state, InputButton button, bool down, uint16_t now)
{
    const uint8_t bit = (uint8_t)(1u << button);
    uint16_t &holdUntil = state.holdUntil[button];

    if (!(state.pressed & bit))
    {
        if (down)
        {
            state.pressed |= bit;
            holdUntil = (uint16_t)(now + DEBOUNCE_PRESS_TIME);
        }
        return down;
    }

    if (down)
    {
        if (timeLeft(holdUntil, now) < DEBOUNCE_RELEASE_TIME)
        {
            holdUntil = (uint16_t)(now + DEBOUNCE_RELEASE_TIME);
        }
    }
    else if (timeLeft(holdUntil, now) == 0)
    {
        state.pressed &= (uint8_t)~bit;
        state.repeatArmed &= (uint8_t)~bit;
    }

    return false;
}

// What is held at this moment sends nothing more until it has been let go
//
// For the stick that is its return to the center. A held button stays
// pressed, so that it is not reported anew, and is not sent again.
void inputDropHeld(InputState &state)
{
    state.repeat = REPEAT_DROPPED;
    state.repeatArmed = 0;
}

// Advance every button and the stick by one pass
//
// A direction of the stick is sent on the pass that finds it, again after
// REPEAT_DELAY and then every REPEAT_RATE for as long as it is held. A
// direction button is sent on the pass that reports its press and then again
// in the same rhythm, on passes that find it down. The other buttons are sent
// once per press. A pass is for the screen only when it has a press, a repeat
// or a direction.
InputEvents inputPoll(InputState &state, uint8_t buttonsDown, bool joystickActive, uint8_t joystickX, uint8_t joystickY, uint16_t now)
{
    InputEvents events = {0, 0, CENTER, 0, 0, false};

    if (joystickActive)
    {
        const JoystickDirection direction = inputJoystickDirection(joystickX, joystickY);

        events.offsetX = joystickOffset(joystickX);
        events.offsetY = joystickOffset(joystickY);

        if (direction == CENTER)
        {
            state.direction = CENTER;
        }
        else if (state.direction == CENTER || state.repeat != REPEAT_DROPPED)
        {
            // A dropped direction stays silent whichever way the stick turns
            if (direction != state.direction)
            {
                state.direction = (uint8_t)direction;
                state.directionSent = now;
                state.repeat = REPEAT_WAITING;
                events.direction = direction;
            }
            else if (repeatDue(state.directionSent, state.repeat == REPEAT_RUNNING, now))
            {
                state.directionSent = now;
                state.repeat = REPEAT_RUNNING;
                events.direction = direction;
            }
        }
    }

    for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
    {
        if (button == INPUT_BUTTON_JOYSTICK && !joystickActive)
        {
            continue;
        }

        const uint8_t bit = (uint8_t)(1u << button);
        const bool down = (buttonsDown & bit) != 0;

        if (inputButtonStep(state, (InputButton)button, down, now))
        {
            events.pressed |= bit;

            if (button >= REPEAT_FIRST_BUTTON)
            {
                state.repeatSent[button - REPEAT_FIRST_BUTTON] = now;
                state.repeatArmed |= bit;
                state.repeatRunning &= (uint8_t)~bit;
            }
        }
        else if (down && (state.repeatArmed & bit))
        {
            uint16_t &sent = state.repeatSent[button - REPEAT_FIRST_BUTTON];

            if (repeatDue(sent, (state.repeatRunning & bit) != 0, now))
            {
                sent = now;
                state.repeatRunning |= bit;
                events.repeated |= bit;
            }
        }
    }

    events.dispatch = (events.pressed != 0 || events.repeated != 0 || events.direction != CENTER);

    return events;
}
