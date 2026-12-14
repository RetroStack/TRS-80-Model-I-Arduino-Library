# M1Shield Examples

Two sketches that exercise the hardware of the M1Shield itself with the `M1Shield` object: display, buttons, joystick and RGB LED. A third, SupportReport, prints what a bug report asks for.

## What You'll Learn

- How to select the display provider for the panel on the shield and start the shield with `M1Shield.begin(displayProvider)`
- How to read the six buttons, the joystick button and the joystick direction
- How to set the color of the RGB LED
- How to draw on the display through `M1Shield.getGFX()` and push the drawing with `M1Shield.display()`
- How to collect the facts a bug report asks for: versions, chip, memory, display, SD card and Model I

## What It Does

| Sketch                                                   | What it does                                                                                                                                                  |
| -------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [SimpleM1Shield](SimpleM1Shield/README.md)               | Reports every press, release and joystick direction on Serial and on the display, and shows a color on the LED for each input.                                |
| [ComprehensiveM1Shield](ComprehensiveM1Shield/README.md) | Counts inputs and the time between presses, cycles through three pages on the display and prints statistics and a status at intervals.                        |
| [SupportReport](SupportReport/README.md)                 | Prints the library version, compiler, clock, board entry, chip signature, free memory, display, SD card, inputs and Model I state on Serial, again on SELECT. |

All three sketches start with a block that lists the ten display providers of the library, with one of them active:

```cpp
// For ST7789 240x320 displays (most common, landscape becomes 320x240)
#include <Display_ST7789_320x240.h>
Display_ST7789_320x240 displayProvider;
```

Uncomment the two lines of the provider for your panel and comment out the rest: exactly one `displayProvider` may be declared. The comments of the two OLED entries name the bus each provider defaults to, SPI on header J4 for `Display_SSD1306` and I2C on header J5 for `Display_SH1106`, and the argument that puts it on the other one.

What is on the shield, and which of the sketches use it:

| Part                                      | Mega pins        | Used by                                                              |
| ----------------------------------------- | ---------------- | -------------------------------------------------------------------- |
| Display: chip select, data/command, reset | 9, 8, 38         | All three                                                            |
| MENU and SELECT buttons                   | 41, 40           | All three                                                            |
| UP, DOWN, LEFT and RIGHT buttons          | A11, A10, A8, A9 | All three                                                            |
| Joystick: button, X, Y                    | 39, A12, A13     | All three                                                            |
| RGB LED: red, green, blue                 | 12, 11, 10       | SimpleM1Shield and ComprehensiveM1Shield                             |
| SD card slot: chip select                 | 49               | SimpleM1Shield and SupportReport, which look for a card              |
| Buzzer                                    | 4                | None                                                                 |
| Cassette interface: CR1, CR2, in, out     | 43, 42, A14, A15 | None                                                                 |

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- M1Shield with a display that one of the ten [providers](../../docs/Compatibility.md#display-providers) supports.
- A shield with the current pin map: revision 1.5, or a board checked as [Checking a Board](../../docs/Compatibility.md#checking-a-board) shows. Every sketch here drives pins 4 and 10 to 13 through `M1Shield.begin()`, and SimpleM1Shield and ComprehensiveM1Shield ask for the buttons to be pressed; on a board wired for the map before 1.4.0 the buttons go unread, and MENU on pin 10 shorts the blue LED output, held HIGH, to ground when pressed.
- Serial Monitor at 115200 baud.

SimpleM1Shield and ComprehensiveM1Shield do not call `Model1`: nothing is read from or written to a Model I, and none has to be connected. SupportReport calls `Model1.begin()`, `isPowered()` and `logState()`, which read the lines of the bus and drive none of them; a Model I may be connected or not.

## See Also

- [M1Shield](../../docs/M1Shield.md): reference of the class
- [DisplayProvider](../../docs/DisplayProvider.md): the providers and their panels
- [Pin Mapping](../../docs/PinMapping.md): all pins of the shield
- [UI examples](../UI/README.md): screens, menus and consoles on the shield
- [Troubleshooting](../../docs/Troubleshooting.md): what to check when something does not work
- [All examples](../README.md)
