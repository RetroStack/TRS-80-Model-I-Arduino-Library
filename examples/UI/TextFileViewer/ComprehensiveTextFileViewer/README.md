# ComprehensiveTextFileViewer Example

A menu of four text files. Three open in the viewer of the library; the log opens in a class of the sketch that follows the file and draws a position bar.

## What You'll Learn

- How to open a viewer from a menu and give it the way back with `setBackScreen()`
- How to set up a viewer for a log: auto-paging and a color of its own
- How to derive a class from `TextFileViewer` and draw over what it has drawn

## What It Does

The menu "File Viewer" offers four files from the root folder of the card:

| Item | File | Title of the viewer | Viewer |
| --- | --- | --- | --- |
| View README.TXT | `readme.txt` | README File | `TextFileViewer`, white text |
| View CONFIG.TXT | `config.txt` | Configuration | `TextFileViewer`, white text |
| View DEBUG.LOG | `debug.log` | Debug Log | `EnhancedTextFileViewer`, green text, auto-paging on |
| View SYSTEM.INI | `system.ini` | System Settings | `TextFileViewer`, white text |

- With auto-paging on, the log viewer shows the last page again whenever the file has grown.
- `EnhancedTextFileViewer` adds a bar at the right end of the status line, with a marker where the current page lies in the file. The marker is green while the viewer follows the file and yellow otherwise. The bar is drawn only where the content is at least 300 pixels wide, so not on the narrower displays.
- A file that is not on the card opens a viewer that shows "Cannot open file".
- MENU in a viewer creates a new menu, with the selection on the first item.

## Controls

The sketch does not activate the joystick. Menu and viewers show their hints in the footer. A small display, such as the 128x64 and 160x128 panels the sketch offers, has no footer: there a viewer shows hints only under a message, such as an error, and the sketch prints the controls on Serial at the start.

| Screen | Hint | Input | Action |
| --- | --- | --- | --- |
| Menu | `[^v] Move` | UP, DOWN | Select the previous or next file |
| Menu | `[S] Open` | SELECT, LEFT, RIGHT | Open the selected file |
| Menu | | MENU | Nothing: the menu is the first screen |
| Viewer | `[^v] Page` | UP, DOWN | Previous or next page |
| Viewer | `[^v] Retry` | UP, DOWN | Count the file again while it has no page: after an error, or for an empty file |
| Viewer | `[<>] Scroll` | LEFT, RIGHT | Move the view sideways |
| Viewer | `[S] Auto` | SELECT | Switch auto-paging on or off |
| Viewer | `[M] Back` | MENU | Back to the menu |

## Hardware Requirements

- Arduino Mega 2560 with the M1Shield and one of the supported displays
- Your display selected at the top of `ComprehensiveTextFileViewer.ino`
- An SD card (FAT16 or FAT32, see [SD Cards](../../../../docs/Compatibility.md#sd-cards)) with `readme.txt`, `config.txt`, `debug.log` and `system.ini` in its root folder; any text will do
- The card this sketch expects is in the repository: copy the files it keeps in [`extras/workbench/cards/files/`](../../../../extras/workbench/README.md#the-cards), with their folders, to the root folder of the card. On a Mac, run `dot_clean -m` on the card before you eject it, as [SD Card Problems](../../../../docs/Troubleshooting.md#sd-card-problems) shows.

## The Code

Every viewer gets its way back from the menu that creates it:

```cpp
// The menu button in the viewer comes back to this menu
viewer->setBackScreen(_backToMenu);

// Configure the viewer
viewer->setTitleF(title);
viewer->setAutoPagingEnabled(autoPaging);
```

The class of the sketch lets the library draw the page and then adds to it:

```cpp
void EnhancedTextFileViewer::_drawContent()
{
    // Draw the file content
    TextFileViewer::_drawContent();

    // Add the position bar
    _drawStatusInfo();
}
```

## See Also

- [SimpleTextFileViewer](../SimpleTextFileViewer/README.md): one viewer without a menu
- [TextFileViewer examples](../README.md)
- [TextFileViewer reference](../../../../docs/TextFileViewer.md)
- [MenuScreen examples](../../MenuScreen/README.md)
