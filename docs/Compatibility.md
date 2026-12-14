# Compatibility

What the library is built with and what it fits: the board, the Arduino core, the libraries it depends on, the display providers and the shield. The versions on this page are the ones the build of this repository installs (`.github/workflows/build.yml`). They are what was compiled, not the only versions that work. For a release, the first green CI run after its push confirms that they compile; [RELEASING.md](../RELEASING.md) waits for that run before the tag.

Nothing in that build runs on hardware. It shows that the code compiles; it cannot show that a panel, a shield or a Model I behaves.

## Table of Contents

- [Board and Core](#board-and-core)
- [Dependencies](#dependencies)
- [Display Providers](#display-providers)
- [Fitting a Panel](#fitting-a-panel)
- [SD Cards](#sd-cards)
- [Model I](#model-i)
- [Shield Revisions](#shield-revisions)
  - [What the Repository Says](#what-the-repository-says)
  - [What It Does Not Say](#what-it-does-not-say)
  - [Checking a Board](#checking-a-board)

## Board and Core

| Item             | What CI builds with                             | Where it is set                                                              |
| ---------------- | ----------------------------------------------- | ---------------------------------------------------------------------------- |
| Board            | Arduino Mega 2560 (`arduino:avr:mega`)          | `fqbn` in the workflow                                                       |
| Arduino AVR core | `arduino:avr` 1.8.7                             | `AVR_CORE_VERSION` in the workflow                                           |
| Build tool       | `arduino-cli` 1.4.1                             | `ARDUINO_CLI_VERSION` and `ARDUINO_CLI_SHA256` in the workflow               |
| Arduino Lint     | 1.3.0, with `library-manager: submit`           | The lint job of the workflow                                                 |
| Native tests     | The host compiler of the runner, `ubuntu-24.04` | `make -C extras/test`, see [extras/test/README.md](../extras/test/README.md) |

- **The Mega 2560 is the only board supported.** `src/port_config.h` stops the build for any processor but the ATmega2560 with `The TRS-80 Model I library requires an Arduino Mega 2560 (ATmega2560).`, and `library.properties` names `avr` as the only architecture. The pins and timers the library uses are those of the ATmega2560. The test is of the processor, not of the board, so other board entries with that processor build the library as well: the Arduino Mega ADK (`arduino:avr:megaADK`), which Arduino AVR Boards builds with the variant and the clock of the Mega 2560, and a core such as MegaCore (see the next bullet). Only the Mega 2560 is built by CI, and none of the others was tried. The bus is driven through the port registers of the ATmega2560, but the shield's buttons, LEDs, panel and card are named by the Arduino pin numbers of the Mega in the source: a core that numbers the pins another way puts each of them on another pin. [SupportReport](../examples/M1Shield/SupportReport/README.md) prints the board entry a sketch was built for.
- **A 16 MHz clock.** The bus cycles, their waits and the timer of the memory refresh are counted in cycles of the 16 MHz clock of the Mega. A core that lets the clock be chosen, such as MegaCore, can build the library for another one: `src/port_config.h` then warns `The TRS-80 Model I library counts its bus timing for a 16 MHz clock (F_CPU 16000000); with another clock the timing is wrong.` and the build goes on, with timing that does not fit the Model I. The warning shows only where compiler warnings are on; the Arduino IDE hides it at its default setting, "None". The [SupportReport](../examples/M1Shield/SupportReport/README.md) example prints the clock a sketch was built for, `Clock: 16000000 Hz` on a Mega.
- **avr-gcc 5 or later.** Each `.cpp` of `src/` that needs the SD library or the Adafruit GFX Library tests for it with `__has_include` (see [Dependencies](#dependencies)), which GCC has from version 5 on. Arduino AVR Boards ships avr-gcc 5.4.0 from 1.6.22 on and 7.3.0 from 1.8.1 on, as its package index lists. With an older compiler the build stops at the first of these tests with `missing binary operator before token "("`. The library does not test the version itself.
- **The Arduino IDE is not part of any check.** It builds with the core and the libraries that are installed, at whatever version they have.
- **PlatformIO is not a build check.** `platformio.ini` describes the library for code completion: `pio run` compiles `src/` and cannot link, because a library has no `setup()` and no `loop()`. It pins `atmelavr@5.3.0`, which is not the core CI builds with.

## Dependencies

The libraries a sketch is compiled with, as the Library Manager names them.

| Library Manager package            | CI builds with | `library.properties` asks for | Compiled into                                  |
| ---------------------------------- | -------------- | ----------------------------- | ---------------------------------------------- |
| Adafruit GFX Library               | 1.12.6         | 1.12.6 or later               | Sketches with M1Shield, a screen or a provider |
| Adafruit BusIO                     | 1.17.4         | Not named                     | Sketches with M1Shield, a screen or a provider |
| SD                                 | 1.3.0          | 1.3.0 or later                | Sketches that include an SD header             |
| Adafruit ST7735 and ST7789 Library | 1.11.0         | 1.11.0 or later               | Sketches with an ST7789, ST7735 or ST7796      |
| Adafruit ILI9341                   | 1.6.3          | 1.6.3 or later                | Sketches with an ILI9341                       |
| Adafruit HX8357 Library            | 1.1.20         | 1.1.20 or later               | Sketches with an HX8357                        |
| Adafruit SSD1306                   | 2.5.17         | 2.5.17 or later               | Sketches with an SSD1306                       |
| Adafruit SH110X                    | 2.1.15         | 2.1.15 or later               | Sketches with an SH1106                        |

- **What a sketch compiles.** The Arduino build compiles every `.cpp` of `src/`, but each one that needs the SD library gates its SD code with `#if __has_include(<SD.h>)`, the whole file or, in `Model1.cpp`, `Video.cpp` and `M1Shield.cpp`, the include of `SD.h` and the functions that use the card, and each one that needs the Adafruit GFX Library starts with `#if __has_include(<Adafruit_GFX.h>)`. The test is true only when a header of the sketch has brought that library into the build. A sketch with `M1Shield.h`, a screen header other than `Screen.h` or a display provider brings GFX in, and with it BusIO, Wire and SPI (a sketch that shows a screen includes `M1Shield.h` anyway); a sketch with `SDCard.h`, `SD.h`, `SDCardLogger.h`, `FileBrowser.h`, `TextFileViewer.h` or `BinaryFileViewer.h` brings SD in ([The SD Library in a Build](SDCard.md#the-sd-library-in-a-build)). A sketch that uses only `Model1` and the classes of the Model I compiles none of these libraries. The display providers are headers only, so a driver is compiled only into a sketch that includes its provider.
- **Builders.** arduino-cli, the Arduino IDE 2, the CI of this repository and Patchbay find the libraries of a build from the includes, and leave out what a sketch does not bring in. PlatformIO's dependency finder, in the `deep+` mode of `platformio.ini`, reads `__has_include` as 0 and leaves the test to the compiler, which sees the libraries of `lib_deps`: how much a project there leaves out depends on what its `lib_deps` lists. A sketch build with PlatformIO has not been tried.
- **Archive.** `library.properties` sets `dot_a_linkage=true`: the objects of the library are linked from an archive, and a sketch takes only those it uses. A library of another author that is built on this one, and is found after it in the build, can use only the parts of it that the sketch or a library found before it already uses; with any other part its link stops at an undefined reference into this library. Including the header of that library before the headers of this one has it found first ([Troubleshooting](Troubleshooting.md#undefined-reference-into-this-library-from-another-library)).
- **Adafruit BusIO** is not in `depends=` of `library.properties`. The Adafruit GFX Library includes its headers, and the workflow installs it by name.
- **Both compile jobs** of the workflow install all eight packages from one list, `LIBRARIES`, whose order keeps every pin: an install also fetches what a package depends on at its newest release and replaces the copy installed before. **The example job** compiles every sketch under `examples/`, **the provider job** one generated sketch per provider.
- **Adafruit SH110X 2.1.15 is the lowest version for a reason.** In 2.1.14 and older, `begin()` of the SH1106 driver goes on when it cannot allocate the 1024 bytes of its framebuffer, or its I2C device: it draws its splash screen through a null pointer, over the registers, the I/O ports and the start of the RAM of the Mega, and the sketch can hang or misbehave from there. From 2.1.15 on it returns `false`, and `M1Shield.begin()` with it, which logs that the panel cannot be created. The driver has no version macro, so this library cannot refuse an older one: update it with the Library Manager.
- **Newer versions are not compiled by CI.** `library.properties` sets a lowest version and no highest, so the Library Manager installs the newest one. CI installs exactly the versions in the table, and the warning gate fails when one of them is not installed at its version.
- **`platformio.ini`** pins all eight packages to the same versions. Its `lib_extra_dirs` stays for the driver of `Display_ILI9325`; a copy of a pinned package found there is used instead of the pin, as the comment in the file says.
- **`extras/tools/deps-check.py`** compares the versions of the workflow, `library.properties`, `platformio.ini` and this table, and the versions of the core, `arduino-cli` and Arduino Lint in the workflow with [Board and Core](#board-and-core). The docs job of the workflow runs it.
- The Library Manager also installs what the Adafruit drivers themselves depend on. No sketch of this repository includes those libraries.

## Display Providers

One provider class per panel, each in a header of its own name (`Display_ILI9341.h` for `Display_ILI9341`). The name and the size are what the provider reports with `getName()`, `getScreenWidth()` and `getScreenHeight()`.

| Provider class           | `getName()`                               | Width x height | Driver header        | Library Manager package            | In the CI provider job |
| ------------------------ | ----------------------------------------- | -------------- | -------------------- | ---------------------------------- | ---------------------- |
| `Display_ST7789_320x240` | `ST7789 320x240`                          | 320 x 240      | `Adafruit_ST7789.h`  | Adafruit ST7735 and ST7789 Library | Yes                    |
| `Display_ST7789_240x240` | `ST7789 240x240`                          | 240 x 240      | `Adafruit_ST7789.h`  | Adafruit ST7735 and ST7789 Library | Yes                    |
| `Display_ST7789_320x170` | `ST7789 320x170`                          | 320 x 170      | `Adafruit_ST7789.h`  | Adafruit ST7735 and ST7789 Library | Yes                    |
| `Display_ST7735`         | `ST7735 160x128`                          | 160 x 128      | `Adafruit_ST7735.h`  | Adafruit ST7735 and ST7789 Library | Yes                    |
| `Display_ST7796`         | `ST7796S 480x320`                         | 480 x 320      | `Adafruit_ST7796S.h` | Adafruit ST7735 and ST7789 Library | Yes                    |
| `Display_ILI9341`        | `ILI9341 320x240`                         | 320 x 240      | `Adafruit_ILI9341.h` | Adafruit ILI9341                   | Yes                    |
| `Display_HX8357`         | `HX8357D 320x480`                         | 320 x 480      | `Adafruit_HX8357.h`  | Adafruit HX8357 Library            | Yes                    |
| `Display_SSD1306`        | `SSD1306 128x64 SPI`, `SSD1306 128x64 I2C` | 128 x 64       | `Adafruit_SSD1306.h` | Adafruit SSD1306                   | Yes                    |
| `Display_SH1106`         | `SH1106 128x64 I2C`, `SH1106 128x64 SPI`  | 128 x 64       | `Adafruit_SH110X.h`  | Adafruit SH110X                    | Yes                    |
| `Display_ILI9325`        | `ILI9325 320x240`                         | 320 x 240      | `Adafruit_ILI9325.h` | None of the packages above         | No                     |

- **The example sketches** that use a display select `Display_ST7789_320x240` and list the other providers commented out. The comments of the two OLED entries name the bus each defaults to and the argument for the other one. ComprehensiveRenderTargets adds a `Display_ST7735` as its second panel.
- **`Display_ILI9325`** includes a driver header that is in none of the packages of `library.properties`, and this repository does not say where to get it. The workflow leaves the provider out because the library with that header is not published. A sketch that includes `Display_ILI9325.h` needs that driver installed.
- **The two monochrome providers** take their bus in the constructor: `Display_SSD1306` is on SPI by default, `Display_SH1106` on I2C.
- `extras/tools/panels-check.py` compares the providers of `src/` with this table, the table of [Fitting a Panel](#fitting-a-panel), the one of [Available Providers](DisplayProvider.md#available-providers), the provider job of the workflow and the panel-selection block of the example sketches.
- The versions are those of [Dependencies](#dependencies). [DisplayProvider](DisplayProvider.md) describes the providers themselves, and [Troubleshooting](Troubleshooting.md#the-display-stays-blank) what to check when a panel stays blank.

## Fitting a Panel

The shield takes an SPI panel on its header J4 and an I2C panel on J5. [Shield Headers](PinMapping.md#shield-headers) gives the pin order, the supply and the levels of both; a module fits when its pins come in that order and it takes that supply and those levels. In short, J4 supplies 3.3 V, passes its five signals through dividers and has no MISO pin, and J5 carries a 5 V supply and 5 V signals.

Each provider sets up one variant of its controller in `create()`. A module of another variant may stay blank, show its picture shifted or show wrong colors:

| Provider class           | Header                              | What `create()` sets up                                                                                                                           | Run on the shield |
| ------------------------ | ----------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------- |
| `Display_ST7789_320x240` | J4                                  | `Adafruit_ST7789`, `init(240, 320, SPI_MODE0)`, rotation 3: a module with a chip select pin, in SPI mode 0                                        | Not recorded      |
| `Display_ST7789_240x240` | J4                                  | `Adafruit_ST7789`, `init(240, 240, SPI_MODE0)`, rotation 0: a module with a chip select pin, in SPI mode 0                                        | Not recorded      |
| `Display_ST7789_320x170` | J4                                  | `Adafruit_ST7789`, `init(170, 320, SPI_MODE0)`, rotation 3: a module with a chip select pin, in SPI mode 0                                        | Not recorded      |
| `Display_ST7735`         | J4                                  | `Adafruit_ST7735`, `initR(INITR_BLACKTAB)`, rotation 3: the black-tab variant of the ST7735R                                                      | Not recorded      |
| `Display_ST7796`         | J4                                  | `Adafruit_ST7796S`, `init(320, 480, 0, 0, ST7796S_BGR)`, rotation 1, colors inverted                                                              | Not recorded      |
| `Display_ILI9341`        | J4                                  | `Adafruit_ILI9341`, `begin()`, rotation 3                                                                                                         | Not recorded      |
| `Display_HX8357`         | J4                                  | `Adafruit_HX8357`, `begin(HX8357D)`, rotation 0: the HX8357D, not the HX8357B                                                                     | Not recorded      |
| `Display_SSD1306`        | J4 (SPI, the default) or J5 (I2C)   | `Adafruit_SSD1306` at 128x64, `begin(SSD1306_SWITCHCAPVCC, address)`: the panel makes its own drive voltage; on I2C at 0x3C or the address given, then asks that address and fails without an answer | Not recorded      |
| `Display_SH1106`         | J5 (I2C, the default) or J4 (SPI)   | `Adafruit_SH1106G` at 128x64; on I2C at 0x3C or the address given, after waiting half a second, switching the panel off and waiting another second | Not recorded      |
| `Display_ILI9325`        | The pins of J4, as the provider has them | `Adafruit_ILI9325(cs, dc, rst)`, `begin()`, rotation 3; the driver is not published, so which bus the panel needs is not known                | Not recorded      |

The last column records which module ran with which provider on revision 1.5 of the shield, from the bench tests of the owner of the repository and from reports made with the [hardware report form](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/new?template=hardware_report.yml). OLED panels that stay blank after a cold start or after being plugged in again are [issue #19](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/19); [The Display Stays Blank](Troubleshooting.md#the-display-stays-blank) goes through the checks.

Common modules that no provider sets up: an ST7735 of the green or the red tab, the 128 x 128 and the 160 x 80 ST7735 modules, a 240 x 280 ST7789, a 240 x 240 ST7789 without a chip select pin, whose pins do not come in the order of J4, a 128 x 32 SSD1306 and an SH1107. A provider of your own sets one up with the call its driver has for it, as [Adding a Display](DisplayProvider.md#adding-a-display) shows; [The Picture Is Shifted, Garbled or in Wrong Colors](Troubleshooting.md#the-picture-is-shifted-garbled-or-in-wrong-colors) names the signs of a module of another variant. None of them was tried on the shield.

## SD Cards

The card in the slot of the shield is read by the SD library, 1.3.0 in the build of this repository ([Dependencies](#dependencies)). This is what that library mounts, as read in its source (`Sd2Card::init()`, `SdVolume::init()` and `SdFile::openRoot()`); no card was tried for this page:

- **Cards.** SD cards of up to 2 GB, SDHC cards of up to 32 GB and SDXC cards above that, all over SPI.
- **The volume.** FAT16 or FAT32 with sectors of 512 bytes, in the first partition of an MBR (Master Boot Record) partition table, or on a card without a partition table.
- **Not read:** exFAT, FAT12, a GUID partition map, and a volume in any partition but the first. `SDCard.getStatus()` reports such a card as `SD_CARD_STATUS_NO_FAT_VOLUME`, printed as `no FAT volume`, and the screens of the library show `Card not FAT16/32`.

What that means for a card:

- **32 GB or less.** Such a card is usually sold with FAT32, or FAT16 up to 2 GB, in an MBR partition, and works as it comes.
- **64 GB or more.** An SDXC card is sold with exFAT, and the SD Memory Card Formatter of the SD Association writes exFAT on it as well. Format it as FAT32 with a tool that does so on a large card, or use a card of 32 GB or less. On a Mac, erase the card in Disk Utility as MS-DOS (FAT) with the scheme Master Boot Record; the scheme is offered where the card itself, not its volume, is selected (View > Show All Devices). On Linux, `mkfs.vfat -F 32` formats its first partition. The format dialog of the Windows Explorer offers FAT32 only up to 32 GB.
- **A card a Mac has erased.** Check that its scheme is Master Boot Record: a card with the GUID Partition Map is not read, though its volume is MS-DOS (FAT).
- **File names** are 8.3, and a Mac leaves entries of its own on a card, see [SD Card Problems](Troubleshooting.md#sd-card-problems). After a card that could not be mounted, a good one can read as `No SD card` until the card is asked what it is: [Card Swaps](SDCard.md#card-swaps).

Which cards have run on the shield is not recorded. A [hardware report](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/new?template=hardware_report.yml) adds one, with its size and how it was formatted. An SDXC card as it is sold, the same card in FAT32 and a card with the GUID scheme are on the list of [open hardware checks](../extras/bench/README.md#cards-the-sd-library-reads).

## Model I

The library reaches the Model I through its 40-pin edge connector, which has the same signals on every revision. What differs from one machine to the next:

- **Edge pin 39.** In RetroStack's board files it carries +5V on revisions A, D and E and ground on revision G. The shield wires it to Mega pin 17, which `Model1.isPowered()` reads. On a machine with ground there, `isPowered()` is always `false`, and the first `activateTestSignal()` after each `begin()` warns that the Model I appears to be off; the bus is taken all the same. The Model1 examples wait 10 seconds for pin 17 before they take it; on such a machine ROMDumper refuses unless its `CHECK_POWER` is set to `false`. [Power and Ground](PinMapping.md#power-and-ground) and [Power Detection](Model1.md#power-detection) have the details. Measure pin 39 on your machine before anything is connected to it.
- **The TEST modification.** On an unmodified Model I, taking the bus with TEST* does not keep the state of the machine for the moment it gets the bus back. [TEST Signal Fix](TESTMod.md) explains the cause and the modification that cures it, and when it is needed.
- **Clones.** `identifyROM()` names the ROMs of the System-80, the LNW-80 and the HT-1080Z, so a sketch can tell them apart. Whether their bus works with the library has not been tried.
- **RAM.** A Model I has 4 KB or 16 KB of RAM from 0x4000, so on a 4 KB machine it ends at 0x4FFF. With an Expansion Interface it has 32 KB or 48 KB, up to 0xFFFF, the range of `isHigherMemoryAddress()` ([Memory Map Constants](Model1.md#memory-map-constants)); no example tests RAM above 0x7FFF. The [ComprehensiveRAM](../examples/Model1/RAM/ComprehensiveRAM/README.md) example tests RAM in the range 0x4000 to 0x7FFF and assumes 16 KB: on a 4 KB machine its lines for the region at 0x7000 are no verdict on the RAM. The same holds for the probe of 0x7000 in [ComprehensiveModel1](../examples/Model1/Model1/ComprehensiveModel1/README.md).
- **The lower-case modification.** `Video` writes a lower-case letter as its capital unless the sketch calls `video.setLowerCaseMod(true)`, which belongs on a machine with the modification: the library does not ask the hardware ([setLowerCaseMod()](Video.md#void-setlowercasemodbool-haslowercasemod)). On a machine without it, `true` writes codes of which the video RAM does not keep bit 6, so lower-case letters show as other characters; that is reasoned from the circuit, not seen. With the modification, 0xC0 is an empty graphics cell as 0x80 is.
- **The ROM level.** `identifyROM()` names the Level II sets of its table, and Level I as `LI v1.0`, which covers v1.0 and v1.2; a v1.1 machine is not named until the checksums of one have been read ([identifyROM()](ROM.md#const-__flashstringhelper-identifyrom-const)).
- **The Expansion Interface.** The shield connects to the 40-pin edge connector that the cable of the Expansion Interface plugs into as well. A set-up with an Expansion Interface, or with another device on the bus at the same time, has not been tried. Such a device can hold TEST*, WAIT* or INT* low; `Model1.begin()` warns of each of the three that it reads low on its pull-up.

None of this was measured for this page: it is read from the board files, the schematic of the shield and the source. Which revisions the library has run on is not recorded yet. A [hardware report](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/new?template=hardware_report.yml) adds one, and the four checksums of a ROM set that `identifyROM()` does not name, which can then join its table once they read the same after a clean and reseated edge connector ([Troubleshooting](Troubleshooting.md#the-model-i-does-not-answer-or-crashes), step 12).

## Shield Revisions

The pins the library drives are fixed in the source: the Model I bus in `src/port_config.h`, the shield's own parts at the top of `src/M1Shield.cpp` and the SD card select as `SDCardClass::SELECT_PIN` in `src/SDCard.h` (also `PIN_SD_SELECT` at the top of `src/M1Shield.cpp`). A shield fits a version of the library when its copper leads to those pins.

### What the Repository Says

- **The design files in [`Shield/`](../Shield/README.md) are revision 1.5** of the "TRS-80 Model I - Arduino Mega 2560 Shield". The board file has the text `Rev 1.5` on its front silkscreen.
- **The pins of the current source are the pins of that board.** [Pin Mapping](PinMapping.md#pin-mapping-table) was compared with the netlist of the board file, and the board connects every signal to the same Mega pin as the code.
- **The pins changed with 1.4.0.** The 1.4.0 entry of [CHANGELOG.md](../CHANGELOG.md) says "Updated M1Shield pin assignments for new hardware revision" and names the new pins. The source at the git tag `1.3.2`, the last tag before that change, has the earlier ones. From 1.4.0 to today no pin has moved; `Model1.isPowered()`, which reads pin 17, was added later.

| Library version | Pin map                                                    | Board                                              |
| --------------- | ---------------------------------------------------------- | -------------------------------------------------- |
| 1.3.2           | The earlier one, see [Checking a Board](#checking-a-board) | Not named anywhere in the repository               |
| 1.4.0 and later | The current one, see [Pin Mapping](PinMapping.md)          | Matches the revision 1.5 design files in `Shield/` |

Versions before 1.3.2 were not compared pin by pin for this page. The bus pins of `src/port_config.h` are the same at the tag `0.92-alpha` as at `1.3.2`.

### What It Does Not Say

- **Which revision the earlier pin map belongs to.** No file, changelog entry or commit message gives that board a number, and its design files are not in the repository.
- **Whether a board with another revision number has the current pin map.** The 1.4.0 entry speaks of a "new hardware revision" without a number. Only revision 1.5 has been compared with the code.
- **Which revision a board without `Rev 1.5` on it is.**

So for any board other than a revision 1.5 one, compare it with the code before you use it.

### Checking a Board

These are the pins that differ between the two maps, from the source at tag `1.3.2` and the source today. Measure with a continuity tester from the part on the shield to the header pin of the Mega, without power.

| Signal or part                | Mega pin at tag `1.3.2`                           | Mega pin from 1.4.0 |
| ----------------------------- | ------------------------------------------------- | ------------------- |
| OUT*                          | 38                                                | 14                  |
| WR*                           | 40                                                | 15                  |
| MUX                           | 49                                                | 16                  |
| Menu button                   | 10                                                | 41                  |
| Left, right, down, up buttons | 7, 6, 5, 4                                        | A8, A9, A10, A11    |
| Select button                 | None                                              | 40                  |
| Activity LED                  | 41                                                | 13                  |
| RGB LED: blue, green, red     | A9, A10, A11                                      | 10, 11, 12          |
| Display reset                 | Not used                                          | 38                  |
| Buzzer                        | None                                              | 4                   |
| SD card select                | None                                              | 49                  |
| CR1, CR2                      | 43, 42 in `port_config.h`; 2, 3 in `M1Shield.cpp` | 43, 42              |
| DETECT_5V (edge pin 39)       | None                                              | 17                  |

Unchanged between the two: the address bus, the data bus, RAS*, CAS*, RD*, IN*, TEST*, WAIT*, INT*, SYS_RES* and INT_ACK*, the joystick (39, A12, A13), display chip select and data/command (9, 8) and the two cassette audio lines (A14, A15). [Pin Mapping](PinMapping.md#m1shield-pins) has the whole current map.

> **Warning:** Do not run a library from 1.4.0 on with a board that is wired for the earlier map, or the other way round. In the earlier map Mega pins 38 and 49 are OUT* and MUX of the Model I. In the current one they are outputs of the shield itself: `M1Shield.begin(provider)` pulls pin 38 low for 50 ms and then holds it high as the display reset, and `M1Shield.begin()` makes pin 49 an output at HIGH, the deselected SD card, which the SD library then drives as its chip select.
>
> The danger does not need a Model I. In both maps a button switches its pin to ground (on revision 1.5 by its design files; presumably so on the earlier board, whose files are not in the repository). With a library from 1.4.0 on, pin 10 of an earlier board, its MENU button, is the blue LED output, held HIGH while the LED is off, and pin 4, its UP button, is the buzzer output, HIGH while it sounds. With 1.3.2, pins 41, A9, A10 and A11 of a current board, its MENU, RIGHT, DOWN and UP buttons, are LED outputs held HIGH while the LEDs are off, and pin 40, SELECT, carries WR* while the bus is held. A press of such a button shorts a driven output to ground.

When you ask for help, say which revision your board is, or that you do not know: see [Asking for Help](Troubleshooting.md#asking-for-help).
