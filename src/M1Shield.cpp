/*
 * M1Shield.cpp - Hardware abstraction layer for Arduino shield
 * Authors: Marcel Erz (RetroStack)
 * Released under the MIT License.
 */

// Built only into a sketch that brings the Adafruit GFX Library in, by
// including M1Shield.h, a screen header other than Screen.h or a display
// provider. The test comes before every include: avr-gcc 7.3 skips an
// #include of a header that an earlier __has_include did not find (GCC bug
// 80753), and arduino-cli would then not add the library to the build.
// CONTRIBUTING.md has the rule.
#if __has_include(<Adafruit_GFX.h>)

#include "M1Shield.h"
#include <new>
#include <Adafruit_GFX.h>
#include <Arduino.h>
#include "Model1.h"
#include "Model1LowLevel.h"
// isSDCardInserted() and getSDCardStatus() are built only into a sketch that
// brings the SD library in, by including SDCard.h or another header that
// includes SD.h; without it they are stubs that leave a link error. The test
// comes before every include of SD.h: avr-gcc 7.3 skips an #include of a
// header that an earlier __has_include did not find (GCC bug 80753), and
// arduino-cli would then not add the library to the build. CONTRIBUTING.md
// has the rule.
#if __has_include(<SD.h>)
#include "SDCard.h"
#endif
#include "utils.h"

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
constexpr int8_t PIN_TFT_RST = 38; // Reset pin of the primary panel, fixed by the shield (J4)

// Cassette interface pins
constexpr uint8_t PIN_CR1 = 43;       // Cassette Remote 1 (configurable input/output)
constexpr uint8_t PIN_CR2 = 42;       // Cassette Remote 2 (configurable input/output)
constexpr uint8_t PIN_CASS_IN = A14;  // Cassette input from the perspective of the Model 1
constexpr uint8_t PIN_CASS_OUT = A15; // Cassette output from the perspective of the Model 1

constexpr uint8_t PIN_BUZZER = 4; // Buzzer

// Chip select of the SD card slot. It is SDCardClass::SELECT_PIN, named here
// as well because SDCard.h is not there in a build without the SD library,
// and the pin is deselected and reserved in every build.
constexpr uint8_t PIN_SD_SELECT = 49;
#if __has_include(<SD.h>)
static_assert(PIN_SD_SELECT == SDCardClass::SELECT_PIN, "PIN_SD_SELECT is no longer the chip select pin of SDCard.h");
static_assert(SD_CARD_STATUS_NO_CARD == 1, "getSDCardStatus() without the SD library returns 1 for SD_CARD_STATUS_NO_CARD");
#endif

namespace
{
    // A button: the pin it is read on and the action it sends to a screen
    struct ButtonEntry
    {
        uint8_t pin;
        ActionTaken action;
    };
}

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
static constexpr uint16_t joystickAction(JoystickDirection direction)
{
    return (direction == CENTER) ? 0 : (uint16_t)(1u << (direction - 1));
}

static_assert(joystickAction(LEFT) == JOYSTICK_LEFT && joystickAction(RIGHT) == JOYSTICK_RIGHT &&
                  joystickAction(UP) == JOYSTICK_UP && joystickAction(DOWN) == JOYSTICK_DOWN &&
                  joystickAction(UP_LEFT) == JOYSTICK_UP_LEFT && joystickAction(UP_RIGHT) == JOYSTICK_UP_RIGHT &&
                  joystickAction(DOWN_LEFT) == JOYSTICK_DOWN_LEFT && joystickAction(DOWN_RIGHT) == JOYSTICK_DOWN_RIGHT,
              "JoystickDirection and the joystick bits of ActionTaken do not line up");

// The actions one pass over the inputs sends to a screen: the direction of
// the stick, the buttons that were pressed and those that are held and repeat
static ActionTaken actionOf(const InputEvents &events)
{
    uint16_t action = joystickAction(events.direction);

    for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
    {
        if ((events.pressed | events.repeated) & (1u << button))
        {
            action |= pgm_read_word(&BUTTONS[button].action);
        }
    }

    return static_cast<ActionTaken>(action);
}

// Why addDisplay() refuses a pin, as the log words it after "pin N is": the
// texts one behind the other, each with its terminator, in the order of
// PinUseText. A pin is refused by the number of its text, which is looked up
// only for the log line, so that a sketch without a logger keeps no text.
static const char PIN_USE_TEXTS[] PROGMEM =
    "a Model I control signal\0"
    "on the Model I address bus\0"
    "on the Model I data bus\0"
    "wired to edge pin 39 of the Model I\0"
    "the buzzer\0"
    "used by the primary display\0"
    "an LED\0"
    "a button\0"
    "the joystick\0"
    "a cassette line\0"
    "the SD card select\0"
    "on the SPI bus\0"
    "not a pin of the board\0"
    "used by the Serial port\0"
    "on the I2C bus\0"
    "given twice";

// The number of each text of PIN_USE_TEXTS, and PIN_USE_FREE for a pin that
// is free
enum PinUseText : uint8_t
{
    PIN_USE_CONTROL,
    PIN_USE_ADDRESS,
    PIN_USE_DATA,
    PIN_USE_EDGE_39,
    PIN_USE_BUZZER,
    PIN_USE_DISPLAY,
    PIN_USE_LED,
    PIN_USE_BUTTON,
    PIN_USE_JOYSTICK,
    PIN_USE_CASSETTE,
    PIN_USE_SD,
    PIN_USE_SPI,
    PIN_USE_NO_PIN,
    PIN_USE_SERIAL,
    PIN_USE_I2C,
    PIN_USE_TWICE,
    PIN_USE_FREE
};

