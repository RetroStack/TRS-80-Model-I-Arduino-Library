# SDCard

`SDCard` is the SD card slot of the shield: it owns the chip select pin and
remembers whether the card is mounted. Every part of the library that touches
the card mounts it through `SDCard`, so the card is initialised once instead of
before every file operation. It is a global object, like `Model1` and
`M1Shield`; include `SDCard.h` to use it.

## Table of Contents

- [API](#api)
- [Card Status](#card-status)
- [Card Swaps](#card-swaps)
- [How the Library Uses It](#how-the-library-uses-it)
- [See Also](#see-also)

## API

```cpp
uint8_t getSelectPin() const;  // chip select pin of the slot (49)

bool mount();            // mount the card unless a mount is remembered
bool remount();          // always initialise the card; false if none answered
bool isMounted() const;  // what is remembered; does not touch the card

SDCardStatus getStatus();  // why there is no mount, or SD_CARD_STATUS_OK
const __FlashStringHelper *getStatusText(SDCardStatus status) const;  // a status as text held in flash

File open(const char *path, uint8_t mode = FILE_READ);
```

`open()` is the usual entry point. It mounts the card when that is needed and
returns a `File` exactly as `SD.open()` does: test it, use it, `close()` it.

```cpp
#include <SDCard.h>

File file = SDCard.open("notes.txt", FILE_READ);
if (!file) {
    if (!SDCard.isMounted()) {
        Serial.println(F("No SD card"));
    } else {
        Serial.println(F("No such file"));
    }
    return;
}

while (file.available()) {
    Serial.write(file.read());
}
file.close();
```

After a failed `open()`, `isMounted()` tells the two causes apart: `false` means nothing could be mounted, `true` means the card is there and the file could not be opened. [`getStatus()`](#card-status) says why nothing could be mounted.

`SDCard` logs nothing and holds one byte of state. The chip select pin is fixed by the shield; `M1Shield.getSDCardSelectPin()` returns the same number.

## Card Status

`mount()`, `remount()` and `open()` only say that they failed. `getStatus()` says why, and `getStatusText()` turns its answer into a short text held in flash for a log line or a display: `card mounted`, `no card`, `card error` or `no FAT volume`.

| `SDCardStatus`                 | Meaning                                                                                                        |
| ------------------------------ | -------------------------------------------------------------------------------------------------------------- |
| `SD_CARD_STATUS_OK`            | A card is mounted                                                                                              |
| `SD_CARD_STATUS_NO_CARD`       | Nothing answers the first command: no card in the slot, or the slot is not connected                           |
| `SD_CARD_STATUS_CARD_ERROR`    | Something answers, but the card does not get through its initialisation                                        |
| `SD_CARD_STATUS_NO_FAT_VOLUME` | The card works, but the SD library finds no FAT16 or FAT32 volume on it, as on an exFAT or an unformatted card |

```cpp
#include <SDCard.h>

File file = SDCard.open("notes.txt", FILE_READ);
if (!file) {
    switch (SDCard.getStatus()) {
    case SD_CARD_STATUS_OK:
        Serial.println(F("No such file"));
        break;
    case SD_CARD_STATUS_NO_CARD:
        Serial.println(F("No SD card"));
        break;
    case SD_CARD_STATUS_CARD_ERROR:
        Serial.println(F("SD card does not answer correctly"));
        break;
    case SD_CARD_STATUS_NO_FAT_VOLUME:
        Serial.println(F("SD card is not formatted as FAT16 or FAT32"));
        break;
    }
    return;
}
```

How it works, and what it costs:

- **While a mount is remembered the answer is `SD_CARD_STATUS_OK` and the card is not touched**, exactly as with `isMounted()`. A card that was pulled since still counts as mounted until `open()` or `remount()` notices.
- **Without a mount the card is asked.** `SD.begin()` does not report why it fails, so `getStatus()` initialises the card by itself with the SD library's `Sd2Card` class and looks at its error code. If the card answers, it mounts it with `remount()`: a mount that succeeds makes the status `SD_CARD_STATUS_OK` and is remembered, and one that fails means that the volume is what is missing.
- **Mounting does not get slower.** `mount()`, `remount()` and `open()` never look for the reason of a failure. Only `getStatus()` does, and only when nothing is mounted.
- **An empty slot takes time.** The SD library waits two seconds for a card before it gives up. After a mount that failed for that reason, `getStatus()` waits those two seconds once more. Ask for the status when you are about to tell the user what is wrong, not in a loop.

`M1Shield.getSDCardStatus()` returns the same value.

## Card Swaps

A remembered mount goes stale when the card is pulled, even if the same card is put straight back: the card has to be initialised again before it answers. `open()` covers that case. On a remembered mount it first opens the file for reading and reads one byte, which proves that the card answers. If that fails, it forgets the mount, initialises the card and opens the file once more, so the next `open()` after a swap works without any help from the caller.

Opening the file is not proof on its own. The SD library keeps the last block it read, and it can find a file in that block without asking the card.

What this costs: a file that is missing or empty proves nothing, so opening one on a remembered mount initialises the card again - the same work every operation did before `SDCard` existed.

What it does not cover:

- **Folders.** The root folder of a FAT16 card opens without a read from the card. Call `remount()` before listing a folder; `FileBrowser` does.
- **`mount()` and `isMounted()`.** Both report what is remembered. Call `remount()` before using `SD.exists()`, `SD.remove()` or `SD.mkdir()` directly when the card may have been swapped.
- **A card pulled while a file is open.** Reads and writes on that file fail as the SD library reports them.

## How the Library Uses It

| Caller | Call | Why |
|---|---|---|
| `TextFileViewer` (every page, every auto-refresh check) | `open()` | Opens one file per operation; the mount is reused |
| `BinaryFileViewer` (every page) | `open()` | Same |
| `Model1.dumpMemoryToSD()`, `ROM.dumpROMToSD()` | `remount()` | Removes the old file with `SD.remove()` before writing, see above |
| `Video.captureToSD()` | `open()` | Same; also learns whether the file is already there |
| `FileBrowser` (when the screen opens) | `remount()` | Lists folders, see above |
| `M1Shield.isSDCardInserted()` | `remount()` | Its answer has to be about the card now |
| `SDCardLogger::begin()` | `remount()` | An explicit request to initialise the card |

## See Also

- [M1Shield](M1Shield.md) - `isSDCardInserted()`, `getSDCardStatus()` and `getSDCardSelectPin()`
- [FileBrowser](FileBrowser.md), [TextFileViewer](TextFileViewer.md), [BinaryFileViewer](BinaryFileViewer.md) - the screens that read the card
- [SDCardLogger](SDCardLogger.md) - logging to a file on the card
