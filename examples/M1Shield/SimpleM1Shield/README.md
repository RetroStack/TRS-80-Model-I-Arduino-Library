# SimpleM1Shield Example

Starts the M1Shield with its display, reports every button and joystick change on Serial and shows a color on the RGB LED for each input.

## What You'll Learn

- How to select a display provider and call `M1Shield.begin(displayProvider)`
- How to read the buttons with `isMenuPressed()`, `isSelectPressed()`, `isUpPressed()`, `isDownPressed()`, `isLeftPressed()` and `isRightPressed()`
- How to read the joystick with `isJoystickPressed()` and `getJoystickDirection()`
- How to set the LED with `setLEDColor()`
- How to draw text with `getGFX()` and show it with `display()`
- How to ask for the state of the SD card with `getSDCardStatus()` and print it with `SDCard.getStatusText()`

## What It Does

`setup()` prints the name of the selected display provider, which carries the size of its panel, starts the shield, prints the status of the SD card as `SDCard.getStatusText()` names what `getSDCardStatus()` returns, and draws three lines of text: `Simple M1Shield`, `Press buttons to test` and `Status: Ready`. The text does not change afterwards.

`loop()` reads all inputs about every 100 ms. It prints a line when a button goes down or up and when the joystick direction changes, and sets the LED for what is held at that moment:

```cpp
// Report a button on Serial when its state differs from the one remembered
void reportButton(const __FlashStringHelper *name, bool pressed, bool &lastPressed)
{
    if (pressed != lastPressed)
    {
        Serial.print(name);
        Serial.print(F(": "));
        Serial.println(pressed ? F("PRESSED") : F("RELEASED"));
        lastPressed = pressed;
    }
}
```

## Controls

| Control                             | Serial                                              | LED while held |
| ----------------------------------- | --------------------------------------------------- | -------------- |
| `[M]` MENU                          | `Menu: PRESSED`, `Menu: RELEASED`                   | Cyan           |
| `[S]` SELECT                        | `Select: PRESSED`, `Select: RELEASED`               | Yellow         |
| `[^v]` UP, DOWN                     | `Up: ...`, `Down: ...`                              | Blue           |
| `[<>]` LEFT, RIGHT                  | `Left: ...`, `Right: ...`                           | Blue           |
| Joystick button                     | `Joystick Button: PRESSED`, `... RELEASED`          | White          |
| Joystick moved                      | `Joystick: UP`, `DOWN`, `LEFT`, `RIGHT`, `DIAGONAL` | Green          |
| Joystick let go                     | `Joystick: CENTER`                                  | Off            |

When several inputs are held, the LED shows the first of them in this order: joystick button, MENU, SELECT, a direction button, the joystick.

## Hardware Requirements

- Arduino Mega 2560. The library compiles for no other board.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
- Serial Monitor at 115200 baud.
- An SD card is optional. The sketch only reports its status.

The sketch does not call `Model1`: nothing is read from or written to a Model I, and none has to be connected.

## Sample Output

With the ST7789 320x240 provider and an SD card, after pressing MENU and UP and moving the joystick up:

```
=== Simple M1Shield Example ===
Learning M1Shield basics...

Display: ST7789 320x240
Initializing M1Shield...
SD Card Status: card mounted
M1Shield ready!
Press buttons and move joystick...
=====================================
Menu: PRESSED
Menu: RELEASED
Up: PRESSED
Up: RELEASED
Joystick: UP
Joystick: CENTER
```

Without a card the status line is `SD Card Status: no card`, and it takes about two seconds to appear. With a card that does not answer the way a card has to it is `card error`, and with one that holds no FAT16 or FAT32 volume `no FAT volume`. If the display cannot be started, `Display failed to initialize. Check the display provider and the wiring.` follows `Initializing M1Shield...`.

## See Also

- [ComprehensiveM1Shield](../ComprehensiveM1Shield/README.md): input statistics and three display pages
- [M1Shield](../../../docs/M1Shield.md): reference of the class
- [DisplayProvider](../../../docs/DisplayProvider.md): the providers and their panels
- [M1Shield examples](../README.md)