// The text of a PinUseText, which is not PIN_USE_FREE
static const __FlashStringHelper *pinUseText(uint8_t use)
{
    const char *text = PIN_USE_TEXTS;
    while (use-- > 0)
    {
        text += strlen_P(text) + 1u;
    }
    return (const __FlashStringHelper *)text;
}

// A run of pins that follow each other, and the PinUseText of what they are
// used for: PinUse of utils.h with the number of a text in place of its
// address, so that the table holds no address of a text
struct PinRun
{
    uint8_t first; // First pin of the run
    uint8_t last;  // Last pin of the run
    uint8_t use;   // A PinUseText
};

// The pins a panel added with addDisplay() cannot have, kept in flash: the
// Model 1 bus as port_config.h assigns it, what the shield itself has on a
// pin, and the numbers past the last pin of the board, which the core would
// look up beyond the end of its pin tables. Pin 53, the SPI select of the
// Mega, is not refused, though every SD mount makes it an output driven HIGH.
// The pins of the Serial port and of the I2C bus are refused only while
// those are switched on: see busPinUse().
static const PinRun FIXED_PINS[] PROGMEM = {
    {PIN_RAS_NUMBER, PIN_CAS_NUMBER, PIN_USE_CONTROL}, // RAS*, CAS*
    {PIN_BUZZER, PIN_BUZZER, PIN_USE_BUZZER},
    {PIN_TFT_DC, PIN_TFT_DC, PIN_USE_DISPLAY},
    {PIN_TFT_CS, PIN_TFT_CS, PIN_USE_DISPLAY},
    {PIN_LED_BLUE, PIN_LED_BLUE, PIN_USE_LED},
    {PIN_LED_GREEN, PIN_LED_GREEN, PIN_USE_LED},
    {PIN_LED_RED, PIN_LED_RED, PIN_USE_LED},
    {PIN_ACTIVE_LED, PIN_ACTIVE_LED, PIN_USE_LED},
    {PIN_OUT_NUMBER, PIN_MUX_NUMBER, PIN_USE_CONTROL}, // OUT*, WR*, MUX
    {PIN_DETECT_5V_NUMBER, PIN_DETECT_5V_NUMBER, PIN_USE_EDGE_39},
    {PIN_IN_NUMBER, PIN_RD_NUMBER, PIN_USE_CONTROL},         // IN*, RD*
    {BUS_ADDR_FIRST_PIN, BUS_ADDR_LAST_PIN, PIN_USE_ADDRESS}, // Ports A and C
    {PIN_TFT_RST, PIN_TFT_RST, PIN_USE_DISPLAY},
    {PIN_JOYSTICK_BUTTON, PIN_JOYSTICK_BUTTON, PIN_USE_JOYSTICK},
    {PIN_SELECT, PIN_SELECT, PIN_USE_BUTTON},
    {PIN_MENU, PIN_MENU, PIN_USE_BUTTON},
    {PIN_CR2, PIN_CR2, PIN_USE_CASSETTE},
    {PIN_CR1, PIN_CR1, PIN_USE_CASSETTE},
    {PIN_INT_ACK_NUMBER, PIN_INT_NUMBER, PIN_USE_CONTROL}, // INT_ACK*, SYS_RES*, WAIT*, TEST*, INT*
    {PIN_SD_SELECT, PIN_SD_SELECT, PIN_USE_SD},
    {MISO, MISO, PIN_USE_SPI},
    {MOSI, MOSI, PIN_USE_SPI},
    {SCK, SCK, PIN_USE_SPI},
    {BUS_DATA_FIRST_PIN, BUS_DATA_LAST_PIN, PIN_USE_DATA}, // Port F
    {PIN_LEFT, PIN_LEFT, PIN_USE_BUTTON},
    {PIN_RIGHT, PIN_RIGHT, PIN_USE_BUTTON},
    {PIN_DOWN, PIN_DOWN, PIN_USE_BUTTON},
    {PIN_UP, PIN_UP, PIN_USE_BUTTON},
    {PIN_JOYSTICK_X, PIN_JOYSTICK_X, PIN_USE_JOYSTICK},
    {PIN_JOYSTICK_Y, PIN_JOYSTICK_Y, PIN_USE_JOYSTICK},
    {PIN_CASS_IN, PIN_CASS_IN, PIN_USE_CASSETTE},
    {PIN_CASS_OUT, PIN_CASS_OUT, PIN_USE_CASSETTE},
    {NUM_DIGITAL_PINS, 127, PIN_USE_NO_PIN},
};

constexpr uint8_t FIXED_PIN_COUNT = sizeof(FIXED_PINS) / sizeof(FIXED_PINS[0]);

