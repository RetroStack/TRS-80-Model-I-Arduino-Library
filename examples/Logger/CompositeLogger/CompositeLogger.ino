/*
 * CompositeLogger Example
 *
 * One log call written to the Serial Monitor and to a LoggerScreen.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <new>
#include <M1Shield.h>
#include <CompositeLogger.h>
#include <SerialLogger.h>
#include <LoggerScreen.h>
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

// Create logger instances
SerialLogger serialLogger;
LoggerScreen *screenLogger;
CompositeLogger multiLogger;

// Application state. The two counters are 32 bits wide: an int has 16 bits
// on this board, and the polls of one day do not fit into it.
uint32_t connectionAttempts = 0;    // Polls of a device, one for each device in every scan
uint32_t successfulConnections = 0; // Polls that found their device online
unsigned long lastScanTime = 0;
unsigned long lastStatusTime = 0;

// Names of the simulated devices. They stay in flash, and a log format
// prints such a string with %S (capital S) where %s takes one in SRAM.
const char NAME_TEMPERATURE[] PROGMEM = "Temperature Sensor";
const char NAME_HUMIDITY[] PROGMEM = "Humidity Sensor";
const char NAME_MOTION[] PROGMEM = "Motion Detector";
const char NAME_LIGHT[] PROGMEM = "Light Sensor";
const char NAME_DOOR[] PROGMEM = "Door Sensor";

// Simulate device registry
struct Device
{
    int id;
    const char *name; // Held in flash: logged with %S
    bool online;
    int signalStrength;
};

Device devices[] = {
    {1, NAME_TEMPERATURE, true, 85},
    {2, NAME_HUMIDITY, false, 0},
    {3, NAME_MOTION, true, 92},
    {4, NAME_LIGHT, true, 78},
    {5, NAME_DOOR, false, 0}};

const int DEVICE_COUNT = sizeof(devices) / sizeof(devices[0]);

void setup()
{
    // Initialize serial communication
    Serial.begin(115200);
    delay(1000); // Allow serial to stabilize

    Serial.println(F("=== CompositeLogger Example ==="));
    Serial.println(F("Messages will appear in both Serial Monitor and on-screen display"));
    Serial.println();

    // Initialize M1Shield
    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }

    // Optional: Enable joystick input
    // M1Shield.activateJoystick();

    // Create screen logger
    screenLogger = new (std::nothrow) LoggerScreen(F("Multi-Log Demo"));
    if (!screenLogger)
    {
        Serial.println(F("Not enough memory for the screen."));
        return;
    }
    // Timestamps keep their default: shown, except on a small display, where
    // they would leave a message 8 of 21 columns
    screenLogger->setColorCodingEnabled(true);

    // Set up composite logger with multiple destinations
    Serial.println(F("Setting up multi-destination logging..."));

    if (multiLogger.addLogger(&serialLogger))
    {
        Serial.println(F("Serial logger registered"));
    }

    if (multiLogger.addLogger(screenLogger->asLogger()))
    {
        Serial.println(F("Screen logger registered"));
    }

    Serial.print(F("Total loggers active: "));
    Serial.println(multiLogger.getLoggerCount());

    // Activate the screen
    M1Shield.setScreen(screenLogger);

    // Start logging through composite logger
    multiLogger.infoF(F("Multi-destination logging system started"));
    multiLogger.infoF(F("Active destinations: Serial + Screen"));
    multiLogger.infoF(F("Scanning for %d simulated devices..."), DEVICE_COUNT);

    // Without a seed, random() returns the same numbers after every reset and
    // each start would simulate the same events. The lowest bit of an analog
    // reading usually wobbles, so 32 readings make a seed that differs from
    // one start to the next. The shield wires every analog pin; A12 is the
    // joystick's X axis, and reading it needs no joystick and changes nothing.
    unsigned long seed = 0;
    for (int i = 0; i < 32; i++)
    {
        seed = (seed << 1) | (analogRead(A12) & 1);
    }
    randomSeed(seed);

    // Initial device scan
    scanDevices();

    multiLogger.infoF(F("System initialization complete"));

    Serial.println(F("Starting main monitoring loop..."));
    Serial.println(F("Watch both Serial Monitor and display for synchronized output"));
    Serial.println();
}

void loop()
{
    // Handle M1Shield processing
    M1Shield.loop();

    unsigned long currentTime = millis();

    // Perform device scan every 8 seconds
    if (currentTime - lastScanTime >= 8000)
    {
        lastScanTime = currentTime;
        scanDevices();
    }

    // Log system status every 15 seconds
    if (currentTime - lastStatusTime >= 15000)
    {
        lastStatusTime = currentTime;
        logSystemStatus();
    }

    // Simulate some background activity
    delay(500);
}

void scanDevices()
{
    multiLogger.infoF(F("Device scan initiated"));

    int onlineCount = 0;
    int offlineCount = 0;

    for (int i = 0; i < DEVICE_COUNT; i++)
    {
        Device &device = devices[i];

        // Simulate device state changes
        if (!device.online && random(100) < 30)
        {
            // Bring offline device online
            device.online = true;
            device.signalStrength = random(70, 95);
            multiLogger.infoF(F("%S (ID:%d) came online"), device.name, device.id);
        }
        else if (device.online && random(100) < 10)
        {
            // Take online device offline
            device.online = false;
            device.signalStrength = 0;
            multiLogger.warnF(F("%S (ID:%d) went offline"), device.name, device.id);
        }

        // Log device status
        if (device.online)
        {
            // Simulate signal strength changes
            device.signalStrength += random(-5, 6);
            device.signalStrength = constrain(device.signalStrength, 50, 95);

            multiLogger.infoF(F("%S: Signal %d%%"), device.name, device.signalStrength);

            if (device.signalStrength < 60)
            {
                multiLogger.warnF(F("Weak signal on %S: %d%%"), device.name, device.signalStrength);
            }

            onlineCount++;
            successfulConnections++;
        }
        else
        {
            multiLogger.errF(F("%S: No response"), device.name);
            offlineCount++;
        }

        connectionAttempts++;
    }

    // Summary
    multiLogger.infoF(F("Scan complete: %d online, %d offline"), onlineCount, offlineCount);

    if (offlineCount > 0)
    {
        multiLogger.warnF(F("Devices that need attention: %d"), offlineCount);
    }
}

void logSystemStatus()
{
    multiLogger.infoF(F("System Status Report"));
    multiLogger.infoF(F("Uptime: %lu seconds"), millis() / 1000);
    multiLogger.infoF(F("Connection attempts: %lu"), connectionAttempts);
    multiLogger.infoF(F("Successful connections: %lu"), successfulConnections);

    // The share of the polls that found their device online, in percent.
    // The counters have 32 bits, so the multiplication by 100 is done in 32
    // bits too. In an int, 328 successes times 100 no longer fit.
    uint32_t successRate = (connectionAttempts > 0) ? (successfulConnections * 100 / connectionAttempts) : 0;
    multiLogger.infoF(F("Success rate: %lu%%"), successRate);

    if (successRate < 70)
    {
        multiLogger.warnF(F("Low success rate detected"));
    }

    // The free memory is measured: the SRAM between the heap and the stack
    // at this moment. The CPU usage is simulated, and the log line says so:
    // a number from 15 to 94, above 80 in about one report out of six.
    int freeBytes = freeMemory();
    int cpuUsage = random(15, 95);

    multiLogger.infoF(F("Free memory: %d bytes"), freeBytes);
    multiLogger.infoF(F("CPU usage (simulated): %d%%"), cpuUsage);

    if (freeBytes < 500)
    {
        multiLogger.warnF(F("Low memory: %d bytes"), freeBytes);
    }

    if (cpuUsage > 80)
    {
        multiLogger.warnF(F("High CPU usage (simulated): %d%%"), cpuUsage);
    }

    // Now and then one of four errors that nothing has detected. The line
    // says that it is simulated, as the CPU lines do.
    if (random(100) < 15)
    {
        const __FlashStringHelper *errors[] = {
            F("Network timeout"),
            F("Sensor calibration drift"),
            F("Power fluctuation detected"),
            F("Communication checksum error")};
        multiLogger.errF(F("%S (simulated)"), errors[random(4)]);
    }
}
