/*
 * InputDemoScreen.cpp
 *
 * Implementation of complete input handling demonstration for the Screen class.
 */

#include "InputDemoScreen.h"
#include "ComprehensiveScreen.h"
#include <math.h>
#include <new>

// Large layout: three bands that do not overlap. The status lines run along
// the bottom, the joystick sits above them on the right and the buttons take
// what is left.
static const int STATUS_HEIGHT = 50;   // Rows of the status band
static const int JOYSTICK_WIDTH = 100; // Columns of the joystick band
static const int BUTTON_GAP = 10;      // Space between two D-pad buttons

// Small layout: one line of text every nine rows, seven of them on a panel
// that is 64 rows high. The first three belong to the buttons, the fourth to
// the joystick and the rest to the status.
static const int SMALL_ROW = 9;

InputDemoScreen::InputDemoScreen()
    : Screen()
{
    // Set the screen title
    setTitle("Input Demo");

    // Initialize input state
    memset(&inputState, 0, sizeof(inputState));

    // Initialize button colors (all white initially)
    for (int i = 0; i < 7; i++)
    {
        buttonTestColors[i] = 0xFFFF; // White
    }
    colorResetTime = 0;
    lastJoystickPoll = 0;
}

bool InputDemoScreen::open()
{
    Serial.println("=== InputDemoScreen::open() ===");
    Serial.println("Ready to test ALL input capabilities!");
    Serial.println("Try pressing all buttons and moving the joystick!");

    // CRITICAL: Call base class open() first to set _active flag and perform initialization
    bool result = Screen::open();
    if (!result)
    {
        Serial.println("ERROR: Base Screen::open() failed!");
        return false;
    }

    // Reset input state
    memset(&inputState, 0, sizeof(inputState));
    inputState.lastInputTime = millis();

    // Reset button colors
    resetButtonColors();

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
    drawControllerLayout();
    drawJoystickArea();
    drawStatusArea();
}

void InputDemoScreen::loop()
{
    // Handle color reset timer for button feedback
    if (colorResetTime > 0 && millis() - colorResetTime > 1000)
    {
        resetButtonColors();
        colorResetTime = 0;

        // Update button visuals - function handles small/large display logic
        M1Shield.renderAll([this]
                           {
                               updateButtonVisuals();
                               M1Shield.display();
                           });
    }

    pollJoystick();
}

// Follow the stick between two inputs
//
// actionTaken() hears of the stick only while it is held in a direction, and
// then at the rate a direction repeats. Read here as well, the picture follows
// the stick all the way and returns to the center with it.
void InputDemoScreen::pollJoystick()
{
    if (millis() - lastJoystickPoll < 50)
        return;
    lastJoystickPoll = millis();

    // The offsets actionTaken() is given: the readings relative to the center
    const int x = constrain((int)M1Shield.getJoystickX() - 127, -127, 127);
    const int y = constrain((int)M1Shield.getJoystickY() - 127, -127, 127);

    // A stick at rest does not read the same twice
    if (abs(x - inputState.joystickX) < 4 && abs(y - inputState.joystickY) < 4)
        return;

    inputState.joystickX = x;
    inputState.joystickY = y;

    M1Shield.renderAll([this]
                       {
                           updateJoystickVisual();
                           M1Shield.display();
                       });
}

// Where the parts of the large layout go on the display being drawn
void InputDemoScreen::getLayout(Layout &layout)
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

// Selective updates - each function handles its own small/large display logic
void InputDemoScreen::updateAfterInput(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    if (!isActive())
        return;

    // Every enabled render target gets the update and is pushed
    M1Shield.renderAll([this, action]
                       {
                           // Update buttons if any button was pressed
                           if (action & BUTTON_ANY)
                           {
                               updateButtonVisuals();
                           }

                           // Update joystick if joystick moved or was pressed
                           if ((action & JOYSTICK_ANY) || (action & BUTTON_JOYSTICK) ||
                               (abs(inputState.joystickX) > 0) || (abs(inputState.joystickY) > 0))
                           {
                               updateJoystickVisual();
                           }

                           // Always update status for input counts and timing
                           updateStatusVisual();

                           // Push changes to display
                           M1Shield.display();
                       });
}