// The control signals take runs of the table, which hold only while their
// pins lie next to each other as port_config.h has them
static_assert(PIN_CAS_NUMBER == PIN_RAS_NUMBER + 1, "RAS* and CAS* are no longer one run of FIXED_PINS");
static_assert(PIN_WR_NUMBER == PIN_OUT_NUMBER + 1 && PIN_MUX_NUMBER == PIN_OUT_NUMBER + 2, "OUT*, WR* and MUX are no longer one run of FIXED_PINS");
static_assert(PIN_RD_NUMBER == PIN_IN_NUMBER + 1, "IN* and RD* are no longer one run of FIXED_PINS");
static_assert(PIN_SYS_RES_NUMBER == PIN_INT_ACK_NUMBER + 1 && PIN_WAIT_NUMBER == PIN_INT_ACK_NUMBER + 2 &&
                  PIN_TEST_NUMBER == PIN_INT_ACK_NUMBER + 3 && PIN_INT_NUMBER == PIN_INT_ACK_NUMBER + 4,
              "INT_ACK*, SYS_RES*, WAIT*, TEST* and INT* are no longer one run of FIXED_PINS");

// What the Model 1 bus or the shield itself uses a pin for, as a PinUseText;
// PIN_USE_FREE for a pin that is free and for a negative one, which is not
// connected. The runs are tested as pinUseOf() tests those of a PinUse table.
static uint8_t fixedPinUse(int8_t pin)
{
    if (pin >= 0)
    {
        for (uint8_t i = 0; i < FIXED_PIN_COUNT; i++)
        {
            // One run at a time: the table as a whole stays in flash
            PinRun run;
            memcpy_P(&run, &FIXED_PINS[i], sizeof(run));

            if ((uint8_t)pin >= run.first && (uint8_t)pin <= run.last)
            {
                return run.use;
            }
        }
    }

    return PIN_USE_FREE;
}

// What the Serial port or the I2C bus uses a pin for while it is switched on:
// pins 0 and 1 while USART0 transmits or receives, pins 20 and 21 (SDA, SCL)
// while the TWI is enabled, as a PinUseText; PIN_USE_FREE for every other pin
// and while they are off
static uint8_t busPinUse(int8_t pin)
{
    if ((pin == 0 || pin == 1) && (UCSR0B & ((1 << TXEN0) | (1 << RXEN0))) != 0)
    {
        return PIN_USE_SERIAL;
    }
    if ((pin == 20 || pin == 21) && (TWCR & (1 << TWEN)) != 0)
    {
        return PIN_USE_I2C;
    }
    return PIN_USE_FREE;
}

// What getGFX() hands out while there is no display: a surface of 0 by 0
// pixels, the one of NullGFX.cpp, which a provider without a driver hands out
// as well
Adafruit_GFX &m1NullGFX();

namespace
{
    // What getDisplayProvider() hands out while there is no display: a
    // provider of 0 by 0 pixels that creates and updates nothing
    class NullDisplayProvider : public DisplayProvider
    {
    public:
        bool create(int8_t, int8_t, int8_t) override { return false; }   // Create no panel
        void destroy() override {}                                       // Nothing to destroy
        Adafruit_GFX &getGFX() override { return m1NullGFX(); }          // The GFX of 0 by 0 pixels
        bool display() override { return false; }                        // Nothing to update
        uint16_t convertColor(uint16_t color) override { return color; } // The color as it is given
        const char *getName() const override { return "None"; }          // Name it goes by in the log
        uint16_t getScreenWidth() const override { return 0; }           // No width
        uint16_t getScreenHeight() const override { return 0; }          // No height
    };
}

// The name of a screen in a log line: its title, or "Unknown" without one
static const char *titleOf(const Screen &screen)
{
    const char *title = screen.getTitle();
    return (title != nullptr) ? title : "Unknown";
}

// Say, once, that a function, named in flash, was asked for a display where
// there is none, to a logger that is set
static void reportNoDisplayOnce(ILogger *logger, const __FlashStringHelper *function)
{
    static bool reported = false;

    if (reported)
    {
        return;
    }

    // Set before the line is written: a logger that draws comes back here
    reported = true;
    logger->errF(F("M1Shield: %S(): no display; a stand-in that draws nothing is used until begin(provider) has succeeded"), function);
}

// The same for a logger that may be nullptr, which says nothing. Inlined
// always: as a call it would keep the name of the function, and the call, in
// a sketch without a logger.
__attribute__((always_inline)) static inline void reportNoDisplay(ILogger *logger, const __FlashStringHelper *function)
{
    if (ILogger::isSet(logger))
    {
        reportNoDisplayOnce(logger, function);
    }
}

// Define global instance
M1ShieldClass M1Shield;

// Constructor - Initialize M1Shield with default values
M1ShieldClass::M1ShieldClass() : _screen(nullptr),
                                 _pendingScreen(nullptr),
                                 _logger(nullptr),
                                 _displayTarget(nullptr),
                                 _input(),
                                 _activeJoystick(false),
                                 _screenCallDepth(0)
{
}

#ifdef __AVR__
// Without a destructor the global M1Shield registers none, so no destructor
// code is linked into a sketch; RenderManager and InputState have none either
static_assert(__has_trivial_destructor(M1ShieldClass), "M1ShieldClass has a destructor on the board");
#else
// Destructor - Clean up screen and display resources; host builds only (M1Shield.h)
M1ShieldClass::~M1ShieldClass()
{
    _releaseScreen();

    // A screen that was asked for and has not taken over is deleted unopened,
    // also one that the current screen asked for while it closed or was
    // deleted just now
    _deleteScreen(_pendingScreen);
    _pendingScreen = nullptr;

    // The provider is read from the display target before the target goes
    DisplayProvider *provider = _primaryProvider();
    _releaseDisplayTarget();

    // Clean up display instance if it exists through the provider
    if (provider)
    {
        provider->destroy();
    }
}
#endif

