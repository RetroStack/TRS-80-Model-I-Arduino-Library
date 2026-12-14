# TRS-80 Model I Arduino Pin Mapping

This document provides the complete pin mapping between the TRS-80 Model I 40-pin edge connector and the Arduino Mega 2560. This mapping is essential for users who want to connect their Arduino directly to the TRS-80 without using the dedicated M1Shield. The TRS-80 Model I uses a 40-pin edge connector to interface with external devices. This library maps these signals to specific pins on the Arduino Mega 2560, allowing direct control of the TRS-80's address bus, data bus, and control signals.

## Table of Contents

- [Safety Warnings](#safety-warnings)
  - [Power Order](#power-order)
- [Pin Mapping Table](#pin-mapping-table)
  - [Address Bus (16-bit)](#address-bus-16-bit)
  - [Data Bus (8-bit)](#data-bus-8-bit)
  - [Control Signals](#control-signals)
  - [Names in port_config.h](#names-in-port_configh)
  - [M1Shield Pins](#m1shield-pins)
  - [Shield Headers](#shield-headers)
  - [Pins Free for Additional Panels](#pins-free-for-additional-panels)
  - [Shield Input Timing](#shield-input-timing)
  - [Pins Shared with Mega Peripherals](#pins-shared-with-mega-peripherals)
  - [Power and Ground](#power-and-ground)
- [Connection Diagram](#connection-diagram)
  - [The Shield's Cable](#the-shields-cable)
- [Verification Procedure](#verification-procedure)
  - [Read-Only Test Sketch](#1-read-only-test-sketch)
  - [Continuity Testing](#2-continuity-testing)
  - [Signal Testing](#3-signal-testing)
- [Troubleshooting](#troubleshooting)
  - [Common Issues](#common-issues)
  - [Wires](#wires)
- [M1Shield Alternative](#m1shield-alternative)
- [Notes](#notes)
  - [Pin Assignment Rationale](#pin-assignment-rationale)
- [Example](#example)
- [See Also](#see-also)

## Safety Warnings

WARNING: **CRITICAL SAFETY INFORMATION:**

1. **Power Sequence:** Connect and disconnect the cable only while both machines are off. Switch the Arduino on first and the Model I right after it, and switch the Model I off first. See [Power Order](#power-order)
2. **Signal Levels:** Both systems operate at 5V logic levels, but ensure proper ground connections
3. **Double-Check Wiring:** Incorrect connections can damage both the TRS-80 and Arduino
4. **Use the M1Shield:** For beginners, the dedicated M1Shield is easier to wire correctly. It adds no protection, see [M1Shield Alternative](#m1shield-alternative)
5. **No Serial1, Serial2 or Serial3:** Their pins carry bus control signals. Starting one of them puts a second driver on a Model I control line. See [Pins Shared with Mega Peripherals](#pins-shared-with-mega-peripherals)
6. **No Power Through Edge Pin 39:** Connect only the grounds. Never join the Model I's +5V to the Arduino's 5V pin. See [Power and Ground](#power-and-ground)
7. **DRAM Refresh:** With the default `Model1.begin()` the library runs no DRAM refresh while it holds TEST*, so the contents of the Model I's dynamic RAM decay if TEST* stays active for long. See [DRAM Refresh While the TEST Signal Is Active](Model1.md#dram-refresh-while-the-test-signal-is-active)

### Power Order

Plug and unplug the cable between the two machines only while both are switched off. Never do it while one of them has power.

Switching on:

1. The Arduino.
2. The Model I, right after it, within a few seconds.

Switching off: the Model I first, then the Arduino right after it.

Why this order and no other:

- **The Arduino has power whenever the Model I has.** Every signal line of the edge connector goes straight to a pin of the Mega, on the shield as with direct wiring. A Model I that is switched on drives its bus into those pins, and a Mega without power is fed through them. On the shield one of the lines is a supply: edge pin 39, which carries +5V on some board revisions, goes to Mega pin 17 without a resistor (see [Power and Ground](#power-and-ground)).
- **The Model I follows within seconds.** From `Model1.begin()` until `Model1.end()` the Mega's pull-ups are switched on for INT*, TEST* and WAIT* and for RAS*, CAS*, RD*, WR*, IN* and OUT*, so from that call on these pins feed a little current into a Model I that has no power yet. No pin is driven high.
- **A sketch takes the bus only while the Model I is on.** `Model1.activateTestSignal()` drives the 16 address lines and RAS*, CAS*, MUX, RD*, WR*, IN* and OUT* as well. It does not refuse a Model I that is off: with a logger that takes warnings it warns once when pin 17 reads LOW, and once when TEST* or WAIT* reads low on its pull-up, held low by another device or by a Model I that is off, and takes the bus all the same. It does refuse, with an error, while pin 17 reads HIGH and SYS_RES* reads LOW: the Model I is on and its CPU is in reset, which gives the bus to nobody ([The Model I Has to Be Out of Reset](TESTMod.md#the-model-i-has-to-be-out-of-reset)). A sketch that takes the bus as soon as it starts has done so before the Model I is on: press the reset button of the Arduino or of the shield once the Model I runs, and the sketch starts again. The Model1 examples wait instead: up to 10 seconds for pin 17 to read HIGH, then 2 seconds more while the Model I starts up. Where pin 17 cannot tell, they take the bus after the 10 seconds, and a reset is needed only if the Model I was still off by then. ROMDumper is the exception: after the 10 seconds it takes no bus and dumps nothing, because a dump of a Model I that is off would replace its files with the bytes of an empty bus. On a Model I with the TEST modification a sketch that holds TEST* while the Model I is switched on drives against it until its reset has ended, which no check of the library can catch.

All of this follows from the schematic of the shield and from the code. None of it was measured.

## Pin Mapping Table

How to read the columns:

- **Model I Edge Pin** - contact number on the Model I's expansion edge connector (1 to 40).
- **Shield J1 Pin** - pin number on the M1Shield's 2x20 header J1 ("Edge Connector IDC" in the schematic) that carries the same signal. Within every pair the two numbers are swapped: edge pin 1 is J1 pin 2, edge pin 2 is J1 pin 1, and so on up to edge pin 40, which is J1 pin 39. If you wire directly, use the edge pin column.
- **Arduino Mega Pin** and **AVR Port** - where the library drives or reads the signal, from `src/port_config.h`, translated with the Arduino AVR core's pin table for the Mega (`variants/mega/pins_arduino.h`).
- A `*` after a signal name means active low. The names are the ones the code uses, for example `Model1LowLevel::writeTEST()` and `PIN_TEST_PORT` for TEST*.

How these numbers were checked:

- The Arduino pins were compared with the shield's netlist (`Shield/TRS80_Model_I_Arduino_Mega_Shield.kicad_pcb`). The shield connects every signal to the same Mega pin as the code.
- The J1 pin numbers come from that same netlist.
- The edge pin numbers follow the connector numbering in RetroStack's KiCad board files for the Model I main board (revisions A, D, E and G). They agree with the J1 numbers, under the pair swap described above, for all 40 pins.
- Nothing on this page was measured on a physical machine. Do the [continuity test](#2-continuity-testing) before you apply power.

### Address Bus (16-bit)

| Model I Edge Pin | Shield J1 Pin | Signal | Arduino Mega Pin | AVR Port |
| ---------------- | ------------- | ------ | ---------------- | -------- |
| 25               | 26            | A0     | 22               | PA0      |
| 27               | 28            | A1     | 23               | PA1      |
| 40               | 39            | A2     | 24               | PA2      |
| 34               | 33            | A3     | 25               | PA3      |
| 31               | 32            | A4     | 26               | PA4      |
| 35               | 36            | A5     | 27               | PA5      |
| 38               | 37            | A6     | 28               | PA6      |
| 36               | 35            | A7     | 29               | PA7      |
| 11               | 12            | A8     | 37               | PC0      |
| 17               | 18            | A9     | 36               | PC1      |
| 4                | 3             | A10    | 35               | PC2      |
| 9                | 10            | A11    | 34               | PC3      |
| 5                | 6             | A12    | 33               | PC4      |
| 6                | 5             | A13    | 32               | PC5      |
| 10               | 9             | A14    | 31               | PC6      |
| 7                | 8             | A15    | 30               | PC7      |

Note that the high byte runs backwards on the Arduino header: A8 is pin 37 and A15 is pin 30.

The address bus pins are inputs, except while TEST* is active: `Model1.activateTestSignal()` makes all 16 of them outputs and `Model1.deactivateTestSignal()` makes them inputs again.

### Data Bus (8-bit)

| Model I Edge Pin | Shield J1 Pin | Signal | Arduino Mega Pin | AVR Port |
| ---------------- | ------------- | ------ | ---------------- | -------- |
| 30               | 29            | D0     | A0 (54)          | PF0      |
| 22               | 21            | D1     | A1 (55)          | PF1      |
| 32               | 31            | D2     | A2 (56)          | PF2      |
| 26               | 25            | D3     | A3 (57)          | PF3      |
| 18               | 17            | D4     | A4 (58)          | PF4      |
| 28               | 27            | D5     | A5 (59)          | PF5      |
| 24               | 23            | D6     | A6 (60)          | PF6      |
| 20               | 19            | D7     | A7 (61)          | PF7      |

WARNING: **Two different things are called A0 to A7 here.** The data bus is on the Arduino's _analog input_ pins A0 to A7 (digital pin numbers 54 to 61). The TRS-80's _address lines_ A0 to A7 are on Arduino pins 22 to 29. Do not wire the TRS-80 address lines to the Arduino pins labelled A0 to A7.

The data bus pins are inputs. The library makes them outputs only for the length of a write (`writeMemory()`, `writeIO()`) and while `triggerInterrupt()` answers an interrupt acknowledge.

### Control Signals

| Model I Edge Pin | Shield J1 Pin | Signal   | Arduino Mega Pin | AVR Port | Used by the Library As                                                              |
| ---------------- | ------------- | -------- | ---------------- | -------- | ----------------------------------------------------------------------------------- |
| 23               | 24            | TEST*    | 47               | PL2      | Input with pull-up from `begin()` on. Output LOW while the bus is taken             |
| 33               | 34            | WAIT*    | 46               | PL3      | Input with pull-up from `begin()` on. Output LOW while WAIT* is asserted            |
| 21               | 22            | INT*     | 48               | PL1      | Input with pull-up from `begin()` on. Output LOW requests an interrupt              |
| 2                | 1             | SYS_RES* | 45               | PL4      | Input only (`readSystemResetSignal()`)                                              |
| 14               | 13            | INT_ACK* | 44               | PL5      | Input only (`readInterruptAcknowledgeSignal()`)                                     |
| 1                | 2             | RAS*     | 2                | PE4      | Input with pull-up from `begin()` on. Output (idle HIGH) while TEST* is active      |
| 3                | 4             | CAS*     | 3                | PE5      | Input with pull-up from `begin()` on. Output (idle HIGH) while TEST* is active      |
| 16               | 15            | MUX      | 16               | PH1      | Input. Output (idle LOW) only while TEST* is active                                 |
| 15               | 16            | RD*      | 19               | PD2      | Input with pull-up from `begin()` on. Output (idle HIGH) while TEST* is active      |
| 13               | 14            | WR*      | 15               | PJ0      | Input with pull-up from `begin()` on. Output (idle HIGH) while TEST* is active      |
| 19               | 20            | IN*      | 18               | PD3      | Input with pull-up from `begin()` on. Output (idle HIGH) while TEST* is active      |
| 12               | 11            | OUT*     | 14               | PJ1      | Input with pull-up from `begin()` on. Output (idle HIGH) while TEST* is active      |

These twelve are all the control signals the library has. SYS_RES* and INT_ACK* are called SYSRES* and INTAK* on the Model I and in the shield schematic.

The library does not use, and the shield does not connect, any other Z80 signal: there is no /MREQ, /IORQ, /RFSH, /HALT, /BUSRQ, /BUSAK or clock connection. The reset line is SYS_RES*, and the library only reads it.

Before `Model1.begin()` runs, every pin above is an input. From `begin()` on, TEST*, WAIT* and INT* are inputs with the Mega's pull-up on, and a pin becomes an output only to drive its line low while this board asserts the signal. The Arduino never drives one of the three high, so another device may pull the same line low as well.

### Names in port_config.h

`src/port_config.h` gives every bus signal a port, a bit and its Arduino pin. For a signal, `..._ON` is the bit of the signal within its port, `..._OFF` the complement of that bit, `..._NUMBER` its Arduino pin and `..._PORT` the letter of the port. The two buses take three whole ports, and each has its port macros and a first and last Arduino pin. The header stops the build with an `#error` for any processor but the ATmega2560.

| Signal                 | Bit constants                           | Pin constants                                      | Port macro           | Port |
| ---------------------- | --------------------------------------- | -------------------------------------------------- | -------------------- | ---- |
| Address bus, low byte  |                                         | `BUS_ADDR_FIRST_PIN` to `BUS_ADDR_LAST_PIN`, 22-37 | `BUS_ADDR_LOW_PORT`  | A    |
| Address bus, high byte |                                         | As the low byte                                    | `BUS_ADDR_HIGH_PORT` | C    |
| Data bus               |                                         | `BUS_DATA_FIRST_PIN` to `BUS_DATA_LAST_PIN`, A0-A7 | `BUS_DATA_PORT`      | F    |
| SYS_RES*               | `PIN_SYS_RES_ON`, `PIN_SYS_RES_OFF`     | `PIN_SYS_RES_NUMBER` (45)                          | `PIN_SYS_RES_PORT`   | L    |
| INT_ACK*               | `PIN_INT_ACK_ON`, `PIN_INT_ACK_OFF`     | `PIN_INT_ACK_NUMBER` (44)                          | `PIN_INT_ACK_PORT`   | L    |
| RAS*                   | `PIN_RAS_ON`, `PIN_RAS_OFF`             | `PIN_RAS_NUMBER` (2)                               | `PIN_RAS_PORT`       | E    |
| CAS*                   | `PIN_CAS_ON`, `PIN_CAS_OFF`             | `PIN_CAS_NUMBER` (3)                               | `PIN_CAS_PORT`       | E    |
| MUX                    | `PIN_MUX_ON`, `PIN_MUX_OFF`             | `PIN_MUX_NUMBER` (16)                              | `PIN_MUX_PORT`       | H    |
| RD*                    | `PIN_RD_ON`, `PIN_RD_OFF`               | `PIN_RD_NUMBER` (19)                               | `PIN_RD_PORT`        | D    |
| WR*                    | `PIN_WR_ON`, `PIN_WR_OFF`               | `PIN_WR_NUMBER` (15)                               | `PIN_WR_PORT`        | J    |
| IN*                    | `PIN_IN_ON`, `PIN_IN_OFF`               | `PIN_IN_NUMBER` (18)                               | `PIN_IN_PORT`        | D    |
| OUT*                   | `PIN_OUT_ON`, `PIN_OUT_OFF`             | `PIN_OUT_NUMBER` (14)                              | `PIN_OUT_PORT`       | J    |
| INT*                   | `PIN_INT_ON`, `PIN_INT_OFF`             | `PIN_INT_NUMBER` (48)                              | `PIN_INT_PORT`       | L    |
| TEST*                  | `PIN_TEST_ON`, `PIN_TEST_OFF`           | `PIN_TEST_NUMBER` (47)                             | `PIN_TEST_PORT`      | L    |
| WAIT*                  | `PIN_WAIT_ON`, `PIN_WAIT_OFF`           | `PIN_WAIT_NUMBER` (46)                             | `PIN_WAIT_PORT`      | L    |
| DETECT_5V              | `PIN_DETECT_5V_ON`, `PIN_DETECT_5V_OFF` | `PIN_DETECT_5V_NUMBER` (17)                        | `PIN_DETECT_5V_PORT` | H    |

### M1Shield Pins

These pins belong to the shield's own hardware. They are listed here because they are not free for anything else when the shield is fitted, and because a direct-wiring setup that also uses the `M1Shield` class has to match them. They come from the pin constants at the top of `src/M1Shield.cpp`, except the last two. `DETECT_5V` is in `src/port_config.h`. The SD card select has two homes: `SDCardClass::SELECT_PIN` in `src/SDCard.h`, which the SD code uses, and `PIN_SD_SELECT` at the top of `src/M1Shield.cpp`, with which `M1Shield.begin()` deselects the card in every build, also without the SD library. A `static_assert` keeps the two equal, but only in a sketch with the SD library, so a shield that moves the select changes both.

| Function                       | Constant                  | Arduino Mega Pin | AVR Port | How the Library Uses It                                        |
| ------------------------------ | ------------------------- | ---------------- | -------- | -------------------------------------------------------------- |
| Activity LED                   | `PIN_ACTIVE_LED`          | 13               | PB7      | Output from `M1Shield.begin()` on. LOW while TEST* is held     |
| RGB LED, blue                  | `PIN_LED_BLUE`            | 10               | PB4      | Output from `M1Shield.begin()` on. Lit while the pin is low    |
| RGB LED, green                 | `PIN_LED_GREEN`           | 11               | PB5      | Output from `M1Shield.begin()` on. Lit while the pin is low    |
| RGB LED, red                   | `PIN_LED_RED`             | 12               | PB6      | Output from `M1Shield.begin()` on. Lit while the pin is low    |
| Menu button                    | `PIN_MENU`                | 41               | PG0      | Input with pull-up. LOW while pressed                          |
| Select button                  | `PIN_SELECT`              | 40               | PG1      | Input with pull-up. LOW while pressed                          |
| Left button                    | `PIN_LEFT`                | A8 (62)          | PK0      | Input with pull-up. LOW while pressed                          |
| Right button                   | `PIN_RIGHT`               | A9 (63)          | PK1      | Input with pull-up. LOW while pressed                          |
| Down button                    | `PIN_DOWN`                | A10 (64)         | PK2      | Input with pull-up. LOW while pressed                          |
| Up button                      | `PIN_UP`                  | A11 (65)         | PK3      | Input with pull-up. LOW while pressed                          |
| Joystick button                | `PIN_JOYSTICK_BUTTON`     | 39               | PG2      | Input with pull-up. LOW while pressed                          |
| Joystick X axis                | `PIN_JOYSTICK_X`          | A12 (66)         | PK4      | Analog input, without pull-up                                  |
| Joystick Y axis                | `PIN_JOYSTICK_Y`          | A13 (67)         | PK5      | Analog input, without pull-up                                  |
| Display chip select            | `PIN_TFT_CS`              | 9                | PH6      | Handed to the display provider by `M1Shield.begin(provider)`   |
| Display data/command           | `PIN_TFT_DC`              | 8                | PH5      | Handed to the display provider by `M1Shield.begin(provider)`   |
| Display reset                  | `PIN_TFT_RST`             | 38               | PD7      | Output, pulsed LOW for 50 ms before the panel is created       |
| Cassette remote 1 (CR1)        | `PIN_CR1`                 | 43               | PL6      | Untouched until `setCR1Mode()`                                 |
| Cassette remote 2 (CR2)        | `PIN_CR2`                 | 42               | PL7      | Untouched until `setCR2Mode()`                                 |
| Cassette input of the Model I  | `PIN_CASS_IN`             | A14 (68)         | PK6      | Untouched until `writeCassetteIn()`, which makes it an output  |
| Cassette output of the Model I | `PIN_CASS_OUT`            | A15 (69)         | PK7      | Analog input, read by `readCassetteOut()`                      |
| Buzzer                         | `PIN_BUZZER`              | 4                | PG5      | Output from `M1Shield.begin()` on. HIGH while the buzzer is on |
| SD card chip select            | `SDCardClass::SELECT_PIN` | 49               | PL0      | Output HIGH from `M1Shield.begin()` on; SD library chip select |
| DETECT_5V                      | `PIN_DETECT_5V_NUMBER`    | 17               | PH0      | Input only (see [Power and Ground](#power-and-ground))         |

The display and the SD card also use the Mega's hardware SPI pins (50 MISO, 51 MOSI, 52 SCK), and the shield brings the I2C pins (20 SDA, 21 SCL) out on a header.

CR1 and CR2 need care of their own: see the cassette section of the [M1Shield documentation](M1Shield.md#cassette-interface).

### Shield Headers

Besides J1, the shield has five pin headers. The table says what revision 1.5 connects to each of them. It is read from the design files in `Shield/`, where the board and the schematic agree on every pin of these headers; nothing was measured. Pin 1 of a header has the square pad. The name is what the board prints at the header; of the reference numbers it prints J6 alone. A number in parentheses is the Arduino Mega pin of the line.

| Header | Name on the Board | Pins, from Pin 1                                                                      | Supply Pin | Signal Levels                                           |
| ------ | ----------------- | ------------------------------------------------------------------------------------- | ---------- | ------------------------------------------------------- |
| J2     | Cassette Int.     | CR1 (43), GND, CR2 (42), cassette input (A14), cassette output (A15)                  | None       | The Mega pins themselves                                |
| J3     | SD-CARD           | GND, +5V, MISO (50), MOSI (51), SCK (52), chip select (49)                            | +5V        | The Mega pins themselves: 5 V                           |
| J4     | SPI Disp.         | GND, +3.3V, SCK (52), MOSI (51), reset (38), data/command (8), chip select (9), +3.3V | +3.3V      | Each of the five signals through a divider: about 3.0 V |
| J5     | I2C               | GND, +5V, SCL (21), SDA (20)                                                          | +5V        | The Mega pins themselves: 5 V                           |
| J6     | Joystick          | GND, +5V, X axis (A12), Y axis (A13), button (39)                                     | +5V        | The Mega pins themselves                                |

- **J4 is the only header with level conversion.** Each of its five signals comes from its Mega pin through a 2.2k resistor (R5 to R9) and has 3.3k to ground at the header (RN1), so a HIGH of 5 V arrives as 5 V x 3.3 / 5.5 = 3.0 V. The dividers lead from the Mega to the panel only, and J4 has no MISO pin: nothing can be read from a panel on this header.
- **J4 supplies +3.3V, on pin 2 and on pin 8**, from the 3.3V pin of the Mega. The board prints `+5V` beside pin 2 and `BL` beside pin 8, but in the board file and in the schematic both pins are on the +3.3V net: measure pin 2 before you connect a panel. The other labels at J4 are `GND`, `SCL` for SCK, `SDA` for MOSI, `RST`, `OC` for data/command and `CS`.
- **J3 and J5 carry 5 V.** Their supply pin is +5V, and their signal pins are the Mega pins with nothing in between: no divider, and on J5 no pull-up resistor. What is plugged into J3 or J5 has to take a 5 V supply and 5 V signals.
- **No other pin has a divider.** The pins that `addDisplay()` leaves free are no exception: see [Pins Free for Additional Panels](#pins-free-for-additional-panels).

### Pins Free for Additional Panels

`M1Shield.addDisplay()` gives a second panel pins of its own. It refuses every pin of the tables above, the SPI pins 50 to 52 and every number from 70 up, before anything is driven, and the pins of the Serial port and of the I2C bus while those are switched on. What it does not refuse:

| Arduino Mega Pin | Note                                                             |
| ---------------- | ---------------------------------------------------------------- |
| 5, 6, 7          | Free                                                             |
| 53               | Not free: the SPI select pin, output HIGH after every SD mount   |
| 20, 21           | The I2C bus (SDA, SCL). Refused while the I2C bus is switched on |
| 0, 1             | The serial port. Refused while `Serial` is switched on           |

On revision 1.5 of the shield only 20 and 21 reach a header, J5. The board routes 0, 1, 5, 6, 7 and 53 nowhere: they end at the pads of the Mega connector. That is the board file and the Gerber files; the schematic file differs for 5 and 6, which it joins to J1 pins 30 and 38. All of them carry 5 V, and none passes a divider as the lines of the display header do, so a 3.3 V panel must not be wired to them directly (see [Shield Headers](#shield-headers)). See [addDisplay()](M1Shield.md#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1).

### Shield Input Timing

The buttons and the joystick are read by software, not by an interrupt. Their debounce, repeat and center values are in [Input Timing](M1Shield.md#input-timing).

### Pins Shared with Mega Peripherals

Several bus pins are also the pins of a built-in Mega peripheral. Those peripherals cannot be used together with this library.

| Arduino Mega Pin | Bus Signal                      | Mega Peripheral on the Same Pin |
| ---------------- | ------------------------------- | ------------------------------- |
| 14               | OUT*                            | Serial3 TX                      |
| 15               | WR*                             | Serial3 RX                      |
| 16               | MUX                             | Serial2 TX                      |
| 17               | DETECT_5V, on the shield only   | Serial2 RX                      |
| 18               | IN*                             | Serial1 TX, external interrupt  |
| 19               | RD*                             | Serial1 RX, external interrupt  |
| 2                | RAS*                            | PWM, external interrupt         |
| 3                | CAS*                            | PWM, external interrupt         |
| 44               | INT_ACK*                        | PWM                             |
| 45               | SYS_RES*                        | PWM                             |
| 46               | WAIT*                           | PWM                             |
| A0-A7 (54-61)    | D0-D7                           | Analog inputs                   |

What that means in a sketch:

- **Never call `Serial1.begin()`, `Serial2.begin()` or `Serial3.begin()`.** `begin()` switches on the UART's transmitter and receiver, and from then on the UART controls both pins, whatever direction the library has set. The TX pin is driven all the time, also while the Model I itself is driving that line. The RX pin is forced to be an input, so the library can no longer drive it. Serial1 therefore fights the Model I on IN* and takes RD* away from the library, Serial3 does the same to OUT* and WR*, and Serial2 drives MUX. With a logger set, `Model1.begin()` warns of each of the three that is started, as `Model1: begin(): Serial3 is started, and its pins 14 and 15 carry OUT* and WR*; call Serial3.end()`. It only warns: the port keeps its pins until the sketch calls its `end()`.
- `Serial` (pins 0 and 1, the USB connection) is not affected. Use it for logging.
- Do not call `analogWrite()` on pins 2, 3, 44, 45 or 46. It turns the pin into an output and drives it.
- Do not connect anything else to these pins. A0 to A7 are not available as analog inputs, and pins 2, 3, 18 and 19 are not available as interrupt inputs.
- On the shield, pin 17 is wired straight to edge pin 39 (see [Power and Ground](#power-and-ground)). The library only reads it, for `Model1.isPowered()`. Never make it an output.

### Power and Ground

| Model I Edge Pin | Shield J1 Pin | Signal                                | Arduino Connection | Notes                                        |
| ---------------- | ------------- | ------------------------------------- | ------------------ | -------------------------------------------- |
| 8, 29, 37        | 7, 30, 38     | GND                                   | GND                | Ground connections. Connect all of them      |
| 39               | 40            | +5V or GND, depending on the revision | None               | Not a power connection. Leave it unconnected |

Edge pin 39 is not the same on every Model I. In RetroStack's board files it is +5V on revisions A, D and E and ground on revision G. Measure it on your machine before you connect anything to it.

WARNING: **Do not connect edge pin 39 to the Arduino's 5V pin.** Where pin 39 is +5V, that would tie the Model I's supply to the Arduino's own supply, and each could then feed current into the other. Where pin 39 is ground, it would short the Arduino's 5V to ground. Power the two systems from their own supplies and connect only the grounds.

The shield does not use pin 39 for power either. It routes it only to Mega pin 17, as the net `DETECT_5V`:

| Model I Edge Pin | Shield J1 Pin | Signal    | Arduino Mega Pin | AVR Port | Used by the Library As                             |
| ---------------- | ------------- | --------- | ---------------- | -------- | -------------------------------------------------- |
| 39               | 40            | DETECT_5V | 17               | PH0      | Input only, without pull-up (`Model1.isPowered()`) |

The net has two ends and nothing in between: J1 pin 40 and Mega pin 17, with no resistor in series and none to ground or to 5V. The pin is `PIN_DETECT_5V_ON` on `PIN_DETECT_5V_PORT` in `src/port_config.h`.

- The library reads the pin and never drives it. `Model1.isPowered()` is `true` while it reads HIGH, and `Model1.activateTestSignal()` logs one warning when it reads LOW. See [Power Detection](Model1.md#power-detection).
- The internal pull-up stays off. A pull-up would make a pin that is connected to nothing read HIGH, which is the answer for a Model I that is switched on.
- Without a pull-down the pin floats whenever nothing drives it: with direct wiring that leaves pin 17 open, and on a shield that is not plugged into a Model I. `isPowered()` can then return either value.
- On a Model I whose pin 39 is ground, the pin reads LOW all the time and `isPowered()` is always `false`.
- Never make pin 17 an output: on a Model I with +5V on pin 39 it would drive against that supply, and where pin 39 is ground a HIGH output would be shorted.

## Connection Diagram

```
TRS-80 Model I Expansion Edge Connector (40 contacts, 20 on each side)
=======================================================================

  Odd-numbered side          Even-numbered side

   1  RAS*                    2  SYS_RES*
   3  CAS*                    4  A10
   5  A12                     6  A13
   7  A15                     8  GND
   9  A11                    10  A14
  11  A8                     12  OUT*
  13  WR*                    14  INT_ACK*
  15  RD*                    16  MUX
  17  A9                     18  D4
  19  IN*                    20  D7
  21  INT*                   22  D1
  23  TEST*                  24  D6
  25  A0                     26  D3
  27  A1                     28  D5
  29  GND                    30  D0
  31  A4                     32  D2
  33  WAIT*                  34  A3
  35  A5                     36  A7
  37  GND                    38  A6
  39  +5V or GND (see above) 40  A2
```

**Pin Numbering:**

- The connector has 40 contacts, 20 on each side of the board edge. Pins 1 and 2 are opposite each other, as are 3 and 4, and so on
- In RetroStack's board files the odd-numbered contacts are on the solder side (bottom) and the even-numbered contacts on the component side (top)
- Pin 1 is where the board of the Model I has its "1" marked. That board numbers its edge pins unusually, so take pin 1 from the marking, not from counting the contacts, then confirm it with a continuity tester: pins 8, 29 and 37 must all be connected to the Model I's ground

### The Shield's Cable

The shield reaches the Model I through a 40-pin ribbon cable, about 50 cm long at most, with a connector for J1 on one end and an edge connector for the Model I on the other.

- **The J1 end is keyed.** Its connector goes onto J1 only one way round.
- **The Model I end has no key.** It is a bare edge connector and can be put on the wrong way round: it is the end to check.
- **Pin 1 on both ends.** The red side of the ribbon goes to the "1" marked on each board, the shield and the Model I. Go by that marking and the red side, not by counting the contacts, as the board of the Model I numbers its edge pins unusually.

Plug the cable in and take it off only while both machines are off ([Power Order](#power-order)).

## Verification Procedure

Before connecting your TRS-80 to the Arduino, follow this verification procedure:

### 1. Read-Only Test Sketch

```arduino
// Test sketch to verify pin assignments.
// It only reads: every bus pin stays an input.

// Every pin the library uses for the Model I bus
const uint8_t BUS_PINS[] = {
  22, 23, 24, 25, 26, 27, 28, 29,   // A0-A7  (Port A)
  37, 36, 35, 34, 33, 32, 31, 30,   // A8-A15 (Port C)
  54, 55, 56, 57, 58, 59, 60, 61,   // D0-D7  (Port F, analog pins A0-A7)
  2, 3, 16,                         // RAS*, CAS*, MUX
  19, 15, 18, 14,                   // RD*, WR*, IN*, OUT*
  48, 47, 46, 45, 44                // INT*, TEST*, WAIT*, SYS_RES*, INT_ACK*
};

void setup() {
  Serial.begin(115200);
  Serial.println(F("TRS-80 Arduino Pin Mapping Test"));

  // Every bus pin is an input without pull-up, so nothing is fed into the Model I
  for (uint8_t i = 0; i < sizeof(BUS_PINS); i++) {
    pinMode(BUS_PINS[i], INPUT);
  }

  Serial.println(F("All bus pins are inputs"));
}

void loop() {
  // Read and display some key signals
  Serial.print(F("A0: ")); Serial.print(digitalRead(22));
  Serial.print(F(" D0: ")); Serial.print(digitalRead(54));
  Serial.print(F(" RD*: ")); Serial.print(digitalRead(19));
  Serial.print(F(" WR*: ")); Serial.print(digitalRead(15));
  Serial.print(F(" TEST*: ")); Serial.print(digitalRead(47));
  Serial.println();

  delay(1000);
}
```

### 2. Continuity Testing

1. Power off both systems
2. Use a multimeter to verify connections between edge connector and Arduino pins
3. Check for short circuits between adjacent pins
4. Verify ground connections

### 3. Signal Testing

1. Upload the test sketch above to the Arduino while it is not connected to the Model I, then take its power away
2. With both machines off, connect the cable
3. Power the Arduino, then switch the Model I on (see [Power Order](#power-order))
4. Open the serial monitor and verify that the signals change while the Model I runs
5. Switch the Model I off first, then the Arduino

## Troubleshooting

### Common Issues

[Troubleshooting](Troubleshooting.md#the-model-i-does-not-answer-or-crashes) goes through the checks one by one and says what each line of the library's log means: [attach a logger first](Troubleshooting.md#attach-a-logger-first), as it says.

**No Communication:**

- Verify ground connections first
- Check that TRS-80 is powered and booted
- Ensure correct pin mapping
- Test with multimeter for signal presence

**Erratic Behavior:**

- Check for loose connections
- Verify power supply stability
- The bus timing is not the sketch's to set: it is fixed for a 16 MHz Mega ([Bus Cycle Timing](Model1.md#bus-cycle-timing))
- Consider signal integrity issues on long wires

**System Crashes:**

- Never assert the TEST* signal during TRS-80 boot: a CPU in reset gives the bus to nobody. `activateTestSignal()` refuses while pin 17 reads HIGH and SYS_RES* reads LOW, but cannot tell where pin 17 reads LOW ([The Model I Has to Be Out of Reset](TESTMod.md#the-model-i-has-to-be-out-of-reset))
- Without the [TEST modification](TESTMod.md), taking the bus can crash or reset a Model I that runs a program
- Use proper power sequencing ([Power Order](#power-order))
- Check for short circuits

### Wires

Keep the wires short: they carry the bus of a running Z80, and neither the shield nor direct wiring puts anything between the edge connector and the Mega. The Model I and the Mega both use 5 V logic, so no level shifter belongs on the bus, and only the grounds of the two machines are joined (see [Power and Ground](#power-and-ground)).

## M1Shield Alternative

**Strongly Recommended:** Instead of direct wiring, consider using the dedicated TRS-80 Model I Arduino Shield:

### Advantages of M1Shield:

- **Pre-verified connections** - No wiring errors
- **Integrated display** - ST7789, ST7735, ST7796, ILI9341, HX8357, SSD1306, SH1106 and ILI9325, whose driver is not in the Library Manager ([Compatibility](Compatibility.md#display-providers))
- **User interface** - Buttons, joystick, LED
- **Easier debugging** - Known-good hardware

Protection is not among them. On revision 1.5 of the shield, the one in `Shield/`, the 36 bus lines and edge pin 39 run straight from J1 to the pins of the Mega: there are no series resistors, no fuses and no ESD parts on them. The only resistors of the board belong to the LEDs and to the display header. What the shield saves is the wiring and the errors that come with it; the [power order](#power-order) and the warnings at the top of this page hold with it as they do with direct wiring.

### When to Use Direct Wiring:

- Custom applications requiring modified pin assignments
- Educational purposes to understand the interface
- Prototyping new shield designs

## Notes

**Important:** This mapping is designed specifically for the Arduino Mega 2560. Other Arduino boards do not have sufficient GPIO pins for this application.

**The code is the reference.** The Arduino pins on this page mirror `src/port_config.h` (the bus) and the pin constants at the top of `src/M1Shield.cpp` (the shield). Those files are what the library actually drives. If this page and the code ever disagree, trust the code, and note that this page has to change whenever `port_config.h` does.

### Pin Assignment Rationale

The pin assignments were chosen based on:

1. **Port Grouping:** The address bus uses all of ports A and C and the data bus all of port F, so each byte is read or written with a single port access
2. **Signal Grouping:** TEST*, WAIT*, INT*, SYS_RES* and INT_ACK* share port L. RAS* and CAS* share port E
3. **Arduino Constraints:** Pins 0-1 (Serial) stay free, so `Serial` works for logging. The control signals do not avoid special-function pins: several of them sit on the Serial1, Serial2, Serial3 and PWM pins. See [Pins Shared with Mega Peripherals](#pins-shared-with-mega-peripherals)

The mapping is fixed at compile time in `src/port_config.h`. It is not compatible with sketches or libraries that use Serial1, Serial2, Serial3, PWM on the pins listed above, or the analog inputs A0 to A7.

## Example

Here's how the library uses these pins:

```arduino
#include <Model1.h>

void setup()
{
    Serial.begin(115200);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (#power-order)
    // Initialize the Model1 interface
    // This configures all pins according to the mapping above
    Model1.begin();

    // Take control of the TRS-80 bus
    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why"));
        return;
    }

    // Read from address 0x0000 (ROM)
    uint8_t data = Model1.readMemory(0x0000);
    Serial.print(F("ROM byte 0: 0x"));
    Serial.println(data, HEX);

    // Release control
    Model1.deactivateTestSignal();
}

void loop()
{
    // Main application code
}
```

## See Also

- [M1Shield](M1Shield.md) - the class behind the shield's own pins
- [Model1](Model1.md) - the class that drives the bus pins
- [Model1LowLevel](Model1LowLevel.md) - direct access to each bus signal
- [DisplayProvider](DisplayProvider.md) - the panels the display pins can carry
- [TEST Mod](TESTMod.md) - what the Model I does with TEST*, and a hardware fix
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