Screen *InputDemoScreen::actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)
{
    // SELECT is shown like every other button. Pressed again while it is
    // still lit, it goes back to the list of demos.
    if ((action & BUTTON_SELECT) && inputState.selectPressed)
    {
        return new (std::nothrow) ComprehensiveScreen();
    }

    // Record ALL input details for comprehensive demonstration
    inputState.lastInputTime = millis();
    inputState.totalInputs++;

    // Now offsetX and offsetY are already signed coordinates from M1Shield (-127 to +128)
    inputState.joystickX = offsetX;
    inputState.joystickY = offsetY; // Debug output to understand the values
    Serial.print("Raw joystick: X=");
    Serial.print(offsetX);
    Serial.print(" Y=");
    Serial.print(offsetY);
    Serial.print(" -> Converted: X=");
    Serial.print(inputState.joystickX);
    Serial.print(" Y=");
    Serial.println(inputState.joystickY);

    // Update input state based on action
    if (action & BUTTON_MENU)
    {
        inputState.menuPressed = true;
        buttonTestColors[0] = 0xF800; // Red
        inputState.lastAction = "MENU";
    }

    if (action & BUTTON_SELECT)
    {
        inputState.selectPressed = true;
        buttonTestColors[6] = 0xFD20; // Orange
        inputState.lastAction = "SELECT";
    }

    if (action & BUTTON_LEFT)
    {
        inputState.leftPressed = true;
        buttonTestColors[1] = 0x07E0; // Green
        inputState.lastAction = "LEFT";
    }

    if (action & BUTTON_RIGHT)
    {
        inputState.rightPressed = true;
        buttonTestColors[2] = 0x001F; // Blue
        inputState.lastAction = "RIGHT";
    }

    if (action & BUTTON_UP)
    {
        inputState.upPressed = true;
        buttonTestColors[3] = 0xFFE0; // Yellow
        inputState.lastAction = "UP";
    }

    if (action & BUTTON_DOWN)
    {
        inputState.downPressed = true;
        buttonTestColors[4] = 0xF81F; // Magenta
        inputState.lastAction = "DOWN";
    }

    if (action & BUTTON_JOYSTICK)
    {
        inputState.joystickPressed = true;
        buttonTestColors[5] = 0x07FF; // Cyan
        inputState.lastAction = "JOYSTICK";
    }

    if (action & JOYSTICK_ANY)
    {
        inputState.lastAction = "JOYSTICK_MOVE";
    }

    // Set color reset timer
    colorResetTime = millis();

    // Log detailed input information
    Serial.println("=== INPUT DETECTED ===");
    Serial.print("Action bits: ");
    Serial.print(action, BIN);
    Serial.print(" (");
    Serial.print(action);
    Serial.println(")");
    Serial.print("Joystick offset: X=");
    Serial.print(offsetX);
    Serial.print(", Y=");
    Serial.println(offsetY);
    Serial.print("Total inputs: ");
    Serial.println(inputState.totalInputs);

    // Force selective updates to show input feedback immediately
    updateAfterInput(action, offsetX, offsetY);

    return nullptr; // Stay on this screen
}

void InputDemoScreen::drawControllerLayout()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    if (isSmallDisplay())
    {
        // Compact button layout for small displays
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFFF));

        // Show last action prominently
        display.setCursor(0, 0);
        display.print("Last Action:");
        display.setTextColor(M1Shield.convertColor(0x07E0));
        display.setCursor(0, SMALL_ROW);
        display.print(inputState.lastAction);

        // Show simple button status
        display.setTextColor(M1Shield.convertColor(0xC618));
        display.setCursor(0, 2 * SMALL_ROW);
        display.print("Buttons: ");
        if (inputState.menuPressed)
            display.print("M ");
        if (inputState.selectPressed)
            display.print(F("S "));
        if (inputState.leftPressed)
            display.print("L ");
        if (inputState.rightPressed)
            display.print("R ");
        if (inputState.upPressed)
            display.print("U ");
        if (inputState.downPressed)
            display.print("D ");
        if (inputState.joystickPressed)
            display.print("J ");
    }
    else
    {
        // Full controller layout for large displays
        Layout layout;
        getLayout(layout);

        int buttonSize = layout.button;
        int spacing = buttonSize + BUTTON_GAP;
        int centerX = layout.dpadLeft + spacing;
        int topY = layout.top;

        // D-Pad layout (LEFT, UP, RIGHT, DOWN in cross formation)
        // UP button (top center)
        drawButton(centerX, topY, buttonSize, buttonSize, "UP", inputState.upPressed, buttonTestColors[3]);

        // LEFT button (left side)
        drawButton(centerX - spacing, topY + spacing, buttonSize, buttonSize, "L", inputState.leftPressed, buttonTestColors[1]);

        // RIGHT button (right side)
        drawButton(centerX + spacing, topY + spacing, buttonSize, buttonSize, "R", inputState.rightPressed, buttonTestColors[2]);

        // DOWN button (bottom center)
        drawButton(centerX, topY + spacing * 2, buttonSize, buttonSize, "DN", inputState.downPressed, buttonTestColors[4]);

        // MENU button (top left, above the LEFT button)
        drawButton(4, topY, 40, 25, "MENU", inputState.menuPressed, buttonTestColors[0]);

        // SELECT button (top right, above the RIGHT button)
        drawButton(centerX + spacing, topY, 40, 25, "SELECT", inputState.selectPressed, buttonTestColors[6]);
    }
}