// Initialize the shield hardware that does not depend on a display: the LEDs, the buttons, the joystick and the buzzer, and deselect the SD card
bool M1ShieldClass::begin()
{
    pinMode(PIN_ACTIVE_LED, OUTPUT);
    _inactive();

    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_BLUE, OUTPUT);
    setLEDColor(LEDColor::COLOR_OFF);

    for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
    {
        pinMode(pgm_read_byte(&BUTTONS[button].pin), INPUT_PULLUP);
    }

    pinMode(PIN_JOYSTICK_X, INPUT);
    pinMode(PIN_JOYSTICK_Y, INPUT);

    pinMode(PIN_BUZZER, OUTPUT);

    // The SD card shares SCK and MOSI with the display. Deselected before
    // begin(provider) creates a panel, it takes no display traffic for
    // commands. The level is set before the direction, so that the pin is
    // never driven LOW on the way.
    digitalWrite(PIN_SD_SELECT, HIGH);
    pinMode(PIN_SD_SELECT, OUTPUT);

    return true;
}

// Initialize the shield and bring up its display as the primary render target
//
// The result is true only when the panel was created and registered. A panel
// that an earlier call registered is given up first, whatever becomes of the
// new one: creating a panel resets the one on these pins, and a provider that
// is created again frees the driver the old target draws through. Another
// provider than before leaves the earlier one its driver: that provider is
// an object of the sketch, and its destroy() frees the driver.
// The end of the errors of begin(provider): the version of the library, as
// the line of a display that came up has it. The log of one that did not is
// the one that is pasted.
static const char BEGIN_ERROR_SUFFIX[] PROGMEM = "; library " M1_VERSION_STRING;

bool M1ShieldClass::begin(DisplayProvider &provider)
{
    // Shared, display-independent initialization
    begin();

    _releaseDisplayTarget();

    DisplayRenderTarget *target = new (std::nothrow) DisplayRenderTarget(provider);
    if (!target)
    {
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, F("M1Shield: begin(): display '%s' not added; cannot allocate the render target%S"), provider.getName(), (const __FlashStringHelper *)BEGIN_ERROR_SUFFIX);
        }
        return false;
    }

    // Index 0, not the tail: target 0 is the layout authority, and behind
    // targets that were registered before this call the whole UI would be
    // laid out for one of them.
    if (!_initPanel(*target, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST, 0, F("begin"), (const __FlashStringHelper *)BEGIN_ERROR_SUFFIX))
    {
        delete target;
        return false;
    }

    _displayTarget = target;

    // The version is part of the text in flash, written there by the compiler
    ILogger::logInfoF(_logger, F("M1Shield: begin(): display '%s' initialized (%ux%u), library " M1_VERSION_STRING), provider.getName(), provider.getScreenWidth(), provider.getScreenHeight());

    return true;
}

// Take the primary display target out of the registry and delete it, if there
// is one
void M1ShieldClass::_releaseDisplayTarget()
{
    if (_displayTarget)
    {
        _renderManager.removeRenderTarget(_displayTarget);
        delete _displayTarget;
        _displayTarget = nullptr;
    }
}

// The provider of the primary display target; nullptr without one
DisplayProvider *M1ShieldClass::_primaryProvider() const
{
    return (_displayTarget != nullptr) ? &_displayTarget->getDisplayProvider() : nullptr;
}

// The target the display accessors answer for: the active render target, or
// the primary display target, which passes every call on to the provider of
// begin(provider), when no target is active; nullptr with neither
RenderTarget *M1ShieldClass::_drawTarget() const
{
    RenderTarget *active = _renderManager.getActiveTarget();
    return (active != nullptr) ? active : _displayTarget;
}

