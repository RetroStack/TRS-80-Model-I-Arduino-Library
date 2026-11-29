# Troubleshooting

What to check when something does not work, sorted by what you see. Each section goes from the symptom to the checks and to the fix, and names the page that has the details. The log lines quoted here are the ones the library writes.

## Table of Contents

- [Attach a Logger First](#attach-a-logger-first)
- [The Display Stays Blank](#the-display-stays-blank)
- [Nothing on the Serial Monitor](#nothing-on-the-serial-monitor)
- [No Log Lines](#no-log-lines)
- [SD Card Problems](#sd-card-problems)
- [The Model I Does Not Answer or Crashes](#the-model-i-does-not-answer-or-crashes)
- [The Sketch Builds Another Copy of the Library](#the-sketch-builds-another-copy-of-the-library)
- [Low Memory](#low-memory)
- [A Display Driver Is Missing](#a-display-driver-is-missing)
- [Asking for Help](#asking-for-help)

## Attach a Logger First

The library says why it refuses something, but only to a logger. Without one, nothing is reported. This sketch attaches one to both halves of the library:

```cpp
#include <Display_ST7789_320x240.h> // The provider of your panel
#include <M1Shield.h>
#include <Model1.h>
#include <SerialLogger.h>

Display_ST7789_320x240 displayProvider;
SerialLogger logger;

void setup() {
    Serial.begin(115200);

    // Before the begin() calls, so that what they report is logged
    M1Shield.setLogger(logger);
    Model1.setLogger(logger);

    if (!M1Shield.begin(displayProvider)) {
        Serial.println(F("The display was not created"));
    }
    Model1.begin();
}

void loop() {
    M1Shield.loop();
}
```

Open the serial monitor at 115200 baud and reset the board.

## The Display Stays Blank

1. **Check the result of `M1Shield.begin(displayProvider)`.** `false` means that the panel was not created or not registered. A logger that was attached before the call gets one error line with the name of the provider and the reason:
   - `M1Shield: begin(): display '...' not added; cannot allocate the render target`
   - `M1Shield: begin(): display '...' not added; cannot create the panel`
   - `M1Shield: begin(): display '...' not added; it is registered already`
   - `M1Shield: begin(): display '...' not added; no room for another render target`

   After a `true` the line is `M1Shield: begin(): display '...' initialized (320x240), library 2.2.0`, with the size of the panel and the version of the library.
2. **Check the provider against the panel.** The providers of the color TFTs cannot notice a panel that is missing or of another kind: their `create()` fails only when there is no memory for the driver, so `begin()` returns `true` all the same. Use the class for the controller and the size of your panel; [Compatibility](Compatibility.md#display-providers) lists them.
3. **Check the pins.** `begin(provider)` creates the panel on chip select 9, data/command 8 and reset 38, on the SPI pins of the Mega. [Pin Mapping](PinMapping.md#m1shield-pins) has every pin of the shield, and [Compatibility](Compatibility.md#shield-revisions) says how to tell a shield that was made for other pins.
4. **On a monochrome panel (`Display_SSD1306`, `Display_SH1106`):**
   - Nothing appears before `M1Shield.display()`: drawing fills a buffer, and `display()` sends it to the panel. The screen classes call it after they have drawn. Code that draws through `M1Shield.getGFX()` has to call it itself.
   - The bus is chosen in the constructor. `Display_SSD1306` is on SPI unless it is constructed with `false`, which selects I2C at address 0x3C; a second argument gives another address. `Display_SH1106` is on I2C at address 0x3C unless it is constructed with `true`, which selects SPI; on I2C a second argument gives another address.
   - A color with a luminance below 32 of 255 is an unlit pixel there. Pure blue (`0x001F`, luminance 18) is one.
   - A color must be converted once. The screen classes take raw RGB565 colors and convert them when they draw. `setTextColor(M1Shield.convertColor(0xFFFF))` on a `ConsoleScreen` converts white twice, and it comes out as an unlit pixel.
   - A panel that was unplugged and plugged in again, or that lost its power while the Arduino kept it, stays blank: `begin(provider)` started it once, and a panel without power forgets that. Call `M1Shield.begin(displayProvider)` again once the panel has power, for instance from a button: it gives up the old panel, resets it and starts it anew, and the screen is drawn again with the next `setScreen()` or `refresh()`. On I2C, `Display_SH1106` waits half a second for the panel, switches it off and waits another second before its driver starts it; `Display_SSD1306` starts it at once, so give that panel some time after it gets power before you call `begin()`. Panels that stay blank after a cold start or after being plugged in again are [issue #19](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/19); which start-up step cures them has not been tried on a bench.
5. **Check that the display exists before it is drawn to.** Before `begin(provider)`, and after one that returned `false`, `M1Shield.getGFX()` hands out a stand-in of 0 by 0 pixels that draws nothing, and the log has, once: `M1Shield: getGFX(): no display; a stand-in that draws nothing is used until begin(provider) has succeeded`

[DisplayProvider](DisplayProvider.md) describes the providers, and [M1Shield](M1Shield.md) the display methods.

## Nothing on the Serial Monitor

- **The sketch has to start the port.** The library never calls `Serial.begin()`. Call `Serial.begin(115200)` in `setup()`, before the first line is printed or logged.
- **A port that was not started can stop the sketch.** The Arduino core keeps what is written to a `Serial` that `Serial.begin()` has not started: 64 bytes at the most, none of which is sent, and the call that brings one byte more does not return. A sketch that prints or logs more than that without `Serial.begin()` hangs in that call, with nothing on the monitor. That goes for `Serial.print()` in the sketch and for a [SerialLogger](SerialLogger.md). An [SDCardLogger](SDCardLogger.md#initialization) writes its error lines to `Serial` only while the port transmits, so it does not hang there: its `begin()` then returns `false` without a word. This is read from the code of the core, version 1.8.7, and was not tried on a board.
- **The serial monitor has to be at 115200 baud.** That is the rate of every example sketch.
- **`SerialLogger` writes to `Serial` only**, the USB port of the Mega. Do not start `Serial1`, `Serial2` or `Serial3`: their pins carry bus signals of the Model I, see [Pins Shared with Mega Peripherals](PinMapping.md#pins-shared-with-mega-peripherals).

If the sketch's own lines arrive and the library's do not, go on with the next section.

## No Log Lines

1. **A logger has to be set, and there are two places to set one.** They do not reach each other:

   | Call                    | Who then logs to it                                                                 |
   | ----------------------- | ----------------------------------------------------------------------------------- |
   | `M1Shield.setLogger()`  | `M1Shield`, and every screen that has no logger of its own                          |
   | `Model1.setLogger()`    | `Model1`, and every `Video`, `ROM`, `Keyboard` and `Cassette` object without its own |

2. **Set the logger before the call you want to hear about.** What the code does today:
   - `M1Shield.begin(provider)` logs its result to the logger that is set at that moment. Set after the call, the logger has missed that line.
   - `Model1.begin()` keeps its warnings (an invalid refresh timer, a refresh timer that needs an interrupt function) when no logger is set, and `Model1.setLogger()` logs them. For these two the calls can come in either order.
   - Everything else is logged when it happens and is lost without a logger.
   - A screen takes the logger of `M1Shield` when it is constructed and when it is passed to `setScreen()`; the screen that is active takes it when `M1Shield.setLogger()` is called. A screen that has a logger keeps it.
3. **Check that the logger is not muted.** `mute()` drops every line, and `setMinimumLevel()` drops the lines below a level. A new logger is not muted and passes every level. See [ILogger](ILogger.md#muting-and-minimum-level).
4. **A `SerialLogger` needs `Serial.begin(115200)`**, see above.
5. **An `SDCardLogger` needs a `begin()` that returned `true`.** After one that returned `false` it accepts every call and drops every line. It says why on `Serial` if `Serial.begin()` came before it, for example `SDCardLogger: begin(): cannot mount the SD card (no card)`. `isFailed()` tells at any time whether it has stopped, also after a card that was pulled later. The path of its file has at most 31 characters and 8.3 names. See [SDCardLogger](SDCardLogger.md).

## SD Card Problems

Ask the card what is wrong. `M1Shield.getSDCardStatus()` and `SDCard.getStatus()` return the same value; include `SDCard.h` for its names.

```cpp
#include <M1Shield.h>
#include <SDCard.h>

void setup() {
    Serial.begin(115200);
    Serial.println(SDCard.getStatusText(M1Shield.getSDCardStatus()));
}

void loop() {
}
```

| Value                          | Printed as      | Meaning                                                                 | Fix                                                                    |
| ------------------------------ | --------------- | ----------------------------------------------------------------------- | ---------------------------------------------------------------------- |
| `SD_CARD_STATUS_OK`            | `card mounted`  | A card is mounted                                                       | The card is fine. Look at the file name, see below                     |
| `SD_CARD_STATUS_NO_CARD`       | `no card`       | Nothing answers the first command                                       | Put a card in. Without the shield, check the wiring of the slot        |
| `SD_CARD_STATUS_CARD_ERROR`    | `card error`    | Something answers, but the card does not get through its initialization | Take the card out and put it back; try another card                    |
| `SD_CARD_STATUS_NO_FAT_VOLUME` | `no FAT volume` | The card works, but the SD library finds no FAT16 or FAT32 volume on it | Format the card as FAT16 or FAT32. exFAT is not read                   |

- **File names are 8.3.** The SD library opens names of up to 8 characters, a dot and up to 3 more, for the file and for every folder in its path: `notes.txt`, not `my_notes.text`.
- **The chip select pin is 49.** It is `SDCardClass::SELECT_PIN` in `src/SDCard.h`, and `SDCard.getSelectPin()` and `M1Shield.getSDCardSelectPin()` return it. The card shares the SPI pins of the Mega (50, 51, 52) with the display.
- **An empty slot takes time.** The SD library waits two seconds for a card, and `getStatus()` asks the card only when nothing is mounted. Call it when you are about to tell the user what is wrong, not in a loop.
- **A card that was swapped** is mounted again by the next `SDCard.open()`. Before listing a folder, or before using the SD library directly, call `SDCard.remount()`.
- **What the screens show:** `No SD card`, `Cannot open folder` and `Invalid root folder` in a `FileBrowser`; `No SD card`, `Cannot open file` or `Cannot read file` in a `TextFileViewer` and in a `BinaryFileViewer`.

[SDCard](SDCard.md#card-status) has the details and what each call costs.

## The Model I Does Not Answer or Crashes

1. **Power order.** Connect the cable only while both machines are off. Switch the Arduino on first and the Model I right after it, and switch the Model I off first ([Power Order](PinMapping.md#power-order)). A Model I that is on feeds a Mega that has no power through the lines of the bus. One of them is a supply: the shield wires edge pin 39 straight to Mega pin 17, without a resistor, so a Model I with +5V on that pin feeds the Mega through it. That follows from the schematic of the shield and was not measured. A sketch that took the bus before the Model I was on has read nothing valid: reset the Arduino once the Model I runs.
2. **Reads return 0 and the log says `Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first`.** The line names the class and the method that was refused. The bus is locked until the sketch takes it. Every read and write is refused while it is: one error in the log, no bus cycle, and `0`, `false` or `nullptr` as the result. Call `Model1.begin()` and then `Model1.activateTestSignal()`, and `Model1.deactivateTestSignal()` when the accesses are done. `Model1.isMutable()` asks without a line in the log.
3. **`Model1: activateTestSignal(): not initialized; call begin() first`.** `activateTestSignal()` is refused before `Model1.begin()` and after `Model1.end()`. So are `deactivateTestSignal()`, `triggerInterrupt()`, `activateInterruptRequestSignal()` and `activateWaitSignal()`, each with its own name in the line: until `begin()` the pins of TEST*, INT* and WAIT* are inputs and assert nothing.
4. **The Model I crashes or resets when the sketch takes the bus.** A Model I does not wait for its CPU to end the current machine cycle when TEST* is asserted. [TEST Signal Modification](TESTMod.md) describes the fault and the change to the main board that removes it.
5. **The Model I has lost its RAM contents after the sketch held the bus.** With the default `Model1.begin()` the library runs no memory refresh while TEST* is active, and the log says so once: `Model1: activateTestSignal(): no memory refresh, so dynamic RAM loses its contents while TEST* is held; begin(1) or begin(2) selects a refresh timer`. Release the bus quickly, or select a refresh timer and define its interrupt function:

   ```cpp
   #include <Model1.h>

   // Timer 2: TIMER2_COMPA_vect. After Model1.begin(1) it is TIMER1_COMPA_vect.
   ISR(TIMER2_COMPA_vect) {
       Model1.nextUpdate();
   }

   void setup() {
       Model1.begin(2);
   }

   void loop() {
   }
   ```

   `begin(1)` and `begin(2)` log which function is needed: `Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), ...`.
6. **The RAM is lost after `begin(1)` or `begin(2)`, and the log says `Model1: begin(): timer 2 has no ISR(TIMER2_COMPA_vect); define one that calls Model1.nextUpdate(); memory refresh is disabled`.** The interrupt function of step 5 is missing. `begin()` found no function for the timer's interrupt and selected no refresh, which keeps the sketch from hanging at the first `activateTestSignal()`. Define the function as step 5 shows. See [Model1](Model1.md#initialization).
7. **The RGB LED no longer dims after `begin(1)` or `begin(2)`.** The LED channels on the pins of the refresh timer are switched on and off instead: green and red with timer 1, blue with timer 2. See [Refresh Timers, PWM and the RGB LED](Model1.md#refresh-timers-pwm-and-the-rgb-led).
8. **`Model1.isPowered()` is `false` although the Model I is on, or the log warns that `DETECT_5V (pin 17) reads low`.** `isPowered()` reads Arduino pin 17, which the shield wires to edge pin 39. It is `true` only on a Model I that supplies +5V on that pin, connected through the shield. On a machine with ground on pin 39 it is always `false`, and with direct wiring, or with a shield that is not plugged in, the pin floats and the answer can be either. `activateTestSignal()` logs the warning once after each `begin()` and takes the bus all the same. See [Power Detection](Model1.md#power-detection); the levels there follow from the schematic and were not measured.
9. **`Serial1`, `Serial2` or `Serial3` is started.** Their pins are IN*, RD*, MUX, OUT* and WR*. See [Pins Shared with Mega Peripherals](PinMapping.md#pins-shared-with-mega-peripherals).

## The Sketch Builds Another Copy of the Library

The symptom is a sketch that fails on names this documentation describes, or a change to the library that has no effect. A copy of the library in the Arduino `libraries` folder is built in place of the one you mean.

- **Read which copy was built.** Compile with verbose output. The output has the line `Using library TRS-80 Model1 at version ... in folder: ...`, with the version and the folder of the copy that was compiled.
- **Let the sketch check.** `M1_VERSION` is one comparable number, major x 10000 + minor x 100 + revision. A copy from before `M1Version.h` existed does not define it, and an undefined name counts as 0 here:

  ```cpp
  #include <Model1.h>

  #if M1_VERSION < 20100
  #error "This sketch needs version 2.1.0 or later of the TRS-80 Model1 library"
  #endif

  void setup() {
  }

  void loop() {
  }
  ```

- **Ask at run time.** `Model1.getVersionMajor()`, `getVersionMinor()` and `getVersionRevision()` return the version of the copy that was compiled.
- **Fix:** replace or remove the copy in the `libraries` folder; the Arduino IDE builds what is there. With `arduino-cli`, `--library <folder>` names the copy to build, as [CONTRIBUTING.md](../CONTRIBUTING.md) shows.

Once the new copy is the one that is built, a sketch written for an earlier version may stop compiling. [Migration](Migration.md) maps each compiler message to the change behind it.

## Low Memory

The Mega has 8 KB of SRAM for variables, heap and stack together. `freeMemory()` from `utils.h` returns the bytes that are free between the heap and the stack at the moment of the call:

```cpp
#include <utils.h>

void setup() {
    Serial.begin(115200);
    Serial.print(F("Free memory: "));
    Serial.println(freeMemory());
}

void loop() {
}
```

- **Read it where memory is tight**, for example after a screen was opened. The answer is smaller when the call comes from deep inside nested functions, and memory that was freed inside the heap is not counted. 0 or less means that the stack has reached the heap.
- **What the library does when memory runs out:** a screen shows `Out of memory`; a display is `not added; cannot allocate the render target`; `Model1` logs `cannot allocate ... bytes` and returns `nullptr`; `M1Shield.setScreen()` refuses a screen that `new (std::nothrow)` could not create, with `M1Shield: setScreen(): screen is null; the current screen stays` in the log.
- **Keep text in flash.** Use the `F()` forms (`setTitleF()`, `drawTextF()`, `infoF()`); a plain string literal takes SRAM for the whole run.
- **Free what you were given.** The block form of `Model1.readMemory()`, `Model1.getState()` and `Model1.getVersion()` return memory from `malloc()` that the sketch has to `free()`.

## A Display Driver Is Missing

The compiler stops at a line such as `fatal error: Adafruit_ILI9341.h: No such file or directory`. Each provider header includes the header of one driver, and that driver is a library of its own. Install the one that has the missing header with the Library Manager:

| Missing header                                                 | Library Manager package            |
| -------------------------------------------------------------- | ---------------------------------- |
| `Adafruit_GFX.h`                                               | Adafruit GFX Library               |
| `Adafruit_I2CDevice.h`, `Adafruit_SPIDevice.h`                 | Adafruit BusIO                     |
| `Adafruit_ST7789.h`, `Adafruit_ST7735.h`, `Adafruit_ST7796S.h` | Adafruit ST7735 and ST7789 Library |
| `Adafruit_ILI9341.h`                                           | Adafruit ILI9341                   |
| `Adafruit_HX8357.h`                                            | Adafruit HX8357 Library            |
| `Adafruit_SSD1306.h`                                           | Adafruit SSD1306                   |
| `Adafruit_SH110X.h`                                            | Adafruit SH110X                    |
| `SD.h`                                                         | SD                                 |

`Adafruit_ILI9325.h`, which `Display_ILI9325.h` includes, is in none of these packages, and this repository does not say where to get it. The build of this repository leaves that provider out for that reason.

Every sketch needs the first two and SD, whether it has a display or not; beyond that a sketch needs the driver of the provider it includes and no other. [Compatibility](Compatibility.md#dependencies) has the versions the library is built with.

## Asking for Help

Open an issue at <https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues>. The bug report form asks for what is needed. The [SupportReport](../examples/M1Shield/SupportReport/README.md) example prints part of it on the serial monitor: the library version, the compiler, the chip, free memory, the display provider and what `begin()` returned, the SD card, whether the Model I is on, and the state of the bus lines. Have this ready:

- **The library version**: the `Using library TRS-80 Model1 at version ... in folder: ...` line of a verbose compile, or the version SupportReport prints, and the commit if you cloned the repository.
- **The tools**: the version of the "Arduino AVR Boards" core and of the Arduino IDE or `arduino-cli`.
- **The board**: the library supports the Arduino Mega 2560 only. Say whether yours is an original or a clone.
- **The shield revision**, or `direct wiring`. See [Compatibility](Compatibility.md#shield-revisions).
- **The display provider and the panel**: the `Display_...` class in the sketch, and the controller, resolution and bus of the panel.
- **The Model I**, if the bus is involved: board revision, and whether the [TEST modification](TESTMod.md) is fitted.
- **The log**: the serial monitor at 115200 baud with a logger attached as shown at the top of this page, from reset on.
- **The smallest sketch that shows the problem**, and whether the nearest example sketch shows it as well.

A defect that can damage a Model I or the shield, or that corrupts memory, is not reported in a public issue. [SECURITY.md](../SECURITY.md) says how.
