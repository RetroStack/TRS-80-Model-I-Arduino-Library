/*
 * M1Shield.cpp - Hardware abstraction layer for Arduino shield
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

#include "M1Shield.h"
#include <Adafruit_GFX.h>
#include <SPI.h>
#include <Arduino.h>
#include "Model1.h"
#include "SDCard.h"

// RGB LED pin assignments
constexpr uint8_t PIN_ACTIVE_LED = 13; // Activity indicator LED pin
constexpr uint8_t PIN_LED_BLUE = 10;   // Blue channel of RGB LED
constexpr uint8_t PIN_LED_GREEN = 11;  // Green channel of RGB LED
constexpr uint8_t PIN_LED_RED = 12;    // Red channel of RGB LED

// Button pins
constexpr uint8_t PIN_MENU = 41;
constexpr uint8_t PIN_SELECT = 40;
constexpr uint8_t PIN_LEFT = A8;
constexpr uint8_t PIN_RIGHT = A9;
constexpr uint8_t PIN_DOWN = A10;
constexpr uint8_t PIN_UP = A11;

// Joystick pins
constexpr uint8_t PIN_JOYSTICK_BUTTON = 39;
constexpr uint8_t PIN_JOYSTICK_X = A12;
constexpr uint8_t PIN_JOYSTICK_Y = A13;

// Display pin definitions
constexpr int8_t PIN_TFT_CS = 9;   // Chip Select
constexpr int8_t PIN_TFT_DC = 8;   // Data/Command
constexpr int8_t PIN_TFT_RST = 38; // Reset pin (-1 if not used)

// Cassette interface pins
constexpr uint8_t PIN_CR1 = 43;       // Cassette Remote 1 (configurable input/output)
constexpr uint8_t PIN_CR2 = 42;       // Cassette Remote 2 (configurable input/output)
constexpr uint8_t PIN_CASS_IN = A14;  // Cassette input from the perspective of the Model 1
constexpr uint8_t PIN_CASS_OUT = A15; // Cassette output from the perspective of the Model 1

constexpr uint8_t PIN_BUZZER = 4; // Buzzer

// A button: the pin it is read on and the action its press sends to a screen
struct ButtonEntry
{
    uint8_t pin;
    ActionTaken action;
};

// The buttons in the order of InputButton, kept in flash
static const ButtonEntry BUTTONS[INPUT_BUTTON_COUNT] PROGMEM = {
    {PIN_JOYSTICK_BUTTON, BUTTON_JOYSTICK},
    {PIN_MENU, BUTTON_MENU},
    {PIN_SELECT, BUTTON_SELECT},
    {PIN_LEFT, BUTTON_LEFT},
    {PIN_RIGHT, BUTTON_RIGHT},
    {PIN_UP, BUTTON_UP},
    {PIN_DOWN, BUTTON_DOWN},
};

static_assert(INPUT_BUTTON_JOYSTICK == 0 && INPUT_BUTTON_MENU == 1 && INPUT_BUTTON_SELECT == 2 && INPUT_BUTTON_LEFT == 3 &&
                  INPUT_BUTTON_RIGHT == 4 && INPUT_BUTTON_UP == 5 && INPUT_BUTTON_DOWN == 6 && INPUT_BUTTON_COUNT == 7,
              "BUTTONS is not in the order of InputButton");

// The action a direction of the stick is sent to a screen as: the bit of its number less one
constexpr uint16_t joystickAction(JoystickDirection direction)
{
    return (direction == CENTER) ? 0 : (uint16_t)(1u << (direction - 1));
}

static_assert(joystickAction(LEFT) == JOYSTICK_LEFT && joystickAction(RIGHT) == JOYSTICK_RIGHT &&
                  joystickAction(UP) == JOYSTICK_UP && joystickAction(DOWN) == JOYSTICK_DOWN &&
                  joystickAction(UP_LEFT) == JOYSTICK_UP_LEFT && joystickAction(UP_RIGHT) == JOYSTICK_UP_RIGHT &&
                  joystickAction(DOWN_LEFT) == JOYSTICK_DOWN_LEFT && joystickAction(DOWN_RIGHT) == JOYSTICK_DOWN_RIGHT,
              "JoystickDirection and the joystick bits of ActionTaken do not line up");

// The actions one pass over the inputs sends to a screen
static ActionTaken actionOf(const InputEvents &events)
{
    uint16_t action = joystickAction(events.direction);

    for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
    {
        if (events.pressed & (1u << button))
        {
            action |= pgm_read_word(&BUTTONS[button].action);
        }
    }

    return static_cast<ActionTaken>(action);
}

// Define global instance
M1ShieldClass M1Shield;

// Constructor - Initialize M1Shield with default values
M1ShieldClass::M1ShieldClass() : _screen(nullptr),
                                 _pendingScreen(nullptr),
                                 _displayProvider(nullptr),
                                 _logger(nullptr),
                                 _displayTarget(nullptr),
                                 _input(),
                                 _screenWidth(0),
                                 _screenHeight(0),
                                 _activeJoystick(false),
                                 _screenCallDepth(0)
{
}

// Destructor - Clean up screen and display resources
M1ShieldClass::~M1ShieldClass()
{
    // Close and delete the current screen if it exists
    if (_screen)
    {
        _screen->close();
        delete _screen;
        _screen = nullptr;
    }

    // Clean up display render target
    if (_displayTarget)
    {
        _renderManager.removeRenderTarget(_displayTarget);
        delete _displayTarget;
        _displayTarget = nullptr;
    }

    // Clean up display instance if it exists through the provider
    if (_displayProvider)
    {
        _displayProvider->destroy();
    }
}

// Initialize the shield hardware that does not depend on a display.
//
// This no-argument overload is the library's standard initialization entry
// point. It is always safe to call, and shared setup added here in future
// releases reaches existing sketches without changing their call sites -
// which is why it exists even when its body is trivial.
//
// It deliberately does not touch the display; use begin(DisplayProvider &)
// for that. begin(DisplayProvider &) calls this first.
bool M1ShieldClass::begin()
{
    pinMode(PIN_ACTIVE_LED, OUTPUT);
    _inactive();

    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_BLUE, OUTPUT);
    setLEDColor(LEDColor::COLOR_OFF);

    pinMode(PIN_MENU, INPUT_PULLUP);
    pinMode(PIN_SELECT, INPUT_PULLUP);
    pinMode(PIN_LEFT, INPUT_PULLUP);
    pinMode(PIN_RIGHT, INPUT_PULLUP);
    pinMode(PIN_DOWN, INPUT_PULLUP);
    pinMode(PIN_UP, INPUT_PULLUP);

    pinMode(PIN_JOYSTICK_BUTTON, INPUT_PULLUP);
    pinMode(PIN_JOYSTICK_X, INPUT);
    pinMode(PIN_JOYSTICK_Y, INPUT);

    pinMode(PIN_BUZZER, OUTPUT);

    return true;
}

// Initialize M1Shield with display provider and configure pins
bool M1ShieldClass::begin(DisplayProvider &provider)
{
    // Shared, display-independent initialization
    begin();

    // Initialize display with error handling
    // Manual Reset Sequence
    if (PIN_TFT_RST >= 0)
    {
        pinMode(PIN_TFT_RST, OUTPUT);
        digitalWrite(PIN_TFT_RST, LOW);
        delay(50);
        digitalWrite(PIN_TFT_RST, HIGH);
        delay(50);
    }

    bool success = provider.create(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

    if (!success)
    {
        if (_logger)
        {
            _logger->errF(F("M1Shield: Failed to initialize display provider"));
        }
        return false;
    }

    _displayProvider = &provider;

    // Adafruit_GFX wraps text at the screen edge by default, so anything wider
    // than the panel spilled onto the row below instead of being clipped. Every
    // region here manages its own truncation, so wrapping is never wanted.
    provider.getGFX().setTextWrap(false);

    // Initialize display based on the selected type
    _screenWidth = provider.getScreenWidth();
    _screenHeight = provider.getScreenHeight();

    // Create and add display render target
    if (_displayTarget)
    {
        _renderManager.removeRenderTarget(_displayTarget);
        delete _displayTarget;
    }
    
    // Index 0, not the tail: removing and re-appending demoted the panel below
    // any target registered in between, and target 0 is the layout authority --
    // the whole UI would reflow to the secondary panel's geometry.
    _displayTarget = new DisplayRenderTarget(provider);
    if (_displayTarget && _renderManager.insertRenderTarget(_displayTarget, 0))
    {
        if (_logger)
        {
            _logger->infoF(F("M1Shield: Display render target created and added"));
        }
    }
    else
    {
        if (_logger)
        {
            _logger->warnF(F("M1Shield: Failed to create or add display render target"));
        }
        if (_displayTarget)
        {
            delete _displayTarget;
            _displayTarget = nullptr;
        }
    }

    if (_logger)
    {
        _logger->infoF(F("M1Shield: Display initialized successfully (%dx%d)"), _screenWidth, _screenHeight);
    }

    return success;
}

// Enable joystick input processing
void M1ShieldClass::activateJoystick()
{
    _activeJoystick = true;
}

// Disable joystick input processing
void M1ShieldClass::deactivateJoystick()
{
    _activeJoystick = false;
}

// Check if display has been properly initialized
bool M1ShieldClass::isDisplayInitialized() const
{
    // Answered from _displayProvider while getGFX() answered from the render
    // manager, so the two could disagree once a target was registered or its
    // provider swapped. Both now ask the manager.
    RenderTarget *active = _renderManager.getActiveTarget();
    if (active != nullptr)
    {
        return active->getScreenWidth() > 0 && active->getScreenHeight() > 0;
    }

    return (_displayProvider != nullptr && _screenWidth > 0 && _screenHeight > 0);
}

// Get reference to the Adafruit_GFX display object.
// Drawing goes through the primary render target; the provider is only used
// before begin() has registered one.
Adafruit_GFX &M1ShieldClass::getGFX()
{
    RenderTarget *target = _renderManager.getActiveTarget();
    if (target)
    {
        return target->getGFX();
    }

    if (!_displayProvider)
    {
        if (_logger)
        {
            _logger->errF(F("M1Shield: Attempted to get GFX without initialized display provider"));
        }
        // This will likely cause a crash, but at least we log it
    }
    return _displayProvider->getGFX();
}

// Get display screen width in pixels
uint16_t M1ShieldClass::getScreenWidth() const
{
    RenderTarget *target = _renderManager.getActiveTarget();
    return target ? target->getScreenWidth() : _screenWidth;
}

// Get display screen height in pixels
uint16_t M1ShieldClass::getScreenHeight() const
{
    RenderTarget *target = _renderManager.getActiveTarget();
    return target ? target->getScreenHeight() : _screenHeight;
}

// Get reference to the display provider
DisplayProvider &M1ShieldClass::getDisplayProvider() const
{
    // Every sibling accessor resolves through the active render target; this
    // one answered from _displayProvider unconditionally, so under a render
    // pass on a second panel it returned the primary's provider while
    // getScreenWidth() beside it returned the secondary's width.
    RenderTarget *active = _renderManager.getActiveTarget();
    if (active != nullptr)
    {
        DisplayProvider *provider = active->getProvider();
        if (provider != nullptr)
        {
            return *provider;
        }
    }

    if (!_displayProvider)
    {
        if (_logger)
        {
            _logger->errF(F("M1Shield: Attempted to get display provider that is not initialized"));
        }
        // This will likely cause a crash, but at least we log it
    }
    return *_displayProvider;
}

// Set the logger for debugging and information output
void M1ShieldClass::setLogger(ILogger &logger)
{
    _logger = &logger;
}

// Get the current logger instance
ILogger *M1ShieldClass::getLogger() const
{
    return _logger;
}

// Update display with current frame buffer contents.
//
// Inside a render pass this pushes only the target currently being drawn -
// pushing the others would transfer targets that have not been drawn yet this
// frame, and would touch a second device's bus while the current one holds an
// open SPI transaction. Outside a pass it pushes every enabled target, which
// is the documented behaviour and is byte-identical to the single-target case.
bool M1ShieldClass::display()
{
    RenderTarget *pass = _renderManager.getPassTarget();
    if (pass)
    {
        return pass->display();
    }

    if (_renderManager.getRenderTargetCount() > 0)
    {
        bool result = _renderManager.displayAll();
        if (!result && _logger)
        {
            _logger->warnF(F("M1Shield: Display update failed"));
        }
        return result;
    }

    if (_logger)
    {
        _logger->warnF(F("M1Shield: Attempted to update display without initialized display provider"));
    }
    return false;
}

// Convert color from RGB to display format
uint16_t M1ShieldClass::convertColor(uint16_t color)
{
    RenderTarget *target = _renderManager.getActiveTarget();
    if (target)
    {
        return target->convertColor(color);
    }
    if (_displayProvider)
    {
        return _displayProvider->convertColor(color);
    }
    return color; // Return original color if no display provider
}

// Whether the display being drawn only has lit and unlit pixels
bool M1ShieldClass::isMonochrome() const
{
    RenderTarget *target = _renderManager.getActiveTarget();
    if (target)
    {
        return target->isMonochrome();
    }
    if (_displayProvider)
    {
        return _displayProvider->isMonochrome();
    }
    return false; // No display, so nothing to adapt to
}

// Set and switch to a new screen, replacing the current one
//
// Ownership of the screen passes to M1Shield. Called while no method of the
// current screen is running, the switch is complete on return and the result
// is that of open(). Called from inside the current screen, the switch waits
// until M1Shield's call into that screen has returned, because the switch
// deletes that screen; the result is then true.
bool M1ShieldClass::setScreen(Screen *screen)
{
    if (!screen)
    {
        if (_logger)
        {
            _logger->warnF(F("M1Shield: Attempted to set null screen"));
        }
        return false;
    }

    // Already the current screen, or already about to become it
    if (screen == _screen || screen == _pendingScreen)
    {
        return true;
    }

    // Automatically propagate logger from M1Shield to screen if screen doesn't have one
    if (_logger && !screen->getLogger())
    {
        screen->setLogger(*_logger);
    }

    // The last screen asked for wins. One that it overtakes was never opened.
    delete _pendingScreen;
    _pendingScreen = screen;

    if (_screenCallDepth > 0)
    {
        return true;
    }

    return _applyPendingScreen();
}

// Switch to the screen that was asked for
//
// Nothing happens while a call into the current screen is still running. The
// current screen is closed and deleted before the new one opens, so that the
// two never hold their memory together. A screen may ask for a further one
// while it closes or opens, hence the loop. Returns whether the screen that
// took over opened.
bool M1ShieldClass::_applyPendingScreen()
{
    bool opened = true;

    while (_screenCallDepth == 0 && _pendingScreen != nullptr)
    {
        if (_screen)
        {
            if (_logger)
            {
                // Log screen closing with title if available
                const char *title = _screen->getTitle();
                if (title)
                {
                    _logger->infoF(F("M1Shield: Closing screen '%s'"), title);
                }
                else
                {
                    _logger->infoF(F("M1Shield: Closing current screen"));
                }
            }

            _screenCallDepth++;
            _screen->close();
            _screenCallDepth--;

            delete _screen;
        }

        _screen = _pendingScreen;
        _pendingScreen = nullptr;

        // A stick that is still held acted on the screen before, not on this one
        inputDropHeld(_input);

        // Log new screen opening with context if available
        if (_logger)
        {
            const char *title = _screen->getTitle();
            if (title)
            {
                _logger->infoF(F("M1Shield: Opening screen '%s'"), title);
            }
            else
            {
                _logger->infoF(F("M1Shield: Opening new screen"));
            }
        }

        _screenCallDepth++;
        opened = _screen->open();
        if (!opened)
        {
            // The screen stays the current one. Activated and drawn as it is,
            // it has the buttons and can be left again.
            _screen->Screen::open();
        }
        _screenCallDepth--;

        if (_logger)
        {
            if (opened)
            {
                _logger->infoF(F("M1Shield: Screen transition completed successfully"));
            }
            else
            {
                _logger->errF(F("M1Shield: Failed to open new screen"));
            }
        }
    }

    return opened;
}

// Get reference to render manager
// Initialize and register an additional display panel
bool M1ShieldClass::addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst)
{
    // Sharing the primary's reset line would reset the primary panel: the
    // Adafruit driver toggles reset unconditionally while initializing, and
    // nothing re-initializes the primary afterwards, so it would go blank.
    if (rst >= 0 && rst == PIN_TFT_RST)
    {
        if (_logger)
        {
            _logger->errF(F("M1Shield: Additional display cannot share the primary reset pin"));
        }
        return false;
    }

    if (!target.begin(cs, dc, rst))
    {
        if (_logger)
        {
            _logger->errF(F("M1Shield: Failed to initialize additional display"));
        }
        return false;
    }

    if (!_renderManager.addRenderTarget(&target))
    {
        if (_logger)
        {
            _logger->errF(F("M1Shield: No room to register additional render target"));
        }
        return false;
    }

    if (_logger)
    {
        _logger->infoF(F("M1Shield: Added render target '%s'"), target.getName());
    }

    return true;
}

RenderManager &M1ShieldClass::getRenderManager()
{
    return _renderManager;
}

// Set active LED state
void M1ShieldClass::_active() const
{
    digitalWrite(PIN_ACTIVE_LED, LOW);
}

// Set inactive LED state
void M1ShieldClass::_inactive() const
{
    digitalWrite(PIN_ACTIVE_LED, HIGH);
}

// Set RGB LED color using individual channel values
void M1ShieldClass::setLEDColor(uint8_t r, uint8_t g, uint8_t b) const
{
    analogWrite(PIN_LED_RED, 255 - r);
    analogWrite(PIN_LED_GREEN, 255 - g);
    analogWrite(PIN_LED_BLUE, 255 - b);
}

// Set RGB LED color using predefined color constants
void M1ShieldClass::setLEDColor(LEDColor color, uint8_t intensity) const
{
    // The header declares this with `intensity = 255` and says nothing about it
    // being inert, so a caller passing 64 got full brightness and no
    // diagnostic. Scale the channels instead of discarding it.
    const uint8_t full = intensity;
    switch (color)
    {
    case LEDColor::COLOR_OFF:
        setLEDColor(0, 0, 0);
        break;
    case LEDColor::COLOR_RED:
        setLEDColor(full, 0, 0);
        break;
    case LEDColor::COLOR_GREEN:
        setLEDColor(0, full, 0);
        break;
    case LEDColor::COLOR_BLUE:
        setLEDColor(0, 0, full);
        break;
    case LEDColor::COLOR_YELLOW:
        setLEDColor(full, full, 0);
        break;
    case LEDColor::COLOR_MAGENTA:
        setLEDColor(full, 0, full);
        break;
    case LEDColor::COLOR_CYAN:
        setLEDColor(0, full, full);
        break;
    case LEDColor::COLOR_WHITE:
        setLEDColor(full, full, full);
        break;
    }
}

// Check if a button reads as held down at this moment
bool M1ShieldClass::_isButtonDown(InputButton button) const
{
    return (digitalRead(pgm_read_byte(&BUTTONS[button].pin)) == LOW);
}

// Edge-detect one button, advancing its stored state
bool M1ShieldClass::_wasPressed(InputButton button)
{
    return inputButtonStep(_input, button, _isButtonDown(button), (uint16_t)millis());
}

// --- Button Input ---

// Check if menu button is currently pressed
bool M1ShieldClass::isMenuPressed() const
{
    return _isButtonDown(INPUT_BUTTON_MENU);
}

// Check if menu button was just pressed (debounced)
bool M1ShieldClass::wasMenuPressed()
{
    return _wasPressed(INPUT_BUTTON_MENU);
}

// Check if select button is currently pressed
bool M1ShieldClass::isSelectPressed() const
{
    return _isButtonDown(INPUT_BUTTON_SELECT);
}

// Check if select button was just pressed (debounced)
bool M1ShieldClass::wasSelectPressed()
{
    return _wasPressed(INPUT_BUTTON_SELECT);
}

// Check if left button is currently pressed
bool M1ShieldClass::isLeftPressed() const
{
    return _isButtonDown(INPUT_BUTTON_LEFT);
}

// Check if left button was just pressed (debounced)
bool M1ShieldClass::wasLeftPressed()
{
    return _wasPressed(INPUT_BUTTON_LEFT);
}

// Check if right button is currently pressed
bool M1ShieldClass::isRightPressed() const
{
    return _isButtonDown(INPUT_BUTTON_RIGHT);
}

// Check if right button was just pressed (debounced)
bool M1ShieldClass::wasRightPressed()
{
    return _wasPressed(INPUT_BUTTON_RIGHT);
}

// Check if up button is currently pressed
bool M1ShieldClass::isUpPressed() const
{
    return _isButtonDown(INPUT_BUTTON_UP);
}

// Check if up button was just pressed (debounced)
bool M1ShieldClass::wasUpPressed()
{
    return _wasPressed(INPUT_BUTTON_UP);
}

// Check if down button is currently pressed
bool M1ShieldClass::isDownPressed() const
{
    return _isButtonDown(INPUT_BUTTON_DOWN);
}

// Check if down button was just pressed (debounced)
bool M1ShieldClass::wasDownPressed()
{
    return _wasPressed(INPUT_BUTTON_DOWN);
}

// --- Joystick Input ---

// Check if joystick button is currently pressed
bool M1ShieldClass::isJoystickPressed() const
{
    return _isButtonDown(INPUT_BUTTON_JOYSTICK);
}

// Check if joystick button was just pressed (debounced)
bool M1ShieldClass::wasJoystickPressed()
{
    return _wasPressed(INPUT_BUTTON_JOYSTICK);
}

// Get joystick direction based on analog position
JoystickDirection M1ShieldClass::getJoystickDirection() const
{
    uint8_t x = getJoystickX();
    uint8_t y = getJoystickY();

    return inputJoystickDirection(x, y);
}

// Check if joystick is in center position
bool M1ShieldClass::isJoystickCentered() const
{
    return getJoystickDirection() == CENTER;
}

// Get joystick X-axis position (0-255 scaled to 0-63)
uint8_t M1ShieldClass::getJoystickX() const
{
    return analogRead(PIN_JOYSTICK_X) >> 2;
}

// Get joystick Y-axis position (0-255 scaled to 0-63)
uint8_t M1ShieldClass::getJoystickY() const
{
    return analogRead(PIN_JOYSTICK_Y) >> 2;
}

// ========== Cassette Interface Implementation ==========

// Configure CR1 pin as input or output
void M1ShieldClass::setCR1Mode(bool isOutput) const
{
    pinMode(PIN_CR1, isOutput ? OUTPUT : INPUT);
}

// Configure CR2 pin as input or output
void M1ShieldClass::setCR2Mode(bool isOutput) const
{
    pinMode(PIN_CR2, isOutput ? OUTPUT : INPUT);
}

// Write digital value to CR1 pin
void M1ShieldClass::writeCR1(bool value) const
{
    digitalWrite(PIN_CR1, value ? HIGH : LOW);
}

// Write digital value to CR2 pin
void M1ShieldClass::writeCR2(bool value) const
{
    digitalWrite(PIN_CR2, value ? HIGH : LOW);
}

// Read digital value from CR1 pin
bool M1ShieldClass::readCR1() const
{
    return digitalRead(PIN_CR1) == HIGH;
}

// Read digital value from CR2 pin
bool M1ShieldClass::readCR2() const
{
    return digitalRead(PIN_CR2) == HIGH;
}

// Write analog value to cassette input pin
void M1ShieldClass::writeCassetteIn(uint8_t value) const
{
    analogWrite(PIN_CASS_IN, value);
}

// Read analog value from cassette output pin
uint16_t M1ShieldClass::readCassetteOut() const
{
    return analogRead(PIN_CASS_OUT);
}

// ========== SD Card Methods ==========

// Get SD card chip select pin number
uint8_t M1ShieldClass::getSDCardSelectPin() const
{
    return SDCard.getSelectPin();
}

// Check if SD card is inserted and can be initialized
bool M1ShieldClass::isSDCardInserted() const
{
    // Try to initialize the SD card on every call, whatever mount is remembered
    bool cardDetected = SDCard.remount();

    if (cardDetected && _logger)
    {
        _logger->infoF(F("M1Shield: SD card detected and initialized successfully"));
    }
    else if (!cardDetected && _logger)
    {
        _logger->warnF(F("M1Shield: SD card not detected or initialization failed"));
    }

    return cardDetected;
}

// ========== Buzzer Methods ==========

// Activate buzzer sound
void M1ShieldClass::buzzerOn() const
{
    digitalWrite(PIN_BUZZER, HIGH);
}

// Deactivate buzzer sound
void M1ShieldClass::buzzerOff() const
{
    digitalWrite(PIN_BUZZER, LOW);
}

// Buzz for specified duration in milliseconds
void M1ShieldClass::buzz(unsigned int durationMs) const
{
    buzzerOn();
    delay(durationMs);
    buzzerOff();
}

// Main loop - Process input and update current screen
void M1ShieldClass::loop()
{
    // Keep track of TEST* signal and show state
    if (Model1.hasActiveTestSignal())
    {
        _active();
    }
    else
    {
        _inactive();
    }

    // If there is no screen attached, don't do more and ignore the rest
    if (!_screen)
        return;

    // Read the stick and every button, and have the kernel say what they amount to
    uint8_t x = 0;
    uint8_t y = 0;
    if (_activeJoystick)
    {
        x = getJoystickX();
        y = getJoystickY();
    }

    uint8_t buttonsDown = 0;
    for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
    {
        if (_isButtonDown(static_cast<InputButton>(button)))
        {
            buttonsDown |= (uint8_t)(1u << button);
        }
    }

    const InputEvents events = inputPoll(_input, buttonsDown, _activeJoystick, x, y, (uint16_t)millis());

    // Was any action taken?
    if (events.dispatch)
    {
        _screenCallDepth++;
        Screen *newScreen = _screen->actionTaken(actionOf(events), events.offsetX, events.offsetY);

        // Was a new screen returned? It takes over once the call has returned,
        // like one the screen asked for with setScreen().
        if (newScreen != nullptr)
        {
            setScreen(newScreen);
        }
        _screenCallDepth--;

        _applyPendingScreen();
    }

    // Execute a loop within the screen in case it needs it
    _screenCallDepth++;
    _screen->loop();
    _screenCallDepth--;

    _applyPendingScreen();
}
