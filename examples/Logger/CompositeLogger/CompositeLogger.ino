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

// For smaller ST7735 128x160 displays
// #include <Display_ST7735.h>
// Display_ST7735 displayProvider;

// For large ST7796 320x480 displays (landscape becomes 480x320)
// #include <Display_ST7796.h>
// Display_ST7796 displayProvider;

// For parallel ILI9325 240x320 displays (landscape becomes 320x240)
// #include <Display_ILI9325.h>
// Display_ILI9325 displayProvider;

// For ILI9341 240x320 displays (landscape becomes 320x240)
// #include <Display_ILI9341.h>
// Display_ILI9341 displayProvider;

// For large HX8357 320x480 displays
// #include <Display_HX8357.h>
// Display_HX8357 displayProvider;

// For monochrome SSD1306 OLED displays (128x64)
// #include <Display_SSD1306.h>
// Display_SSD1306 displayProvider;

// For monochrome SH1106 OLED displays (128x64)
// #include <Display_SH1106.h>
// Display_SH1106 displayProvider;

// Create logger instances
SerialLogger serialLogger;
LoggerScreen *screenLogger;
CompositeLogger multiLogger;

// Application state
int connectionAttempts = 0;
int successfulConnections = 0;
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

    Serial.println(F("=== Multi-Destination Logging Example ==="));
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
        Serial.println(F("Not enough memory for the screen logger."));
        while (1)
            delay(100);
    }
    screenLogger->setTimestampEnabled(true);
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
            successfulConnections++;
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
        multiLogger.warnF(F("%d devices need attention"), offlineCount);
    }
}

void logSystemStatus()
{
    multiLogger.infoF(F("System Status Report"));
    multiLogger.infoF(F("Uptime: %lu seconds"), millis() / 1000);
    multiLogger.infoF(F("Connection attempts: %d"), connectionAttempts);
    multiLogger.infoF(F("Successful connections: %d"), successfulConnections);

    int successRate = (connectionAttempts > 0) ? (successfulConnections * 100 / connectionAttempts) : 0;
    multiLogger.infoF(F("Success rate: %d%%"), successRate);

    if (successRate < 70)
    {
        multiLogger.warnF(F("Low success rate detected"));
    }

    // The free memory is measured: the SRAM between the heap and the stack
    // at this moment. The CPU usage is simulated, and the log line says so.
    int freeBytes = freeMemory();
    int cpuUsage = random(15, 45);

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

    // Simulate occasional errors
    if (random(100) < 15)
    {
        const __FlashStringHelper *errors[] = {
            F("Network timeout"),
            F("Sensor calibration drift"),
            F("Power fluctuation detected"),
            F("Communication checksum error")};
        multiLogger.errF(F("%S"), errors[random(4)]);
    }
}

/*
 * EXAMPLE OUTPUT (appears in BOTH Serial Monitor and on-screen):
 *
 * === Serial Monitor Output ===
 * [INFO] Multi-destination logging system started
 * [INFO] Active destinations: Serial + Screen
 * [INFO] Scanning for 5 simulated devices...
 * [INFO] Device scan initiated
 * [INFO] Temperature Sensor: Signal 85%
 * [ERR ] Humidity Sensor: No response
 * [INFO] Motion Detector: Signal 92%
 * [INFO] Light Sensor: Signal 78%
 * [ERR ] Door Sensor: No response
 * [INFO] Scan complete: 3 online, 2 offline
 * [WARN] 2 devices need attention
 * [INFO] System initialization complete
 * ...
 *
 * === Screen Display ===
 * Multi-Log Demo
 * ===============
 * [00:01] [INFO] Multi-destination logging system started
 * [00:01] [INFO] Active destinations: Serial + Screen
 * [00:01] [INFO] Scanning for 5 simulated devices...
 * [00:01] [INFO] Device scan initiated
 * [00:01] [INFO] Temperature Sensor: Signal 85%
 * [00:01] [ERR ] Humidity Sensor: No response
 * [00:01] [INFO] Motion Detector: Signal 92%
 * [00:01] [INFO] Light Sensor: Signal 78%
 * [00:01] [ERR ] Door Sensor: No response
 * [00:01] [INFO] Scan complete: 3 online, 2 offline
 * [00:01] [WARN] 2 devices need attention
 * [00:01] [INFO] System initialization complete
 * ...
 *
 * Benefits of Multi-Destination Logging:
 * - Serial: Detailed logging, copy/paste capability, permanent record
 * - Screen: Real-time visual feedback, color coding, standalone operation
 * - Synchronized: Identical messages in both destinations
 * - Flexible: Can disable either destination independently
 */
