# Patchbay Benches

Every example sketch has a bench beside it, `<Sketch>.wbench`, for Patchbay 1.0.0 (called Arduino Workbench before it), a simulator that runs the sketch on an emulated Mega 2560 with the M1Shield, its display, joystick and SD card, and an emulated TRS-80 Model I. This folder holds the SD cards those benches use.

Patchbay is not published yet: there is no download and no install step for it. Until it is, the benches serve the maintainer, who runs the sketches on them. A sketch builds and runs on the hardware without its bench, with the Arduino IDE or arduino-cli.

## What a Bench Holds

- An Arduino Mega 2560 with the M1Shield.
- An ST7789 320x240 display on J4, the panel the sketches are built for.
- The joystick module on J6.
- An SD card module on J3, holding one of the cards below.
- For the Model1 sketches, SerialLogger and SupportReport: a 16K Model I, revision E, on the ribbon cable from J1 and the cassette cable from J2. Revision E puts +5 V on pin 39 of the edge connector, so the sketches see the Model I switched on.
- The sketch beside the bench as its firmware.

The Model1 sketches other than ROMDumper never start the shield. On their benches the display stays dark, and the joystick and the card do nothing.

## Opening a Bench

Name this library's `examples` folder in Patchbay's Settings, on its Examples page, and its Welcome window offers every bench here under Examples, grouped as the folders are; a click opens one. Or choose Open... and pick the `.wbench` file, or start it from a terminal:

```sh
patchbay gui --bench examples/Model1/Video/SimpleVideo/SimpleVideo.wbench
```

The window builds the sketch with arduino-cli when it opens the bench. It builds against this library, the folder the bench names relative to itself, and not against a copy installed in the libraries folder of the sketchbook. arduino-cli needs the Arduino AVR Boards core and the libraries `library.properties` lists in `depends=`.

The Model I needs its ROMs. Set Model I ROMs in Patchbay's Settings, on its Folders page, or pass `--rom-dir`.

## The Cards

Patchbay builds a card from its folder when the bench is switched on. Patchbay 1.0.0 writes the card back into the folder when the bench closes: the files that changed, never deleting one. A Patchbay later than 1.0.0 holds what a sketch writes on a card whose folder lies outside the bench's folder, as every card folder here does: the card's tab says what is held, and Allow Write-Back writes it into the folder, at once and until the bench closes. A file deleted on the card's tab is deleted from the folder as well; `git checkout -- extras/workbench/cards/files` brings back what the repository keeps.

| Folder | Used by | What it holds |
| --- | --- | --- |
| `cards/files/` | every sketch but SDCardLogger and ROMDumper | `README.TXT`, `FIRMWARE.BIN`, `CONFIG.TXT` and the other files the viewer and browser sketches open, in the folders `DATA`, `DOCS` and `LOGS`. No sketch writes to it. |
| `cards/written/` | SDCardLogger and ROMDumper | Only `README.TXT` at first. SDCardLogger adds to `DEMO.LOG`, ROMDumper writes `ROMS.BIN`, `ROMA.BIN` to `ROMD.BIN` and `VIDEO.BIN`; after 1.0.0, once Allow Write-Back is pressed. Git keeps only `README.TXT`; delete the other files to start from an empty card again. |

A file in a card folder is on the card, a `.DS_Store` that the Finder leaves there too.

The files of `cards/files/` are also the card for the viewer and browser sketches on real hardware: copy the files the repository keeps there, with their folders, to the root folder of a FAT16 or FAT32 card. On a Mac, run `dot_clean -m` on the card before you eject it, as [SD Card Problems](../../docs/Troubleshooting.md#sd-card-problems) shows.

## Known Limitations

- Under Patchbay 1.0.0, a bench whose sketch sets a logger on `Model1` shows the warnings of `Model1.begin()` that `Serial1`, `Serial2` and `Serial3` are started, such as `Model1: begin(): Serial1 is started, and its pins 18 and 19 carry IN* and RD*; call Serial1.end()`. They are false: the simulator, simavr, sets TXEN on every USART at reset, while a real ATmega2560 resets UCSRnB to 0. A board shows no such warning.

## What Patchbay Leaves Behind

- `.build/` beside a bench, where the window builds its sketch. Git ignores it, and the checkers in `extras/tools/` do not look into it.
- `<Sketch>.eeprom` beside a bench, the Mega's EEPROM, read when the bench is switched on and written when it stops. Git ignores it; delete it to start from an erased EEPROM.
- Saving a bench in Patchbay writes the whole file again, starting with the banner `# A Patchbay bench: ...` that the benches here carry. Whether it writes the rest of a bench exactly as it stands here was not checked: look at the diff of a bench you saved without meaning to change it.
- Patchbay 1.0.0 keeps the name of a `.wbench` when it saves one, and names a new bench `<name>.patchbay`, as Save As does. The bench of a new example is `<Sketch>.wbench`, which `extras/tools/readme-check.py` asks for: rename the file Patchbay saved, or copy the bench of a sibling sketch and change its `name` and, for a sketch that writes to its card, the card's `folder` to `cards/written`.
