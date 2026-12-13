/*
 * Model 1 Comprehensive Video Example
 *
 * Character conversion, a video memory dump, viewport queries, character modes and graphics characters.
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

// Logger for debugging and information output
SerialLogger logger;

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
    video.setAutoScroll(true);

    Serial.println(F("=== Comprehensive Video Example ==="));
    Serial.println(F("Demonstrating advanced video operations"));
}

void loop()
{
    // Advanced screen operations
    demonstrateAdvancedScreenOperations();
    delay(3000);

    // Character conversion demonstrations
    demonstrateCharacterConversion();
    delay(3000);

    // Memory reading and analysis
    demonstrateMemoryOperations();
    delay(3000);

    // Viewport information
    demonstrateViewportInformation();
    delay(3000);

    // Auto-scroll on and off
    demonstrateAutoScroll();
    delay(3000);

    // Character mode switching
    demonstrateCharacterModes();
    delay(3000);

    // Graphics characters, written and read as codes
    demonstrateGraphics();
    delay(3000);
}

void demonstrateAdvancedScreenOperations()
{
    Serial.println(F("--- Advanced Screen Operations ---"));

    video.cls();

    // Test different clear patterns
    video.clsF(F("*-*-"));
    Serial.println(F("Cleared with pattern: *-*-"));
    delay(1500);

    // Advanced positioning with bounds checking
    video.cls();
    video.printF(20, 0, F("TESTING BOUNDARIES"));

    // Test edge positions
    video.printF(0, 0, F("TOP-LEFT "));
    video.printF(55, 0, F("TOP-RIGHT"));
    video.printF(0, 15, F("BOTTOM-LEFT"));
    video.printF(52, 15, F("BOTTOM-RIGHT")); // 12 characters: columns 52 to 63

    // Test center positioning
    uint8_t centerX = (video.getWidth() - 6) / 2; // 6 = length of "CENTER"
    uint8_t centerY = video.getHeight() / 2;
    video.printF(centerX, centerY, F("CENTER"));

    Serial.println(F("Positioned text at screen boundaries and center"));
    delay(2000);
}

void demonstrateCharacterConversion()
{
    Serial.println(F("--- Character Conversion ---"));

    video.cls();
    video.println(F("CHARACTER CONVERSION TEST:"));
    video.println();

    // Test character conversion both ways. The text is kept in flash, like
    // every other text of the examples, and read a byte at a time.
    static const char testChars[] PROGMEM = "ABCabc123!@#";

    video.print(F("ORIGINAL: "));
    video.println((const __FlashStringHelper *)testChars);

    video.print(F("TO MODEL1: "));
    for (int i = 0; pgm_read_byte(&testChars[i]) != '\0'; i++)
    {
        char converted = video.convertLocalCharacterToModel1(pgm_read_byte(&testChars[i]));
        video.print(converted, true); // Print raw to avoid double conversion
    }
    video.println();

    video.print(F("BACK TO LOCAL: "));
    for (int i = 0; pgm_read_byte(&testChars[i]) != '\0'; i++)
    {
        char toModel1 = video.convertLocalCharacterToModel1(pgm_read_byte(&testChars[i]));
        char backToLocal = video.convertModel1CharacterToLocal(toModel1);
        video.print(backToLocal);
    }

    Serial.println(F("Character conversion test completed"));
    delay(3000);
}

void demonstrateMemoryOperations()
{
    Serial.println(F("--- Memory Operations ---"));

    video.cls();
    video.println(F("MEMORY DUMP EXAMPLE"));
    video.println(F("CHECK SERIAL OUTPUT"));

    // Analyze and display memory contents
    Serial.println(F("=== VIDEO MEMORY DUMP ==="));
    Serial.println(F("Row      | Hex Data, 8 bytes per group | ASCII"));

    char hex[3]; // Two hex digits and the terminating zero
    for (uint16_t row = 0; row < M1_VIDEO_ROWS; row++)
    {
        // Read one row of the screen, 64 bytes. readMemory() with a length
        // returns a buffer it allocates, or nullptr when it cannot; the
        // buffer is freed once the row is printed. A row at a time needs 64
        // bytes of SRAM, where a copy of the whole screen would hold 1 KB of
        // the Mega's 8 KB for as long as the sketch runs.
        uint8_t *rowData = Model1.readMemory(M1_VIDEO_START + row * M1_VIDEO_COLS, M1_VIDEO_COLS);
        if (!rowData)
        {
            Serial.println(F("Not enough memory for a row - dump stopped"));
            break;
        }

        Serial.print(F("Row "));
        if (row < 10)
            Serial.print('0');
        Serial.print(row);
        Serial.print(F("   | "));

        // Print hex values for one row (64 characters)
        for (uint8_t col = 0; col < M1_VIDEO_COLS; col += 8)
        {
            for (uint8_t i = 0; i < 8; i++)
            {
                Serial.print(uint8ToHex(rowData[col + i], hex));
                Serial.print(' ');
            }
            Serial.print(F("| "));
        }

        // Print ASCII representation
        for (uint8_t col = 0; col < M1_VIDEO_COLS; col++)
        {
            char ch = video.convertModel1CharacterToLocal(rowData[col]);
            if (ch >= 32 && ch <= 126)
                Serial.print(ch);
            else
                Serial.print('.');
        }
        Serial.println();

        free(rowData);
    }

    delay(2000);
}

void demonstrateViewportInformation()
{
    Serial.println(F("--- Viewport Information ---"));

    video.cls();
    video.println(F("VIEWPORT INFO:"));

    // Display viewport dimensions
    video.print(F("SIZE: "));
    video.print(video.getWidth());
    video.print(F("X"));
    video.print(video.getHeight());
    video.println();

    video.print(F("START: ("));
    video.print(video.getStartX());
    video.print(F(","));
    video.print(video.getStartY());
    video.println(F(")"));

    // The end is one past the last column and row, (64,16) for the whole screen
    video.print(F("END: ("));
    video.print(video.getEndX());
    video.print(F(","));
    video.print(video.getEndY());
    video.println(F(")"));

    video.print(F("TOTAL CHARS: "));
    video.println(video.getSize());

    // Demonstrate address calculation
    video.println();
    video.println(F("ADDRESS CALCULATION:"));
    uint8_t testX = 10, testY = 5;
    uint16_t address = video.getAddress(testX, testY);
    video.print(F("ADDR("));
    video.print(testX);
    video.print(F(","));
    video.print(testY);
    video.print(F(") = 0x"));
    video.println(address, HEX);

    Serial.println(F("Viewport information displayed"));
    delay(3000);
}

void demonstrateAutoScroll()
{
    Serial.println(F("--- Auto-scroll ---"));

    video.cls();
    video.println(F("AUTO-SCROLL TEST"));

    // Test auto-scroll behavior
    video.println(F("TESTING AUTO-SCROLL..."));
    video.setAutoScroll(true);

    // Fill screen to trigger scrolling
    for (int i = 1; i <= 25; i++)
    {
        video.print(F("LINE "));
        video.print(i);
        video.print(F(" - AUTO SCROLL TEST"));
        video.println();
        delay(200);
    }

    delay(1000);

    // Test without auto-scroll
    video.cls();
    video.println(F("TESTING WITHOUT AUTO-SCROLL..."));
    video.setAutoScroll(false);

    // This should wrap to top when reaching bottom
    for (int i = 1; i <= 20; i++)
    {
        video.print(F("LINE "));
        video.print(i);
        video.print(F(" - NO AUTO SCROLL"));
        video.println();
        delay(100);
    }

    // Re-enable auto-scroll for normal operation
    video.setAutoScroll(true);

    Serial.println(F("Auto-scroll test completed"));
    delay(2000);
}

void demonstrateCharacterModes()
{
    Serial.println(F("--- Character Mode Switching ---"));

    video.cls();
    video.println(F("CHARACTER MODE TEST"));
    video.println();

    // Test 64-character mode
    video.println(F("64-CHAR MODE:"));
    // These characters will automatically be mapped as best as possible
    video.println(F("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*()_+-=[]{}|;:,.<>?"));
    delay(2000);

    // Switch to 32-character mode. The Model 1 then shows every second cell
    // of video memory at double width, and the 32-column layout makes Video
    // print into the cells it shows.
    cassette.set32CharacterMode();
    delay(500);

    video.cls(); // Still in the 64-column layout: clears the cells that are not shown as well
    video.set32CharacterLayout(true);
    video.println(F("32-CHAR MODE:"));
    video.print(F("ABCDEFGHIJKLMNOPQRSTUVWXYZ012345")); // 32 characters fill the row
    video.print(F("NOTICE THE DOUBLING EFFECT"));
    delay(3000);

    // Switch back to 64-character mode, and the layout with it
    cassette.set64CharacterMode();
    video.set32CharacterLayout(false);
    delay(500);

    video.cls();
    video.println(F("BACK TO 64-CHAR MODE"));
    video.println(F("FULL WIDTH RESTORED"));

    Serial.println(F("Character mode switching completed"));
    delay(2000);
}

void demonstrateGraphics()
{
    Serial.println(F("--- Graphics Characters ---"));

    // clsRaw() fills the screen with a code as it is. 0x80 is the graphics
    // character with no block lit, so the screen looks empty.
    video.clsRaw(0x80);

    // The 64 graphics characters, 0x80 to 0xBF, side by side in row 8. Bits 0
    // to 5 of a code light the six blocks of its cell, two across and three
    // down. writeRaw() writes the codes as they are, where print() would
    // convert them as text.
    uint8_t codes[M1_VIDEO_COLS];
    for (uint8_t i = 0; i < M1_VIDEO_COLS; i++)
    {
        codes[i] = 0x80 + i;
    }
    video.writeRaw(0, 8, codes, M1_VIDEO_COLS);

    // read() with raw true gives the codes as video memory holds them. This
    // form fills a buffer of the sketch, here with the first eight cells of
    // the row, and returns the number of cells it read.
    uint8_t cells[8];
    uint16_t count = video.read(0, 8, cells, sizeof(cells), true);

    char hex[3]; // Two hex digits and the terminating zero
    Serial.print(F("Raw codes in row 8:"));
    for (uint16_t i = 0; i < count; i++)
    {
        Serial.print(' ');
        Serial.print(uint8ToHex(cells[i], hex));
    }
    Serial.println();

    // The form without a buffer returns a new string, which has to be freed.
    // Not raw, a graphics code reads as '#', or as a space with no block lit.
    char *text = video.read(0, 8, 8, false);
    if (text)
    {
        Serial.print(F("The same cells as text: '"));
        Serial.print(text);
        Serial.println(F("'"));
        free(text);
    }

    Serial.println(F("Graphics characters completed"));
    delay(2000);
}
