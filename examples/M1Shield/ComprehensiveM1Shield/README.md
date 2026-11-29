# ComprehensiveM1Shield Example

Counts the inputs of the M1Shield and the time between button presses, cycles through three pages on the display and prints statistics and a status on Serial at intervals.

## What You'll Learn

- How to detect a press as a change of `is...Pressed()` and take the time between two presses
- How to read the joystick position with `getJoystickX()` and `getJoystickY()`
- How to lay a page out for a small display with `RenderTarget::isSmallSize()`
- How to measure free SRAM with `freeMemory()`
- How to work out how much of a `loop()` pass is work

## What It Does

`setup()` prints the name of the selected display provider, which carries the size of its panel, and its color depth, starts the shield and prints how long that took. It then draws a test pattern and reports `PASS` when `M1Shield.display()` succeeded and the display is initialized, shows red, green and blue on the LED for 50 ms each, and draws a blue gradient with a title bar. A dot in the title bar is green when the display test passed and red when it failed.

`loop()` runs about every 10 ms:

- **Inputs**: prints a line for every button that goes down, with the time since the press before it (`Response`), and a line with the joystick position whenever its direction changes.
- **Display**: every 10 seconds the area below the title bar shows the next of three pages: `DIAGNOSTICS MODE` (the result of the display test and the system load), `PERFORMANCE MODE` (frames and pages drawn, uptime and free SRAM) and `STATISTICS MODE` (the input counts and the average time between presses).
- **Serial**: every 5 seconds the statistics, every 10 seconds the result of the display test from `setup()` and a rating of the system load: `EXCELLENT` below 50%, `GOOD` below 75%, `STRESSED` otherwise.

The system load is the share of a `loop()` pass that is not its 10 ms delay:

```cpp
    unsigned long loopTime = micros() - loopStart;
    hardwareHealth.systemLoad = loopTime / (loopTime + 10000.0) * 100.0;
```

## Controls

| Control                              | Serial                                   | LED while held |
| ------------------------------------ | ---------------------------------------- | -------------- |
| `[M]` MENU                           | `INPUT: Menu pressed`                    | Cyan           |
| `[S]` SELECT                         | `INPUT: Select pressed`                  | Yellow         |
| `[^v]` UP, DOWN, `[<>]` LEFT, RIGHT  | `INPUT: Up pressed` and so on            | Magenta        |
| Joystick button                      | `INPUT: JoyBtn pressed`                  | White          |
| Joystick moved or let go             | `JOYSTICK: X=N, Y=N (Direction changed)` | No color of its own |

No input switches the page: the pages change by time alone. While no button is held, the LED blinks blue, about 2 seconds on and 2 seconds off, until the first input, and green, about 1 second on and 1 second off, from then on.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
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
Initialization completed in N ms
Performing comprehensive hardware test...
  Display test: PASS
  LED test: watch for red, green and blue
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
Display Health: HEALTHY
System Performance: EXCELLENT
============================
```

A monochrome provider prints `Color Depth: 1-bit monochrome`. A failed display test prints `Display test: FAIL` and, later, `Display Health: ERROR`.

## See Also

- [SimpleM1Shield](../SimpleM1Shield/README.md): the inputs and the LED without the statistics
- [M1Shield](../../../docs/M1Shield.md): reference of the class
- [DisplayProvider](../../../docs/DisplayProvider.md): the providers and their panels
- [M1Shield examples](../README.md)
