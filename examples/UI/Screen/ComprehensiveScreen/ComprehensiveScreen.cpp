/*
 * ComprehensiveScreen.cpp
 *
 * Complete demonstration of Screen base class capabilities.
 * This shows all the features available in the Screen class.
 */

#include "ComprehensiveScreen.h"
#include "InputDemoScreen.h"
#include "AnimationDemoScreen.h"
#include <new>

// The demos, in the order the list shows them and launchSelectedDemo() creates
// them. The names and the table of them are held in flash.
static const char DEMO_NAME_INPUT[] PROGMEM = "Input Demo";
static const char DEMO_NAME_ANIMATION[] PROGMEM = "Animation Demo";
static const char *const DEMO_NAMES[] PROGMEM = {DEMO_NAME_INPUT, DEMO_NAME_ANIMATION};
static const int DEMO_COUNT = sizeof(DEMO_NAMES) / sizeof(DEMO_NAMES[0]);

int ComprehensiveScreen::_screenActivations = 0;

ComprehensiveScreen::ComprehensiveScreen()
    : Screen(), _currentDemo(0), _activationTime(0)
{
    // Set the main screen title
    setTitleF(F("Comprehensive Screen Demo"));
}

ComprehensiveScreen::~ComprehensiveScreen()
{
    // Clean screen management demonstration
}

bool ComprehensiveScreen::open()
{
    // The one thing done before the base class: count this opening, so that
    // the first frame, which Screen::open() draws, shows it
    _screenActivations++;

    // Call base class open() first to set _active and trigger initial draw
    bool result = Screen::open();
    if (!result)
    {
        _screenActivations--; // Not opened after all
        return false;
    }

    _activationTime = millis();

    // In the form of the library's own lines: class, title of the screen,
    // function. logInfoF() logs nothing when the screen has no logger.
    ILogger::logInfoF(getLogger(), F("ComprehensiveScreen[%s]: open(): activation %d"), _logName(), _screenActivations);

    // Note: Don't call switchToNextDemo() here since base open() already calls _drawScreen()
    // The screen will start with demo 0 (Input Demo) as initialized

    return true;
}

void ComprehensiveScreen::close()
{
    unsigned long duration = millis() - _activationTime;

    ILogger::logInfoF(getLogger(), F("ComprehensiveScreen[%s]: close(): open for %lu ms"), _logName(), duration);

    // Call base class close() to set _active = false
    Screen::close();
}

void ComprehensiveScreen::_drawScreen()
{
    // Get access to the display
    Adafruit_GFX &display = M1Shield.getGFX();

    // Clear the display
    display.fillScreen(M1Shield.convertColor(0x0000));
    display.setTextColor(M1Shield.convertColor(0xFFFF));

    // A small display gets every line at text size 1, nine rows apart: seven
    // lines then fit a panel that is 64 rows high.
    const bool small = isSmallDisplay();
    const int left = small ? 0 : 10;

    // Draw title
    display.setTextSize(small ? 1 : 2);
    display.setCursor(left, small ? 0 : 10);
    display.print(F("Screen Demos"));

    // Draw menu options
    display.setTextSize(1);
    display.setCursor(left, small ? 9 : 40);
    display.print(F("Available demos:"));

    // Show current demo option highlighted
    for (int i = 0; i < DEMO_COUNT; i++)
    {
        display.setCursor(small ? 0 : 20, small ? 18 + (i * 9) : 60 + (i * 15));

        if (i == _currentDemo)
        {
            display.print(F(">> "));
            display.print(getDemoName(i));
            display.print(F(" <<"));
        }
        else
        {
            display.print(F("   "));
            display.print(getDemoName(i));
        }
    }

    // Instructions
    display.setCursor(left, small ? 36 : 120);
    display.print(F("[S] Launch demo"));
    display.setCursor(left, small ? 45 : 135);
    display.print(F("[^v] Move"));

    // Show statistics
    display.setCursor(left, small ? 54 : 160);
    display.print(F("Activations: "));
    display.print(_screenActivations);
}

void ComprehensiveScreen::loop()
{
    // This is a simple menu screen, so no continuous updates needed
    // Individual demo screens will handle their own loop() requirements
}

Screen *ComprehensiveScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // Handle menu navigation. UP_ANY and DOWN_ANY take the button and the
    // stick, pushed straight or diagonally.
    if (action & UP_ANY)
    {
        Serial.println(F("UP - previous demo"));
        _currentDemo = (_currentDemo + DEMO_COUNT - 1) % DEMO_COUNT; // Previous (add the count to avoid negative)
        refresh();
        return nullptr;
    }

    if (action & DOWN_ANY)
    {
        Serial.println(F("DOWN - next demo"));
        _currentDemo = (_currentDemo + 1) % DEMO_COUNT; // Next
        refresh();
        return nullptr;
    }

    // Launch selected demo: SELECT, as in the library's menus, or MENU
    if (action & (BUTTON_SELECT | BUTTON_MENU))
    {
        return launchSelectedDemo();
    }

    // Log other input for demonstration
    if (action & BUTTON_LEFT)
    {
        ILogger::logInfoF(getLogger(), F("ComprehensiveScreen[%s]: actionTaken(): LEFT pressed"), _logName());
    }
    if (action & BUTTON_RIGHT)
    {
        ILogger::logInfoF(getLogger(), F("ComprehensiveScreen[%s]: actionTaken(): RIGHT pressed"), _logName());
    }
    if (action & BUTTON_JOYSTICK)
    {
        ILogger::logInfoF(getLogger(), F("ComprehensiveScreen[%s]: actionTaken(): joystick pressed at %d,%d"), _logName(), offsetX, offsetY);
    }

    return nullptr; // Stay on this screen
}

Screen *ComprehensiveScreen::launchSelectedDemo()
{
    // %S (capital S) prints a string held in flash
    ILogger::logInfoF(getLogger(), F("ComprehensiveScreen[%s]: launchSelectedDemo(): demo %d, %S"), _logName(), _currentDemo, getDemoName(_currentDemo));

    // Create and return new screen instance based on selected demo
    switch (_currentDemo)
    {
    case 0:
        return new (std::nothrow) InputDemoScreen();
    case 1:
        return new (std::nothrow) AnimationDemoScreen();
    default:
        Serial.println(F("Unknown demo number - staying on current screen"));
        return nullptr;
    }
}

const __FlashStringHelper *ComprehensiveScreen::getDemoName(int demo)
{
    return (const __FlashStringHelper *)pgm_read_ptr(&DEMO_NAMES[demo]);
}