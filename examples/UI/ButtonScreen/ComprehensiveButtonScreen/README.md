# ComprehensiveButtonScreen Example

Two button bars over one set of made-up settings. Values under the buttons change as the settings do, a button is disabled while another setting rules it out, and the buttons lead to four kinds of screens.

## What You'll Learn

- How to show a value under a button from flash (`_getButtonItemConfigValueF()`) or built at run time (`_getButtonItemConfigValue()`)
- How to enable a button depending on state with `_isButtonItemEnabled()`
- How to change a setting in place and redraw the bar with `refreshButtons()`
- How to redraw only the content area with `_refreshContent()`
- How to give a screen a way back with `setBackScreen()`, or handle MENU yourself

## What It Does

The settings are kept in one global struct, so every screen shows the same values and they survive a change of screen. They change nothing on the hardware.

- **Main screen** "Comprehensive Demo": the content area lists Audio, WiFi, Debug and Volume, and the controls below them. A 128x64 display has room for three of the values; the Audio button shows the volume there too. The buttons are Settings (MANAGE), Info (VIEW), About (SHOW), Test (N/A, always disabled), Audio (the volume in percent, or OFF while audio is off) and Debug (ON or OFF). Audio stays enabled while audio is off: its screen is where audio is switched on again.
- **Settings** opens a second bar, "Advanced Settings". Activating a button there changes its setting at once: Audio, Network and Debug toggle; Bright, Volume and View step through 25%, 50%, 75% and 100%. Volume shows N/A and is disabled while audio is off. While Debug is on, its value is animated twice a second; the bar is drawn again only then. The content area names the selected button and shows the controls below it; when the selection moves, the new name is drawn over the old one, in a field as wide as "Network", and nothing is cleared.
- **Info** opens a console that lists all six settings, two to a line, so that they and `[M] Back` fit the one page of five lines that a 128x64 display has. A larger display shows a banner above them.
- **About** opens a console with three lines of text.
- **Audio** and **Debug** on the main screen open a console for that one setting, in four lines: its name, its status, `[^v] Toggle` and `[M] Back`. A page that is full waits for a button, so a console that fits its page lets every toggle show at once.

## Controls

The sketch does not activate the joystick. Both bars show their hints at the bottom of the content area, on two lines on a small display, and the consoles print theirs.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Both bars | `[<>] Move` | LEFT, RIGHT | Select the previous or next enabled button, wrapping at the ends |
| Both bars | `[S] Select` | SELECT, UP, DOWN | Activate the selected button |
| Main screen | | MENU | Nothing |
| Advanced Settings | `[M] Back` | MENU | Back to the main screen |
| Audio, Debug | `[^v] Toggle` | UP, DOWN | Switch the setting on or off |
| Info, About, Audio, Debug | `[M] Back` | MENU | Back to the main screen |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveButtonScreen.ino`

## The Code

The About screen and the screen of one setting get their way back from the screen that opens them. The function builds a new main screen, because the one that opened them is deleted by then:

```cpp
static Screen *backToMainScreen(void *)
{
    return new (std::nothrow) ComprehensiveButtonScreen();
}
```

```cpp
AboutScreen *aboutScreen = new (std::nothrow) AboutScreen();
if (aboutScreen != nullptr)
{
    // The menu button on it comes back to this screen
    aboutScreen->setBackScreen(backToMainScreen);
}
return aboutScreen;
```

`InfoScreen` and the second bar take the other way: they act on MENU themselves and return a new `ComprehensiveButtonScreen`.

## See Also

- [SimpleButtonScreen](../SimpleButtonScreen/README.md): one bar with fixed values
- [ButtonScreen examples](../README.md)
- [ButtonScreen reference](../../../../docs/ButtonScreen.md)
- [ConsoleScreen examples](../../ConsoleScreen/README.md): the screens behind Info, About, Audio and Debug
