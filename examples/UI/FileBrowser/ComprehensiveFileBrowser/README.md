# ComprehensiveFileBrowser Example

A menu of five `FileBrowser` configurations: the whole card, a browser confined to a folder, one that starts with a file selected, and two with their own list of text extensions.

## What You'll Learn

- How to confine a browser to a folder
- How to start a browser with a file selected
- How to choose which extensions open in the text viewer with `clearTextExtensions()` and `addTextExtension()`
- How to open a browser from a menu and give it the way back with `setBackScreen()`

## What It Does

The menu "FileBrowser Examples" shows the kind of each browser at the right end of its row:

| Item | Value | Browser |
| --- | --- | --- |
| Browse Root Directory | Full Access | The root folder, with the default text extensions `txt` and `log` |
| Browse Logs (Restricted) | Restricted | `/logs`, confined: it has no `..` that leads above `/logs` |
| Browse Data (Pre-select) | Pre-select | `/data` with `config.txt` selected; `..` leads up to the root |
| Browse with Custom Types | Custom Types | The root folder, with the text extensions `cfg`, `ini`, `conf`, `log` and `txt` |
| Browse Documents Only | Docs Only | `/documents`, confined, with the text extensions `txt`, `md` and `doc` |

- Every browser has the menu as its back screen, so its footer also shows `[M] Back`.
- The text extensions decide the viewer only. A browser lists every file, also "Docs Only"; a file whose extension is not in the list opens as a hex dump.
- A folder that the card does not have shows "Cannot read folder" with `[S] Retry`.

Two names in the sketch do not fit the 8.3 form the SD library works with:

- `/documents` has nine characters, so the last item cannot open its folder. To try it, change the name in `FileBrowserMenu.cpp` to one of eight characters or less, such as `/docs`.
- `conf` has four characters. No file name on the card has such an extension, so that entry of the list never matches.

## Controls

The sketch does not activate the joystick. Menu, browsers and viewers show their hints in the footer.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Menu | `[^v] Move` | UP, DOWN | Select the previous or next configuration |
| Menu | `[S] Select` | SELECT, LEFT, RIGHT | Open the browser |
| Menu | | MENU | Nothing: the menu is the first screen |
| Browser | `[^v] Move` | UP, DOWN | Select the previous or next entry |
| Browser | `[S] Open` | SELECT, LEFT, RIGHT | Enter the folder or open the file |
| Browser | `[S] Retry` | SELECT | Read the card again after a card or folder error |
| Browser | `[M] Back` | MENU | Back to the menu |
| Viewer | `[M] Back` | MENU | Back to the browser |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveFileBrowser.ino`
- An SD card (FAT16 or FAT32) with a folder `LOGS` that holds a few `.log` files and a folder `DATA` that holds `config.txt`. A few files with other extensions in the root folder show the difference the fourth item makes.

## The Code

A confined browser takes its folder, no file to select, and `true`:

```cpp
browser = new (std::nothrow) FileBrowser(F("/logs"), F(""), true);
```

The list of text extensions is emptied and filled again:

```cpp
browser->clearTextExtensions();
browser->addTextExtension(F("txt"));
browser->addTextExtension(F("md"));
browser->addTextExtension(F("doc"));
```

The way back is the same for all five:

```cpp
if (browser != nullptr)
{
    browser->setBackScreen(backToMenu);
}
return browser;
```

## See Also

- [SimpleFileBrowser](../SimpleFileBrowser/README.md): one browser on the whole card
- [FileBrowser examples](../README.md): the states of the browser and the rule for names
- [FileBrowser reference](../../../../docs/FileBrowser.md)
- [MenuScreen examples](../../MenuScreen/README.md)
