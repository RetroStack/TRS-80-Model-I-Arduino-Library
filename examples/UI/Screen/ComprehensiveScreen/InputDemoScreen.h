/*
 * InputDemoScreen.h - The input demo of the ComprehensiveScreen example
 *
 * Demonstrates ALL input capabilities of the Screen class:
 * - All button types (MENU, SELECT, LEFT, RIGHT, UP, DOWN, JOYSTICK)
 * - All joystick directions including diagonals
 * - Analog joystick offset values (offsetX, offsetY)
 * - Input combination detection
 * - Real-time input state display
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#ifndef INPUT_DEMO_SCREEN_H
#define INPUT_DEMO_SCREEN_H

#include <Arduino.h>
#include <Screen.h>

class InputDemoScreen : public Screen
{
private:
    // The buttons the demo shows; _buttons describes them in this order
    enum ButtonIndex : uint8_t
    {
        INDEX_MENU,
        INDEX_SELECT,
        INDEX_LEFT,
        INDEX_RIGHT,
        INDEX_UP,
        INDEX_DOWN,
        INDEX_JOYSTICK,
        BUTTON_COUNT
    };

    // What the demo knows about one button
    struct ButtonInfo
    {
        ActionTaken action;              // Bit of the button in the action of actionTaken()
        const __FlashStringHelper *name; // Held in flash. Shown as the last action; its first letter stands for the button on a small display
        uint16_t color;                  // Color of the button while it is lit (RGB565, converted when drawn)
    };
    static const ButtonInfo _buttons[BUTTON_COUNT];

    // Track all possible inputs
    struct InputState
    {
        bool pressed[BUTTON_COUNT]; // Whether each button is lit
        int joystickX;
        int joystickY;
        unsigned long lastInputTime; // When the last input came, or the demo opened before the first
        unsigned long sincePrevious; // Milliseconds from the input before the last one to the last
        int totalInputs;
        String lastAction;
    } _inputState;

    // Visual feedback
    unsigned long _colorResetTime;
    unsigned long _lastJoystickPoll; // When loop() last read the stick
    int _dotJoystickX;               // Stick offsets the dot was last drawn at, so that it can be drawn over
    int _dotJoystickY;

    // Where the parts of the large layout go
    struct Layout
    {
        int statusTop;    // First row of the status band
        int joystickLeft; // First column of the joystick band
        int top;          // First row the buttons and the joystick use
        int button;       // Edge of a D-pad button
        int dpadLeft;     // First column of the D-pad
        int radius;       // Radius of the joystick circle
    };

    // New organized layout methods
    void _drawControllerLayout();    // Button layout like a real controller
    void _drawJoystickArea();        // Prominent joystick visualization
    void _drawStatusArea();          // Status and information area
    void _getLayout(Layout &layout); // Work the large layout out from the size of the display
    void _getDotCenter(const Layout &layout, int joystickX, int joystickY, int &x, int &y); // Where the dot of the large layout stands for these stick offsets

    // Selective update methods for performance optimization
    void _updateAfterInput(ActionTaken action);
    void _updateButtonVisuals();  // Update only button area
    void _updateJoystickVisual(); // Update only joystick area
    void _updateStatusVisual();   // Update only status area
    void _pollJoystick();         // Follow the stick between two inputs

    // Utility methods
    void _drawButton(int x, int y, int w, int h, const __FlashStringHelper *label, ButtonIndex button);
    void _resetButtonColors();

protected:
    void _drawScreen() override;

public:
    InputDemoScreen();

    void loop() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
    bool open() override;
};

#endif /* INPUT_DEMO_SCREEN_H */
