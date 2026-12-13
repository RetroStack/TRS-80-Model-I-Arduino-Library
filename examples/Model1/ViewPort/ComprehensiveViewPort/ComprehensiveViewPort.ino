/*
 * Model 1 Comprehensive ViewPort Example
 *
 * Several viewports, coordinate translation, viewport memory and edge cases.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <Video.h>
#include <Cassette.h>
#include <SerialLogger.h>

// Video class instance for TRS-80 screen control
Video video;

// Cassette class needed for 32/64 character mode selection
Cassette cassette;

// Logger for debugging viewport operations
SerialLogger logger;

// Multiple viewport configurations for testing
ViewPort fullScreen = {0, 0, M1_VIDEO_COLS, M1_VIDEO_ROWS};
ViewPort mainWindow = {5, 2, 54, 12};
ViewPort smallWindow = {20, 5, 24, 6};
ViewPort narrowColumn = {M1_VIDEO_COLS - 4, 0, 4, M1_VIDEO_ROWS};
ViewPort statusBar = {0, M1_VIDEO_ROWS - 1, M1_VIDEO_COLS, 1};

// Refreshes the Model 1's RAM while the TEST signal is active (Timer 2)
ISR(TIMER2_COMPA_vect)
{
    Model1.nextUpdate();
}

void setup()
{
    // Initialize serial communication
    Serial.begin(115200);
    delay(1000);

    // Take the bus only while the Model I is switched on (docs/PinMapping.md,
    // Power Order). Pin 17 reads HIGH then, where the shield connects it to
    // edge pin 39 and this Model I has +5V there. The Arduino is switched on
    // first, so the sketch waits up to 10 seconds for pin 17, and 2 seconds
    // more once it reads HIGH, while the Model I starts up. Where pin 17
    // cannot tell, the bus is taken after the 10 seconds anyway, and the
    // logger shows the library's warning.
    if (!Model1.isPowered())
    {
        Serial.println(F("Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on"));
        for (uint8_t i = 0; i < 100 && !Model1.isPowered(); i++)
        {
            delay(100);
        }
        if (Model1.isPowered())
        {
            delay(2000);
        }
    }

    // Initialize the Model 1 hardware interface with RAM refresh on Timer 2:
    // this sketch holds the TEST signal for as long as it runs
    Model1.begin(2);

    // Set up logging: Model1 reports begin() and the take of the bus, and
    // Cassette logs through it; video has the logger of its own
    Model1.setLogger(logger);
    video.setLogger(logger);

    // Take control of the TRS-80 bus. Where it is refused, the logger has
    // said why, and the sketch stops: every call of video would be refused.
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; the log line above says why"));
        while (true)
        {
            delay(1000);
        }
    }

    // Configure video system
    cassette.set64CharacterMode();
    video.setLowerCaseMod(false);

    Serial.println(F("=== Comprehensive ViewPort Example ==="));
    Serial.println(F("Testing multiple viewport configurations"));
}

void loop()
{
    // Multiple viewport demonstrations
    demonstrateMultipleViewports();
    delay(4000);

    // Advanced viewport operations
    demonstrateAdvancedViewportOperations();
    delay(4000);

    // Viewport boundary analysis
    demonstrateViewportAnalysis();
    delay(4000);

    // Dynamic viewport switching
    demonstrateDynamicViewportSwitching();
    delay(4000);

    // Viewport memory operations
    demonstrateViewportMemoryOperations();
    delay(4000);

    // Edge case testing
    demonstrateViewportEdgeCases();
    delay(4000);
}

void demonstrateMultipleViewports()
{
    Serial.println(F("--- Multiple Viewport Demonstration ---"));

    // Start with full screen viewport
    video.setViewPort(fullScreen);
    video.cls('.');

    // Create main content window
    video.setViewPort(mainWindow);
    video.cls(' ');
    drawBorder(F("MAIN WINDOW"));

    // Create small overlay window
    video.setViewPort(smallWindow);
    video.cls(' ');
    drawBorder(F("SMALL"));

    // Create status bar
    video.setViewPort(statusBar);
    video.cls('-');
    video.printF(2, 0, F("STATUS: MULTI-VIEWPORT DEMO ACTIVE"));

    // Create narrow side column
    video.setViewPort(narrowColumn);
    video.cls(' ');
    video.printF(0, 0, F("SIDE"));
    video.printF(1, 1, F("BAR"));

    Serial.println(F("Multiple viewports created with different sizes"));
    delay(3000);
}

void demonstrateAdvancedViewportOperations()
{
    Serial.println(F("--- Advanced Viewport Operations ---"));

    // Work in main window
    video.setViewPort(mainWindow);
    video.cls();

    video.println(F("ADVANCED VIEWPORT FEATURES:"));
    video.println();

    // Demonstrate coordinate system
    video.print(F("VIEWPORT SIZE: "));
    video.print(video.getWidth());
    video.print(F(" x "));
    video.println(video.getHeight());

    video.print(F("SCREEN POSITION: ("));
    video.print(video.getStartX());
    video.print(F(","));
    video.print(video.getStartY());
    // getEndX() and getEndY() are one past the last column and row
    video.print(F(") to ("));
    video.print(video.getEndX() - 1);
    video.print(F(","));
    video.print(video.getEndY() - 1);
    video.println(F(")"));

    video.print(F("TOTAL CHARACTERS: "));
    video.println(video.getSize());
    video.println();

    // Test reading from viewport
    video.println(F("READING TEST:"));
    video.printF(5, 8, F("READ THIS TEXT"));
    char *readText = video.read(5, 8, 4, false);
    video.printF(0, 9, F("READ: '"));
    if (readText)
    {
        video.print(readText);
        free(readText);
    }
    else
    {
        video.print(F("ERROR"));
    }
    video.println(F("'"));

    Serial.println(F("Advanced viewport operations completed"));
}

void demonstrateViewportAnalysis()
{
    Serial.println(F("--- Viewport Analysis ---"));

    video.setViewPort(mainWindow);
    video.cls();

    // The heading and the ten lines below take eleven of the twelve rows. A
    // newline on the last row would scroll the heading out of the viewport.
    video.println(F("VIEWPORT COORDINATE ANALYSIS:"));

    // Show how viewport coordinates translate to screen coordinates
    for (int viewY = 0; viewY < 5; viewY++)
    {
        for (int viewX = 0; viewX < 10; viewX += 5)
        {
            uint8_t screenX = video.getAbsoluteX(viewX);
            uint8_t screenY = video.getAbsoluteY(viewY);
            uint16_t address = video.getAddress(viewX, viewY);

            video.print(F("VP("));
            video.print(viewX);
            video.print(F(","));
            video.print(viewY);
            video.print(F(")=SCR("));
            video.print(screenX);
            video.print(F(","));
            video.print(screenY);
            video.print(F(")"));

            if (viewX == 0)
            {
                video.print(F(" @0x"));
                video.print(address, HEX);
            }
            video.println();
        }
    }

    Serial.println(F("Viewport coordinate analysis completed"));
}

void demonstrateDynamicViewportSwitching()
{
    Serial.println(F("--- Dynamic Viewport Switching ---"));

    // Animate viewport size changes
    for (int size = 10; size <= 50; size += 5)
    {
        ViewPort dynamicViewPort;
        dynamicViewPort.x = (M1_VIDEO_COLS - size) / 2;
        dynamicViewPort.y = (M1_VIDEO_ROWS - size / 3) / 2;
        dynamicViewPort.width = size;
        dynamicViewPort.height = size / 3;

        video.setViewPort(dynamicViewPort);
        video.cls();

        video.print(F("SIZE: "));
        video.print(size);
        video.print(F(" x "));
        video.println(size / 3);

        video.print(F("DYNAMIC VIEWPORT"));
        video.println();
        video.print(F("ANIMATION TEST"));

        delay(500);
    }

    // Return to main window
    video.setViewPort(mainWindow);
    video.cls();
    video.println(F("DYNAMIC SWITCHING COMPLETE"));

    Serial.println(F("Dynamic viewport switching completed"));
}

void demonstrateViewportMemoryOperations()
{
    Serial.println(F("--- Viewport Memory Operations ---"));

    video.setViewPort(smallWindow);
    video.cls();

    // Fill viewport with pattern
    video.clsF(F("AB"));
    delay(1000);

    Serial.println(F("Viewport Memory Contents:"));
    for (uint8_t y = 0; y < video.getHeight(); y++)
    {
        Serial.print(F("Row "));
        Serial.print(y);
        Serial.print(F(": "));

        for (uint8_t x = 0; x < video.getWidth(); x++)
        {
            uint16_t address = video.getAddress(x, y);
            uint8_t memByte = Model1.readMemory(address);
            char character = video.convertModel1CharacterToLocal(memByte);

            if (character >= 32 && character <= 126)
                Serial.print(character);
            else
                Serial.print('.');
        }
        Serial.println();
    }

    // Show memory address mapping
    video.cls();
    video.println(F("MEMORY MAPPING:"));
    uint16_t startAddr = video.getAddress(0, 0);
    uint16_t endAddr = video.getAddress(video.getWidth() - 1, video.getHeight() - 1);

    video.print(F("START: 0x"));
    video.println(startAddr, HEX);
    video.print(F("END: 0x"));
    video.println(endAddr, HEX);

    Serial.println(F("Viewport memory operations completed"));
}

void demonstrateViewportEdgeCases()
{
    Serial.println(F("--- Viewport Edge Cases ---"));

    // Test minimum viewport
    ViewPort miniViewPort = {30, 8, 4, 2};
    video.setViewPort(miniViewPort);
    video.cls();
    video.print(F("MINI"));
    video.printF(0, 1, F("4x2"));
    delay(2000);

    // Test single character viewport
    ViewPort singleChar = {32, 8, 1, 1};
    video.setViewPort(singleChar);
    video.cls();
    video.print(F("X"));
    delay(1000);

    // Test viewport at screen edges
    ViewPort rightEdge = {M1_VIDEO_COLS - 1, 0, 1, M1_VIDEO_ROWS};
    video.setViewPort(rightEdge);
    video.cls('I');
    delay(1000);

    ViewPort bottomEdge = {0, M1_VIDEO_ROWS - 1, M1_VIDEO_COLS, 1};
    video.setViewPort(bottomEdge);
    video.cls('-');
    video.printF(25, 0, F("BOTTOM EDGE"));
    delay(2000);

    // Test auto-scroll in small viewport
    video.setViewPort(miniViewPort);
    video.cls();
    video.setAutoScroll(true);

    for (int i = 1; i <= 5; i++)
    {
        video.print(F("L"));
        video.println(i);
        delay(800);
    }

    Serial.println(F("Edge case testing completed"));

    // Reset to main window for next iteration
    video.setViewPort(mainWindow);
}

void drawBorder(const __FlashStringHelper *title)
{
    // Draw top border
    drawHorizontalBorder(0);

    // Draw title in top border
    size_t titleLength = title ? strlen_P((PGM_P)title) : 0;
    if (titleLength > 0)
    {
        uint8_t titleStart = (video.getWidth() - titleLength - 2) / 2;
        video.printF(titleStart, 0, F(" "));
        video.print(title);
        video.print(F(" "));
    }

    // Draw side borders
    for (int y = 1; y < video.getHeight() - 1; y++)
    {
        video.printF(0, y, F("I"));
        video.printF(video.getWidth() - 1, y, F("I"));
    }

    // Draw bottom border
    drawHorizontalBorder(video.getHeight() - 1);
}

// Draw a border across the viewport on one row: a '+' at each end and '-'
// between them. It ends without a newline, which on the last row would
// scroll the viewport.
void drawHorizontalBorder(uint8_t row)
{
    video.printF(0, row, F("+"));
    for (int x = 1; x < video.getWidth() - 1; x++)
    {
        video.print(F("-"));
    }
    video.print(F("+"));
}
