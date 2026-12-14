# SimpleM1Shield Example

Starts the M1Shield with its display, reports every button and joystick change on Serial and on the display, and shows a color on the RGB LED for each input.

## What You'll Learn

- How to select a display provider and call `M1Shield.begin(displayProvider)`
- How to read the buttons with `isMenuPressed()`, `isSelectPressed()`, `isUpPressed()`, `isDownPressed()`, `isLeftPressed()` and `isRightPressed()`
- How to read the joystick with `isJoystickPressed()` and `getJoystickDirection()`
- How to set the LED with `setLEDColor()`
- How to draw text with `getGFX()` and show it with `display()`, and how to replace a line of text that is on the panel
- How to ask for the state of the SD card with `getSDCardStatus()` and print it with `SDCard.getStatusText()`

## What It Does

`setup()` prints the name of the selected display provider, which carries the size of its panel, starts the shield, prints the status of the SD card as `SDCard.getStatusText()` names what `getSDCardStatus()` returns, and draws three lines of text: `Simple M1Shield`, `Press buttons to test` and `Status: Ready`. The third is the status line: it shows the last input from the first one on.

`loop()` reads all inputs about every 10 ms, so a quick tap is seen as well. When a button goes down or up and when the joystick direction changes, it prints a line on Serial and writes the same text on the status line, and it sets the LED for what is held at that moment:

```cpp
// Report a button when its state differs from the one remembered
void reportButton(const __FlashStringHelper *name, bool pressed, bool &lastPressed)
{
    if (pressed != lastPressed)
    {
        reportInput(name, pressed ? F("PRESSED") : F("RELEASED"));
        lastPressed = pressed;
    }
}
```

A panel keeps what was drawn on it, so the status line is cleared before the new text is written:

```cpp
    gfx.fillRect(0, y, M1Shield.getScreenWidth(), 8, M1Shield.convertColor(0x0000));
```

## Controls

| Control                             | Serial and status line                              | LED while held |
| ----------------------------------- | --------------------------------------------------- | -------------- |
| `[M]` MENU                          | `Menu: PRESSED`, `Menu: RELEASED`                   | Cyan           |
| `[S]` SELECT                        | `Select: PRESSED`, `Select: RELEASED`               | Yellow         |
| `[^v]` UP, DOWN                     | `Up: ...`, `Down: ...`                              | Blue           |
| `[<>]` LEFT, RIGHT                  | `Left: ...`, `Right: ...`                           | Blue           |
| Joystick button                     | `Joy Button: PRESSED`, `Joy Button: RELEASED`       | White          |
| Joystick moved                      | `Joystick: UP`, `DOWN`, `LEFT`, `RIGHT`, `DIAGONAL` | Green          |
| Joystick let go                     | `Joystick: CENTER`                                  | Off            |

When several inputs are held, the LED shows the first of them in this order: joystick button, MENU, SELECT, a direction button, the joystick.

## Hardware Requirements

- Arduino Mega 2560. The library supports no other board.
- M1Shield with a display. Select its provider at the top of the sketch: uncomment exactly one and comment out the rest.
- A shield with the current pin map: revision 1.5, or a board checked as [Checking a Board](../../../docs/Compatibility.md#checking-a-board) shows. `M1Shield.begin()` drives pins 4 and 10 to 13 and the sketch reads the buttons on 40, 41 and A8 to A11; on a board wired for the map before 1.4.0 the buttons go unread, and MENU on pin 10 shorts the blue LED output, held HIGH, to ground when pressed.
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

Without a card the status line is `SD Card Status: no card`, and it takes about two seconds to appear. With a card that does not answer the way a card has to it is `card error`, and with one that holds no FAT16 or FAT32 volume `no FAT volume` ([SD Cards](../../../docs/Compatibility.md#sd-cards)). If the display cannot be started, `Display failed to initialize. Check the display provider and the wiring.` follows `Initializing M1Shield...`, and `M1Shield ready!` is left out.

## See Also

- [ComprehensiveM1Shield](../ComprehensiveM1Shield/README.md): input statistics and three display pages
- [M1Shield](../../../docs/M1Shield.md): reference of the class
- [DisplayProvider](../../../docs/DisplayProvider.md): the providers and their panels
- [M1Shield examples](../README.md)
