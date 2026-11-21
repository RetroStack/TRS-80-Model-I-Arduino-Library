/*
 * InputDemoScreen.h
 *
 * Demonstrates ALL input capabilities of the Screen class:
 * - All button types (MENU, SELECT, LEFT, RIGHT, UP, DOWN, JOYSTICK)
 * - All joystick directions including diagonals
 * - Analog joystick offset values (offsetX, offsetY)
 * - Input combination detection
 * - Real-time input state display
 */

#ifndef INPUT_DEMO_SCREEN_H
#define INPUT_DEMO_SCREEN_H

#include <Arduino.h>
#include <Screen.h>
#include <M1Shield.h>

class InputDemoScreen : public Screen
{
private:
    // Track all possible inputs
    struct InputState
    {
        bool menuPressed;
        bool selectPressed;
        bool leftPressed;
        bool rightPressed;
        bool upPressed;
        bool downPressed;
        bool joystickPressed;
        int joystickX;
        int joystickY;
        unsigned long lastInputTime;
        int totalInputs;
        String lastAction;
    } inputState;

    // Visual feedback
    uint16_t buttonTestColors[7];   // Colors for each button when pressed (RGB565, converted when drawn)
    unsigned long colorResetTime;
    unsigned long lastJoystickPoll; // When loop() last read the stick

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

public:
    InputDemoScreen();

    void _drawScreen() override;
    void loop() override;
    Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override;
    bool open() override;

private:
    // New organized layout methods
    void drawControllerLayout();    // Button layout like a real controller
    void drawJoystickArea();        // Prominent joystick visualization
    void drawStatusArea();          // Status and information area
    void getLayout(Layout &layout); // Work the large layout out from the size of the display

    // Selective update methods for performance optimization
    void updateAfterInput(ActionTaken action, int8_t offsetX, int8_t offsetY);
    void updateButtonVisuals();  // Update only button area
    void updateJoystickVisual(); // Update only joystick area
    void updateStatusVisual();   // Update only status area
    void pollJoystick();         // Follow the stick between two inputs

    // Utility methods
    void drawButton(int x, int y, int w, int h, const char *label, bool pressed, uint16_t pressedColor);
    void resetButtonColors();
    uint16_t getActionColor(ActionTaken action);
    const char *getActionName(ActionTaken action);
};

#endif /* INPUT_DEMO_SCREEN_H */