void InputDemoScreen::drawJoystickArea()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    if (isSmallDisplay())
    {
        // Compact joystick display for small screens
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFFF));
        display.setCursor(0, 3 * SMALL_ROW);
        display.print("Joy:");

        display.setTextColor(M1Shield.convertColor(0x07FF));
        display.print(inputState.joystickX);
        display.print(",");
        display.print(inputState.joystickY);

        if (inputState.joystickPressed)
        {
            display.setTextColor(M1Shield.convertColor(0xF800));
            display.print(" BTN");
        }
    }
    else
    {
        // Large joystick visualization on the right side
        Layout layout;
        getLayout(layout);

        int outerRadius = layout.radius;
        int innerRadius = 6;
        int centerX = layout.joystickLeft + JOYSTICK_WIDTH / 2;
        int centerY = layout.top + 10 + outerRadius;

        // Draw outer circle (joystick boundary)
        display.drawCircle(centerX, centerY, outerRadius, M1Shield.convertColor(0x8410)); // Gray
        display.drawCircle(centerX, centerY, outerRadius - 1, M1Shield.convertColor(0x8410));

        // Draw center cross for reference
        display.drawFastHLine(centerX - 15, centerY, 30, M1Shield.convertColor(0x4208)); // Dark gray
        display.drawFastVLine(centerX, centerY - 15, 30, M1Shield.convertColor(0x4208));

        // Calculate joystick position (scale to radius)
        // joystickX and joystickY are signed values (-127 to +127)
        int joyX = centerX + (inputState.joystickX * (outerRadius - 10) / 127);
        int joyY = centerY + (inputState.joystickY * (outerRadius - 10) / 127);

        // Clamp to circle bounds
        int deltaX = joyX - centerX;
        int deltaY = joyY - centerY;
        int distance = sqrt(deltaX * deltaX + deltaY * deltaY);
        if (distance > outerRadius - 10)
        {
            float ratio = (float)(outerRadius - 10) / distance;
            joyX = centerX + deltaX * ratio;
            joyY = centerY + deltaY * ratio;
        }

        // Draw joystick position
        uint16_t joyColor = inputState.joystickPressed ? M1Shield.convertColor(0xF800) : // Red when pressed
                                M1Shield.convertColor(0x07E0);                           // Green normal

        display.fillCircle(joyX, joyY, innerRadius, joyColor);
        display.drawCircle(joyX, joyY, innerRadius, M1Shield.convertColor(0xFFFF)); // White border

        // Joystick button indicator
        drawButton(centerX - 25, centerY + outerRadius + 6, 50, 20, "JOY BTN",
                   inputState.joystickPressed, buttonTestColors[5]);

        // Label
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFFF));
        display.setCursor(centerX - 24, layout.top);
        display.print("JOYSTICK");

        // Show coordinates
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xC618));
        display.setCursor(centerX - 25, centerY + outerRadius + 30);
        display.print(inputState.joystickX);
        display.print(",");
        display.print(inputState.joystickY);
    }
}

void InputDemoScreen::drawStatusArea()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    if (isSmallDisplay())
    {
        // Compact status for small displays
        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFE0)); // Yellow
        display.setCursor(0, 4 * SMALL_ROW);
        display.print("Total: ");
        display.setTextColor(M1Shield.convertColor(0xFFFF));
        display.print(inputState.totalInputs);

        // Instructions
        display.setTextColor(M1Shield.convertColor(0x8410)); // Dark gray
        display.setCursor(0, 5 * SMALL_ROW);
        display.print("Try all inputs!");
        display.setCursor(0, 6 * SMALL_ROW);
        display.print(F("SELECT twice: Back"));
    }
    else
    {
        // Full status information at the bottom for large displays
        int bottomY = display.height() - STATUS_HEIGHT;

        display.setTextSize(1);
        display.setTextColor(M1Shield.convertColor(0xFFE0)); // Yellow
        display.setCursor(10, bottomY);
        display.print("Total Inputs: ");
        display.setTextColor(M1Shield.convertColor(0xFFFF));
        display.print(inputState.totalInputs);

        // Time since last input
        unsigned long timeSince = millis() - inputState.lastInputTime;
        display.setTextColor(M1Shield.convertColor(0xC618)); // Light gray
        display.setCursor(10, bottomY + 15);
        display.print("Last: ");
        display.print(timeSince);
        display.print("ms ago");

        // Instructions
        display.setTextColor(M1Shield.convertColor(0x8410)); // Dark gray
        display.setCursor(10, bottomY + 30);
        display.print("Try all buttons & joystick!");

        // The way out, at the right end of the first status line
        display.setCursor(display.width() - 112, bottomY);
        display.print(F("SELECT twice: Back"));
    }
}

