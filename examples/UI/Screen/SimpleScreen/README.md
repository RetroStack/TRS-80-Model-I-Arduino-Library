# SimpleScreen Example

The smallest screen there is: a class derived from `Screen` that draws its own text, counts button presses and changes the color of the LED.

## What You'll Learn

- The three methods every screen implements: `_drawScreen()`, `loop()` and `actionTaken()`
- How to tell the inputs apart by the bits of `ActionTaken`
- How to draw with `M1Shield.getGFX()`, and how to draw again only what changed with `M1Shield.renderAll()`
- How to hand a screen to `M1Shield.setScreen()`

## What It Does

- Shows the title "Simple Screen Demo", the number of button presses and the name of the LED color: Off, Red, Green, Blue, Yellow, Magenta, Cyan or White.
- Counts every input: each button and, because the sketch calls `M1Shield.activateJoystick()`, each joystick direction.
- Draws the whole screen when it opens. After an input it draws only the count and the LED color again, over their old text, so nothing flickers.
- On a small display (128 pixels or less in either dimension) all six lines are drawn in text size 1 from the left edge.

## Controls

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Change LED` | UP, DOWN, joystick up or down | Next or previous LED color, wrapping between White and Off |
| `[M] Reset counter` | MENU | Sets the count back to 0 |
| | any other input | Counted only |

The screen draws the two hints itself. A direction button that is held down repeats, so the count keeps rising.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleScreen.ino`: uncomment its two lines and comment out the default (ST7789, 320x240)

## The Code

The screen is created with `new` in `setup()`; `M1Shield` owns it from then on. `setScreen()` refuses the null that `new (std::nothrow)` returns when memory is short, and says so with `false`:

```cpp
if (!M1Shield.setScreen(new (std::nothrow) SimpleScreen()))
{
    Serial.println(F("Not enough memory for the screen."));
    return;
}
```

`actionTaken()` returns `nullptr` to stay on the screen. Returning another screen would switch to it.

```cpp
if (action & (JOYSTICK_UP | BUTTON_UP))
{
    // Up button: next LED color
    _ledColor++;
    if (_ledColor > 7)
        _ledColor = 0; // Wrap around (colors 0-7)
}
```

The screen draws on the display directly, so it converts its colors itself with `M1Shield.convertColor()`.

## See Also

- [ComprehensiveScreen](../ComprehensiveScreen/README.md): several screens, every input and an animation
- [Screen examples](../README.md)
- [Screen reference](../../../../docs/Screen.md)
