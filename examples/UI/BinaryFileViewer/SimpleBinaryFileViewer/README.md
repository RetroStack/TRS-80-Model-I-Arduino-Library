# SimpleBinaryFileViewer Example

One `BinaryFileViewer` on the file `firmware.bin` in the root folder of the SD card.

## What You'll Learn

- How to create a `BinaryFileViewer` for a file and make it the screen
- How to read its hex dump and status line
- How to give it a title of your own

## What It Does

- Opens `firmware.bin` as a hex dump in a viewer titled "Firmware Hex Dump".
- Shows the offsets in yellow and the bytes in cyan, with the status line at the bottom of the content.
- Without a card it shows "No SD card", without the file "Cannot open file". An exFAT or an unformatted card shows "Card not FAT16/32", and a card that fails "SD card not working"; SELECT reads the card again, also a good card put in after such a card.
- The sketch has no other screen, so MENU does nothing and the footer shows no `[M] Back`.
- The sketch gives `M1Shield` a `SerialLogger`, so the warnings of the library, about the card or the file, appear on Serial at 115200 baud.

## Controls

The sketch does not activate the joystick.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Page` | UP, DOWN | Previous or next page |
| `[<>] Ends` | LEFT, RIGHT | First or last page |
| `[S] Retry` | SELECT | Read the file again while an error or "File is empty" is shown |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleBinaryFileViewer.ino`
- An SD card (FAT16 or FAT32, see [SD Cards](../../../../docs/Compatibility.md#sd-cards)) in the slot of the shield, with a file named `firmware.bin` in its root folder. Any file will do; to show another one, change the name in the sketch. It has to be an 8.3 name.
- The card this sketch expects is in the repository: copy the files it keeps in [`extras/workbench/cards/files/`](../../../../extras/workbench/README.md#the-cards), with their folders, to the root folder of the card. On a Mac, run `dot_clean -m` on the card before you eject it, as [SD Card Problems](../../../../docs/Troubleshooting.md#sd-card-problems) shows.

## The Code

```cpp
BinaryFileViewer *viewer = new (std::nothrow) BinaryFileViewer(F("firmware.bin"));
if (viewer == nullptr)
{
    Serial.println(F("Not enough memory for the screen."));
    return;
}

// Optional: Set custom title
viewer->setTitleF(F("Firmware Hex Dump"));

// Set the screen
M1Shield.setScreen(viewer);
```

## See Also

- [ComprehensiveBinaryFileViewer](../ComprehensiveBinaryFileViewer/README.md): several files, a way back and a viewer class of your own
- [BinaryFileViewer examples](../README.md)
- [BinaryFileViewer reference](../../../../docs/BinaryFileViewer.md)
