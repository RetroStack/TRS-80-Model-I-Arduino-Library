# SupportReport Example

Prints the facts a bug report asks for on the Serial Monitor: the library version, the compiler, the clock and the board the sketch was built for, the chip, free memory, the display, the SD card, the joystick and the buttons, and the Model I. It prints them once at start and again whenever SELECT is pressed.

## What You'll Learn

- How to attach a `SerialLogger` to `M1Shield` and `Model1` before their `begin()` calls, so that what they report is logged
- How to print the library version, `M1_VERSION_STRING` from `M1Version.h`, and the `ARDUINO`, `__VERSION__` and `F_CPU` macros the build defines, and how to tell the board entry by its `ARDUINO_AVR_...` macro
- How to read the signature bytes of the chip with `boot_signature_byte_get()`
- How to ask for free memory with `freeMemory()` from `utils.h`
- How to name the SD card status with `SDCard.getStatusText()`
- How to read the stick with `getJoystickX()` and `getJoystickY()`, and the buttons held with the `is...Pressed()` queries, none of which needs `activateJoystick()`
- How to ask whether a Model I is switched on with `Model1.isPowered()`, and how to log every bus line with `Model1.logState()`

## What It Does

`setup()` gives one `SerialLogger` to `M1Shield` and to `Model1`, starts the shield with the selected display provider and calls `Model1.begin()`. That call leaves every line of the bus an input and drives nothing; it switches the pull-ups of TEST*, WAIT* and INT* on and logs a warning that names each one that still reads low. When `M1Shield.begin()` returned true, the sketch writes `Report on Serial` at the top left of the panel and `[S] Print again` below it; each line fits the 21 columns of a 128x64 panel. Then it prints the report.

Each line of the report, and the field of the [bug report form](../../../.github/ISSUE_TEMPLATE/bug_report.yml) it belongs to:

| Line              | What it is                                                                                                                                                                                                                       | Field of the form                            |
| ----------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------- |
| `Library version` | `M1_VERSION_STRING` from `src/M1Version.h`, the version `library.properties` gives                                                                                                                                               | Library version                              |
| `ARDUINO`         | The number the IDE or `arduino-cli` hands to the compiler; `arduino-cli` 1.4.1 hands `10607`. It names neither the builder (the Arduino IDE 2 or 1.8, `arduino-cli`, PlatformIO or Patchbay) nor the core: type those in by hand | Builder, Arduino core and IDE or CLI version |
| `Compiler`        | The version of avr-gcc that compiled the sketch, from `__VERSION__`                                                                                                                                                              | Builder, Arduino core and IDE or CLI version |
| `Clock`           | The clock the sketch was built for, from `F_CPU`: `16000000 Hz` on a Mega. The library counts its bus timing for 16 MHz                                                                                                          | Builder, Arduino core and IDE or CLI version |
| `Board`           | The board entry the sketch was built for, from the macro the build defines: `Arduino Mega or Mega 2560`, `Arduino Mega ADK`, or `another board entry`, which the `Using board` line of a verbose compile names                   | Board                                        |
| `MCU signature`   | The three signature bytes of the chip. An ATmega2560 has `1E 98 01`                                                                                                                                                              | Board                                        |
| `Free memory`     | Bytes of SRAM between the heap and the stack at that moment                                                                                                                                                                      | Serial log                                   |
| `Display`         | The name of the provider, which carries the size of its panel, and what `M1Shield.begin()` returned                                                                                                                              | Display provider and panel                   |
| `SD card`         | `card mounted`, `no card`, `card error` or `no FAT volume`                                                                                                                                                                       | Serial log                                   |
| `Joystick`        | `X <n>, Y <n>`: each axis from 0 to 255, and 100 to 155 is the center. The axis pins have no pull-up, so without a stick fitted they float                                                                                       | Serial log                                   |
| `Buttons down`    | The buttons held at that moment, from `MENU`, `SELECT`, `LEFT`, `RIGHT`, `UP`, `DOWN` and `JOYSTICK` (the push button of the stick), or `none`                                                                                   | Serial log                                   |
| `Model I powered` | `yes` when pin 17 reads high, that is when a Model I supplies +5V on edge pin 39                                                                                                                                                 | Serial log                                   |
| `Model1: State`   | Logged lines with the direction and level of every bus line                                                                                                                                                                      | Serial log                                   |

