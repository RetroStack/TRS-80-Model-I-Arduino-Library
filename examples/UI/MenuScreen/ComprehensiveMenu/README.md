# ComprehensiveMenu Example

A settings menu of ten items that uses everything `MenuScreen` offers: values beside the items, disabled items, dialogs and a submenu that leads back.

## What You'll Learn

- How to show a value at the right end of a row with `_getMenuItemConfigValueF()` (fixed words in flash) and `_getMenuItemConfigValue()` (text built at run time)
- How to disable items with `_isMenuItemEnabled()`
- How to redraw the rows after a value changed with `refreshMenu()`
- How to use `alertF()`, `confirmF()` and `notifyF()` from a menu
- How to open a submenu and give it a way back with `setBackScreen()`

## What It Does

The menu "Settings Menu" holds made-up settings. Nothing but the LED is changed by them.

| Item | Value | When it is activated |
| --- | --- | --- |
| Sound Effects | ON / OFF | Toggles. While it is off, Difficulty is disabled |
| Difficulty | Easy / Normal / Hard | Next level. Changing to Easy switches Auto Save off |
| Timeout | 15 s at the start | 5 s more; after 60 s back to 5 s, which also lowers Brightness to 50% if it was higher |
| Brightness | 80% at the start | 10% more, up to 100%. Disabled while the timeout is below 10 s |
| Auto Save | ON / OFF | Toggles. While it is on, Language is English and disabled |
| Language | English / Spanish / French | Next language |
| Go to Submenu | | Opens the submenu |
| Reset to Demo | | Asks, then sets Sound off, Timeout 5 s and Auto Save on, which disables three items |
| Feedback demo | | A chain of alerts and confirmations that ends with a notification |
| Exit (Demo) | | Asks, then says that there is no screen to exit to |

- A disabled item is drawn in gray, the selection skips it, and in place of its value it says why: `No sound`, `Short timeout` or `Auto Save on`. A monochrome display cannot draw it gray: there the row carries `-` where the selected row has `>`, beside the reason and the skipping.
- Ten items do not fit one page of a 320x240 display, which holds six rows, so the header shows the position as `n/10`.
- The submenu "Example Submenu" has three options that answer with dialogs and an item "Back to Main Menu". The settings menu gives it a back screen, so its footer also shows `[M] Back`.
- Both ways back create a new settings menu. The settings are kept in a struct outside the screen, so they are as they were left; the selection starts at the first item again.
- The LED is blue in the settings menu and green in the submenu, and flashes white on every selection. Every selection is printed to Serial.

## Controls

The sketch does not activate the joystick. The menus show the hints in their footer.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Move` | UP, DOWN | Select the previous or next enabled item, wrapping at the ends |
| `[S] Select` | SELECT, LEFT, RIGHT | Activate the selected item |
| `[M] Back` | MENU | In the submenu: back to the settings menu. In the settings menu: nothing |

Dialogs take the place of the footer and wait for a button:

| Dialog | Input | Action |
| --- | --- | --- |
| Alert | any button | Dismiss |
| Confirmation | LEFT, MENU | The left label |
| Confirmation | RIGHT, SELECT, joystick press | The right label |

A notification does not wait: it leaves after its time. A dialog or another notification takes its place at once, so the feedback demo shows one only at the end.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveMenu.ino`
- Serial Monitor at 115200 baud, if you want to follow the selections

## The Code

`ComprehensiveMenuScreen` overrides these four methods of `MenuScreen`:

```cpp
// Required MenuScreen virtual method - handles item selection
Screen *_getSelectedMenuItemScreen(int index) override;

// Optional MenuScreen virtual methods - provide configuration values, as
// a flash string or, where that answers nullptr, as a string in SRAM
const __FlashStringHelper *_getMenuItemConfigValueF(uint8_t index) override;
const char *_getMenuItemConfigValue(uint8_t index) override;

// Optional MenuScreen virtual method - controls item enabled/disabled state
bool _isMenuItemEnabled(uint8_t index) const override;
```

The submenu is created when its item is activated. `setBackScreen()` takes a function that builds the screen to go back to, not a pointer to this menu, because this menu is deleted as soon as the submenu opens:

```cpp
SimpleSubmenu *submenu = new (std::nothrow) SimpleSubmenu();
if (submenu != nullptr)
{
    // The menu button in the submenu comes back to this menu
    submenu->setBackScreen(backToSettingsMenu);
}
return submenu; // Navigate to the submenu!
```

## See Also

- [SimpleMenu](../SimpleMenu/README.md): a menu without values or dialogs
- [MenuScreen examples](../README.md)
- [MenuScreen reference](../../../../docs/MenuScreen.md)
- [ContentScreen reference](../../../../docs/ContentScreen.md): dialogs, notifications and `setBackScreen()`
