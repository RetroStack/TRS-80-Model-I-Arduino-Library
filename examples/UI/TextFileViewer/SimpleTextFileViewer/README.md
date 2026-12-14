# SimpleTextFileViewer Example

One `TextFileViewer` on the file `readme.txt` in the root folder of the SD card.

## What You'll Learn

- How to create a `TextFileViewer` for a file and make it the screen
- How to set its colors, text size and title
- What auto-paging is and how to switch it

## What It Does

- Opens `readme.txt` in a viewer titled "Text File Viewer", white on black in text size 1. For a file of more than 16384 bytes the progress bar fills while its lines are counted.
- Shows the file a page at a time, with the status line at the bottom of the content.
- Auto-paging is off at the start; SELECT switches it and a notification says which way.
- Without a card the viewer shows "No SD card" in place of the text, without the file "Cannot open file". An exFAT or an unformatted card shows "Card not FAT16/32", and a card that fails "SD card not working"; UP or DOWN reads the card again, also a good card put in after such a card.
- The sketch has no other screen, so MENU does nothing and the footer shows no `[M] Back`.
- The sketch gives `M1Shield` a `SerialLogger`, so the warnings of the library, about the card or the file, appear on Serial at 115200 baud.

## Controls

The sketch calls `M1Shield.activateJoystick()`, so the joystick pages and scrolls like the buttons.

| Hint | Input | Action |
| --- | --- | --- |
| `[^v] Page` | UP, DOWN | Previous or next page |
| `[^v] Retry` | UP, DOWN | Count the file again while it has no page: after an error, or for an empty file |
| `[<>] Scroll` | LEFT, RIGHT | Move the view sideways; only where a line of the page is longer than the display |
| `[S] Auto` | SELECT, joystick press | Switch auto-paging on or off |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `SimpleTextFileViewer.ino`
- An SD card (FAT16 or FAT32, see [SD Cards](../../../../docs/Compatibility.md#sd-cards)) in the slot of the shield, with a text file named `readme.txt` in its root folder. To show another file, change the name in the sketch; it has to be an 8.3 name.
- The card this sketch expects is in the repository: copy the files it keeps in [`extras/workbench/cards/files/`](../../../../extras/workbench/README.md#the-cards), with their folders, to the root folder of the card. On a Mac, run `dot_clean -m` on the card before you eject it, as [SD Card Problems](../../../../docs/Troubleshooting.md#sd-card-problems) shows.

## The Code

```cpp
TextFileViewer *viewer = new (std::nothrow) TextFileViewer(F("readme.txt"));
if (viewer == nullptr)
{
    Serial.println(F("Not enough memory for the screen."));
    return;
}

// Configure appearance
viewer->setTextColor(0xFFFF);       // White text
viewer->setBackgroundColor(0x0000); // Black background
viewer->setTextSize(1);             // Size 1 text
```

The colors are raw RGB565 values. The viewer converts them for the display, so they are not passed through `M1Shield.convertColor()`.

## See Also

- [ComprehensiveTextFileViewer](../ComprehensiveTextFileViewer/README.md): several files, a way back and a viewer class of your own
- [TextFileViewer examples](../README.md)
- [TextFileViewer reference](../../../../docs/TextFileViewer.md)
