# SimpleFileBrowser Example

A `FileBrowser` on the root folder of the SD card: one line of code for the whole card.

## What You'll Learn

- How to create a `FileBrowser` and make it the screen
- How the browser chooses the viewer for a file
- Which other forms its constructor has

## What It Does

- Lists the root folder of the card and lets you move through its folders.
- Opens a `.txt` or `.log` file in the text viewer and every other file as a hex dump.
- MENU in a viewer comes back to the browser, in the folder it was in and with that file selected.
- Without a card the browser shows "No SD card", and on an empty card "Folder is empty"; SELECT reads the card again in both cases. An exFAT or an unformatted card shows "Card not FAT16/32", and a card that fails "SD card not working".
- The browser is the first screen and has no back screen, so MENU in it goes to the folder above, up to the top of the card.
- The sketch gives `M1Shield` a `SerialLogger`, so the warnings of the library, about the card or the file, appear on Serial at 115200 baud.

## Controls

The sketch does not activate the joystick. Browser and viewers show their hints in the footer. A small display, such as the 128x64 and 160x128 panels the sketch offers, has no footer: there the browser or a viewer shows hints only under a message, such as an error or an empty top folder, and the sketch prints the controls on Serial at the start.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Browser | `[^v] Move` | UP, DOWN | Select the previous or next entry |
| Browser | `[S] Open` | SELECT, LEFT, RIGHT | Enter the folder or open the file |
| Browser | `[S] Retry` | SELECT | Read the card again after a card error, a missing folder or a shortage of memory, and in an empty top folder |
| Browser | `[M] Up` | MENU | Go to the folder above, with the folder that was left selected |
| Text viewer | `[^v] Page`, `[<>] Scroll`, `[S] Auto` | UP, DOWN, LEFT, RIGHT, SELECT | Page, move the view sideways, switch auto-paging; `[^v] Retry` counts a file without a page again |
| Hex viewer | `[^v] Page`, `[<>] Ends`, `[S] Retry` | UP, DOWN, LEFT, RIGHT, SELECT | Page, go to the first or last page, read the file again after an error |
| Either viewer | `[M] Back` | MENU | Back to the browser |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleFileBrowser.ino`
- An SD card (FAT16 or FAT32, see [SD Cards](../../../../docs/Compatibility.md#sd-cards)) in the slot of the shield, with a few files and folders on it
- The card this sketch expects is in the repository: copy the files it keeps in [`extras/workbench/cards/files/`](../../../../extras/workbench/README.md#the-cards), with their folders, to the root folder of the card. On a Mac, run `dot_clean -m` on the card before you eject it, as [SD Card Problems](../../../../docs/Troubleshooting.md#sd-card-problems) shows.

## The Code

```cpp
if (!M1Shield.setScreen(new (std::nothrow) FileBrowser()))
{
    Serial.println(F("Not enough memory for the screen."));
    return;
}
```

The constructor takes up to three arguments: a folder or a path to a file, a file to select, and whether the browser is confined to its folder.

| Call | Browser |
| --- | --- |
| `FileBrowser()` | The root folder |
| `FileBrowser("/LOGS")` | The folder `/LOGS`; `..` leads up to the root |
| `FileBrowser("/LOGS", "ERROR.LOG")` | `/LOGS` with `ERROR.LOG` selected |
| `FileBrowser("/LOGS/SYSTEM.LOG")` | `/LOGS` with `SYSTEM.LOG` selected, from one path: a last part with a dot in it is taken for a file |
| `FileBrowser("/DATA", "CONFIG.TXT", true)` | `/DATA` with `CONFIG.TXT` selected, and no way above `/DATA` |

## See Also

- [ComprehensiveFileBrowser](../ComprehensiveFileBrowser/README.md): confined browsers, a file selected at the start and other text extensions
- [FileBrowser examples](../README.md): the states of the browser and the rule for names
- [FileBrowser reference](../../../../docs/FileBrowser.md)
