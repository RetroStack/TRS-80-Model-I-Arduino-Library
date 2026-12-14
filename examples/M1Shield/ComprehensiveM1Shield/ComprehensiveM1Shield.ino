/*
 * Comprehensive M1Shield Example
 *
 * Input statistics, three display pages and periodic diagnostics on Serial.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <M1Shield.h>
#include <utils.h> // freeMemory()

// First, tell the system which display you have.
// Uncomment exactly one and comment out the rest.

// For ST7789 240x320 displays (most common, landscape becomes 320x240)
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;

// For ST7789 240x240 square displays
// #include <Display_ST7789_240x240.h>
// Display_ST7789_240x240 displayProvider;

// For ST7789 320x170 wide displays (landscape)
// #include <Display_ST7789_320x170.h>
// Display_ST7789_320x170 displayProvider;

// For smaller ST7735 128x160 displays (landscape becomes 160x128)
// #include <Display_ST7735.h>
// Display_ST7735 displayProvider;

// For large ST7796 320x480 displays (landscape becomes 480x320)
// #include <Display_ST7796.h>
// Display_ST7796 displayProvider;

// For ILI9325 240x320 displays (pins as the SPI panels, landscape becomes 320x240)
// #include <Display_ILI9325.h>
// Display_ILI9325 displayProvider;

// For ILI9341 240x320 displays (landscape becomes 320x240)
// #include <Display_ILI9341.h>
// Display_ILI9341 displayProvider;

// For large HX8357 320x480 displays (portrait: the provider keeps rotation 0)
// #include <Display_HX8357.h>
// Display_HX8357 displayProvider;

// For monochrome SSD1306 OLED displays (128x64) on SPI, header J4; on I2C,
// header J5, declare displayProvider(false), or (false, 0x3D)
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

// For monochrome SH1106 OLED displays (128x64) on I2C, header J5, at 0x3C, or
// (false, 0x3D); on SPI, header J4, declare displayProvider(true)
// #include <Display_SH1106.h>
// Display_SH1106 displayProvider;

// ===================================================================
// GLOBAL VARIABLES FOR ANALYSIS
// ===================================================================
struct InputStatistics
{
    unsigned long buttonPresses = 0;
    unsigned long joystickMoves = 0;
    unsigned long totalInputs = 0;
    unsigned long sessionStart = 0;
    unsigned long responseCount = 0;     // Times between two button presses that were measured
    unsigned long totalResponseTime = 0; // Sum of those times
    float averageResponseTime = 0.0;
    unsigned long fastestResponse = 999999;
    unsigned long slowestResponse = 0;
};

struct DisplayStatistics
{
    unsigned long frameCount = 0;
    unsigned long drawCalls = 0;
};

struct HardwareHealth
{
    bool displayStarted = false; // Whether begin() started the display driver and a frame could be pushed
    float systemLoad = 0.0;
};

InputStatistics inputStats;
DisplayStatistics displayStats;
HardwareHealth hardwareHealth;

unsigned long lastStatsUpdate = 0;
unsigned long lastDiagnostic = 0;
int currentDisplayMode = 0;
unsigned long modeChangeTime = 0;
unsigned long lastPageDraw = 0; // When the page of the current display mode was last drawn
const __FlashStringHelper *lastInput = nullptr; // Name of the last button pressed or direction of the stick entered, for the title bar

// ===================================================================
// SETUP FUNCTION
// ===================================================================
void setup()
{
    Serial.begin(115200);

    Serial.println(F("=== Comprehensive M1Shield Example ==="));
    Serial.println(F("Advanced hardware testing and diagnostics"));
    Serial.println();

    // Initialize statistics
    inputStats.sessionStart = millis();

    // Display provider information. The name of a provider carries the size
    // of its panel, as in "ST7789 320x240".
    Serial.println(F("Display Provider Analysis:"));
    Serial.print(F("  Provider: "));
    Serial.println(displayProvider.getName());
    Serial.print(F("  Color Depth: "));
    Serial.println(displayProvider.isMonochrome() ? F("1-bit monochrome") : F("16-bit RGB565"));
    Serial.println();

    // Initialize M1Shield with comprehensive setup
    Serial.println(F("Initializing M1Shield hardware..."));
    unsigned long initStart = millis();
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
    unsigned long initTime = millis() - initStart;

    Serial.print(F("M1Shield.begin() took "));
    Serial.print(initTime);
    Serial.println(F(" ms"));

    // Perform comprehensive hardware test
    performHardwareTest();

    // Initialize display with advanced graphics
    initializeAdvancedDisplay();

    Serial.println();
    Serial.println(F("=== System Ready for Analysis ==="));
    Serial.println(F("Real-time statistics will be displayed every 5 seconds"));
    Serial.println(F("Press buttons and use joystick for comprehensive testing"));
    Serial.println(F("========================================"));
}

// ===================================================================
// MAIN LOOP
// ===================================================================
void loop()
{
    unsigned long loopStart = micros();

    // Advanced input monitoring
    analyzeInputs();

    // Update display with current mode
    updateAdvancedDisplay();

    // Update LED with advanced patterns
    updateAdvancedLED();

    // Periodic statistics and diagnostics
    if (millis() - lastStatsUpdate > 5000)
    {
        displayStatistics();
        lastStatsUpdate = millis();
    }

    if (millis() - lastDiagnostic > 10000)
    {
        performDiagnostics();
        lastDiagnostic = millis();
    }

    // Calculate system load: the share of this pass that was work, the rest
    // of it being the 10 ms delay below
    unsigned long loopTime = micros() - loopStart;
    hardwareHealth.systemLoad = loopTime / (loopTime + 10000.0) * 100.0;

    delay(10); // High-frequency monitoring
}

// ===================================================================
// HARDWARE TESTING FUNCTIONS
// ===================================================================
void performHardwareTest()
{
    Serial.println(F("Performing comprehensive hardware test..."));

    // Check the display driver. That is all the sketch can check: the driver
    // of a color TFT, and of an SSD1306 or SH1106 on SPI, sends its commands
    // whether a panel is connected or not.
    Serial.print(F("  Display driver: "));
    hardwareHealth.displayStarted = checkDisplayDriver();
    Serial.println(driverText(hardwareHealth.displayStarted));
    Serial.println(F("  Only an SSD1306 or SH1106 on I2C reports a missing panel. Blank? See docs/Troubleshooting.md, The Display Stays Blank"));

    // Show the LED colors. Nothing reads the LED back, so whether it works
    // is for the user to see.
    Serial.println(F("  LED test: watch for red, green and blue"));
    showLEDColors();

    Serial.println(F("Hardware test completed"));
}

// Whether the display driver was started: begin() created the panel and a
// test pattern could be pushed to it. Whether a panel shows it, the sketch
// cannot tell.
bool checkDisplayDriver()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Draw test pattern
    gfx.fillScreen(M1Shield.convertColor(0x0000));
    gfx.fillRect(0, 0, 10, 10, M1Shield.convertColor(0xFFFF));

    // Push the drawing to the panel. A TFT panel shows it as it is drawn, a
    // buffered panel (the OLEDs) only now.
    bool pushed = M1Shield.display();

    return pushed && M1Shield.isDisplayInitialized();
}

// One color of the LED test, named on Serial as it is shown and held for half
// a second, long enough to be checked by eye
void showLEDColor(LEDColor color, const __FlashStringHelper *name)
{
    Serial.print(F("  LED: "));
    Serial.println(name);
    M1Shield.setLEDColor(color);
    delay(500);
}

void showLEDColors()
{
    showLEDColor(LEDColor::COLOR_RED, F("red"));
    showLEDColor(LEDColor::COLOR_GREEN, F("green"));
    showLEDColor(LEDColor::COLOR_BLUE, F("blue"));
    M1Shield.setLEDColor(LEDColor::COLOR_OFF);
}

// ===================================================================
// ADVANCED INPUT ANALYSIS
// ===================================================================
void analyzeInputs()
{
    static JoystickDirection lastJoyDir = CENTER;
    static unsigned long lastPressTime = 0;

    // Menu, Select, Up, Down, Left, Right, Joy. was...Pressed() is true once
    // for each press: the library debounces the button, so a contact that
    // bounces is one press and letting go is none. is...Pressed() is the
    // level of the pin at this moment. It tells what is held, as in
    // updateAdvancedLED(), and counts every bounce if it is used to count.
    const bool pressedButtons[7] = {
        M1Shield.wasMenuPressed(),
        M1Shield.wasSelectPressed(),
        M1Shield.wasUpPressed(),
        M1Shield.wasDownPressed(),
        M1Shield.wasLeftPressed(),
        M1Shield.wasRightPressed(),
        M1Shield.wasJoystickPressed()};

    const __FlashStringHelper *buttonNames[] = {F("Menu"), F("Select"), F("Up"), F("Down"), F("Left"), F("Right"), F("JoyBtn")};
    const __FlashStringHelper *input = nullptr; // The last input of this pass

    // Analyze button presses with timing
    for (int i = 0; i < 7; i++)
    {
        if (pressedButtons[i])
        {
            unsigned long pressTime = millis();

            inputStats.buttonPresses++;
            inputStats.totalInputs++;

            Serial.print(F("INPUT: "));
            Serial.print(buttonNames[i]);
            Serial.print(F(" pressed"));

            // The response time is the time since the press before this
            // one. The first press has none.
            if (lastPressTime > 0)
            {
                unsigned long responseTime = pressTime - lastPressTime;

                // Update response time statistics
                if (responseTime < inputStats.fastestResponse)
                {
                    inputStats.fastestResponse = responseTime;
                }
                if (responseTime > inputStats.slowestResponse)
                {
                    inputStats.slowestResponse = responseTime;
                }

                // Update average response time
                inputStats.responseCount++;
                inputStats.totalResponseTime += responseTime;
                inputStats.averageResponseTime =
                    (float)inputStats.totalResponseTime / inputStats.responseCount;

                Serial.print(F(" (Response: "));
                Serial.print(responseTime);
                Serial.print(F(" ms)"));
            }
            Serial.println();

            lastPressTime = pressTime;
            input = buttonNames[i];
        }
    }

    // Analyze joystick movement
    JoystickDirection currentJoyDir = M1Shield.getJoystickDirection();
    if (currentJoyDir != lastJoyDir)
    {
        inputStats.joystickMoves++;
        inputStats.totalInputs++;

        Serial.print(F("JOYSTICK: "));
        Serial.print(F("X="));
        Serial.print(M1Shield.getJoystickX());
        Serial.print(F(", Y="));
        Serial.print(M1Shield.getJoystickY());
        Serial.print(F(" (Direction changed)"));
        Serial.println();

        // A direction is an input for the title bar, the return to the
        // center is not. The names are in the order of JoystickDirection.
        if (currentJoyDir != CENTER)
        {
            const __FlashStringHelper *stickNames[] = {F("Joy <"), F("Joy >"), F("Joy ^"), F("Joy v"), F("Joy ^<"), F("Joy ^>"), F("Joy v<"), F("Joy v>")};
            input = stickNames[currentJoyDir - 1];
        }

        lastJoyDir = currentJoyDir;
    }

    // The title bar shows the last input on every page, at once
    if (input != nullptr)
    {
        lastInput = input;
        drawLastInput();
        M1Shield.display();
        displayStats.frameCount++;
    }
}

// ===================================================================
// ADVANCED DISPLAY FUNCTIONS
// ===================================================================
void initializeAdvancedDisplay()
{
    // Clear screen with gradient background
    drawGradientBackground();

    // Draw comprehensive interface
    drawAdvancedInterface();
    drawLastInput();

    // Push the drawing to the panel, as in checkDisplayDriver()
    M1Shield.display();

    displayStats.frameCount++;

    // Draw the first page, the statistics. Its 10 seconds start now.
    modeChangeTime = millis();
    clearModePage();
    drawCurrentMode();
}

void updateAdvancedDisplay()
{
    // Cycle through different display modes every 10 seconds
    if (millis() - modeChangeTime > 10000)
    {
        currentDisplayMode = (currentDisplayMode + 1) % 3;
        modeChangeTime = millis();

        clearModePage();
        drawCurrentMode();
    }
    else if (millis() - lastPageDraw >= 1000)
    {
        // While a page is up, its lines are written again once a second, so
        // that a press shows on the statistics page soon after it was made
        drawCurrentMode();
    }
}

// Write the lines of the current display mode with the values of this moment
void drawCurrentMode()
{
    switch (currentDisplayMode)
    {
    case 0:
        drawStatisticsMode();
        break;
    case 1:
        drawDiagnosticsMode();
        break;
    case 2:
        drawPerformanceMode();
        break;
    }

    // Push the drawing to the panel, as in checkDisplayDriver()
    M1Shield.display();

    lastPageDraw = millis();
    displayStats.frameCount++;
    displayStats.drawCalls++;
}

void drawGradientBackground()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    // Simple gradient effect
    for (int y = 0; y < M1Shield.getScreenHeight(); y += 4)
    {
        uint16_t color = M1Shield.convertColor((y * 0x1F) / M1Shield.getScreenHeight());
        gfx.fillRect(0, y, M1Shield.getScreenWidth(), 4, color);
    }
}

// Whether the display is a small one: 128 pixels or less either way, as the
// OLEDs are. The pages are laid out for 64 rows then.
bool isSmallPanel()
{
    return RenderTarget::isSmallSize(M1Shield.getScreenWidth(), M1Shield.getScreenHeight());
}

// Row of a line of a display mode, line 0 being its heading. A small display
// has a title bar of 10 rows and five lines 10 rows apart below it.
int16_t modeLineY(uint8_t line)
{
    if (isSmallPanel())
    {
        return 12 + 10 * line;
    }
    return (line == 0) ? 30 : 35 + 10 * line;
}

void drawAdvancedInterface()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();
    const bool small = isSmallPanel();

    // Title bar. The title leaves room for the last input before the dot:
    // 6 characters on a small display, 12 on the others, which have the full
    // title from 320 pixels across.
    gfx.fillRect(0, 0, M1Shield.getScreenWidth(), small ? 10 : 20, M1Shield.convertColor(0x001F));
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);
    gfx.setCursor(2, small ? 1 : 6);
    if (small)
    {
        gfx.print(F("M1 Analysis"));
    }
    else
    {
        gfx.print((M1Shield.getScreenWidth() >= 320) ? F("M1Shield Comprehensive Analysis") : F("M1Shield Analysis"));
    }

    // Status indicator: green when the display driver was started
    gfx.fillCircle(M1Shield.getScreenWidth() - (small ? 6 : 10), small ? 5 : 10, small ? 3 : 5,
                   M1Shield.convertColor(hardwareHealth.displayStarted ? 0x07E0 : 0xF800));
}

// Write the last input into the title bar, right-aligned and 2 pixels clear
// of the status dot: "Last: Select" on a display that is not small, "Select"
// on a small one, and "-" before the first input. The field is cleared to
// the color of the bar first, as wide as its longest text: 6 characters of
// 6 pixels for a name, and "Last: " in front of it.
void drawLastInput()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();
    const bool small = isSmallPanel();
    const int16_t right = M1Shield.getScreenWidth() - (small ? 11 : 17);
    const int16_t width = small ? 36 : 72;

    gfx.fillRect(right - width, 0, width, small ? 10 : 20, M1Shield.convertColor(0x001F));

    const __FlashStringHelper *name = (lastInput != nullptr) ? lastInput : F("-");
    const int16_t length = (int16_t)strlen_P((const char *)name) + (small ? 0 : 6);
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);
    gfx.setCursor(right - 6 * length, small ? 1 : 6);
    if (!small)
    {
        gfx.print(F("Last: "));
    }
    gfx.print(name);
}

void drawStatisticsMode()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    beginModePage(gfx, F("STATISTICS MODE"));

    beginModeLine(gfx, 1);
    gfx.print(F("Button Presses: "));
    gfx.print(inputStats.buttonPresses);

    beginModeLine(gfx, 2);
    gfx.print(F("Joystick Moves: "));
    gfx.print(inputStats.joystickMoves);

    beginModeLine(gfx, 3);
    gfx.print(F("Total Inputs: "));
    gfx.print(inputStats.totalInputs);

    // There is an average once a time between two presses was measured. The
    // label is short where a line holds 20 characters.
    if (inputStats.responseCount > 0)
    {
        beginModeLine(gfx, 4);
        gfx.print(isSmallPanel() ? F("Avg: ") : F("Avg Response: "));
        gfx.print(inputStats.averageResponseTime, 1);
        gfx.print(F(" ms"));
    }
}

void drawDiagnosticsMode()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    beginModePage(gfx, F("DIAGNOSTICS MODE"));

    drawDriverLine(gfx, 1, F("Driver: "), hardwareHealth.displayStarted);

    beginModeLine(gfx, 2);
    gfx.print(F("System Load: "));
    gfx.print(hardwareHealth.systemLoad, 1);
    gfx.print(F("%"));
}

void drawPerformanceMode()
{
    Adafruit_GFX &gfx = M1Shield.getGFX();

    beginModePage(gfx, F("PERFORMANCE MODE"));

    beginModeLine(gfx, 1);
    gfx.print(F("Frames: "));
    gfx.print(displayStats.frameCount);

    beginModeLine(gfx, 2);
    gfx.print(F("Draw Calls: "));
    gfx.print(displayStats.drawCalls);

    beginModeLine(gfx, 3);
    gfx.print(F("Uptime: "));
    gfx.print((millis() - inputStats.sessionStart) / 1000);
    gfx.print(F(" s"));

    // Measured: the SRAM between the heap and the stack at this moment
    beginModeLine(gfx, 4);
    gfx.print(F("Free RAM: "));
    gfx.print(freeMemory());
    gfx.print(F(" bytes"));
}

// Clear the content area for the page of another display mode. That takes
// far longer than writing its lines, so it is done once per page.
void clearModePage()
{
    // The page starts below the title bar, which is 10 rows high on a small
    // display and 20 on the others
    const int16_t top = isSmallPanel() ? 11 : 25;

    M1Shield.getGFX().fillRect(0, top, M1Shield.getScreenWidth(), M1Shield.getScreenHeight() - top,
                               M1Shield.convertColor(0x0000));
}

// Set the text up for a display mode and print its heading
void beginModePage(Adafruit_GFX &gfx, const __FlashStringHelper *title)
{
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
    gfx.setTextSize(1);

    beginModeLine(gfx, 0);
    gfx.print(title);
}

// Start a line of a display mode: clear its row and put the cursor at its
// start. A panel keeps what was drawn on it, so without the clearing a new
// value would be written over the old one. A character at text size 1 is 8
// rows high.
void beginModeLine(Adafruit_GFX &gfx, uint8_t line)
{
    gfx.fillRect(0, modeLineY(line), M1Shield.getScreenWidth(), 8, M1Shield.convertColor(0x0000));
    gfx.setCursor(5, modeLineY(line));
}

// Print a label and, in its colour, whether the display driver was started.
// The text colour is white again afterwards.
void drawDriverLine(Adafruit_GFX &gfx, uint8_t line, const __FlashStringHelper *label, bool started)
{
    beginModeLine(gfx, line);
    gfx.print(label);
    gfx.setTextColor(M1Shield.convertColor(started ? 0x07E0 : 0xF800));
    gfx.print(driverText(started));
    gfx.setTextColor(M1Shield.convertColor(0xFFFF));
}

// What the check of the display driver found, on the display and on Serial
const __FlashStringHelper *driverText(bool started)
{
    return started ? F("started") : F("not started");
}

// ===================================================================
// ADVANCED LED FUNCTIONS
// ===================================================================
void updateAdvancedLED()
{
    static unsigned long lastLEDUpdate = 0;
    static int ledPhase = 0;

    // Advanced LED patterns based on system state
    if (millis() - lastLEDUpdate > 100)
    {
        if (inputStats.totalInputs > 0)
        {
            // Pulse pattern when inputs detected
            ledPhase = (ledPhase + 1) % 20;
            if (ledPhase < 10)
            {
                M1Shield.setLEDColor(LEDColor::COLOR_GREEN);
            }
            else
            {
                M1Shield.setLEDColor(LEDColor::COLOR_OFF);
            }
        }
        else
        {
            // Breathing pattern when idle
            ledPhase = (ledPhase + 1) % 40;
            if (ledPhase < 20)
            {
                M1Shield.setLEDColor(LEDColor::COLOR_BLUE);
            }
            else
            {
                M1Shield.setLEDColor(LEDColor::COLOR_OFF);
            }
        }
        lastLEDUpdate = millis();
    }

    // Override with input-specific colors
    if (M1Shield.isJoystickPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_WHITE);
    }
    else if (M1Shield.isMenuPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_CYAN);
    }
    else if (M1Shield.isSelectPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_YELLOW);
    }
    else if (M1Shield.isUpPressed() || M1Shield.isDownPressed() ||
             M1Shield.isLeftPressed() || M1Shield.isRightPressed())
    {
        M1Shield.setLEDColor(LEDColor::COLOR_MAGENTA);
    }
}

// ===================================================================
// STATISTICS AND DIAGNOSTICS
// ===================================================================
void displayStatistics()
{
    unsigned long sessionTime = millis() - inputStats.sessionStart;
    float inputRate = inputStats.totalInputs / (sessionTime / 1000.0);

    Serial.println();
    Serial.println(F("=== REAL-TIME STATISTICS ==="));
    Serial.print(F("Session Time: "));
    Serial.print(sessionTime / 1000);
    Serial.println(F(" seconds"));

    Serial.print(F("Total Inputs: "));
    Serial.println(inputStats.totalInputs);

    Serial.print(F("Button Presses: "));
    Serial.println(inputStats.buttonPresses);

    Serial.print(F("Joystick Moves: "));
    Serial.println(inputStats.joystickMoves);

    Serial.print(F("Input Rate: "));
    Serial.print(inputRate, 2);
    Serial.println(F(" inputs/sec"));

    // The response times exist once a time between two presses was measured
    if (inputStats.responseCount > 0)
    {
        Serial.print(F("Avg Response: "));
        Serial.print(inputStats.averageResponseTime, 1);
        Serial.println(F(" ms"));

        Serial.print(F("Fastest Response: "));
        Serial.print(inputStats.fastestResponse);
        Serial.println(F(" ms"));

        Serial.print(F("Slowest Response: "));
        Serial.print(inputStats.slowestResponse);
        Serial.println(F(" ms"));
    }

    Serial.print(F("Display Frames: "));
    Serial.println(displayStats.frameCount);

    Serial.print(F("System Load: "));
    Serial.print(hardwareHealth.systemLoad, 1);
    Serial.println(F("%"));

    Serial.println(F("============================"));
}

void performDiagnostics()
{
    Serial.println();
    Serial.println(F("=== HARDWARE DIAGNOSTICS ==="));

    // The check of the display driver, which ran once, in setup()
    Serial.print(F("Display driver: "));
    Serial.print(driverText(hardwareHealth.displayStarted));
    Serial.println(F(" (from setup)"));

    // System performance
    Serial.print(F("System Performance: "));
    if (hardwareHealth.systemLoad < 50)
    {
        Serial.println(F("EXCELLENT"));
    }
    else if (hardwareHealth.systemLoad < 75)
    {
        Serial.println(F("GOOD"));
    }
    else
    {
        Serial.println(F("STRESSED"));
    }

    Serial.println(F("============================"));
}
