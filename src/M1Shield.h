/*
 * M1Shield.h - Hardware abstraction layer for TRS-80 Model I Arduino Shield
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef M1_SHIELD_H
#define M1_SHIELD_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include "M1Version.h"
#include "Screen.h"
#include "InputKernel.h"
#include "DisplayProvider.h"
#include "ILogger.h"
#include "RenderManager.h"
#include "DisplayRenderTarget.h"

enum SDCardStatus : uint8_t; // Defined in SDCard.h, which a sketch that calls the SD methods below includes

// RGB LED color enumeration for status indication
enum LEDColor
{
    COLOR_OFF,     // LED turned off
    COLOR_RED,     // Red color - typically for errors or alerts
    COLOR_GREEN,   // Green color - typically for success or ready states
    COLOR_BLUE,    // Blue color - typically for information or processing
    COLOR_YELLOW,  // Yellow color - typically for warnings
    COLOR_MAGENTA, // Magenta color - typically for special states
    COLOR_CYAN,    // Cyan color - typically for active operations
    COLOR_WHITE,   // White color - maximum brightness
};

// Hardware abstraction layer for the TRS-80 Model I Arduino Shield
class M1ShieldClass
{
    friend class ContentScreen; // Calls _wasJoystickMovedAside() and _pollPresses()

private:
    Screen *_screen;                   // Currently active screen
    Screen *_pendingScreen;            // Screen asked for that has not taken over yet, nullptr when none
    ILogger *_logger;                  // Logger instance for debugging output
    RenderManager _renderManager;      // Manages multiple render targets
    DisplayRenderTarget *_displayTarget; // Display render target (automatically created)

    InputState _input; // Debouncing state of the buttons and repeat state of the direction buttons and the joystick

    bool _activeJoystick; // True if joystick is currently active

    uint8_t _screenCallDepth; // Calls into the current screen that have not returned yet

    bool _isButtonDown(InputButton button) const; // Current level of a button, shared by every is*Pressed()
    bool _wasPressed(InputButton button);         // Edge detection shared by every was*Pressed()
    uint16_t _pollPresses(uint16_t actions);      // Poll once each the buttons named by their bits of ActionTaken, as was*Pressed() does, and return the bits of those that report a press
    JoystickDirection _wasJoystickMovedAside();   // As wasJoystickMoved(), for a direction with a left or right part: straight up or down is followed, not taken, and a lean from it into the diagonal beside it is a new direction

    bool _applyPendingScreen(const __FlashStringHelper *function); // Switch to the screen asked for, unless a call into the current one is still running; the log lines name the function, held in flash, that makes the switch
    void _releaseScreen();      // Close and delete the current screen, if there is one
    void _deleteScreen(Screen *screen); // Delete a screen that lies on the heap; one that does not, as a global or a local screen, is left as it is

    void _releaseDisplayTarget(); // Take the primary display target out of the registry and delete it, if there is one

    DisplayProvider *_primaryProvider() const; // The provider of the primary display target, that of begin(provider); nullptr without one
    RenderTarget *_drawTarget() const;         // The target the display accessors answer for: the active render target, else the primary display target; nullptr with neither

    bool _initPanel(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst, uint8_t index, const __FlashStringHelper *function, const __FlashStringHelper *suffix); // Register a target at an index and bring up its panel; logs why, for the function named in flash, when it cannot, with the text suffix, in flash, at the end of the line

    void _active() const;   // Set shield to active state (internal)
    void _inactive() const; // Set shield to inactive state (internal)

    void _renderAll(void (*draw)(void *context), void *context); // The loop of renderAll(): draw(context) once per enabled render target, or once in a pass that runs

public:
    M1ShieldClass(); // Default constructor initializes shield in uninitialized state

    // On the board main() never returns, so the global M1Shield is never
    // destroyed and the class has no destructor there: none is linked into a
    // sketch. A host build keeps it for the tests and the leak checker.
#ifndef __AVR__
    ~M1ShieldClass(); // Destructor performs cleanup of display and screen resources
#endif

    // The no-argument begin() is the standard initialization entry point and always safe to call: setup added to it reaches every sketch that calls it.
    // It does not initialize the display: begin(DisplayProvider &) does that, and calls this first.
    bool begin();                          // Initialize shield hardware (no display)
    bool begin(DisplayProvider &provider); // Initialize shield with custom display provider; false when the panel could not be created or registered

    void setLogger(ILogger &logger); // Set logger for debugging output
    ILogger *getLogger() const;      // Get logger instance

    void activateJoystick();   // Activate joystick input
    void deactivateJoystick(); // Deactivate joystick input
    bool isJoystickActive() const; // Check if joystick input is activated
    void dropHeldInput();          // A button or a direction of the stick that is held now, as the inputs were last read, sends nothing more to the screen until it has been let go

    bool isDisplayInitialized() const; // Check if display hardware was successfully initialized
    Adafruit_GFX &getGFX();            // Get reference to underlying graphics context; without a display, one of 0 by 0 pixels that draws nothing

    uint16_t getScreenWidth() const;  // Get display width in pixels
    uint16_t getScreenHeight() const; // Get display height in pixels

    DisplayProvider &getDisplayProvider() const; // Get reference to the display provider; without one, a provider of 0 by 0 pixels that does nothing

    bool display();                              // Update the display
    uint16_t convertColor(uint16_t color) const; // Convert a color value for the current display type
    bool isMonochrome() const;                   // Whether the current display only has lit and unlit pixels

    // setScreen() takes ownership of the screen and closes and deletes the current one before the new one opens. Asked for from inside
    // the current screen, also while it closes or is deleted, the switch waits until M1Shield's call into that screen has returned. A screen
    // whose open() fails stays the current one.
    bool setScreen(Screen *screen); // Set the active screen and perform transition
    Screen *getScreen() const;      // Get the active screen, nullptr when there is none; M1Shield keeps owning it, and it is deleted when the next screen takes over

    // The render-target registry. Its addRenderTarget() neither checks pins nor calls begin() on a target: it is for targets
    // that manage themselves, such as a serial mirror, and addDisplay() below is the way to add a display panel.
    RenderManager &getRenderManager(); // Get reference to render manager

    // Initialize an additional display panel and register it as a render target, which the caller keeps owning; false, with nothing registered,
    // when the panel cannot be created, a pin belongs to the Model 1 bus, to the shield, or to the Serial port or the I2C bus while
    // that is switched on, one pin is given for two lines, or the target is registered already or eight targets are. Pass -1 for a
    // pin the panel does not have.
    bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1);

    // Run a drawing operation once per enabled render target, primary last and with text wrap off; inside it M1Shield's display accessors
    // resolve to the target being drawn. The callable ends with M1Shield.display(), which inside a pass pushes only the target being
    // drawn. A nested call draws once, on the target of the outer pass.
    // IMPORTANT: resolve getGFX(), sizes and colors inside the callable; one taken outside is the primary's, so every target draws into the primary.
    // A local captured by reference to collect a result over the targets is safe: the callable runs before renderAll() returns.
    template <typename DrawFn>
    void renderAll(DrawFn draw)
    {
        // The loop is _renderAll(), once in the sketch for every caller; it
        // reaches the callable through a function that calls it
        _renderAll([](void *context)
                   { (*static_cast<DrawFn *>(context))(); },
                   &draw);
    }

    void setLEDColor(uint8_t r, uint8_t g, uint8_t b) const;         // Set RGB LED color using individual channel control
    void setLEDColor(LEDColor color, uint8_t intensity = 255) const; // Set RGB LED color using predefined color enumeration

    // Button state detection methods

    bool isMenuPressed() const; // Check current menu button state (non-consuming)
    bool wasMenuPressed();      // Check and consume menu button press event

    bool isSelectPressed() const; // Check current select button state (non-consuming)
    bool wasSelectPressed();      // Check and consume select button press event

    bool isLeftPressed() const; // Check current left button state (non-consuming)
    bool wasLeftPressed();      // Check and consume left button press event

    bool isRightPressed() const; // Check current right button state (non-consuming)
    bool wasRightPressed();      // Check and consume right button press event

    bool isUpPressed() const; // Check current up button state (non-consuming)
    bool wasUpPressed();      // Check and consume up button press event

    bool isDownPressed() const; // Check current down button state (non-consuming)
    bool wasDownPressed();      // Check and consume down button press event

    bool isJoystickPressed() const; // Check current joystick button state (non-consuming)
    bool wasJoystickPressed();      // Check and consume joystick button press event

    JoystickDirection getJoystickDirection() const; // Get current joystick directional state
    JoystickDirection wasJoystickMoved();           // Check and consume a direction the stick has newly entered, with the hysteresis of loop(); CENTER when none, or while the joystick is not active
    bool isJoystickCentered() const;                // Check if joystick is in center (rest) position
    uint8_t getJoystickX() const;                   // Get joystick X-axis position: the analog reading (0-1023) scaled to 0-255
    uint8_t getJoystickY() const;                   // Get joystick Y-axis position: the analog reading (0-1023) scaled to 0-255

    // ========== Cassette Interface Methods ==========
    // WARNING: Incorrect usage can damage your Arduino!
    // CR1 and CR2 are the two contacts of the Model I's motor relay and are joined whenever it closes.

    void setCR1Mode(bool isOutput) const; // Configure CR1 pin as input or output; an output only while CR2 is an input, else refused with an error
    void setCR2Mode(bool isOutput) const; // Configure CR2 pin as input or output; an output only while CR1 is an input, else refused with an error

    void writeCR1(bool value) const; // Write digital value to CR1 pin (when configured as output)
    void writeCR2(bool value) const; // Write digital value to CR2 pin (when configured as output)

    bool readCR1() const; // Read digital value from CR1 pin (when configured as input)
    bool readCR2() const; // Read digital value from CR2 pin (when configured as input)

    void writeCassetteIn(uint8_t value) const; // Write a digital level to Model 1 cassette input (A14, a pin without PWM): LOW below 128, HIGH from 128 on
    uint16_t readCassetteOut() const;          // Read analog value from Model 1 cassette output (A15)

    // ========== SD Card Methods ==========
    uint8_t getSDCardSelectPin() const;   // Get SD card chip select pin number
    bool isSDCardInserted() const;        // Check if SD card is inserted and can be initialized; needs #include <SDCard.h> in the sketch
    SDCardStatus getSDCardStatus() const; // Get what the SD card amounts to: ok, no card, a card that does not answer correctly or no FAT volume (values in SDCard.h); needs #include <SDCard.h> in the sketch

    // ========== Buzzer Methods ==========
    void buzzerOn() const;                    // Activate buzzer sound
    void buzzerOff() const;                   // Deactivate buzzer sound
    void buzz(unsigned int durationMs) const; // Buzz for specified duration in milliseconds

    void loop(); // Main update loop for shield operations

    M1ShieldClass(const M1ShieldClass &) = delete;            // Disable copy constructor - shield manages hardware resources
    M1ShieldClass &operator=(const M1ShieldClass &) = delete; // Disable copy assignment - shield manages hardware resources
};

extern M1ShieldClass M1Shield; // Global M1Shield instance for hardware access

#endif /* M1_SHIELD_H */
