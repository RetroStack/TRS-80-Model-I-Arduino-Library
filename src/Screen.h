/*
 * Screen.h - Abstract base class for all screen implementations in the TRS-80 Model I library
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef SCREEN_H
#define SCREEN_H

#include <Arduino.h>
// No Adafruit_GFX.h here: utils.cpp, compiled into every sketch, includes this header for ActionTaken; M1Shield.h brings GFX to a screen
#include "ILogger.h"

// Input action enumeration using bit flags for combining multiple simultaneous actions
enum ActionTaken : uint16_t
{
    NONE = 0, // No input

    // Joystick directions (bit range 1-128)
    JOYSTICK_LEFT = 1,         // Joystick moved left
    JOYSTICK_RIGHT = 2,        // Joystick moved right
    JOYSTICK_UP = 4,           // Joystick moved up
    JOYSTICK_DOWN = 8,         // Joystick moved down
    JOYSTICK_UP_LEFT = 16,     // Joystick moved diagonally up-left
    JOYSTICK_UP_RIGHT = 32,    // Joystick moved diagonally up-right
    JOYSTICK_DOWN_LEFT = 64,   // Joystick moved diagonally down-left
    JOYSTICK_DOWN_RIGHT = 128, // Joystick moved diagonally down-right

    // Button presses (bit range 256-16384)
    BUTTON_MENU = 256,      // Menu button pressed
    BUTTON_LEFT = 512,      // Left directional button pressed
    BUTTON_RIGHT = 1024,    // Right directional button pressed
    BUTTON_UP = 2048,       // Up directional button pressed
    BUTTON_DOWN = 4096,     // Down directional button pressed
    BUTTON_JOYSTICK = 8192, // Joystick button (center press) pressed
    BUTTON_SELECT = 16384,  // Select button pressed

    // Convenience masks for input detection
    JOYSTICK_ANY = JOYSTICK_LEFT | JOYSTICK_RIGHT | JOYSTICK_UP | JOYSTICK_DOWN |
                   JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT,                    // Any joystick movement
    BUTTON_ANY = BUTTON_MENU | BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN | BUTTON_JOYSTICK | BUTTON_SELECT, // Any button press
    BUTTON_DIRECTIONAL = BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN,                                         // Any directional button (excludes menu, select and joystick buttons)

    // Directional input masks (joystick + button combinations)
    LEFT_ANY = JOYSTICK_LEFT | JOYSTICK_UP_LEFT | JOYSTICK_DOWN_LEFT | BUTTON_LEFT,      // Any leftward input
    RIGHT_ANY = JOYSTICK_RIGHT | JOYSTICK_UP_RIGHT | JOYSTICK_DOWN_RIGHT | BUTTON_RIGHT, // Any rightward input
    UP_ANY = JOYSTICK_UP | JOYSTICK_UP_LEFT | JOYSTICK_UP_RIGHT | BUTTON_UP,             // Any upward input
    DOWN_ANY = JOYSTICK_DOWN | JOYSTICK_DOWN_LEFT | JOYSTICK_DOWN_RIGHT | BUTTON_DOWN    // Any downward input
};

// Abstract base class for all screen implementations
class Screen
{
private:
    bool _active;     // Track whether this screen is currently active
    ILogger *_logger; // Logger instance for debugging output
    char *_title;     // Dynamic title buffer (allocated as needed)

    void _redrawAll();                              // Draw the screen to every enabled render target and push each
    void _setTitle(const char *title, bool inFlash); // Set the title from a text in RAM or, with inFlash, in flash; without memory for the copy it stays as it was

protected:
    virtual void _drawScreen() = 0; // Pure virtual: draw the whole screen on the display being drawn; open() and refresh() call it once per enabled render target

    const char *_logName() const;                                              // Name of this screen in a log line: its title, or "Unknown" without one
    void _logAllocFailure(const __FlashStringHelper *format) const;            // Log an error for an allocation that failed, unless there is no logger: a format with a place for the name of the screen, %s
    void _logAllocFailure(const __FlashStringHelper *format, int index) const; // The same for a format that has a place for an index behind the name, %d

public:
    Screen();                    // Default constructor initializes screen in inactive state, with the logger M1Shield has at that time
    virtual ~Screen();           // Virtual destructor ensures proper cleanup of derived classes
    bool isSmallDisplay() const; // Check if the current display is considered small (either dimension <= 128 pixels)

    void setLogger(ILogger &logger); // Set logger for debugging output
    ILogger *getLogger() const;      // Get logger instance

    // Title management
    void setTitle(const char *title);                 // Set the screen title/name
    void setTitle(String title);                      // Set the screen title from Arduino String object
    void setTitleF(const __FlashStringHelper *title); // Set the screen title from FlashString (F() macro)
    void clearTitle();                                // Clear the current title
    const char *getTitle() const;                     // Get current screen title

    bool isActive() const; // Check if this screen is currently active

    void refresh(); // Force a complete redraw of the screen content

    virtual bool open();  // Activate the screen and perform initial setup
    virtual void close(); // Deactivate the screen and perform cleanup

    virtual void loop() = 0; // Main update loop called every frame while screen is active

    // Handle user input events and return navigation result
    virtual Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0;

    Screen(const Screen &) = delete;            // Disable copy constructor to prevent screen duplication
    Screen &operator=(const Screen &) = delete; // Disable copy assignment to prevent screen duplication
};

#endif /* SCREEN_H */
