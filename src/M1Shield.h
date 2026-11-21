/*
 * M1Shield.h - Hardware abstraction layer for TRS-80 Model I Arduino Shield
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#ifndef M1SHIELD_H
#define M1SHIELD_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include "M1Version.h"
#include "Screen.h"
#include "InputKernel.h"
#include "DisplayProvider.h"
#include "ILogger.h"
#include "RenderManager.h"
#include "DisplayRenderTarget.h"

enum SDCardStatus : uint8_t; // Defined in SDCard.h, which a sketch includes to name the values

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
private:
    Screen *_screen;                   // Currently active screen
    Screen *_pendingScreen;            // Screen asked for that has not taken over yet, nullptr when none
    DisplayProvider *_displayProvider; // Display provider instance
    ILogger *_logger;                  // Logger instance for debugging output
    RenderManager _renderManager;      // Manages multiple render targets
    DisplayRenderTarget *_displayTarget; // Display render target (automatically created)

    InputState _input; // Debouncing state of the buttons and repeat state of the direction buttons and the joystick

    // Display properties
    uint16_t _screenWidth;  // Display width in pixels
    uint16_t _screenHeight; // Display height in pixels

    bool _activeJoystick; // True if joystick is currently active

    uint8_t _screenCallDepth; // Calls into the current screen that have not returned yet

    bool _isButtonDown(InputButton button) const; // Current level of a button, shared by every is*Pressed()
    bool _wasPressed(InputButton button);         // Edge detection shared by every was*Pressed()

    bool _applyPendingScreen(); // Switch to the screen asked for, unless a call into the current one is still running
    void _releaseScreen();      // Close and delete the current screen, if there is one

    void _releaseDisplayTarget(); // Take the primary display target out of the registry and delete it, if there is one

    bool _initPanel(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst, uint8_t index); // Register a target at an index and bring up its panel; logs why when it cannot

    void _active() const;   // Set shield to active state (internal)
    void _inactive() const; // Set shield to inactive state (internal)

public:
    M1ShieldClass(); // Default constructor initializes shield in uninitialized state

    ~M1ShieldClass(); // Destructor performs cleanup of display and screen resources

    // Standard initialization entry point. Always safe to call; shared setup
    // added here in future releases reaches existing sketches unchanged.
    // Does not initialize the display - begin(DisplayProvider &) does that,
    // and calls this first.
    bool begin();                          // Initialize shield hardware (no display)
    bool begin(DisplayProvider &provider); // Initialize shield with custom display provider; false when the panel could not be created or registered

    void setLogger(ILogger &logger); // Set logger for debugging output
    ILogger *getLogger() const;      // Get logger instance

    void activateJoystick();   // Activate joystick input
    void deactivateJoystick(); // Deactivate joystick input
    bool isJoystickActive() const; // Check if joystick input is activated

    bool isDisplayInitialized() const; // Check if display hardware was successfully initialized
    Adafruit_GFX &getGFX();            // Get reference to underlying graphics context; without a display, one of 0 by 0 pixels that draws nothing

    uint16_t getScreenWidth() const;  // Get display width in pixels
    uint16_t getScreenHeight() const; // Get display height in pixels

    DisplayProvider &getDisplayProvider() const; // Get reference to the display provider; without one, a provider of 0 by 0 pixels that does nothing

    bool display();                        // Update the display
    uint16_t convertColor(uint16_t color); // Convert a color value for the current display type
    bool isMonochrome() const;             // Whether the current display only has lit and unlit pixels

    // Takes ownership of the screen. The current screen is closed and deleted
    // before the new one opens. Asked for from inside the current screen, the
    // switch waits until M1Shield's call into that screen has returned. A
    // screen whose open() fails stays the current one and keeps the buttons.
    bool setScreen(Screen *screen); // Set the active screen and perform transition
    Screen *getScreen() const;      // Get the active screen, nullptr when there is none; M1Shield keeps owning it, and it is deleted when the next screen takes over

    // The render-target registry. addRenderTarget() on it does not validate a
    // reset pin or call begin() on the target -- addDisplay() above is the door
    // for a display panel; use this one for targets that manage themselves,
    // such as a serial mirror.
    RenderManager &getRenderManager(); // Get reference to render manager

    // Initialize an additional display panel and register it as a render
    // target, so the UI is drawn to it as well as to the primary panel.
    //
    // The caller owns the target and its provider; neither is deleted here.
    // Returns false without registering anything if the panel fails to
    // initialize, so a half-set-up target can never end up in the manager.
    // A pin of the Model 1 bus or one the shield uses itself is refused
    // before anything is driven; pass -1 for a pin the panel does not have.
    bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1);

    // Run a drawing operation once per enabled render target.
    //
    // Inside the callable, M1Shield's display accessors resolve to the target
    // being drawn, so existing drawing code reaches every target unchanged.
    // The callable is responsible for pushing what it drew, so end it with
    // M1Shield.display().
    //
    // Targets are visited in reverse registration order, primary last, so any
    // state the drawing mutates ends the pass holding the primary's values.
    // A nested call draws once against the target the outer pass nominated.
    //
    // Text wrap is switched off on each target before it is drawn. The UI
    // cuts its own text off at the edge; a target that wraps would spill it
    // onto the row below.
    //
    // IMPORTANT: never capture by reference, and never let an Adafruit_GFX
    // reference cross into the callable. Resolve getGFX() *inside* it -
    // otherwise every target draws into the primary's canvas, and it compiles
    // cleanly while doing so.
    template <typename DrawFn>
    void renderAll(DrawFn draw)
    {
        if (_renderManager.inRenderPass())
        {
            draw(); // Nested: a target is already nominated
            return;
        }

        for (uint8_t i = _renderManager.getRenderTargetCount(); i-- > 0;)
        {
            RenderTarget *target = _renderManager.getRenderTarget(i);
            if (!target || !target->isEnabled())
            {
                continue;
            }

            _renderManager.beginRenderPass(target);
            target->getGFX().setTextWrap(false);
            draw();
        }

        _renderManager.endRenderPass();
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
    bool isJoystickCentered() const;                // Check if joystick is in center (rest) position
    uint8_t getJoystickX() const;                   // Get raw joystick X-axis position
    uint8_t getJoystickY() const;                   // Get raw joystick Y-axis position

    // ========== Cassette Interface Methods ==========
    // WARNING: Incorrect usage can damage your Arduino!
    // CR1 and CR2 may be connected together on some systems.

    void setCR1Mode(bool isOutput) const; // Configure CR1 pin as input or output
    void setCR2Mode(bool isOutput) const; // Configure CR2 pin as input or output

    void writeCR1(bool value) const; // Write digital value to CR1 pin (when configured as output)
    void writeCR2(bool value) const; // Write digital value to CR2 pin (when configured as output)

    bool readCR1() const; // Read digital value from CR1 pin (when configured as input)
    bool readCR2() const; // Read digital value from CR2 pin (when configured as input)

    void writeCassetteIn(uint8_t value) const; // Write analog value to Model 1 cassette input (A14)
    uint16_t readCassetteOut() const;          // Read analog value from Model 1 cassette output (A15)

    // ========== SD Card Methods ==========
    uint8_t getSDCardSelectPin() const;   // Get SD card chip select pin number
    bool isSDCardInserted() const;        // Check if SD card is inserted and can be initialized
    SDCardStatus getSDCardStatus() const; // Get what the SD card amounts to: ok, no card, a card that does not answer correctly or no FAT volume (values in SDCard.h)

    // ========== Buzzer Methods ==========
    void buzzerOn() const;                    // Activate buzzer sound
    void buzzerOff() const;                   // Deactivate buzzer sound
    void buzz(unsigned int durationMs) const; // Buzz for specified duration in milliseconds

    void loop(); // Main update loop for shield operations

private:
    M1ShieldClass(const M1ShieldClass &) = delete;            // Disable copy constructor - shield manages hardware resources
    M1ShieldClass &operator=(const M1ShieldClass &) = delete; // Disable copy assignment - shield manages hardware resources
};

extern M1ShieldClass M1Shield; // Global M1Shield instance for hardware access

#endif /* M1SHIELD_H */