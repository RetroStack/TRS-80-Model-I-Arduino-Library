# FileBrowser Examples

Two sketches for the `FileBrowser` class: a browser on the whole card, and a menu of six configurations.

## What You'll Learn

- How to browse the card and open files in the viewer for their type
- How to confine a browser to a folder and start it with a file selected
- How to choose which files count as text
- How to narrow the listing with a subclass

## What It Does

| Sketch | What it does |
| --- | --- |
| [SimpleFileBrowser](SimpleFileBrowser/README.md) | A browser on the root folder of the card. |
| [ComprehensiveFileBrowser](ComprehensiveFileBrowser/README.md) | A menu of six browsers: the whole card, a browser confined to a folder, one that starts with a file selected, two with their own text extensions, and a subclass that lists only some of the files. |

`FileBrowser` is a `MenuScreen` whose rows are the entries of a folder on the SD card. Opening a folder lists it; opening a file shows it in a [TextFileViewer](../TextFileViewer/README.md) when its extension is in the list of text extensions (`txt` and `log` unless the sketch sets others) and in a [BinaryFileViewer](../BinaryFileViewer/README.md) otherwise. MENU in the viewer comes back to the same folder with the file selected.

What the screen shows:

- **Rows**: the entry `..` for the folder above, marked `UP`, then the entries of the folder. A folder is marked `DIR`, a file shows its size.
- **Header**: the title at the root of the browser, which is the root folder of the card or the folder the browser is confined to, and below it the path of the current folder. In a folder with more entries than a page holds, the position of the selection is shown as `n/N`.
- **States**: "Loading..." while the card is read, and a row "Folder is empty" in a folder without entries, or "No matching files" where the filter of a subclass left out every file of a folder that has no folder. In an empty top folder, at the top of the card or at the root of a confined browser, SELECT reads the card again, so that a card filled meanwhile is listed. A folder with more entries than there is memory for shows as many as fit and says so in a notification, such as "Showing 40 of 63". The progress bar moves while a folder is listed.
- **Errors**: "No SD card", "SD card not working", "Card not FAT16/32" and "Cannot open folder" take the place of the rows; SELECT then reads the card again. The first three tell an empty slot from a card that fails and from one without a FAT16 or FAT32 volume, such as an exFAT or an unformatted card. "Out of memory" in the same place, for a folder that the listing found no memory for, is read again on SELECT as well, and so is "Invalid root folder" for the root of a confined browser with a dot in its last part that the card has nothing for. A root the browser refuses shows "Invalid root folder", and a root or a folder path that could not be copied "Out of memory", without the retry. A folder or a file whose path could not be built for want of memory is not entered or opened, and a notification says "Out of memory".

The SD library knows 8.3 names only: up to eight characters, a dot and up to three more. A folder or file with a longer name on the card is listed under its short form, such as `DOCUME~1`. A path in a sketch has to be given in the short form, and an extension of more than three characters never matches.

## Controls

These are the controls of every `FileBrowser`. The footer shows the hints for those that do something at that moment. A small display, 128x64 or 160x128, has no footer: there the hints show only under a message, such as an error or an empty top folder.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Move` | UP, DOWN | Select the previous or next entry, wrapping at the ends |
| `[S] Open` | SELECT, joystick press, LEFT, RIGHT | Enter the selected folder or open the selected file; on `..`, go to the folder above |
| `[S] Retry` | SELECT, joystick press | Read the card again while one of the **Errors** above is shown, all but a refused root and a folder path that could not be copied, and in an empty top folder |
| `[M] Back` | MENU | Go to the back screen. The hint is shown only where one was set with `setBackScreen()` |
| `[M] Up` | MENU | Without a back screen: go to the folder above, as `..` does. Not shown at the top of the card or at the root of a confined browser |

UP and DOWN repeat while they are held. The joystick works like the buttons once the sketch has called `M1Shield.activateJoystick()`.

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- An SD card (FAT16 or FAT32, see [SD Cards](../../../docs/Compatibility.md#sd-cards)) in the slot of the shield; each sketch page says what it has to hold

## See Also

- [FileBrowser reference](../../../docs/FileBrowser.md)
- [SDCard reference](../../../docs/SDCard.md)
- [MenuScreen examples](../MenuScreen/README.md): the class the browser is built on
- [UI examples](../README.md)
