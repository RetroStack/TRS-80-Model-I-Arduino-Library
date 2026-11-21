/*
 * InputKernel.cpp - Buttons and joystick of the shield as a state machine on plain values
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "InputKernel.h"

// Timing constants, in milliseconds
constexpr uint16_t DEBOUNCE_PRESS_TIME = 250;  // After a press, how long the button counts as pressed whatever it reads
constexpr uint16_t DEBOUNCE_RELEASE_TIME = 40; // How long a button has to read up, after it last read down, to be let go
constexpr uint16_t DEBOUNCE_LONGEST_TIME = (DEBOUNCE_PRESS_TIME > DEBOUNCE_RELEASE_TIME) ? DEBOUNCE_PRESS_TIME : DEBOUNCE_RELEASE_TIME;

constexpr uint16_t JOYSTICK_REPEAT_DELAY = 400; // Hold time before a direction repeats
constexpr uint16_t JOYSTICK_REPEAT_RATE = 120;  // Interval between repeats after that

// How far the repeat of a held direction has come
constexpr uint8_t REPEAT_WAITING = 0; // Sent once; the first repeat is JOYSTICK_REPEAT_DELAY away
constexpr uint8_t REPEAT_RUNNING = 1; // Repeating every JOYSTICK_REPEAT_RATE
constexpr uint8_t REPEAT_DROPPED = 2; // Sends nothing more until the stick has been at the center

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
// contact bounce and a second tap inside that time for the same press. After
// that it is let go once it has read up for DEBOUNCE_RELEASE_TIME since the
// last reading that found it down, so that contacts which bounce as it comes
// up are not a press either.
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
    }

    return false;
}

// What is held at this moment sends nothing more until it has been let go
//
// For the stick that is its return to the center. A button is sent once per
// press and has nothing to drop.
void inputDropHeld(InputState &state)
{
    state.repeat = REPEAT_DROPPED;
}

// Advance every button and the stick by one pass
//
// A direction of the stick is sent on the pass that finds it, again after
// JOYSTICK_REPEAT_DELAY and then every JOYSTICK_REPEAT_RATE for as long as it
// is held. A pass is for the screen only when it has a press or a direction.
InputEvents inputPoll(InputState &state, uint8_t buttonsDown, bool joystickActive, uint8_t joystickX, uint8_t joystickY, uint16_t now)
{
    InputEvents events = {0, CENTER, 0, 0, false};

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
            else if ((uint16_t)(now - state.directionSent) >= ((state.repeat == REPEAT_RUNNING) ? JOYSTICK_REPEAT_RATE : JOYSTICK_REPEAT_DELAY))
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
        if (inputButtonStep(state, (InputButton)button, (buttonsDown & bit) != 0, now))
        {
            events.pressed |= bit;
        }
    }

    events.dispatch = (events.pressed != 0 || events.direction != CENTER);

    return events;
}
