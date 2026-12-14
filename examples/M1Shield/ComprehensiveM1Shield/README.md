# ComprehensiveM1Shield Example

Counts the inputs of the M1Shield and the time between button presses, cycles through three pages on the display and prints statistics and a status on Serial at intervals.

## What You'll Learn

- How to count presses with `was...Pressed()`, which the library debounces, and take the time between two presses
- What `is...Pressed()` is for: the button that is held at this moment
- How to read the joystick position with `getJoystickX()` and `getJoystickY()`
- How to lay a page out for a small display with `RenderTarget::isSmallSize()`, and how to write its values again while it is shown
- How to measure free SRAM with `freeMemory()`
- How to work out how much of a `loop()` pass is work

## What It Does

`setup()` prints the name of the selected display provider, which carries the size of its panel, and its color depth, starts the shield and prints how long that took. It then draws a test pattern and reports the display driver `started` when the display is initialized and `M1Shield.display()` succeeded, `not started` otherwise. That is all a sketch can check: the driver of a color TFT, and of an SSD1306 or SH1106 on SPI, sends its commands whether a panel is connected or not, so the sketch adds a line, whatever the provider, that says which providers report a missing panel and points to [The Display Stays Blank](../../../docs/Troubleshooting.md#the-display-stays-blank). It shows red, green and blue on the LED for half a second each, and names each color on Serial as it shows it, and draws a blue gradient, a title bar and the first page below the bar. The page covers the gradient but for the rows between the two. A dot in the title bar is green when the driver was started and red when it was not. Left of the dot the bar shows the last input, `-` until the first one. The title is "M1Shield Comprehensive Analysis" on a display 320 pixels across or more, and shorter on a narrower one, so that the input fits beside it.

`loop()` runs about every 10 ms; a pass that writes the page takes longer:

- **Inputs**: prints a line for every press of a button, with the time since the press before it (`Response`), and a line with the joystick position whenever its direction changes. It writes the input into the title bar at once, on every page; when the joystick comes back to the center, the direction it left stays there. A press is what `was...Pressed()` reports: once for each time a button goes down, with the contact debounced by the library, so that a button that bounces as it is let go does not count again.
- **Display**: the area below the title bar shows one of three pages, the first from `setup()` on and the next every 10 seconds: `STATISTICS MODE` (the input counts and the average time between presses), `DIAGNOSTICS MODE` (whether the display driver was started and the system load) and `PERFORMANCE MODE` (frames and pages drawn, uptime and free SRAM). The lines of the page that is up are written again once a second, so an input shows on the statistics page within about a second.
- **Serial**: every 5 seconds the statistics, every 10 seconds the result of the check of the display driver, marked `(from setup)`, and a rating of the system load: `EXCELLENT` below 50%, `GOOD` below 75%, `STRESSED` otherwise.

The system load is the share of a `loop()` pass that is not its 10 ms delay:

```cpp
    unsigned long loopTime = micros() - loopStart;
    hardwareHealth.systemLoad = loopTime / (loopTime + 10000.0) * 100.0;
```

## Controls

| Control                              | Serial                                   | Title bar                           | LED while held |
| ------------------------------------ | ---------------------------------------- | ----------------------------------- | -------------- |
| `[M]` MENU                           | `INPUT: Menu pressed`                    | `Last: Menu`                        | Cyan           |
| `[S]` SELECT                         | `INPUT: Select pressed`                  | `Last: Select`                      | Yellow         |
| `[^v]` UP, DOWN, `[<>]` LEFT, RIGHT  | `INPUT: Up pressed` and so on            | `Last: Up` and so on                | Magenta        |
| Joystick button                      | `INPUT: JoyBtn pressed`                  | `Last: JoyBtn`                      | White          |
| Joystick moved or let go             | `JOYSTICK: X=N, Y=N (Direction changed)` | `Last: Joy <`, `Last: Joy ^>` and so on; let go, no change | No color of its own |

No input switches the page: the pages change by time alone. The last input shows in the title bar on every page, and the counts on the statistics page. A small display, such as an OLED of 128x64, leaves out `Last: ` and shows the name alone. A direction of the stick is `Joy` with the marks of the library's hints: `<` and `>` for left and right, `^` and `v` for up and down, two of them for a diagonal. While no button is held, the LED blinks blue, about 2 seconds on and 2 seconds off, until the first input, and green, about 1 second on and 1 second off, from then on.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
- A shield with the current pin map: revision 1.5, or a board checked as [Checking a Board](../../../docs/Compatibility.md#checking-a-board) shows. `M1Shield.begin()` drives pins 4 and 10 to 13 and the sketch reads the buttons on 40, 41 and A8 to A11; on a board wired for the map before 1.4.0 the buttons go unread, and MENU on pin 10 shorts the blue LED output, held HIGH, to ground when pressed.
- Serial Monitor at 115200 baud.

The sketch does not call `Model1`: nothing is read from or written to a Model I, and none has to be connected. It does not use the SD card.

## Sample Output

With the ST7789 320x240 provider. `N` stands for a value that varies. The three `Response` lines of the statistics appear once two presses were made.

```
=== Comprehensive M1Shield Example ===
Advanced hardware testing and diagnostics

Display Provider Analysis:
  Provider: ST7789 320x240
  Color Depth: 16-bit RGB565

Initializing M1Shield hardware...
M1Shield.begin() took N ms
Performing comprehensive hardware test...
  Display driver: started
  Only an SSD1306 or SH1106 on I2C reports a missing panel. Blank? See docs/Troubleshooting.md, The Display Stays Blank
  LED test: watch for red, green and blue
  LED: red
  LED: green
  LED: blue
Hardware test completed

=== System Ready for Analysis ===
Real-time statistics will be displayed every 5 seconds
Press buttons and use joystick for comprehensive testing
========================================
INPUT: Menu pressed
INPUT: Select pressed (Response: N ms)
JOYSTICK: X=N, Y=N (Direction changed)

=== REAL-TIME STATISTICS ===
Session Time: N seconds
Total Inputs: N
Button Presses: N
Joystick Moves: N
Input Rate: N.NN inputs/sec
Avg Response: N.N ms
Fastest Response: N ms
Slowest Response: N ms
Display Frames: N
System Load: N.N%
============================

=== HARDWARE DIAGNOSTICS ===
Display driver: started (from setup)
System Performance: EXCELLENT
============================
```

A monochrome provider prints `Color Depth: 1-bit monochrome`. A driver that was not started prints `Display driver: not started` and, later, `Display driver: not started (from setup)`.

## See Also

- [SimpleM1Shield](../SimpleM1Shield/README.md): the inputs and the LED without the statistics
- [M1Shield](../../../docs/M1Shield.md): reference of the class
- [DisplayProvider](../../../docs/DisplayProvider.md): the providers and their panels
- [M1Shield examples](../README.md)
