/*
 * InputDemoScreen.cpp - Implementation of complete input handling demonstration for the Screen class
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include "InputDemoScreen.h"
#include "ComprehensiveScreen.h"
#include <M1Shield.h>
#include <math.h>
#include <new>

// Large layout: three bands that do not overlap. The status lines run along
// the bottom, the joystick sits above them on the right and the buttons take
// what is left.
static const int STATUS_HEIGHT = 50;   // Rows of the status band
static const int JOYSTICK_WIDTH = 100;    // Columns of the joystick band
static const int BUTTON_GAP = 10;         // Space between two D-pad buttons
static const int JOYSTICK_DOT_RADIUS = 6; // Radius of the dot that stands for the stick

// Small layout: one line of text every nine rows, seven of them on a panel
// that is 64 rows high. The first three belong to the buttons, the fourth to
// the joystick and the rest to the status.
static const int SMALL_ROW = 9;

// Names of the buttons, held in flash
static const char NAME_MENU[] PROGMEM = "MENU";
static const char NAME_SELECT[] PROGMEM = "SELECT";
static const char NAME_LEFT[] PROGMEM = "LEFT";
static const char NAME_RIGHT[] PROGMEM = "RIGHT";
static const char NAME_UP[] PROGMEM = "UP";
static const char NAME_DOWN[] PROGMEM = "DOWN";
static const char NAME_JOYSTICK[] PROGMEM = "JOYSTICK";

// When several buttons arrive in one action, the last of them in this order
// names the action
const InputDemoScreen::ButtonInfo InputDemoScreen::_buttons[BUTTON_COUNT] = {
    {BUTTON_MENU, (const __FlashStringHelper *)NAME_MENU, 0xF800},         // Red
    {BUTTON_SELECT, (const __FlashStringHelper *)NAME_SELECT, 0xFD20},     // Orange
    {BUTTON_LEFT, (const __FlashStringHelper *)NAME_LEFT, 0x07E0},         // Green
    {BUTTON_RIGHT, (const __FlashStringHelper *)NAME_RIGHT, 0x841F},       // Light blue
    {BUTTON_UP, (const __FlashStringHelper *)NAME_UP, 0xFFE0},             // Yellow
    {BUTTON_DOWN, (const __FlashStringHelper *)NAME_DOWN, 0xF81F},         // Magenta
    {BUTTON_JOYSTICK, (const __FlashStringHelper *)NAME_JOYSTICK, 0x07FF}, // Cyan
};

InputDemoScreen::InputDemoScreen()
    : Screen(), _inputState() // No button lit, nothing counted, no action named
{
    // Set the screen title
    setTitleF(F("Input Demo"));

    _colorResetTime = 0;
    _lastJoystickPoll = 0;
    _dotJoystickX = 0;
    _dotJoystickY = 0;
}

bool InputDemoScreen::open()
{
    // CRITICAL: Call base class open() first to set _active flag and perform initialization
    bool result = Screen::open();
    if (!result)
    {
        Serial.println(F("ERROR: Base Screen::open() failed!"));
        return false;
    }

    Serial.println(F("Ready to test ALL input capabilities!"));
    Serial.println(F("Try pressing all buttons and moving the joystick!"));

    // Reset input state. The first input is timed from here.
    _inputState = DemoState();
    _inputState.lastInputTime = millis();

    return true;
}

void InputDemoScreen::_drawScreen()
{
    if (!isActive())
        return;

    // Only do full screen clear and draw on initial load
    Adafruit_GFX &gfx = M1Shield.getGFX();
    gfx.fillScreen(M1Shield.convertColor(0x0000)); // Black background

    // Draw all components - each handles its own small/large display logic
    _drawControllerLayout();
    _drawJoystickArea();
    _drawStatusArea();

    // The dot stands for the offsets of now on every display this draws
    _dotJoystickX = _inputState.joystickX;
    _dotJoystickY = _inputState.joystickY;
}

void InputDemoScreen::loop()
{
    // Handle color reset timer for button feedback
    if (_colorResetTime > 0 && millis() - _colorResetTime > 1000)
    {
        _resetButtonColors();
        _colorResetTime = 0;

        // Update button visuals - function handles small/large display logic
        M1Shield.renderAll([this]
                           {
                               _updateButtonVisuals();
                               M1Shield.display();
                           });
    }

    _pollJoystick();
}

// Follow the stick between two inputs
//
// actionTaken() hears of the stick only while it is held in a direction, and
// then at the rate a direction repeats. Read here as well, the picture follows
// the stick all the way and returns to the center with it.
void InputDemoScreen::_pollJoystick()
{
    if (millis() - _lastJoystickPoll < 50)
        return;
    _lastJoystickPoll = millis();

    // The offsets actionTaken() is given: the readings relative to the center
    const int x = constrain((int)M1Shield.getJoystickX() - 127, -127, 127);
    const int y = constrain((int)M1Shield.getJoystickY() - 127, -127, 127);

    // A stick at rest does not read the same twice
    if (abs(x - _inputState.joystickX) < 4 && abs(y - _inputState.joystickY) < 4)
        return;

    _inputState.joystickX = x;
    _inputState.joystickY = y;

    M1Shield.renderAll([this]
                       {
                           _updateJoystickVisual();
                           M1Shield.display();
                       });

    // Every display has the dot where the stick is now. That is noted after
    // the pass, so that each display draws over the dot it shows.
    _dotJoystickX = x;
    _dotJoystickY = y;
}

// Where the parts of the large layout go on the display being drawn
void InputDemoScreen::_getLayout(Layout &layout)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    layout.statusTop = display.height() - STATUS_HEIGHT;
    layout.joystickLeft = display.width() - JOYSTICK_WIDTH;

    // A display too low for the full sizes gets smaller buttons and a smaller
    // circle. The joystick band holds, top to bottom, its label, the circle,
    // the button of the stick and the offsets: 48 rows beside the circle.
    const int room = layout.statusTop - 4;
    layout.top = (room >= 180) ? 20 : 4;
    layout.button = min(35, (room - layout.top - 2 * BUTTON_GAP) / 3);
    layout.radius = min(40, (room - layout.top - 48) / 2);
    layout.dpadLeft = max(4, (layout.joystickLeft - (3 * layout.button + 2 * BUTTON_GAP)) / 2);
}

// Where the dot of the large layout stands for these stick offsets: scaled to
// the circle, and kept inside it
void InputDemoScreen::_getDotCenter(const Layout &layout, int joystickX, int joystickY, int &x, int &y)
{
    const int outerRadius = layout.radius;
    const int centerX = layout.joystickLeft + JOYSTICK_WIDTH / 2;
    const int centerY = layout.top + 10 + outerRadius;

    // joystickX and joystickY are signed values (-127 to +127)
    x = centerX + (joystickX * (outerRadius - 10) / 127);
    y = centerY + (joystickY * (outerRadius - 10) / 127);

    // Clamp to circle bounds
    int deltaX = x - centerX;
    int deltaY = y - centerY;
    int distance = sqrt(deltaX * deltaX + deltaY * deltaY);
    if (distance > outerRadius - 10)
    {
        float ratio = (float)(outerRadius - 10) / distance;
        x = centerX + deltaX * ratio;
        y = centerY + deltaY * ratio;
    }
}

// Selective updates - each function handles its own small/large display logic
void InputDemoScreen::_updateAfterInput(ActionTaken action)
{
    if (!isActive())
        return;

    // Every enabled render target gets the update and is pushed
    const bool joystickChanged = (action & JOYSTICK_ANY) || (action & BUTTON_JOYSTICK) ||
                                 (abs(_inputState.joystickX) > 0) || (abs(_inputState.joystickY) > 0);
    M1Shield.renderAll([this, action, joystickChanged]
                       {
                           // Update buttons if any button was pressed
                           if (action & BUTTON_ANY)
                           {
                               _updateButtonVisuals();
                           }

                           // Update joystick if joystick moved or was pressed
                           if (joystickChanged)
                           {
                               _updateJoystickVisual();
                           }

                           // Always update status for input counts and timing
                           _updateStatusVisual();

                           // Push changes to display
                           M1Shield.display();
                       });

    // Every display has the dot where the stick is now
    if (joystickChanged)
    {
        _dotJoystickX = _inputState.joystickX;
        _dotJoystickY = _inputState.joystickY;
    }
}

Screen *InputDemoScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // SELECT is shown like every other button. Pressed again while it is
    // still lit, it goes back to the list of demos.
    if ((action & BUTTON_SELECT) && _inputState.pressed[INDEX_SELECT])
    {
        return new (std::nothrow) ComprehensiveScreen();
    }

    // Record ALL input details for comprehensive demonstration. The time
    // since the input before is taken before the time of this one replaces it.
    const unsigned long now = millis();
    _inputState.sincePrevious = now - _inputState.lastInputTime;
    _inputState.lastInputTime = now;
    _inputState.totalInputs++;

    // Now offsetX and offsetY are already signed coordinates from M1Shield (-127 to +127)
    _inputState.joystickX = offsetX;
    _inputState.joystickY = offsetY;

    // Update input state based on action
    for (uint8_t i = 0; i < BUTTON_COUNT; i++)
    {
        if (action & _buttons[i].action)
        {
            _inputState.pressed[i] = true;
            _inputState.lastAction = _buttons[i].name;
        }
    }

    if (action & JOYSTICK_ANY)
    {
        _inputState.lastAction = F("JOYSTICK_MOVE");
    }

    // Set color reset timer
    _colorResetTime = millis();

    // One line for each input
    Serial.print(F("Input "));
    Serial.print(_inputState.totalInputs);
    Serial.print(F(": action bits "));
    Serial.print(action, BIN);
    Serial.print(F(", joystick offset X="));
    Serial.print(offsetX);
    Serial.print(F(", Y="));
    Serial.println(offsetY);

    // Force selective updates to show input feedback immediately
    _updateAfterInput(action);

    return nullptr; // Stay on this screen
}

void InputDemoScreen::_drawControllerLayout()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    if (isSmallDisplay())
    {
        // Compact button layout for small displays
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFFF));

        // Show last action prominently
        display.setCursor(0, 0);
        display.print(F("Last Action:"));
        display.setTextColor(M1Shield.convertColor(0x07E0));
        display.setCursor(0, SMALL_ROW);
        display.print(_inputState.lastAction);

        // Show simple button status: one letter per lit button, without a
        // space, so all seven fit the 21 columns of a 128x64 panel
        display.setTextColor(M1Shield.convertColor(0xC618));
        display.setCursor(0, 2 * SMALL_ROW);
        display.print(F("Buttons: "));
        for (uint8_t i = 0; i < BUTTON_COUNT; i++)
        {
            if (_inputState.pressed[i])
            {
                display.print((char)pgm_read_byte((PGM_P)_buttons[i].name));
            }
        }
    }
    else
    {
        // Full controller layout for large displays
        Layout layout;
        _getLayout(layout);

        int buttonSize = layout.button;
        int spacing = buttonSize + BUTTON_GAP;
        int centerX = layout.dpadLeft + spacing;
        int topY = layout.top;

        // D-Pad layout (LEFT, UP, RIGHT, DOWN in cross formation)
        // UP button (top center)
        _drawButton(centerX, topY, buttonSize, buttonSize, F("UP"), INDEX_UP);

        // LEFT button (left side)
        _drawButton(centerX - spacing, topY + spacing, buttonSize, buttonSize, F("L"), INDEX_LEFT);

        // RIGHT button (right side)
        _drawButton(centerX + spacing, topY + spacing, buttonSize, buttonSize, F("R"), INDEX_RIGHT);

        // DOWN button (bottom center)
        _drawButton(centerX, topY + spacing * 2, buttonSize, buttonSize, F("DN"), INDEX_DOWN);

        // MENU button (top left, above the LEFT button)
        _drawButton(4, topY, 40, 25, F("MENU"), INDEX_MENU);

        // SELECT button (top right, above the RIGHT button)
        _drawButton(centerX + spacing, topY, 40, 25, F("SELECT"), INDEX_SELECT);
    }
}

void InputDemoScreen::_drawJoystickArea()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    if (isSmallDisplay())
    {
        // Compact joystick display for small screens. The text has a
        // background color and the rest of the line is cleared, so the line
        // is drawn again over itself.
        const uint16_t black = M1Shield.convertColor(0x0000);
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFFF), black);
        display.setCursor(0, 3 * SMALL_ROW);
        display.print(F("Joy:"));

        display.setTextColor(M1Shield.convertColor(0x07FF), black);
        display.print(_inputState.joystickX);
        display.print(F(","));
        display.print(_inputState.joystickY);

        if (_inputState.pressed[INDEX_JOYSTICK])
        {
            display.setTextColor(M1Shield.convertColor(0xF800), black);
            display.print(F(" BTN"));
        }
        display.fillRect(display.getCursorX(), 3 * SMALL_ROW, display.width() - display.getCursorX(), SMALL_ROW, black);
    }
    else
    {
        // Large joystick visualization on the right side
        Layout layout;
        _getLayout(layout);

        int outerRadius = layout.radius;
        int innerRadius = JOYSTICK_DOT_RADIUS;
        int centerX = layout.joystickLeft + JOYSTICK_WIDTH / 2;
        int centerY = layout.top + 10 + outerRadius;

        // Draw outer circle (joystick boundary)
        display.drawCircle(centerX, centerY, outerRadius, M1Shield.convertColor(0x8410)); // Gray
        display.drawCircle(centerX, centerY, outerRadius - 1, M1Shield.convertColor(0x8410));

        // Draw center cross for reference
        display.drawFastHLine(centerX - 15, centerY, 30, M1Shield.convertColor(0x4208)); // Dark gray
        display.drawFastVLine(centerX, centerY - 15, 30, M1Shield.convertColor(0x4208));

        // Calculate joystick position (scale to radius)
        int joyX, joyY;
        _getDotCenter(layout, _inputState.joystickX, _inputState.joystickY, joyX, joyY);

        // Draw joystick position
        uint16_t joyColor = _inputState.pressed[INDEX_JOYSTICK] ? M1Shield.convertColor(0xF800) : // Red when pressed
                                M1Shield.convertColor(0x07E0);                                    // Green normal

        display.fillCircle(joyX, joyY, innerRadius, joyColor);
        display.drawCircle(joyX, joyY, innerRadius, M1Shield.convertColor(0xFFFF)); // White border

        // Joystick button indicator
        _drawButton(centerX - 25, centerY + outerRadius + 6, 50, 20, F("JOY BTN"), INDEX_JOYSTICK);

        // Label
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFFF));
        display.setCursor(centerX - 24, layout.top);
        display.print(F("JOYSTICK"));

        // Show coordinates over the old ones: with a background color, and
        // the rest of their line in the band cleared
        const uint16_t black = M1Shield.convertColor(0x0000);
        const int coordinatesY = centerY + outerRadius + 30;
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xC618), black);
        display.setCursor(centerX - 25, coordinatesY);
        display.print(_inputState.joystickX);
        display.print(F(","));
        display.print(_inputState.joystickY);
        display.fillRect(display.getCursorX(), coordinatesY, layout.joystickLeft + JOYSTICK_WIDTH - display.getCursorX(), 8, black);
    }
}

void InputDemoScreen::_drawStatusArea()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    if (isSmallDisplay())
    {
        // Compact status for small displays. The count has a background
        // color and the rest of its line is cleared, so the line is drawn
        // again over itself.
        const uint16_t black = M1Shield.convertColor(0x0000);
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFE0)); // Yellow
        display.setCursor(0, 4 * SMALL_ROW);
        display.print(F("Total: "));
        display.setTextColor(M1Shield.convertColor(0xFFFF), black);
        display.print(_inputState.totalInputs);
        display.fillRect(display.getCursorX(), 4 * SMALL_ROW, display.width() - display.getCursorX(), SMALL_ROW, black);

        // Instructions
        display.setTextColor(M1Shield.convertColor(0x8410)); // Dark gray
        display.setCursor(0, 5 * SMALL_ROW);
        display.print(F("Try all inputs!"));
        display.setCursor(0, 6 * SMALL_ROW);
        display.print(F("[S] twice: Back"));
    }
    else
    {
        // Full status information at the bottom for large displays. The
        // values have a background color and the rest of their lines is
        // cleared, so the lines are drawn again over themselves.
        int bottomY = display.height() - STATUS_HEIGHT;
        const uint16_t black = M1Shield.convertColor(0x0000);

        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFE0)); // Yellow
        display.setCursor(10, bottomY);
        display.print(F("Total Inputs: "));
        display.setTextColor(M1Shield.convertColor(0xFFFF), black);
        display.print(_inputState.totalInputs);
        display.fillRect(display.getCursorX(), bottomY, display.width() - 112 - display.getCursorX(), 8, black);

        // Time between the last input and the one before, the first input
        // timed from the opening of the demo. Nothing redraws this line
        // between two inputs, so it shows no running time.
        display.setTextColor(M1Shield.convertColor(0xC618), black); // Light gray
        display.setCursor(10, bottomY + 15);
        display.print(F("Since previous: "));
        if (_inputState.totalInputs > 0)
        {
            display.print(_inputState.sincePrevious);
            display.print(F(" ms"));
        }
        else
        {
            display.print(F("--"));
        }
        display.fillRect(display.getCursorX(), bottomY + 15, display.width() - display.getCursorX(), 8, black);

        // Instructions
        display.setTextColor(M1Shield.convertColor(0x8410)); // Dark gray
        display.setCursor(10, bottomY + 30);
        display.print(F("Try all buttons & joystick!"));

        // The way out, at the right end of the first status line
        display.setCursor(display.width() - 112, bottomY);
        display.print(F("[S] twice: Back"));
    }
}

// Helper method to draw a button with proper styling
void InputDemoScreen::_drawButton(int x, int y, int w, int h, const __FlashStringHelper *label, ButtonIndex button)
{
    Adafruit_GFX &display = M1Shield.getGFX();
    const bool pressed = _inputState.pressed[button];

    // Button background
    uint16_t bgColor = M1Shield.convertColor(pressed ? _buttons[button].color : 0x2104); // Dark gray when not pressed
    display.fillRect(x, y, w, h, bgColor);

    // Button border
    uint16_t borderColor = pressed ? M1Shield.convertColor(0xFFFF) : M1Shield.convertColor(0x8410);
    display.drawRect(x, y, w, h, borderColor);
    if (pressed)
    {
        display.drawRect(x + 1, y + 1, w - 2, h - 2, borderColor); // Double border when pressed
    }

    // Button label
    display.setTextSize(1);
    display.setTextColor(pressed ? M1Shield.convertColor(0x0000) : M1Shield.convertColor(0xFFFF));

    // Center text in button
    int textWidth = strlen_P((PGM_P)label) * 6; // Approximate width for size 1 text
    int textX = x + (w - textWidth) / 2;
    int textY = y + (h - 8) / 2; // 8 is height of size 1 text

    display.setCursor(textX, textY);
    display.print(label);
}

// A button that is not lit is drawn in its resting color
void InputDemoScreen::_resetButtonColors()
{
    for (uint8_t i = 0; i < BUTTON_COUNT; i++)
    {
        _inputState.pressed[i] = false;
    }
}

// ===================================================================
// Selective Update Methods for Performance Optimization
// ===================================================================

void InputDemoScreen::_updateButtonVisuals()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    display.startWrite();

    if (isSmallDisplay())
    {
        // Clear the three lines of the buttons
        display.fillRect(0, 0, display.width(), 3 * SMALL_ROW, M1Shield.convertColor(0x0000));
    }
    else
    {
        // Clear the band of the buttons: left of the joystick, above the status
        Layout layout;
        _getLayout(layout);
        display.fillRect(0, 0, layout.joystickLeft, layout.statusTop, M1Shield.convertColor(0x0000));
    }

    // Redraw controller layout (handles both small and large internally)
    _drawControllerLayout();

    display.endWrite();
}

void InputDemoScreen::_updateJoystickVisual()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    display.startWrite();

    // Nothing is cleared, so the band does not flicker while the stick moves.
    // On a large display the dot where it was is drawn over in black;
    // _drawJoystickArea() then draws the circle and the cross, which the old
    // dot may have covered, the dot where the stick is now and the offsets.
    if (!isSmallDisplay())
    {
        Layout layout;
        _getLayout(layout);
        int oldX, oldY;
        _getDotCenter(layout, _dotJoystickX, _dotJoystickY, oldX, oldY);
        display.fillCircle(oldX, oldY, JOYSTICK_DOT_RADIUS, M1Shield.convertColor(0x0000));
    }

    // Redraw joystick area (handles both small and large internally)
    _drawJoystickArea();

    display.endWrite();
}

void InputDemoScreen::_updateStatusVisual()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    display.startWrite();

    // Redraw status area (handles both small and large internally). Its
    // values are drawn over the old ones, so the band is not cleared first.
    _drawStatusArea();

    display.endWrite();
}
