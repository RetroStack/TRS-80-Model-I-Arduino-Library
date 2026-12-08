/*
 * SerialLogger Example
 *
 * Log messages of the sketch and of Model1 on the Serial Monitor.
 * See README.md for complete documentation.
 *
 * Authors: Marcel Erz (RetroStack)
 * License: MIT
 */

#include <Arduino.h>
#include <Model1.h>
#include <SerialLogger.h>

// Define the serial logger
SerialLogger logger;

void setup()
{
    // Setup the serial interface
    Serial.begin(115200); // Standard baud rate for consistent user experience
    Serial.println(F("=== SerialLogger Example ==="));

    // Be sure to setup the hardware pins
    Model1.begin();
    Model1.setLogger(logger);

    // You can also directly use it. The forms that end in F take their text
    // with F(), which keeps it in flash and out of the 8 KB of SRAM.
    logger.infoF(F("System is set up"));

    // warnF() and errF() take the same arguments as infoF(). The line starts
    // with [WARN] or [ERR ] instead of [INFO], and setMinimumLevel() can keep
    // the lower levels out.
    logger.warnF(F("TEST* is not active: the writes in loop() will be refused"));
}

void loop()
{
    // This writes the value 128 to address (hex)3400.
    // However, this will result in an error as the Arduino does not yet have access to the
    // bus system as the TEST* signal hasn't been activated yet.
    Model1.writeMemory(0x3400, 128);

    // You can also mute output...
    logger.mute();

    // This will not be logged
    logger.infoF(F("Missing in action..."));

    // ...and unmute again
    logger.unmute();

    // This will show up again. The plain forms work as well, for text that is
    // put together at run time: a literal given to them takes up SRAM.
    logger.info("I am back!");

    // Log some debug states
    Model1.logState();

    // Avoid too many messages by delaying the loop
    delay(1000);
}
