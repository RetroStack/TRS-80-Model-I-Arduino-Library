/*
 * InputKernel.h - Buttons and joystick of the shield as a state machine on plain values
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef INPUT_KERNEL_H
#define INPUT_KERNEL_H

#include <Arduino.h>

// The kernel reads no pin and no clock. Its caller passes the level of every
// button, the two readings of the stick and the time, so that it also runs on
// the host. Times are millis() cut to 16 bits: every interval measured here is
// far shorter than the 65 seconds that leaves.

// Analog joystick direction enumeration
enum JoystickDirection
{
    CENTER,    // Joystick at rest position (center)
    LEFT,      // Joystick moved left
    RIGHT,     // Joystick moved right
    UP,        // Joystick moved up
    DOWN,      // Joystick moved down
    UP_LEFT,   // Joystick moved diagonally up-left
    UP_RIGHT,  // Joystick moved diagonally up-right
    DOWN_LEFT, // Joystick moved diagonally down-left
    DOWN_RIGHT // Joystick moved diagonally down-right
};

// The buttons, in the order they are polled. The four directions come last:
// they are the ones that are sent again while they are held.
enum InputButton : uint8_t
{
    INPUT_BUTTON_JOYSTICK, // Push button of the stick; a pass of inputPoll() polls it only while the joystick is active, inputButtonStep() whenever it is asked
    INPUT_BUTTON_MENU,     // Menu button
    INPUT_BUTTON_SELECT,   // Select button
    INPUT_BUTTON_LEFT,     // Left directional button
    INPUT_BUTTON_RIGHT,    // Right directional button
    INPUT_BUTTON_UP,       // Up directional button
    INPUT_BUTTON_DOWN,     // Down directional button
    INPUT_BUTTON_COUNT     // Number of buttons
};

// What the kernel remembers between two passes. All zero is the state of a
// shield that nobody touches.
struct InputState
{
    uint16_t holdUntil[INPUT_BUTTON_COUNT];                      // Per button, the time up to which it counts as pressed whatever it reads
    uint16_t repeatSent[INPUT_BUTTON_COUNT - INPUT_BUTTON_LEFT]; // Per direction button, LEFT first, when it was last sent
    uint16_t directionSent;                                      // When the direction the stick is held in was entered or last sent
    uint16_t centeredAt;                                         // When the stick last left a direction
    uint8_t pressed;                                             // Bit per InputButton that counts as pressed
    uint8_t repeatArmed;                                         // Bit per InputButton that is sent again while it stays down
    uint8_t repeatRunning;                                       // Bit per InputButton among those that has been sent again before
    uint8_t direction;                                           // JoystickDirection the stick is held in
    uint8_t repeat;                                              // How far the repeat of that direction has come: sent once, repeating, dropped, or followed without being sent
    uint8_t reboundFrom;                                         // JoystickDirection the stick last left, while the other side of the center still counts as the center; CENTER after that
};

// What one pass over the inputs amounts to
struct InputEvents
{
    uint8_t pressed;             // Bit per InputButton whose press this pass reports
    uint8_t repeated;            // Bit per InputButton that is held and sent again by this pass
    JoystickDirection direction; // Direction of the stick this pass sends, CENTER when it sends none
    int8_t offsetX;              // Stick position relative to its center, 0 while the joystick is not active
    int8_t offsetY;              // The same for the other axis
    bool dispatch;               // Whether the pass has a press, a repeat or a direction for the screen
};

JoystickDirection inputJoystickDirection(uint8_t x, uint8_t y); // Direction two stick readings (0-255) amount to

bool inputButtonStep(InputState &state, InputButton button, bool down, uint16_t now); // Advance one button by one reading; true on the reading that is its press. A value outside InputButton is no press and leaves the state as it was

void inputDropHeld(InputState &state); // What the state holds as held at this moment sends nothing more until it has been let go

JoystickDirection inputStickStep(InputState &state, uint8_t x, uint8_t y, uint16_t now, bool repeats, bool sidesOnly = false); // Advance the stick by one reading, as a pass does; the direction it sends, CENTER when none. Without repeats a direction sent is taken: nothing more until the stick has been at the center. With sidesOnly as well, straight up or down is followed, not sent or taken, and a lean from it into the diagonal beside it is sent

InputEvents inputPoll(InputState &state, uint8_t buttonsDown, bool joystickActive, uint8_t joystickX, uint8_t joystickY, uint16_t now); // Advance every button and the stick by one pass; buttonsDown has a bit per InputButton that reads as held down

#endif /* INPUT_KERNEL_H */