Paste the whole output, the warnings of the `begin()` calls included, into the Serial log field of the form. What the sketch cannot read, type in: the builder and its version, the version of the AVR core, whether the board is an original or a clone, the shield revision, the panel and the Model I revision.

- **`begin() returned true` and a blank panel** is a different fault from `false`: a color TFT provider, and an SSD1306 or SH1106 on SPI, cannot notice a missing panel, and no provider notices a wrong one, so `true` only says that the driver was created and, on I2C, that something answered at the address. A `Display:` name that ends in `SPI` for a panel on J5, or in `I2C` for one on J4, means the provider was declared for the other bus: the comment of its entry in the panel block gives the argument. [The Display Stays Blank](../../../docs/Troubleshooting.md#the-display-stays-blank) goes through both.
- **A `Clock` other than `16000000 Hz`**, or `Board: another board entry`, means the sketch was built with another clock or board entry than the Mega 2560 of Arduino AVR Boards, as a core such as MegaCore allows. The bus timing is counted for 16 MHz, and the build only warns about another clock ([Board and Core](../../../docs/Compatibility.md#board-and-core)).
- **`Model I powered: no`** with a Model I that is on means the machine has no +5V on edge pin 39, or the cable is not connected. Which board revisions supply +5V there is in [Power Detection](../../../docs/Model1.md#power-detection).
- **The SD card** counts as mounted from the first mount until the next reset, also when the card is pulled in between. A card put in after a report that found none is found by the next report.
- **`Buttons down: SELECT`** in a report that SELECT asked for is the press itself: SELECT is still held while the report prints. A button listed in the report at start is held at reset, or stuck.
- **`Joystick`** values that wander from one report to the next, or sit outside 100 to 155 with the stick at rest, come from floating axis pins or a stick off its center. [The Buttons or the Joystick Do Nothing](../../../docs/Troubleshooting.md#the-buttons-or-the-joystick-do-nothing) goes through it.
- **The ROM level** of the Model I, which the form asks for, is not in the report: the sketch never takes the bus. [SimpleROM](../../Model1/ROM/SimpleROM/README.md) names the ROM set with `identifyROM()` and prints the checksum of each ROM.

## Controls

| Control      | Action                   |
| ------------ | ------------------------ |
| `[S]` SELECT | Prints the report again  |

## Hardware Requirements

- Arduino Mega 2560. The report says whether the chip is an ATmega2560.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
- Serial Monitor at 115200 baud.
- An SD card and a Model I are optional: the report says what it finds.
- A shield with the current pin map: revision 1.5, or a board checked as [Checking a Board](../../../docs/Compatibility.md#checking-a-board) shows. `M1Shield.begin()` makes pins 4, 10 to 13, 38 and 49 outputs, and on a board wired for the map before 1.4.0 pins 38 and 49 are OUT* and MUX of the Model I bus. With direct wiring or an unchecked board, fill in the bug report form by hand.

Connect a Model I only while both machines are off, and switch them on in the [Power Order](../../../docs/PinMapping.md#power-order): the Arduino first, the Model I right after it. On a shield with the current pin map the sketch reads the bus and never takes it.

## The Code

The loggers are set before the `begin()` calls, so that their warnings reach Serial:

```cpp
    // Before the begin() calls, so that what they report is logged
    M1Shield.setLogger(logger);
    Model1.setLogger(logger);
```

The signature bytes stand at the addresses 0, 2 and 4 of the signature row:

```cpp
    for (uint8_t address = 0; address <= 4; address += 2)
    {
        Serial.print(' ');
        Serial.print(uint8ToHex(boot_signature_byte_get(address), hex));
    }
```

## See Also

- [Troubleshooting](../../../docs/Troubleshooting.md#asking-for-help): what to check first, and what to send
- [SimpleM1Shield](../SimpleM1Shield/README.md): buttons, joystick, LED and display of the shield
- [SimpleROM](../../Model1/ROM/SimpleROM/README.md): the ROM set and the checksums of the ROMs
- [SerialLogger](../../Logger/SerialLogger/README.md): the logger, and what the library logs
- [Model1](../../../docs/Model1.md#state-reporting): `getState()` and `logState()`
- [M1Shield examples](../README.md)