// Helper method to draw a button with proper styling
void InputDemoScreen::drawButton(int x, int y, int w, int h, const char *label,
                                 bool pressed, uint16_t pressedColor)
{
    Adafruit_GFX &display = M1Shield.getGFX();

    // Button background
    uint16_t bgColor = M1Shield.convertColor(pressed ? pressedColor : 0x2104); // Dark gray when not pressed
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
    int textWidth = strlen(label) * 6; // Approximate width for size 1 text
    int textX = x + (w - textWidth) / 2;
    int textY = y + (h - 8) / 2; // 8 is height of size 1 text

    display.setCursor(textX, textY);
    display.print(label);
}

void InputDemoScreen::resetButtonColors()
{
    for (int i = 0; i < 7; i++)
    {
        buttonTestColors[i] = 0xFFFF; // White
    }

    // Reset pressed states
    inputState.menuPressed = false;
    inputState.selectPressed = false;
    inputState.leftPressed = false;
    inputState.rightPressed = false;
    inputState.upPressed = false;
    inputState.downPressed = false;
    inputState.joystickPressed = false;
}

uint16_t InputDemoScreen::getActionColor(ActionTaken action)
{
    if (action & BUTTON_MENU)
        return M1Shield.convertColor(0xF800); // Red
    if (action & BUTTON_LEFT)
        return M1Shield.convertColor(0x07E0); // Green
    if (action & BUTTON_RIGHT)
        return M1Shield.convertColor(0x001F); // Blue
    if (action & BUTTON_UP)
        return M1Shield.convertColor(0xFFE0); // Yellow
    if (action & BUTTON_DOWN)
        return M1Shield.convertColor(0xF81F); // Magenta
    if (action & BUTTON_JOYSTICK)
        return M1Shield.convertColor(0x07FF); // Cyan
    return M1Shield.convertColor(0xFFFF);     // White
}

const char *InputDemoScreen::getActionName(ActionTaken action)
{
    if (action & BUTTON_MENU)
        return "MENU";
    if (action & BUTTON_LEFT)
        return "LEFT";
    if (action & BUTTON_RIGHT)
        return "RIGHT";
    if (action & BUTTON_UP)
        return "UP";
    if (action & BUTTON_DOWN)
        return "DOWN";
    if (action & BUTTON_JOYSTICK)
        return "JOYSTICK";
    if (action & JOYSTICK_ANY)
        return "JOYSTICK_MOVE";
    return "UNKNOWN";
}

// ===================================================================
// Selective Update Methods for Performance Optimization
// ===================================================================

void InputDemoScreen::updateButtonVisuals()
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
        getLayout(layout);
        display.fillRect(0, 0, layout.joystickLeft, layout.statusTop, M1Shield.convertColor(0x0000));
    }

    // Redraw controller layout (handles both small and large internally)
    drawControllerLayout();

    display.endWrite();
}

void InputDemoScreen::updateJoystickVisual()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    display.startWrite();

    if (isSmallDisplay())
    {
        // Clear the line of the joystick
        display.fillRect(0, 3 * SMALL_ROW, display.width(), SMALL_ROW, M1Shield.convertColor(0x0000));
    }
    else
    {
        // Clear the band of the joystick: the right side, above the status
        Layout layout;
        getLayout(layout);
        display.fillRect(layout.joystickLeft, 0, JOYSTICK_WIDTH, layout.statusTop, M1Shield.convertColor(0x0000));
    }

    // Redraw joystick area (handles both small and large internally)
    drawJoystickArea();

    display.endWrite();
}

void InputDemoScreen::updateStatusVisual()
{
    Adafruit_GFX &display = M1Shield.getGFX();

    display.startWrite();

    if (isSmallDisplay())
    {
        // Clear the lines of the status
        display.fillRect(0, 4 * SMALL_ROW, display.width(), 3 * SMALL_ROW, M1Shield.convertColor(0x0000));
    }
    else
    {
        // Clear the band of the status
        int bottomY = display.height() - STATUS_HEIGHT;
        display.fillRect(0, bottomY, display.width(), STATUS_HEIGHT, M1Shield.convertColor(0x0000));
    }

    // Redraw status area (handles both small and large internally)
    drawStatusArea();

    display.endWrite();
}
