# CompositeLogger Example

Sends every log line to the Serial Monitor and to a `LoggerScreen` on the display of the M1Shield with one call, through a `CompositeLogger`. The lines come from a simulated device monitor.

## What You'll Learn

- How to register loggers with `addLogger()` and count them with `getLoggerCount()`
- How to use a `LoggerScreen`, which is a screen and not a logger, as one through `asLogger()`
- How to log with a format string in flash, and a name in flash with `%S`
- How the same line looks on Serial and on the screen

## What It Does

`setup()` starts the shield, creates a `LoggerScreen` titled `Multi-Log Demo` with color coding on and the timestamps the screen shows by default, registers a `SerialLogger` and the screen with the `CompositeLogger` and makes the screen the active one:

```cpp
    if (multiLogger.addLogger(&serialLogger))
    {
        Serial.println(F("Serial logger registered"));
    }

    if (multiLogger.addLogger(screenLogger->asLogger()))
    {
        Serial.println(F("Screen logger registered"));
    }
```

Everything the sketch logs from then on goes through `multiLogger` and reaches both. The data is simulated: five named devices that the sketch switches on and off with `random()`. Before the first scan `setup()` seeds the generator from the noise in 32 readings of an analog input, so each start simulates other events.

- **Device scan**, at the start and every 8 seconds: an offline device comes online with a chance of 30%, an online one goes offline with a chance of 10%. An online device logs its signal strength as info, with a warning below 60%. An offline one logs an error. A summary follows.
- **Status report**, every 15 seconds: uptime, the scan counters, the free SRAM measured with `freeMemory()` and a CPU usage that is a random number and says so. The counters are the polls the scans have made, one for each device in every scan, and the polls that found their device online. Their share is the success rate, with a warning below 70%. The CPU usage is a number from 15 to 94, with a warning above 80. In 15% of the reports one of four invented errors follows, marked `(simulated)`.

On the display a line is `HH:MM:SS [INFO] message`, the time counting from the creation of the screen. The time is gray and the rest of the line has the color of its level. A display of 128 pixels or less shows `[I] message`: the first letter of the level only, and no time, which would leave a message 8 of the 21 columns of a 128x64 display. When more text arrives for a full page, the page is cleared and the log carries on at the top. The buttons do nothing in this sketch.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
- Serial Monitor at 115200 baud.

The sketch does not call `Model1`: nothing is read from or written to a Model I, and none has to be connected. It does not use the SD card. For the seed it reads A12, the input of the joystick's X axis; a joystick need not be plugged in.

## Sample Output

On Serial, from a start whose first scan changed no device, about one start in three. `N` stands for a value that varies. The lines without a level are printed by the sketch on Serial alone.

```
=== CompositeLogger Example ===
Messages will appear in both Serial Monitor and on-screen display

Setting up multi-destination logging...
Serial logger registered
Screen logger registered
Total loggers active: 2
[INFO] Multi-destination logging system started
[INFO] Active destinations: Serial + Screen
[INFO] Scanning for 5 simulated devices...
[INFO] Device scan initiated
[INFO] Temperature Sensor: Signal N%
[ERR ] Humidity Sensor: No response
[INFO] Motion Detector: Signal N%
[INFO] Light Sensor: Signal N%
[ERR ] Door Sensor: No response
[INFO] Scan complete: 3 online, 2 offline
[WARN] Devices that need attention: 2
[INFO] System initialization complete
Starting main monitoring loop...
Watch both Serial Monitor and display for synchronized output

...
[INFO] System Status Report
[INFO] Uptime: N seconds
[INFO] Connection attempts: N
[INFO] Successful connections: N
[INFO] Success rate: N%
[WARN] Low success rate detected
[INFO] Free memory: N bytes
[INFO] CPU usage (simulated): N%
```

A device that changes its state adds `Humidity Sensor (ID:2) came online` or `Temperature Sensor (ID:1) went offline`, with the name and number of the device.

The warning about the success rate is in a report while fewer than 70% of the polls so far found their device online. Two of the five devices start offline, so it is common in the first minutes: about four starts in ten have it in their first report. In the long run three polls out of four find their device online, and the warning gets rarer the longer the sketch runs.

A status report can end with up to three lines more:

- `[WARN] Low memory: N bytes`, when fewer than 500 bytes are free.
- `[WARN] High CPU usage (simulated): N%`, in about one report out of six.
- `[ERR ] Power fluctuation detected (simulated)`, or another of the four invented errors.

## See Also

- [SerialLogger](../SerialLogger/README.md): one logger on its own
- [SDCardLogger](../SDCardLogger/README.md): a `CompositeLogger` with a file on an SD card
- [LoggerScreen examples](../../UI/LoggerScreen/README.md): the screen on its own
- [CompositeLogger](../../../docs/CompositeLogger.md) and [LoggerScreen](../../../docs/LoggerScreen.md): reference of the two classes
- [Logger examples](../README.md)