// Register a target at an index of the registry and bring up its panel on the
// pins given
//
// The target is registered first, so that one the registry refuses is not
// reset and created; it is taken out again when its panel cannot be created.
// Whenever the result is false, one line in the log names the panel and says
// why, unless that line is one about a failed allocation and the stack has
// no room for it. `function` is the name, held in flash, of the function the
// line is logged for.
bool M1ShieldClass::_initPanel(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst, uint8_t index, const __FlashStringHelper *function, const __FlashStringHelper *suffix)
{
    const __FlashStringHelper *reason = nullptr;
    bool loggable = true;

    // A provider owns the one driver it draws through: a second target on
    // it would take that panel away from the first. Tested before the
    // target is registered, so that its panel is not touched.
    const DisplayProvider *provider = &target.getDisplayProvider();
    uint8_t i = 0;
    RenderTarget *other;
    while ((other = _renderManager.getRenderTarget(i)) != nullptr && (other == &target || other->getProvider() != provider))
    {
        i++;
    }

    if (other != nullptr)
    {
        reason = F("its provider draws another render target already; give each panel a provider of its own");
    }
    else if (!_renderManager.insertRenderTarget(&target, index))
    {
        // The registry refuses a target it has, and any target when it is full
        reason = (_renderManager.getRenderTargetCount() < RenderManager::MAX_RENDER_TARGETS)
                     ? F("it is registered already")
                     : F("no room for another render target");
    }
    else if (!target.begin(cs, dc, rst))
    {
        _renderManager.removeRenderTarget(&target);
        reason = F("cannot create the panel");

        // A panel that cannot be created may have found no memory for its
        // driver or its framebuffer: the line is one about a failed allocation
        loggable = ILogger::isSet(_logger) && canLogAllocFailure(_logger);
    }

    if (reason == nullptr)
    {
        return true;
    }

    if (loggable)
    {
        ILogger::logErrF(_logger, F("M1Shield: %S(): display '%s' not added; %S%S"), function, target.getName(), reason, suffix);
    }
    return false;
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

// Check if joystick input processing is enabled
bool M1ShieldClass::isJoystickActive() const
{
    return _activeJoystick;
}

// A button or a direction of the stick that is held now sends nothing more
// to the screen until it has been let go, the stick until it has been at the
// center, as after a change of screens. For a screen that changes what its
// buttons act on without giving way to another one.
void M1ShieldClass::dropHeldInput()
{
    inputDropHeld(_input);
}

// Check if display has been properly initialized
bool M1ShieldClass::isDisplayInitialized() const
{
    // The active render target answers, as it does for getGFX(); the primary
    // display target, the panel of begin(provider), does when none is active
    RenderTarget *target = _drawTarget();
    return target != nullptr && target->getScreenWidth() > 0 && target->getScreenHeight() > 0;
}

// Get reference to the Adafruit_GFX display object.
// Drawing goes through the active render target, or through the primary
// display target, the panel of begin(provider), when none is active, as when
// that target was taken out of the registry. With neither, what is drawn goes
// to a GFX of 0 by 0 pixels.
Adafruit_GFX &M1ShieldClass::getGFX()
{
    RenderTarget *target = _drawTarget();
    if (target)
    {
        return target->getGFX();
    }

    reportNoDisplay(_logger, F("getGFX"));
    return m1NullGFX();
}

// Get display screen width in pixels
uint16_t M1ShieldClass::getScreenWidth() const
{
    RenderTarget *target = _drawTarget();
    return target ? target->getScreenWidth() : 0;
}

// Get display screen height in pixels
uint16_t M1ShieldClass::getScreenHeight() const
{
    RenderTarget *target = _drawTarget();
    return target ? target->getScreenHeight() : 0;
}

// Get reference to the display provider
DisplayProvider &M1ShieldClass::getDisplayProvider() const
{
    // Resolved through the active render target, like every other display
    // accessor: in a render pass on a second panel this is the provider of
    // that panel, as getScreenWidth() is its width
    RenderTarget *active = _renderManager.getActiveTarget();
    if (active != nullptr)
    {
        DisplayProvider *provider = active->getProvider();
        if (provider != nullptr)
        {
            return *provider;
        }
    }

    DisplayProvider *provider = _primaryProvider();
    if (provider)
    {
        return *provider;
    }

    // No display, or a primary target that is not a panel
    static NullDisplayProvider none;
    reportNoDisplay(_logger, F("getDisplayProvider"));
    return none;
}

// Set the logger for debugging and information output
void M1ShieldClass::setLogger(ILogger &logger)
{
    _logger = &logger;

    // The active screen takes it as well if it has none, as a screen does
    // that is set from now on
    if (_screen && !_screen->getLogger())
    {
        _screen->setLogger(logger);
    }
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
// open SPI transaction. Outside a pass it pushes every enabled target.
bool M1ShieldClass::display()
{
    RenderTarget *pass = _renderManager.getPassTarget();
    if (pass)
    {
        if (pass->display())
        {
            return true;
        }

        // Said once: the screens push in every pass. The flag is set before
        // the line is written, as a logger that draws comes back here.
        static bool reported = false;
        if (!reported && ILogger::isSet(_logger))
        {
            reported = true;
            _logger->errF(F("M1Shield: display(): cannot update render target '%s' in a render pass; further failures in a render pass are not logged"), pass->getName());
        }
        return false;
    }

    if (_renderManager.getRenderTargetCount() > 0)
    {
        // Every enabled target is pushed, also behind one that failed. The
        // line names the first that failed, at every call that fails.
        bool pushed = true;
        RenderTarget *failed = nullptr;
        for (uint8_t i = 0; i < _renderManager.getRenderTargetCount(); i++)
        {
            RenderTarget *target = _renderManager.getRenderTarget(i);
            if (target->isEnabled() && !target->display())
            {
                if (pushed)
                {
                    failed = target;
                }
                pushed = false;
            }
        }

        if (!pushed && ILogger::isSet(_logger))
        {
            _logger->errF(F("M1Shield: display(): cannot update render target '%s'"), failed->getName());
        }
        return pushed;
    }

    // The panel of begin(provider), taken out of the registry, is the one
    // getGFX() and the other accessors answer for: it is pushed. It exists
    // only once its driver was created, so its push does not fail and is
    // not logged.
    if (_displayTarget != nullptr)
    {
        return _displayTarget->display();
    }

    // No display at all is said once, as getGFX() and getDisplayProvider() say it
    reportNoDisplay(_logger, F("display"));
    return false;
}

// Convert color from RGB to display format
uint16_t M1ShieldClass::convertColor(uint16_t color) const
{
    RenderTarget *target = _drawTarget();
    return target ? target->convertColor(color) : color; // The color as it is given without a display
}

// Whether the display being drawn only has lit and unlit pixels
bool M1ShieldClass::isMonochrome() const
{
    RenderTarget *target = _drawTarget();
    return target ? target->isMonochrome() : false; // No display, so nothing to adapt to
}

#ifdef __AVR__
extern char *__brkval; // End of the heap; null until the first allocation
#endif

// Whether a block lies on the heap, between the start of the heap and its end
// as malloc() has moved it, as every block from new does. A null pointer does
// not, nor does a global or a local variable. A host has no AVR heap; there
// the tests name a block that is not on it.
static bool isHeapBlock(const void *block)
{
#ifdef __AVR__
    return __brkval != nullptr && (const char *)block >= __malloc_heap_start && (const char *)block < __brkval;
#else
    return block != nullptr && fakeIsHeapBlock(block);
#endif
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
        // nullptr is what new (std::nothrow) gives without the memory for a
        // screen: the line is one about a failed allocation
        if (ILogger::isSet(_logger) && canLogAllocFailure(_logger))
        {
            ILogger::logErrF(_logger, F("M1Shield: setScreen(): screen is null; the current screen stays"));
        }
        return false;
    }

    // Already the current screen, or already about to become it
    if (screen == _screen || screen == _pendingScreen)
    {
        return true;
    }

    // A screen that is not on the heap, as a global one, is taken and never
    // deleted; one that is a local variable still stops existing when its
    // function returns, which no check here can see
    if (ILogger::isSet(_logger) && !isHeapBlock(screen))
    {
        ILogger::logErrF(_logger, F("M1Shield: setScreen(): screen '%s' is not on the heap: it is taken and never deleted, and a local one is gone once its function returns; make screens with new"), titleOf(*screen));
    }

    // Automatically propagate logger from M1Shield to screen if screen doesn't have one
    if (ILogger::isSet(_logger) && !screen->getLogger())
    {
        screen->setLogger(*_logger);
    }

    // The last screen asked for wins. One that it overtakes was never opened.
    if (_pendingScreen != nullptr && ILogger::isSet(_logger))
    {
        _logger->infoF(F("M1Shield: setScreen(): screen '%s' is deleted unopened; '%s' was asked for after it"), titleOf(*_pendingScreen), titleOf(*screen));
    }
    _deleteScreen(_pendingScreen);
    _pendingScreen = screen;

    if (_screenCallDepth > 0)
    {
        return true;
    }

    return _applyPendingScreen(F("setScreen"));
}

// Get the active screen, which stays owned by M1Shield
Screen *M1ShieldClass::getScreen() const
{
    return _screen;
}

// Close and delete the current screen, if there is one
//
// The close and the delete count as a call into that screen, so a screen it
// asks for as it closes, or as it is deleted (its destructor, or the function
// that frees its back context), does not take over in here: it stays the
// pending one. The screen is no longer the current one while it is deleted.
void M1ShieldClass::_releaseScreen()
{
    if (_screen)
    {
        Screen *closing = _screen;
        _screenCallDepth++;
        closing->close();
        _screen = nullptr;
        _deleteScreen(closing);
        _screenCallDepth--;
    }
}

// Delete a screen, if it lies on the heap. A screen that does not, a global
// one or a local one of a function, was not made with new: delete would hand
// free() a block it never gave out and corrupt the heap.
void M1ShieldClass::_deleteScreen(Screen *screen)
{
    if (isHeapBlock(screen))
    {
        delete screen;
    }
}

// Switch to the screen that was asked for
//
// Nothing happens while a call into the current screen is still running. The
// current screen is closed and deleted before the new one opens, so that the
// two never hold their memory together. A screen may ask for a further one
// while it closes or opens, hence the loop. Returns whether the screen that
// took over opened. `function` is the name, held in flash, of the function
// that makes the switch, setScreen() or loop(), for the log lines.
bool M1ShieldClass::_applyPendingScreen(const __FlashStringHelper *function)
{
    bool opened = true;

    while (_screenCallDepth == 0 && _pendingScreen != nullptr)
    {
        _releaseScreen();

        _screen = _pendingScreen;
        _pendingScreen = nullptr;

        // A stick or a button that is still held acted on the screen before, not on this one
        inputDropHeld(_input);

        // A change of screens has one line in the log, and a second one when
        // the new screen does not open
        ILogger::logInfoF(_logger, F("M1Shield: %S(): opening screen '%s'"), function, titleOf(*_screen));

        _screenCallDepth++;
        opened = _screen->open();
        if (!opened)
        {
            // The screen stays the current one. Activated and drawn as it is,
            // it has the buttons and can be left again.
            _screen->Screen::open();
        }
        _screenCallDepth--;

        // Only Screen::open() makes a screen active, which a screen whose
        // open() returned false now is. An override that returns true without
        // it leaves a screen that draws nothing and takes no input; it is left
        // so, as activating it would skip what the open() of its parent class
        // sets up. Either has an error in the log.
        if (!opened || !_screen->isActive())
        {
            ILogger::logErrF(_logger, opened ? F("M1Shield: %S(): screen '%s' is not active; its open() has to call the open() of its parent class first") : F("M1Shield: %S(): open() of screen '%s' returned false; it stays the current screen, drawn as it is"), function, titleOf(*_screen));
        }
    }

    return opened;
}

// Initialize and register an additional display panel
bool M1ShieldClass::addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst)
{
    // Creating the panel makes its pins outputs and drives them. On a pin
    // with a fixed use that reaches the Model 1 or what the shield has there;
    // on the reset pin of the primary it resets the primary, which nothing
    // initializes again. A pin given as -1 is not connected and not driven.
    const int8_t pins[] = {cs, dc, rst};
    int8_t pin = -1;
    uint8_t use = PIN_USE_FREE;
    for (uint8_t i = 0; i < sizeof(pins) && use == PIN_USE_FREE; i++)
    {
        pin = pins[i];
        use = fixedPinUse(pin);
        if (use == PIN_USE_FREE)
        {
            use = busPinUse(pin);
        }
    }

    // One pin for two lines would select or reset the panel with its own
    // traffic. Each pin is compared with the ones before it; -1 may stand for
    // any number of lines.
    for (uint8_t i = 1; i < sizeof(pins) && use == PIN_USE_FREE; i++)
    {
        pin = pins[i];
        if (pin >= 0 && (pin == pins[0] || pin == pins[i - 1]))
        {
            use = PIN_USE_TWICE;
        }
    }

    // The text of the use is looked up only for the line: without a logger
    // the texts are not linked
    if (use != PIN_USE_FREE)
    {
        if (ILogger::isSet(_logger))
        {
            _logger->errF(F("M1Shield: addDisplay(): display '%s' not added; pin %d is %S"), target.getName(), pin, pinUseText(use));
        }
        return false;
    }

    // At the tail of the registry
    if (!_initPanel(target, cs, dc, rst, RenderManager::MAX_RENDER_TARGETS, F("addDisplay"), F("")))
    {
        return false;
    }

    ILogger::logInfoF(_logger, F("M1Shield: addDisplay(): display '%s' added"), target.getName());

    return true;
}

