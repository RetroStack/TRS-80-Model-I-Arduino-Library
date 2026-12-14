# SDCard

`SDCard` is the SD card slot of the shield: it owns the chip select pin and
remembers whether the card is mounted. Every part of the library that touches
the card mounts it through `SDCard`, so the card is initialised once instead of
before every file operation. It is a global object, like `Model1` and
`M1Shield`: the one object of the class `SDCardClass`, which `SDCard.h`
declares (`extern SDCardClass SDCard;`). Include `SDCard.h` to use it; that
includes the Arduino SD library, whose `File`, `FILE_READ` and `FILE_WRITE`
the methods use.

## Table of Contents

- [API](#api)
- [Card Status](#card-status)
- [Card Swaps](#card-swaps)
- [How the Library Uses It](#how-the-library-uses-it)
- [The SD Library in a Build](#the-sd-library-in-a-build)
- [Notes](#notes)
- [Example](#example)
- [See Also](#see-also)

## API

```cpp
static constexpr uint8_t SELECT_PIN = 49;  // chip select pin of the slot
static const char FOR_WRITING_HINT[];  // " for writing (8.3 names only, in a folder that exists)", held in flash
uint8_t getSelectPin() const;  // chip select pin of the slot (49)

bool mount();            // mount the card unless a mount is remembered
bool remount();          // always initialise the card; false when it cannot be mounted
bool isMounted() const;  // what is remembered; does not touch the card

SDCardStatus getStatus();  // why there is no mount, or SD_CARD_STATUS_OK
const __FlashStringHelper *getStatusText(SDCardStatus status) const;  // a status as text held in flash

File open(const char *path, uint8_t mode = FILE_READ);
File open(String path, uint8_t mode = FILE_READ);
File openF(const __FlashStringHelper *path, uint8_t mode = FILE_READ);
```

`mount()` and `remount()` return `true` when the card is mounted afterwards.
Neither has a counterpart that unmounts: a mount is forgotten by a `remount()`
that fails and by an `open()` that finds the card gone.

`open()` is the usual entry point. It mounts the card when that is needed and
returns a `File` exactly as `SD.open()` does: test it, use it, `close()` it.
`FILE_WRITE` is the mode of the SD library: it creates a file that is missing
and appends to one that is there. A null or an empty path gives a closed
`File` without a look at the card. The SD library opens 8.3 names only
(`notes.txt`, not `my_notes.text`), and only in a folder that exists.

It does not say why a file did not open. `Model1.dumpMemoryToSD()`,
`Video::captureToSD()` and `SDCardLogger` end their error line for such a file
with `SDCardClass::FOR_WRITING_HINT`, which names the two usual causes:
`cannot open my_notes.text for writing (8.3 names only, in a folder that exists)`. It is
one text in flash, which a sketch can use as well. It is a `char` array in flash,
not an `F()` text: `print()` takes it only cast to the flash form, and a log line
takes it with `%S`, never `%s`, which would read the flash address from RAM:

```cpp
Serial.print((const __FlashStringHelper *)SDCardClass::FOR_WRITING_HINT);
logger.errF(F("cannot open %s%S"), path, SDCardClass::FOR_WRITING_HINT);
```

The path can be a C string, an Arduino `String` or, with `openF()`, a string
held in flash: `SDCard.openF(F("notes.txt"))`. The SD library reads the path
from RAM, so `openF()` copies it there for the call. A `String` that could not
be allocated and a flash path that cannot be copied count as no path: the
`File` is closed and the card is not touched.

```cpp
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

## Card Status

```cpp
enum SDCardStatus : uint8_t
{
    SD_CARD_STATUS_OK,
    SD_CARD_STATUS_NO_CARD,
    SD_CARD_STATUS_CARD_ERROR,
    SD_CARD_STATUS_NO_FAT_VOLUME
};
```

`mount()`, `remount()` and `open()` only say that they failed. `getStatus()` says why, and `getStatusText()` turns its answer into a short text held in flash for a log line or a display: `card mounted`, `no card`, `card error` or `no FAT volume`. Print it with `Serial.println()`, or log it with `%S` in an `F()` format.

| `SDCardStatus`                 | Meaning                                                                                                                                                                                 |
| ------------------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `SD_CARD_STATUS_OK`            | A card is mounted                                                                                                                                                                       |
| `SD_CARD_STATUS_NO_CARD`       | Nothing answers the first command: no card in the slot, or the slot is not connected                                                                                                    |
| `SD_CARD_STATUS_CARD_ERROR`    | Something answers, but the card does not get through its initialisation                                                                                                                 |
| `SD_CARD_STATUS_NO_FAT_VOLUME` | The card works, but the SD library finds no FAT16 or FAT32 volume on it, as on an exFAT or an unformatted card or one with a GUID partition map ([SD Cards](Compatibility.md#sd-cards)) |

```cpp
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
- **Without a mount the card is asked.** `SD.begin()` does not report why it fails, so `getStatus()` initialises the card by itself with the SD library's `Sd2Card` class and looks at its error code. If the card answers, it mounts it with `remount()`: a mount that succeeds makes the status `SD_CARD_STATUS_OK` and is remembered. When that mount fails, `getStatus()` empties the block the SD library keeps, which can still hold one of a card before (see [Card Swaps](#card-swaps)), and mounts once more. A second mount that fails means that the volume is what is missing.
- **Mounting does not get slower.** `mount()`, `remount()` and `open()` never look for the reason of a failure. Only `getStatus()` does, and only when nothing is mounted.
- **An empty slot takes time.** The SD library waits two seconds for a card before it gives up. After a mount that failed for that reason, `getStatus()` waits those two seconds once more, so a failed `open()` followed by `getStatus()` holds the sketch up for about four seconds. Ask for the status when you are about to tell the user what is wrong, not in a loop. The two seconds are the time-out of the SD library (`SD_INIT_TIMEOUT`); the wait has not been timed on a board.

`M1Shield.getSDCardStatus()` returns the same value.

## Card Swaps

A remembered mount goes stale when the card is pulled, even if the same card is put straight back: the card has to be initialised again before it answers. `open()` covers that case. On a remembered mount it first opens the file for reading and reads one byte, which proves that the card answers. If that fails, it forgets the mount, initialises the card and opens the file once more, so the next `open()` after a swap works without any help from the caller.

Opening the file is not proof on its own. The SD library keeps the last block it read, and it can find a file in that block without asking the card.

`SD.begin()` does not empty that block either, so it outlives a mount and a swap. A mount that succeeds, through any call of `SDCard`, empties it, so that a card swapped in later is read from its own blocks.

What this costs: a file that is missing or empty proves nothing, so opening one on a remembered mount initialises the card again, as a mount does.

What it does not cover:

- **Folders.** The root folder of a FAT16 card opens without a read from the card, and its first block can be the one the SD library holds, so the byte `open()` reads proves nothing for it. A listing that comes back empty on a remembered mount may come from a card that does not answer: call `remount()` and list again, as `FileBrowser` does, or call `remount()` before listing.
- **`mount()` and `isMounted()`.** Both report what is remembered. Call `remount()` before using `SD.exists()`, `SD.remove()` or `SD.mkdir()` directly when the card may have been swapped.
- **A card pulled while a file is open.** Reads and writes on that file fail as the SD library reports them, until a card is mounted again. A write that stays in the block the SD library holds can report success before that: only `flush()`, `close()` or the step into the next block reach the card, and `flush()` and `close()` return nothing. Once a card is mounted, by `remount()` or by any call that mounts (`open()` of a missing or empty file, `M1Shield.isSDCardInserted()`, a `FileBrowser`, `SDCardLogger::begin()`, the dumps and captures, and `getStatus()`), the `File` goes on in the card that is in the slot, at the places the file had on the card before: its data and its directory entry land on that card and damage its files. Put the same card back, or close every `File` before the card can be pulled and open it again afterwards.
- **A card after one that could not be mounted.** After a card without a FAT volume, a blank card or an exFAT card without a partition table for one, the block the SD library keeps is the first block of that card. Every mount then fails, also on a good card. `getStatus()` empties the block and mounts the card; `M1Shield.getSDCardStatus()`, `SDCardLogger::begin()`, a `FileBrowser` that mounts the card from nothing, a `TextFileViewer` or a `BinaryFileViewer` that opens its file with nothing mounted, and `Model1.dumpMemoryToSD()` with the ROM dumps and `Video::captureToSD()` after a mount that failed call it, and the dumps and the capture then go on. A sketch can call `SDCard.getStatus()` itself. Otherwise reset the board. After an exFAT card with a partition table, only the first mount of the next card fails.
- **A card pulled during a write.** The SD library keeps a block it changed until it writes it back. When the card is pulled before that, the next mount writes the block to the card in the slot, at the place it had on the card before. Put the same card back, or reset the board before another card goes in. `SDCard` does not empty the block before every mount to prevent this: emptying it writes it back first, and with no card to take it every later mount would fail until reset.
- **A card that does not take that block either.** When the card in the slot answers but refuses the block, as a smaller SDHC card does for a block that lies past its end, its mount fails. Once `getStatus()` has run with that card in the slot, the block is lost and no card mounts until reset, not even the one that was pulled, and `getStatus()` reports `SD_CARD_STATUS_NO_FAT_VOLUME` for every card that answers. These call it: `M1Shield.getSDCardStatus()`, `SDCardLogger::begin()` after a failed mount, a `FileBrowser` that mounts the card from nothing (as on its second SELECT), a `TextFileViewer` or a `BinaryFileViewer` that opens its file with nothing mounted (as on a retry after a failed mount), and `Model1.dumpMemoryToSD()` with the ROM dumps and `Video::captureToSD()` after a failed mount, with a logger or without. Reset the board; do not format the card. A smaller SDSC card does take the block, at a place its block number wraps to: the write lands, in the wrong place. The SD library offers no way to drop the block without writing it.

## How the Library Uses It

| Caller                                                                                                 | Call                                         | Why                                                                                                    |
| ------------------------------------------------------------------------------------------------------ | -------------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| `TextFileViewer` (every page, with a mount remembered)                                                 | `open()`                                     | Opens one file per operation; the mount is reused                                                      |
| `TextFileViewer` (auto-paging check, while a mount is remembered)                                      | `SD.open()` and one byte, then `open()` once | No mount every second for a missing or empty file; the byte reaches the card; `open()` names the cause |
| `BinaryFileViewer` (every page, with a mount remembered)                                               | `open()`                                     | Same                                                                                                   |
| `TextFileViewer`, `BinaryFileViewer` (every page, with nothing mounted)                                | `getStatus()`, then `open()`                 | Mounts as `remount()` does, and the message names what stands in the way, as in `FileBrowser`          |
| `Model1.dumpMemoryToSD()`, `ROM::dumpROMToSD()`, `ROM::dumpAllROMsToSD()`                              | `remount()`                                  | Removes the old file with `SD.remove()` before writing, see above                                      |
| `Video::captureToSD()`                                                                                 | `open()`                                     | Opens one file per operation; also learns whether the file is already there                            |
| `FileBrowser` (when the screen opens and on `reloadDirectory()`, with a mount remembered)              | `remount()`, then `open()`                   | Lists folders, see above                                                                               |
| `FileBrowser` (when the screen opens and on `reloadDirectory()`, with nothing mounted)                 | `getStatus()`, then `open()`                 | Mounts as `remount()` does, and its message names what stands in the way                               |
| `FileBrowser` (when a folder is entered)                                                               | `open()`                                     | The mount is reused once the folder answers; an empty listing remounts once                            |
| `M1Shield.isSDCardInserted()`                                                                          | `remount()`                                  | Its answer has to be about the card now                                                                |
| `M1Shield.getSDCardStatus()`                                                                           | `getStatus()`                                | Returns it as it is                                                                                    |
| `SDCardLogger::begin()`                                                                                | `remount()`                                  | An explicit request to initialise the card                                                             |
| `Model1.dumpMemoryToSD()`, `Video::captureToSD()`, `SDCardLogger::begin()` (after a mount that failed) | `getStatus()`, `getStatusText()`             | Name the reason in their error line, or go on when the question mounted the card                       |

## The SD Library in a Build

The library compiles its SD code only into a sketch that brings the Arduino SD library into the build itself. A sketch does that by including one of these headers, in any file of the sketch:

- `SDCard.h`
- `SDCardLogger.h`, `FileBrowser.h`, `TextFileViewer.h` or `BinaryFileViewer.h`, which include `SD.h` themselves
- `SD.h`

A sketch without any of them leaves out `SDCard`, `SDCardLogger`, the file viewers and the browser, and also the SD library itself, whose global object and 512-byte block buffer it would otherwise carry: about 3.6 KB of flash and 609 bytes of SRAM. That is every sketch that never touches the card.

These methods of other classes write to or ask the card through `SDCard`, so they need the include as well:

- `Model1.dumpMemoryToSD()`, `dumpMemoryToSDF()`
- `ROM::dumpROMToSD()`, `dumpROMToSDF()`, `dumpAllROMsToSD()`, `dumpAllROMsToSDF()`
- `Video::captureToSD()`, `captureToSDF()`
- `M1Shield.isSDCardInserted()`, `M1Shield.getSDCardStatus()`

A sketch that calls one of them without the include does not link. The error names the function that says what is missing:

```
undefined reference to `sketch_needs_include_SDCard_h_for_the_SD_card()'
```

Add `#include <SDCard.h>` to the sketch. `M1Shield.getSDCardSelectPin()` and the deselect of pin 49 in `M1Shield.begin()` need no include and work in every sketch. Under the hood each `.cpp` file of the library that uses the card gates its SD code with `#if __has_include(<SD.h>)`, which is true exactly when a header of the sketch has brought the SD library in: the whole file, or in `Model1.cpp`, `Video.cpp` and `M1Shield.cpp` the include of `SD.h` and the functions that use the card, which are otherwise the stubs that leave this link error ([CONTRIBUTING.md](../CONTRIBUTING.md#conventions) has the rule); [Troubleshooting](Troubleshooting.md#undefined-reference-to-sketch_needs_include_sdcard_h_for_the_sd_card) has what to do when the error stays after the include was added.

## Notes

- `SDCard` logs nothing and holds one byte of state.
- The chip select pin is fixed by the shield: pin 49, `SDCardClass::SELECT_PIN`, which `getSelectPin()` and `M1Shield.getSDCardSelectPin()` both return. `src/M1Shield.cpp` names it again as `PIN_SD_SELECT`, to deselect the card in a build without the SD library, so a rewired shield changes both.
- `SDCard` needs neither `M1Shield.begin()` nor `Model1.begin()` before it is used.

## Example

```cpp
#include <SDCard.h>

void setup() {
  Serial.begin(115200);

  // Mounts the card and opens the file for reading
  File file = SDCard.open("notes.txt");
  if (!file) {
    // The card is asked why only now. With an empty slot that takes two more seconds.
    SDCardStatus status = SDCard.getStatus();
    if (status == SD_CARD_STATUS_OK) {
      Serial.println(F("notes.txt: no such file"));
    } else {
      Serial.print(F("SD card: "));
      Serial.println(SDCard.getStatusText(status));
    }
    return;
  }

  while (file.available()) {
    Serial.write(file.read());
  }
  file.close();
}

void loop() {
}
```

## See Also

- [M1Shield](M1Shield.md) - `isSDCardInserted()`, `getSDCardStatus()` and `getSDCardSelectPin()`
- [FileBrowser](FileBrowser.md), [TextFileViewer](TextFileViewer.md), [BinaryFileViewer](BinaryFileViewer.md) - the screens that read the card
- [SDCardLogger](SDCardLogger.md) - logging to a file on the card
- [Model1](Model1.md#dumping-memory-to-sd-card), [ROM](ROM.md#dumping-roms-to-sd-card) and [Video](Video.md#capturing-the-screen-to-sd-card) - the dumps and captures that write to the card
