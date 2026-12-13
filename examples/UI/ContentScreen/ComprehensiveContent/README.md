# ComprehensiveContent Example

One screen derived from `ContentScreen` that switches between six modes and draws each of them itself: option lists, bars, a line chart and a circle that the buttons move.

## What You'll Learn

- How to draw graphics in the content area with `M1Shield.getGFX()`, placed through the `_getContentLeft()`, `_getContentTop()`, `_getContentHeight()` and `_getContentWidth()` getters so that they fit every panel
- How to add a second content area with `_drawSecondaryContent()` and `_getSecondaryContentHeight()`
- How to redraw the content areas without the header and footer using `_refreshContent()`
- How to use the progress bar with `setProgressValue()`
- How to name the controls of each mode in the footer with `setButtonItemsF()`
- How to give a notification a background color

## What It Does

The screen opens on the main menu with the notification "ContentScreen demo". The header shows the name of the mode.

| Mode | Content |
| --- | --- |
| Main Menu | The six options Data Display, Chart View, System Info, Interactive Demo, Settings and About |
| Data Display | Five simulated sensor values with a bar each, green, yellow above 50 and red above 70 |
| Chart View | Ten simulated values as a line chart |
| System Info | Runtime, frames per second, the measured share of SRAM in use and a simulated CPU load, marked "(sim)", the last two with a gauge |
| Interactive Demo | A circle that starts in the middle of a frame and stays inside it, with its position in the frame |
| Settings | Show Timestamp, Enable Sound, Refresh Rate and Back to Main |

- The data is made up: ten values that drift a little at every refresh.
- A refresh draws the values over their old text, with a background color, and the charts over their old lines, which it first draws again in the background color. Nothing is cleared, so the display does not flicker. A step of UP or DOWN draws the same way; in the main menu and in Settings it draws only the row it leaves, whose band it fills with the background, the row it selects and the "Option n of m" line.
- **About** shows an alert and prints a description to Serial.
- **Show Timestamp** switches the "Last update" line of the data display. **Refresh Rate** steps through 500, 1000 and 250 ms. **Enable Sound**, off at the start, makes the buzzer of the shield sound for 20 ms with `M1Shield.buzz()` when the selection of a list moves and when an option is activated; `buzz()` waits for those 20 ms, and nothing else runs meanwhile. Each change is confirmed by a notification on a green, red or cyan background.
- The progress bar shows how far down a list the selection is, and stands at the middle in the other modes.
- Every position is taken from the content area. A value column follows the longest label, and the bars, gauges, chart and frame reach to the right edge of the area, so they are wider on a wider display. On the 128x64 OLED the lines are closer together: the data display shows three of the five sensors and no bars, the system information leaves out the CPU load, and the chart and the frame are 21 rows high, with a circle of radius 3.
- On a display at least 240 pixels high, a second content area of 50 pixels below the first shows a status panel: the mode, the uptime and a dot that goes on and off with every refresh, a summary of the data, or system figures.
- The footer names the controls of the mode, set with `setButtonItemsF()` at every change of mode. A display of 128 pixels or less in either direction has no footer. The interactive demo names its controls in the content area as well.

## Controls

The controls are those of the library's own menus: SELECT or RIGHT activates the selected option and MENU goes back. LEFT goes back as well, except in the interactive demo, where it moves the circle. The sketch does not activate the joystick; with `M1Shield.activateJoystick()` in `setup()`, its press activates too.

| Mode | Hint | Input | Action |
| --- | --- | --- | --- |
| Main Menu, Settings | `[^v] Move` | UP, DOWN | Select the previous or next option, wrapping at the ends |
| Main Menu | `[S] Open` | SELECT, RIGHT | Open the selected mode, or the alert of About |
| Settings | `[S] Select` | SELECT, RIGHT | Change the selected setting, or go back with Back to Main |
| Every mode but the main menu | `[M] Back` | MENU | Back to the main menu |
| Every mode but the main menu and the interactive demo | | LEFT | Back to the main menu |
| Interactive Demo | `[^v] [<>] Move` | UP, DOWN, LEFT, RIGHT | Move the circle by five pixels |
| Alert | | any button | Dismiss |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveContent.ino`
- Serial Monitor at 115200 baud for the text behind About

## The Code

The second content area exists as soon as its height is not zero:

```cpp
uint16_t ComprehensiveContent::_getSecondaryContentHeight() const
{
    // Secondary content area height in pixels. A display lower than 240 rows
    // has none: the 50 rows would leave too little for the content itself.
    return (M1Shield.getScreenHeight() >= 240) ? 50 : 0;
}
```

Text in it goes through `drawSecondaryTextF()`, which takes a raw RGB565 color like `drawTextF()`:

```cpp
drawSecondaryTextF(5, 5, F("STATUS"), 0xFFFF);
```

What the sketch draws on the display directly, it converts itself:

```cpp
display.setTextColor(M1Shield.convertColor(0x07E0)); // Green
```

A notification takes a duration and a background color:

```cpp
notifyF(F("Refresh rate set"), 3000, 0x07FF);
```

## See Also

- [SimpleContent](../SimpleContent/README.md): the regions and the three kinds of feedback
- [ContentScreen examples](../README.md)
- [ContentScreen reference](../../../../docs/ContentScreen.md)