// Get reference to render manager
RenderManager &M1ShieldClass::getRenderManager()
{
    return _renderManager;
}

// The loop of renderAll(), which every instance of the template calls with
// its callable as the context and a function that calls it
void M1ShieldClass::_renderAll(void (*draw)(void *context), void *context)
{
    if (_renderManager.inRenderPass())
    {
        draw(context); // Nested: a target is already nominated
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
        draw(context);
    }

    _renderManager.endRenderPass();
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

// Number of the timer a pin is a PWM output of, as the pin table of the core
// has it, for the two timers that memory refresh can run from; -1 for a pin on
// another timer or on none
static int refreshTimerOfPin(uint8_t pin)
{
    switch (digitalPinToTimer(pin))
    {
    case TIMER1A:
    case TIMER1B:
    case TIMER1C:
        return 1;
    case TIMER2A:
    case TIMER2B:
        return 2;
    default:
        return -1;
    }
}

// Drive one channel of the RGB LED, which is lit while its pin is low.
//
// A channel on the timer that Model1 runs memory refresh from is switched
// through its port register. analogWrite() and digitalWrite() both write
// registers of the timer a pin belongs to, which hold the mode and the period
// of the refresh.
static void writeLEDChannel(uint8_t pin, uint8_t intensity)
{
    const LEDChannelDrive drive = ledChannelDrive(Model1.getRefreshTimer(), refreshTimerOfPin(pin), intensity);

    if (drive == LED_CHANNEL_PWM)
    {
        analogWrite(pin, 255 - intensity);
        return;
    }

    const uint8_t bit = digitalPinToBitMask(pin);
    volatile uint8_t *out = portOutputRegister(digitalPinToPort(pin));

    pinMode(pin, OUTPUT);

    const uint8_t oldSREG = SREG;
    noInterrupts();
    if (drive == LED_CHANNEL_ON)
    {
        *out &= ~bit;
    }
    else
    {
        *out |= bit;
    }
    SREG = oldSREG;
}

// Set RGB LED color using individual channel values
void M1ShieldClass::setLEDColor(uint8_t r, uint8_t g, uint8_t b) const
{
    writeLEDChannel(PIN_LED_RED, r);
    writeLEDChannel(PIN_LED_GREEN, g);
    writeLEDChannel(PIN_LED_BLUE, b);
}

// The colors each channel of the LED is lit in, a bit per LEDColor
constexpr uint8_t LED_RED_COLORS = (1 << COLOR_RED) | (1 << COLOR_YELLOW) | (1 << COLOR_MAGENTA) | (1 << COLOR_WHITE);
constexpr uint8_t LED_GREEN_COLORS = (1 << COLOR_GREEN) | (1 << COLOR_YELLOW) | (1 << COLOR_CYAN) | (1 << COLOR_WHITE);
constexpr uint8_t LED_BLUE_COLORS = (1 << COLOR_BLUE) | (1 << COLOR_MAGENTA) | (1 << COLOR_CYAN) | (1 << COLOR_WHITE);

static_assert(COLOR_OFF == 0 && COLOR_WHITE == 7, "the colors of LEDColor are not the values 0 to 7, which a bit of a byte stands for");

// Set RGB LED color using predefined color constants
void M1ShieldClass::setLEDColor(LEDColor color, uint8_t intensity) const
{
    // A value that is no color changes nothing
    if ((unsigned int)color > COLOR_WHITE)
    {
        return;
    }

    // The intensity is the level of every channel the color lights
    const uint8_t bit = (uint8_t)(1u << color);
    setLEDColor((LED_RED_COLORS & bit) ? intensity : 0, (LED_GREEN_COLORS & bit) ? intensity : 0, (LED_BLUE_COLORS & bit) ? intensity : 0);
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

// Poll once each the buttons named by their bits of ActionTaken, as
// was*Pressed() does, and return the bits of those that report a press. The
// order does not matter: a poll advances the state of its own button only.
uint16_t M1ShieldClass::_pollPresses(uint16_t actions)
{
    uint16_t pressed = 0;
    for (uint8_t button = 0; button < INPUT_BUTTON_COUNT; button++)
    {
        const uint16_t action = pgm_read_word(&BUTTONS[button].action);
        if ((actions & action) != 0 && _wasPressed(static_cast<InputButton>(button)))
        {
            pressed |= action;
        }
    }
    return pressed;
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

// Check and consume a direction the stick has newly entered
//
// The stick takes the step that loop() would take, with its hysteresis, but
// a direction taken here is not repeated and is not sent to the screen: it
// counts as taken until the stick has been at the center. A direction that
// loop() has sent already is not taken while the stick stays in it. While the
// joystick is not active the stick is not read. CENTER, which is 0, stands
// for no direction.
JoystickDirection M1ShieldClass::wasJoystickMoved()
{
    if (!_activeJoystick)
    {
        return CENTER;
    }

    return inputStickStep(_input, getJoystickX(), getJoystickY(), (uint16_t)millis(), false);
}

// Check and consume a direction with a left or right part that the stick has
// newly entered, for the waits of ContentScreen
//
// As wasJoystickMoved(), except that straight up or down is followed and
// neither returned nor taken: a push that leans from it into the diagonal
// beside it returns that diagonal at the lean. A pass of loop(), and
// wasJoystickMoved(), take a followed direction as taken.
JoystickDirection M1ShieldClass::_wasJoystickMovedAside()
{
    if (!_activeJoystick)
    {
        return CENTER;
    }

    return inputStickStep(_input, getJoystickX(), getJoystickY(), (uint16_t)millis(), false, true);
}

// Check if joystick is in center position
bool M1ShieldClass::isJoystickCentered() const
{
    return getJoystickDirection() == CENTER;
}

// Get joystick X-axis position (analog reading of 0-1023 scaled to 0-255)
uint8_t M1ShieldClass::getJoystickX() const
{
    return analogRead(PIN_JOYSTICK_X) >> 2;
}

// Get joystick Y-axis position (analog reading of 0-1023 scaled to 0-255)
uint8_t M1ShieldClass::getJoystickY() const
{
    return analogRead(PIN_JOYSTICK_Y) >> 2;
}

// ========== Cassette Interface Implementation ==========

// Whether a pin is an output, read from the data direction register of its port
static bool isOutputPin(uint8_t pin)
{
    return (*portModeRegister(digitalPinToPort(pin)) & digitalPinToBitMask(pin)) != 0;
}

// Configure CR1 pin as input or output
//
// CR1 and CR2 are joined whenever the relay of the Model I closes, which a
// program can make it do at any time. Two outputs at different levels would
// then short against each other, so CR1 becomes an output only while CR2 is
// an input.
void M1ShieldClass::setCR1Mode(bool isOutput) const
{
    if (isOutput && isOutputPin(PIN_CR2))
    {
        ILogger::logErrF(_logger, F("M1Shield: setCR1Mode(): CR1 not made an output; CR2 is one, and the relay of the Model I can join them"));
        return;
    }

    pinMode(PIN_CR1, isOutput ? OUTPUT : INPUT);
}

// Configure CR2 pin as input or output, as an output only while CR1 is an input
void M1ShieldClass::setCR2Mode(bool isOutput) const
{
    if (isOutput && isOutputPin(PIN_CR1))
    {
        ILogger::logErrF(_logger, F("M1Shield: setCR2Mode(): CR2 not made an output; CR1 is one, and the relay of the Model I can join them"));
        return;
    }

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

// Write a digital level to the cassette input pin: A14 has no PWM, so analogWrite() drives it LOW below 128 and HIGH from 128 on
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
    return PIN_SD_SELECT;
}

#if __has_include(<SD.h>)
// Check if SD card is inserted and can be initialized
bool M1ShieldClass::isSDCardInserted() const
{
    // Try to initialize the SD card on every call, whatever mount is remembered
    bool cardDetected = SDCard.remount();

    if (cardDetected)
    {
        ILogger::logDebugF(_logger, F("M1Shield: isSDCardInserted(): the SD card is mounted"));
    }
    else
    {
        ILogger::logDebugF(_logger, F("M1Shield: isSDCardInserted(): cannot mount the SD card"));
    }

    return cardDetected;
}

// Get what the SD card in the slot amounts to
SDCardStatus M1ShieldClass::getSDCardStatus() const
{
    return SDCard.getStatus();
}
#else
// Declared here and defined nowhere: a sketch that calls an SD function
// without the SD library in its build fails to link, and the error names
// this function, which says what the sketch lacks
void sketch_needs_include_SDCard_h_for_the_SD_card();

// Without the SD library in the build: a call leaves the link error
bool M1ShieldClass::isSDCardInserted() const
{
    sketch_needs_include_SDCard_h_for_the_SD_card();
    return false;
}

// Without the SD library in the build: a call leaves the link error. The
// value is that of SD_CARD_STATUS_NO_CARD, whose name SDCard.h holds
SDCardStatus M1ShieldClass::getSDCardStatus() const
{
    sketch_needs_include_SDCard_h_for_the_SD_card();
    return static_cast<SDCardStatus>(1);
}
#endif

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
    // The activity LED shows TEST* while this board asserts it: only then is
    // the pin an output, driven low. A line that another device pulls low
    // does not light it.
    if (Model1LowLevel::configReadTEST() == OUTPUT && Model1.hasActiveTestSignal())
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

        _applyPendingScreen(F("loop"));
    }

    // Execute a loop within the screen in case it needs it
    _screenCallDepth++;
    _screen->loop();
    _screenCallDepth--;

    _applyPendingScreen(F("loop"));
}

#endif // __has_include(<Adafruit_GFX.h>)
