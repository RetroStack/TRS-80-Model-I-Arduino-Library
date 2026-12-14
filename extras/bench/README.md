# Open Hardware Checks

What only a Model I on the bench can settle. Nothing in CI runs on a Model I, on a shield or on a panel, and the [native tests](../test/README.md) reach only the logic that needs no hardware. Every entry below is a statement of the code or of the documentation that was reasoned out, counted from the compiled code or tuned on the host, and that nobody has measured yet.

## Before Any Check

Make sure that the sketch is built from this repository. The Arduino IDE builds the copy of the library that sits in the `libraries` folder of the sketchbook. An older installed copy there shadows the repository: the sketch then runs the old code, and the check says nothing about this one.

1. Replace the installed copy with this repository, or link that folder to it.
2. Compile with verbose output and read the line `Using library TRS-80 Model1 at version ... in folder: ...`. The folder has to be this repository, and the version the one in `library.properties`.

With `arduino-cli`, `--library <folder>` names the copy to build, as [CONTRIBUTING.md](../../CONTRIBUTING.md#compiling-sketches) shows. [Troubleshooting](../../docs/Troubleshooting.md#the-sketch-builds-another-copy-of-the-library) has a way for the sketch itself to check the version.

Read the [safety warnings](../../docs/PinMapping.md#safety-warnings) and [TEST Signal Modification](../../docs/TESTMod.md) before you connect anything.

Keep to the [Power Order](../../docs/PinMapping.md#power-order): the Model I is on whenever a sketch takes its bus. A check that takes the bus while the Model I is off says so in its set-up, and why; no other check does.

## How to Read an Entry

- **Commit** - in the sections Checks Owed by a release only: the subject of the commit that made the statement, so that a change which fails its check can be found with `git log --grep` and reverted.
- **Set-up** - what to connect and what to run.
- **Expected** - the reading that confirms what the code or the documentation says. Any other reading is a finding: open an issue, or follow [SECURITY.md](../../SECURITY.md) when it can damage hardware.
- **Source** - the code or the page the check is about, and why the statement is not yet certain.
- **Result** - empty until the check is done. Fill in the reading, the date and the hardware: the board revision of the Model I, with or without the TEST modification, the shield revision and the panel. Without a pull request, send them with the [hardware report form](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/new?template=hardware_report.yml), which has a field for a bench check.

Edge pins are the contacts of the Model I's edge connector, as in [Pin Mapping](../../docs/PinMapping.md#pin-mapping-table).

## Bus and Control Lines

### Every edge contact reaches its Mega pin

- **Set-up:** Both machines without power. A continuity tester from each of the 40 contacts of the edge connector, through the cable and J1, to the Mega pin that the tables in [Pin Mapping](../../docs/PinMapping.md#pin-mapping-table) name.
- **Expected:** Each contact reaches the pin of its table row and no other signal. Contacts 8, 29 and 37 are joined to the ground of the Model I.
- **Source:** `docs/PinMapping.md`. The edge numbering was taken from board files of the Model I that are not in this repository, and nothing on that page was measured.
- **Result:**

### TEST*, WAIT* and INT* after `Model1.end()`

- **Set-up:** A running Model I. A sketch that calls `Model1.begin()`, takes the bus and releases it once, and then calls `Model1.end()`. A voltmeter or a scope on edge pins 23 (TEST*), 33 (WAIT*) and 21 (INT*).
- **Expected:** The three lines stay HIGH after `end()`, held by the pull-ups of the Model I, and the Model I runs on.
- **Source:** `Model1Class::_releaseExternalControlSignals()` in `src/Model1.cpp`. It leaves the three pins as inputs without pull-up, so the level is the Model I's to hold.
- **Result:**

### DETECT_5V and `Model1.isPowered()`

- **Set-up:** The shield on a Model I. A sketch that prints `Model1.isPowered()` before `Model1.begin()` and after it. Run it with the Model I switched on and with it switched off, on a board revision with +5V on edge pin 39 and on one with ground there.
- **Expected:** With +5V on pin 39: `true` while the Model I is on and `false` while it is off, before `begin()` and after it. With ground on pin 39: always `false`. A `true` after `begin()` for a Model I that is off means that the pull-ups `begin()` switches on lift its supply, and that the warning of `activateTestSignal()` about a Model I that is off cannot be relied on.
- **Source:** `Model1Class::isPowered()` and `Model1Class::activateTestSignal()` in `src/Model1.cpp`, and the table under [Power Detection](../../docs/Model1.md#power-detection). The levels follow from the schematic of the shield.
- **Result:**

### `triggerInterrupt()` on a running Model I

- **Set-up:** A Model I that runs a program with interrupts enabled. The interrupt part of `examples/Model1/Model1/ComprehensiveModel1`. A logic analyzer on INT*, INT_ACK*, WR* and D0 to D7.
- **Expected:** The requests that are made with TEST* released are reported as acknowledged. INT_ACK* goes low once for each request, the byte is on the data bus while INT_ACK* is low, and the Arduino has let go of the data bus before the CPU writes the return address to the stack. Note what the program on the Model I does after an acknowledged RST 10H to RST 38H.
- **Source:** `Model1Class::triggerInterrupt()` in `src/Model1.cpp`. No acknowledge has been seen yet. One poll takes about 0.69 us and an acknowledge lasts about 0.85 us, and the byte is on the data bus from 0.5 us to at most 1.44 us after the start of the poll that saw the acknowledge: see [`triggerInterrupt()` lets go of the data bus before the stack write](#triggerinterrupt-lets-go-of-the-data-bus-before-the-stack-write).
- **Result:**

### `readIO()` reads settled data

- **Set-up:** With the bus taken, `Model1.readIO(0xFF)`, the cassette port, some thousand times in a row, every result compared with the first. A scope on IN* and on one data line.
- **Expected:** Every read returns the same value, and the data line is valid before the Arduino samples it.
- **Source:** `Model1Class::readIO()` in `src/Model1.cpp`. It samples the data bus 1.25 us after CAS* went low (`asmWait(1)`), as long as a write holds its strobes: see [`readIO()` samples 1.25 us after its strobes](#readio-samples-125-us-after-its-strobes).
- **Result:**

### Bus cycles with the 16-bit `asmWait()`

- **Set-up:** A scope on RAS*, CAS*, RD* and WR* during `Model1.readMemory()` and `Model1.writeMemory()`, and on TEST* and one address line during `Model1.activateTestSignal()`. Then `examples/Model1/RAM/SimpleRAM` and `examples/Model1/ROM/SimpleROM`.
- **Expected:** CAS* is low for the 1.75 us of `asmWait(3)` in a read and for the 1.25 us of `asmWait(1)` in a write, each plus the port writes around it. The address line is driven 5 us after TEST* went low (`asmWait(16)`). Both examples read what the Model I holds.
- **Source:** `asmWait()` in `src/utils.cpp`. Its cycle count, 4 x wait + 16, is read from the compiled code and was not measured on a pin.
- **Result:**

### No glitch on the bus at `begin()` and `end()`

- **Set-up:** A running Model I. A scope on address and data lines while a sketch calls `Model1.begin()` and `Model1.end()` again and again, without taking the bus.
- **Expected:** The Arduino drives no address or data line at any moment, and the Model I runs on.
- **Source:** `BusBase::_release()` in `src/BusBase.h`, which writes the direction register of the port at every `begin()` and `end()`.
- **Result:**

### Bus cycle length from sketch to sketch

- **Set-up:** A scope on RAS* for memory cycles and on IN* and OUT* for I/O cycles, in `ComprehensiveModel1`, `ComprehensiveCassette` and `ComprehensiveVideo`. Measure from one strobe to the next in a run of cycles.
- **Expected:** The same strobe widths and the same time from one strobe to the next in the three sketches. From the start of a cycle to its first strobe the sketches differ by a processor cycle or two at the most, 125 ns.
- **Source:** `Model1Class::_driveAddress()` and `Model1Class::_driveData()` in `src/Model1.cpp`, which are always expanded into the cycle. The code around them is laid out by the compiler for each sketch: counted in the compiled code, a memory read takes 9 to 10 processor cycles to its first strobe, or up to 14 where a loop computes the address in the cycle, an I/O read 10 to 11 and a write 27 to 29.
- **Result:**

### ROM checksums of a Level I machine and of the diagnostic ROM

- **Set-up:** `examples/Model1/ROM/SimpleROM` on a Model I with Level I BASIC, on Level I machines of each version, v1.0, v1.1 and v1.2, where they can be found, and on one with the ADB diagnostic ROM.
- **Expected:** v1.0 and v1.2 are named `LI v1.0`, with 0xF6CE for ROM A; the diagnostic ROM is named. A v1.1 machine is not named yet: note its checksum of ROM A, from which "LI v1.1" is keyed. Note the four checksums of each machine, above all the one of 0x1000 to 0x1FFF, where these machines have no ROM.
- **Source:** `ROM_SIGNATURES` and `findROMName()` in `src/ROMSignatures.h`. An entry with 0 for ROM B is found by ROM A alone. "LI v1.0" is keyed from a Level I image of 4 KB whose version is not labelled: its two 2 KB halves sum to 0x5D0C and 0x99C2, the values the list behind the table gives for v1.2, so the entry covers v1.2 as well and the table has no entry for v1.2 of its own. "LI v1.1" still names the values of its two chips, 0x5A51 and 0x9F9A, which no machine reads; 0xF9EB, their sum, is the likely ROM A of v1.1, and the entry waits for this reading.
- **Result:**

## Timers and Refresh

### PWM after `Model1.end()`

- **Set-up:** A sketch that calls `Model1.begin(1)`, takes and releases the bus, calls `Model1.end()` and then `analogWrite()` with a value between 1 and 254 on pins 11 and 12. The same with `Model1.begin(2)` and pin 10. A scope on the pin, or the RGB LED of the shield.
- **Expected:** PWM with the duty that was asked for, at the 490 Hz of the Arduino core: the LED dims smoothly.
- **Source:** `Model1Class::_releaseMemoryRefreshTimer()` in `src/Model1.cpp`, which writes the timer registers back to the set-up of the core.
- **Result:**

### Speed of the sketch under refresh, and how long RAM lasts without it

- **Set-up:** A sketch with `Model1.begin(2)` and its interrupt function that times a fixed loop with `micros()`, once before `Model1.activateTestSignal()` and once while TEST* is held. Then, with `Model1.begin()` and no refresh: write a pattern to RAM, hold TEST* for a time that grows from run to run, and read the pattern back.
- **Expected:** The loop takes about five times as long while refresh runs. For the RAM there is no figure yet: note the longest time after which the pattern still reads back.
- **Source:** `CTC_TRIGGER` and `Model1Class::nextUpdate()` in `src/Model1.cpp`. The slowdown is estimated from the load of the interrupt. [DRAM Refresh While the TEST Signal Is Active](../../docs/Model1.md#dram-refresh-while-the-test-signal-is-active) says that the retention time was not measured.
- **Result:**

### The RGB LED under `begin(2)` while TEST* is held

- **Set-up:** `Model1.begin(2)` with its interrupt function, TEST* held. Change the color and the intensity of the LED again and again with `M1Shield.setLEDColor()`. A scope on RAS*, edge pin 1. Then the RAM examples.
- **Expected:** The period of RAS* stays at about 5.6 us (`OCR2A` at 89). Blue switches on and off, red and green still dim smoothly, and the RAM examples pass.
- **Source:** `M1ShieldClass::setLEDColor()` in `src/M1Shield.cpp` and `Model1Class::activateMemoryRefresh()` in `src/Model1.cpp`. Seen in a simulation only.
- **Result:**

### `begin(1)` or `begin(2)` without the interrupt function

- **Set-up:** A sketch with `Model1.begin(2)` and no `ISR(TIMER2_COMPA_vect)` that prints a line at the start of `setup()` and then calls `Model1.activateTestSignal()`. The serial monitor, and a scope on TEST*.
- **Expected:** `begin(2)` logs `Model1: begin(): timer 2 has no ISR(TIMER2_COMPA_vect); define one that calls Model1.nextUpdate(); memory refresh is disabled`, and `activateTestSignal()` takes the bus without a hang: see [A refresh timer without its interrupt function](#a-refresh-timer-without-its-interrupt-function).
- **Source:** `Model1Class::begin()` in `src/Model1.cpp`, which looks the function up in the vector table, and [Initialization](../../docs/Model1.md#initialization). Without that check the sketch would hang with TEST* active, by the start-up code of the Arduino core.
- **Result:**

## Cassette

### Pitch of a tone

- **Set-up:** `Cassette::play()` with 440 Hz and with 1000 Hz for a few seconds each, after `Model1.begin()` without a refresh timer, and with a frequency below 31 Hz. A frequency counter or a tuner on the cassette output of the Model I.
- **Expected:** A tone a little lower than asked, by a few cents at the most. Note by how much. The tone below 31 Hz has the period that was asked for.
- **Source:** `Cassette::play()` in `src/Cassette.cpp`. Half a period is the delay plus the port write that ends it, and below 31 Hz it is timed against `micros()`.
- **Result:**

## Video

### Scroll after the last cell, wrap, and the first `writeRaw()` in the 32-character layout

- **Set-up:** A sketch that prints into the last cell of the viewport and then one character more, once with auto-scroll on and once with it off, and one that calls `writeRaw()` as the first output after `set32CharacterLayout(true)`.
- **Expected:** The last cell is filled and the viewport stays as it is. With auto-scroll on, it scrolls when the next character arrives. With auto-scroll off, that character goes into the first cell of the top row. The block of `writeRaw()` appears from the column that was asked for.
- **Source:** `Video::_settlePendingScroll()`, `Video::_print()`, `Video::scroll()` and `Video::writeRaw()` in `src/Video.cpp`.
- **Result:**

### The 32-character mode shows the even cells

- **Set-up:** `examples/Model1/Video/ComprehensiveVideo`, the part that switches to the 32-character mode.
- **Expected:** The Model I shows the 32 characters of the row in full, at double width, with none missing.
- **Source:** `Video::set32CharacterLayout()` in `src/Video.cpp`. That the Model I shows the cells at even addresses is how the machine is described; it was not checked.
- **Result:**

## SD Card

### Memory and ROM dumps on a real card

- **Set-up:** `Model1.dumpMemoryToSD()` and the ROM dumps to a card: a dump to a new file, a second dump to the same file name, and a dump after the card was taken out and another one put in.
- **Expected:** Each file has the length that was asked for and the content of the memory. The second dump replaces the file and does not append to it. The dump after the swap lands on the new card.
- **Source:** `Model1Class::dumpMemoryToSD()` in `src/Model1.cpp`. Mounting the card again and replacing the file were checked against a stand-in for the card only.
- **Result:**

### Card status and the wait for an empty slot

- **Set-up:** A sketch that times `M1Shield.getSDCardStatus()` with `millis()`: with an empty slot, with a card formatted as exFAT and with a good FAT card. Then the same call after a mount that failed.
- **Expected:** No card, no FAT volume and card mounted, in that order. The call takes about 2 s with an empty slot, and a failed mount followed by the call about 4 s.
- **Source:** `SDCardClass::getStatus()` in `src/SDCard.cpp`. The 2 s are the timeout of the SD library and were not timed on a board.
- **Result:**

## Shield Input

### Buttons: debounce and repeat

- **Set-up:** `examples/M1Shield/ComprehensiveM1Shield` with the serial monitor open for single presses, and `examples/UI/MenuScreen/ComprehensiveMenu` for held ones. In the first, tap a button fast and press it once. In the second, hold LEFT or RIGHT on a menu item, and hold a button while an `alert()` or a `confirm()` closes.
- **Expected:** A tap, also one of about 60 ms, gives one `INPUT: ... pressed` line and one more in `Button Presses` on the statistics page, and letting go gives none: one press is never reported twice. A tap that falls wholly into the pass in which the sketch writes its page, once a second, is lost by the sketch and says nothing about the debounce. A held LEFT or RIGHT activates the item again after 400 ms and then every 120 ms, at a rate that can be followed. A button that is held through a dialog does nothing on the screen behind it until it is let go.
- **Source:** `DEBOUNCE_PRESS_TIME`, `DEBOUNCE_RELEASE_TIME`, `REPEAT_DELAY` and `REPEAT_RATE` in `src/InputKernel.cpp`. The first sketch reaches the debounce through `was...Pressed()`, about every 10 ms; the second reaches the debounce and the repeat through `M1Shield.loop()`. `examples/M1Shield/SimpleM1Shield` shows neither: it samples the level of the pins about every 10 ms. The values were tuned on the host; the 40 ms after a release were not measured on a switch.
- **Result:**

### Joystick near its thresholds

- **Set-up:** A sketch that prints `M1Shield.getJoystickX()` and `M1Shield.getJoystickY()` in a loop, for the readings, and `examples/M1Shield/SimpleM1Shield` for the directions it reports. Leave the stick at rest, then move it slowly through the readings 100 and 155.
- **Expected:** At rest both readings stay well between 100 and 155. Note how far they wander, and whether SimpleM1Shield, which reads `getJoystickDirection()`, reports a direction more than once while the stick crosses a threshold slowly.
- **Source:** `JOYSTICK_CENTER_MIN`, `JOYSTICK_CENTER_MAX` and `inputJoystickDirection()` in `src/InputKernel.cpp`. `getJoystickDirection()` applies the thresholds afresh on every call, without the hysteresis that `M1Shield.loop()` and `wasJoystickMoved()` add with `JOYSTICK_HELD_MIN` and `JOYSTICK_HELD_MAX`, 110 and 145; that hysteresis is checked under [The joystick at the edge of the center and as it springs back](#the-joystick-at-the-edge-of-the-center-and-as-it-springs-back).
- **Result:**

### A shield without a joystick

- **Set-up:** A shield with no joystick fitted, and a sketch that calls `M1Shield.activateJoystick()`: `SimpleMenu`, `SimpleScreen`, `SimpleButtonScreen`, `SimpleTextFileViewer`, `ComprehensiveConsole` or `ComprehensiveScreen`.
- **Expected:** No input without a button being pressed. Note what the two axis pins read.
- **Source:** `M1ShieldClass::activateJoystick()` in `src/M1Shield.cpp`. The axis pins are inputs without pull-up, and nothing drives them on such a shield.
- **Result:**

### SELECT in the input demo

- **Set-up:** `examples/UI/Screen/ComprehensiveScreen`, the input demo. Press SELECT once, and then twice within a second.
- **Expected:** The first press lights SELECT. A second press while it is lit, which is for about 1 s, goes back to the list of demos.
- **Source:** `InputDemoScreen::actionTaken()` in `examples/UI/Screen/ComprehensiveScreen/InputDemoScreen.cpp`. Compiled only.
- **Result:**

## Display

### `begin(provider)` without a panel

- **Set-up:** `M1Shield.begin(provider)` with nothing on the display header, once for each color TFT provider, with the result printed. Then the same with nothing on J4 for `Display_SSD1306` and `Display_SH1106 displayProvider(true);` on SPI, and with nothing on J5 for `Display_SSD1306 displayProvider(false);` and `Display_SH1106` on I2C, a `SerialLogger` given to `M1Shield.setLogger()` first.
- **Expected:** `true` for every color TFT provider and for both monochrome providers on SPI. `false` for both on I2C, each with `M1Shield: begin(): display '...' not added; cannot create the panel; library <version>` in the log (before 2.5.0 without the version). The SSD1306 on I2C has an entry of its own as well, [An SSD1306 on I2C that does not answer](#an-ssd1306-on-i2c-that-does-not-answer).
- **Source:** [begin(DisplayProvider &provider)](../../docs/M1Shield.md#bool-begindisplayprovider-provider) and the notes of [DisplayProvider](../../docs/DisplayProvider.md#notes), which say that these drivers cannot notice a missing panel, except the two monochrome ones on I2C. On I2C the `begin()` of the SH1106 driver returns `false` when its first command list is not acknowledged (`Adafruit_GrayOLED::oled_commandList()` through `Adafruit_I2CDevice::write()`), and `Display_SSD1306::create()` asks the address itself; `Adafruit_SSD1306::begin()` and the SPI path of both drivers check nothing. Read from the sources of Adafruit SH110X 2.1.14, Adafruit GFX Library 1.12.5, Adafruit BusIO 1.17.4 and Adafruit SSD1306 2.5.16; in SH110X 2.1.15, the version `library.properties` requires, `begin()` returns `false` as well when `Adafruit_GrayOLED::_init()` fails, where 2.1.14 went on. Not confirmed for each driver.
- **Result:**

### Footers and status rows of the two file viewers

- **Set-up:** `TextFileViewer` and `BinaryFileViewer` on a large panel and on a small one, in every state: loading, an error, a retry, an empty file, the last page, a page scrolled sideways.
- **Expected:** In each state the footer shows the hints for the buttons that act in it, and the status row shows the page and the position, with nothing left over from the state before.
- **Source:** `TextFileViewer::_showPage()` in `src/TextFileViewer.cpp` and `BinaryFileViewer::_displayBinaryContent()` in `src/BinaryFileViewer.cpp`. The combined states were not seen on a panel.
- **Result:**

### Header of the file browser across folders

- **Set-up:** A card with two folders that hold the same number of entries. In a `FileBrowser`, enter one, leave it, enter the other and enter the first again.
- **Expected:** After every move the header shows the path of the folder that is listed and the position in it.
- **Source:** `ContentScreen::_refreshContent()` in `src/ContentScreen.cpp` and `FileBrowser::_showDirectory()` in `src/FileBrowser.cpp`. Checked on the host only, with a display that records calls.
- **Result:**

### Row selected when the file browser opens on a file

- **Set-up:** `examples/UI/FileBrowser/ComprehensiveFileBrowser`, the entry that opens a folder with a file selected, on a 320x240 TFT.
- **Expected:** The file is the selected row, and the listing is drawn once: no frame shows another row selected first.
- **Source:** `FileBrowser::_showDirectory()` and `FileBrowser::_updateMenuItems()` in `src/FileBrowser.cpp`, and `MenuScreen::_setMenuItems()` in `src/MenuScreen.cpp`, which draws the menu once with the row selected. The host test "a file browser that draws a listing once" counts the draws; nothing was looked at on a panel.
- **Result:**

### Page prompt of the console

- **Set-up:** A `ConsoleScreen` in a paging mode that waits, on panels 480, 320, 240 and 128 pixels wide: with the count running, paused, with a timeout of 0, and with a notification on the screen at the moment the page fills.
- **Expected:** The prompt fits the band on every panel and counts down once a second. Under a notification the prompt is not drawn, and it follows with the count of that moment when the notification has gone.
- **Source:** `ConsoleScreen::_pollPaging()` and `ConsoleScreen::_drawPagingMessage()` in `src/ConsoleScreen.cpp`. Not seen on a panel.
- **Result:**

### Time of a line on the console

- **Set-up:** A sketch that times `println(F("..."))` with a text of 30 characters on a `ConsoleScreen` with `micros()`, on an SSD1306 on I2C and on an ST7789.
- **Expected:** No figure yet: note the time for each panel.
- **Source:** `ConsoleScreen::write()` in `src/ConsoleScreen.cpp`.
- **Result:**

### First frame of the hex viewer on an OLED

- **Set-up:** Open a `BinaryFileViewer` on an SSD1306 or an SH1106, with its bus named in the constructor: `Display_SSD1306 displayProvider(false);` for an SSD1306 on J5 (I2C), `Display_SH1106 displayProvider;` for an SH1106 on J5; without `false` an SSD1306 is on SPI (J4).
- **Expected:** "Loading..." shows in the middle of the content area before the first page, and no frame without content. [The hex viewer's first frame](#the-hex-viewers-first-frame) has the whole check, on a TFT as well.
- **Source:** `BinaryFileViewer::_drawContent()` in `src/BinaryFileViewer.cpp`, which draws "Loading..." until the first page is read.
- **Result:**

### The serial mirror and input

- **Set-up:** `examples/UI/RenderTargets/ComprehensiveRenderTargets` with the serial monitor at 115200 baud and its timestamps on. Its mirror prints a new frame at most once every 5 seconds. Press DOWN once: the selection moves, and the mirror prints that frame within 5 seconds. While it prints, tap DOWN, short. Then press DOWN again, and before its frame prints, hold DOWN until the print has ended. Repeat the tap with taps of different lengths.
- **Expected:** A frame takes about 0.7 s to print, by the timestamps of its first and last line. The press while nothing prints moves the selection at once. A tap that begins and ends during a print is not seen: the buttons are not read meanwhile, as the READMEs of both RenderTargets sketches say. A button held through a print moves the selection once the print has ended. Note how long a tap has to be to be seen.
- **Source:** `MirrorTarget::flush()` in `examples/UI/RenderTargets/ComprehensiveRenderTargets/MirrorTarget.cpp`, which prints the whole canvas in one call from `loop()`, between two calls of `M1Shield.loop()`.
- **Result:**

### Position bar of the enhanced text viewer

- **Set-up:** `examples/UI/TextFileViewer/ComprehensiveTextFileViewer`, the entry for `debug.log`, on a panel whose content area is at least 300 pixels wide, with a log that grows while auto-paging is on.
- **Expected:** The marker of the bar is at the left end on the first page and at the right end on the last, and follows as the file grows.
- **Source:** `EnhancedTextFileViewer::_drawStatusInfo()` in `examples/UI/TextFileViewer/ComprehensiveTextFileViewer/EnhancedTextFileViewer.cpp`. Never seen on a panel.
- **Result:**

## Memory

### Free memory of an empty sketch

- **Set-up:** A sketch that does nothing but print `freeMemory()` from `utils.h` in `setup()`.
- **Expected:** About 7990: the 8192 bytes of SRAM less the 192 bytes of static data that such a sketch takes, as arduino-cli 1.4.1 with Arduino AVR Boards 1.8.7 reports it ("Global variables use 192 bytes"), and less the few bytes of stack below `setup()`. The compiled code leaves 6 bytes of stack there, which makes 7994.
- **Source:** `freeMemory()` in `src/utils.cpp`.
- **Result:**

### Stack of the deepest logging path

- **Set-up:** Fill the free SRAM with a known byte at the start of `setup()`. Log one `F()` line through a `CompositeLogger` into a `LoggerScreen` and a `SerialLogger`, on an ST7789. Then count how many of the bytes were overwritten.
- **Expected:** About 670 bytes of stack.
- **Source:** The notes of [ILogger](../../docs/ILogger.md#notes) and [CompositeLogger](../../docs/CompositeLogger.md#notes). The figure was added up from the stack frames in the compiled code and was not measured on a board.
- **Result:**

## Checks Owed by 2.2.0 Changes

A change of 2.2.0 that alters what the Arduino does on the bus, or that states something no measurement backs, adds its check here. Each entry names the subject of its commit, so that a change which fails its check can be found with `git log --grep` and reverted.

### What flows while one of the two machines is off

- **Commit:** `docs: one safe power order for the Model I and the Mega`
- **Set-up:** Two measurements. First, the shield on a Mega without any supply (no USB cable and nothing in the barrel jack) and no panel on J4, its ground joined to the ground of the Model I at J1. A 1 kOhm resistor from edge pin 39 of a running Model I with +5V there to J1 pin 40, or in place of the Model I a 5 V bench supply with its current limit at 10 mA. A voltmeter across the resistor and one on the 5V pin of the Mega; with a bench supply, read its current display. This is the state the power order forbids, and the current limit is what keeps it safe to measure: never run it without the resistor or the limit, because the whole unpowered Mega and shield then draw their supply through the input of pin 17 ([Power and Ground](../../docs/PinMapping.md#power-and-ground)), which can destroy that input. Keep it to the seconds a reading takes. Second, the Arduino on with a sketch that has called `Model1.begin()`, and the Model I off. A meter in series with Mega pins 48, 47 and 46 (INT*, TEST*, WAIT*), one after the other, and a voltmeter on the 5 V supply of the Model I.
- **Expected:** First: a few mA through the resistor (the voltage across it in volts is the current in mA), or the bench supply at its limit, and a 5V net of the Mega that rises clearly above 0 V: the path the power order guards against, with the current held down by the resistor or the limit. Second: a small current out of each of the three pins, and a supply of the Model I that stays far below 5 V. Note all values.
- **Source:** [Power Order](../../docs/PinMapping.md#power-order). The net `DETECT_5V` in `Shield/TRS80_Model_I_Arduino_Mega_Shield.kicad_pcb` has no resistor, and `Model1Class::_initExternalControlSignals()` in `src/Model1.cpp` switches the pull-ups of the three lines on. The order is reasoned from these two; nothing was measured.
- **Result:**

### `SDCardLogger::begin()` on a card that is mounted at the second attempt

- **Commit:** `fix: SDCardLogger::begin() goes on when the card is mounted`
- **Set-up:** `examples/Logger/SDCardLogger` with the serial monitor open and the card in the slot before the board gets power. Power the board up from cold several times with each card at hand, an SD card of 2 GB or less and an SDHC card among them. Add a line that prints how long `sdLogger.begin()` takes, measured with `millis()`.
- **Expected:** `SD log ready: lines go to DEMO.LOG.` on every start, and the lines of the run in the file. The line `SDCardLogger: begin(): cannot mount the SD card (card mounted)` never appears. Note whether a card needs the second mount, which shows as a `begin()` that takes clearly longer than on the other starts, and how long it takes then.
- **Source:** `SDCardLogger::begin()` in `src/SDCardLogger.cpp` and `SDCardClass::getStatus()` in `src/SDCard.cpp`. A mount that fails and then works was produced with a stand-in for the card only. Whether a real card behaves so, for instance one that is not ready at the first attempt after power-up, is not known.
- **Result:**

### `Serial` without `Serial.begin()`, and what `SDCardLogger` does then

- **Commit:** `fix: SDCardLogger writes its failure report only while Serial transmits`
- **Set-up:** A Mega with an empty SD slot, or without the shield, and three sketches. Each switches the LED on pin 13 on with `pinMode()` and `digitalWrite()` as the last statement of `setup()`. The first never calls `Serial.begin()` and prints 80 characters with `Serial.print()` before that statement. The second never calls it either: it creates an `SDCardLogger` and calls its `begin()` there. The third is the second with `Serial.begin(115200)` as its first statement and the serial monitor open.
- **Expected:** First sketch: the LED stays off, because the print never returns. Any other reading means that the core does not stop there: the change then guards against nothing, and only keeps the line from a sketch that starts `Serial` after the logger. Second sketch: the LED comes on after the about four seconds `begin()` takes for an empty slot. Third sketch: the same, and the monitor shows `[ERR ] SDCardLogger: begin(): cannot mount the SD card (no card)`.
- **Source:** `serialTransmits()` and `SDCardLogger::_reportFailure()` in `src/SDCardLogger.cpp`, and the notes on a port that was not started in [SDCardLogger](../../docs/SDCardLogger.md#initialization) and [Troubleshooting](../../docs/Troubleshooting.md#nothing-on-the-serial-monitor). That a write to a full buffer does not return while the transmitter is off is read from `HardwareSerial::write()` of the AVR core 1.8.7 and from the data sheet of the ATmega2560. It was not seen on a board.
- **Result:**

### `identifyROM()` where the table leaves ROM B open

- **Commit:** `fix: identifyROM() takes a table ROM B of 0 as any`
- **Set-up:** `examples/Model1/ROM/SimpleROM` on a Model I with Level I BASIC v1.0, on one with the ADB diagnostic ROM in the place of ROM A, and on a Level II machine.
- **Expected:** `LI v1.0` and `ADB Diagnostic ROM`, whatever the checksum of 0x1000 to 0x1FFF is, and no warning `no known ROM set has the checksums`. The Level II machine is named as before. Note the four checksums of each. A Level I v1.2 machine is named `LI v1.0` as well, and a v1.1 machine is not named until its entry is keyed from a reading.
- **Source:** `findROMName()` in `src/ROMSignatures.h`, which takes a ROM B of 0 in the table as any checksum, as it does for ROM C and D. The rule is tested on the host against the values of the table. Whether ROM A of these machines reads the 0xF6CE and 0xAE31 of the table was not seen on a machine: see [ROM checksums of a Level I machine and of the diagnostic ROM](#rom-checksums-of-a-level-i-machine-and-of-the-diagnostic-rom).
- **Result:**

### Presses counted and inputs shown by the M1Shield sketches

- **Commit:** `fix(examples): M1Shield demos count debounced presses and show inputs`
- **Set-up:** `examples/M1Shield/ComprehensiveM1Shield` and `examples/M1Shield/SimpleM1Shield` with the serial monitor open, each on a TFT and on an OLED. In the first sketch press every button ten times, slowly and then as fast as you can, hold one for some seconds, and let one go slowly. In the second press every button, press the stick and move it.
- **Expected:** First sketch: the statistics page is on the display when `setup()` has finished. Each press gives one `INPUT: ... pressed` line and letting go gives none, `Button Presses` on the page equals the presses made, and the page follows within about a second while it is up. Two presses of one button are never less than 40 ms apart. Note whether a fast tap is lost in the pass that writes the page, and how long that pass takes: time `drawCurrentMode()` with `millis()` for each page. Second sketch: the status line shows the text of the last Serial line at once, in full and with nothing left of the line before, also for `Joy Button: RELEASED` on a panel 128 pixels wide.
- **Source:** `analyzeInputs()`, `updateAdvancedDisplay()` and `beginModeLine()` in `examples/M1Shield/ComprehensiveM1Shield/ComprehensiveM1Shield.ino`, and `reportInput()` and `drawStatus()` in `examples/M1Shield/SimpleM1Shield/SimpleM1Shield.ino`. Compiled only. The debounce is `inputButtonStep()` in `src/InputKernel.cpp`, which the native tests cover with made-up contacts; it was not seen on a switch. The time the lines of a page take is estimated at up to 0.1 s on a TFT 320 pixels wide and was not measured.
- **Result:**

### `deactivateTestSignal()` leaves no bus pin driven

- **Commit:** `fix: deactivateTestSignal() releases the bus pins whatever TEST* reads`
- **Set-up:** Two parts. First, the shield without a Model I on its edge connector: a sketch that never calls `Model1.begin()`, makes both buses outputs with `Model1LowLevel::configWriteAddressBus(0xFFFF)` and `Model1LowLevel::configWriteDataBus(0xFF)`, calls `Model1.deactivateTestSignal()` and prints `Model1LowLevel::getStateConfigData()` before and after the call. Second, a running Model I: a sketch that takes the bus, makes the data bus an output with `Model1LowLevel::configWriteDataBus(0xFF)` and calls `Model1.deactivateTestSignal()`, a thousand times in a row. A scope on TEST*, on one address line and on one data line.
- **Expected:** First part: after the call every pin of both buses reads as an input. Second part: the data line and the address line are let go before TEST* rises, each time, and the Model I runs on.
- **Source:** `Model1Class::deactivateTestSignal()` and `Model1Class::activateTestSignal()` in `src/Model1.cpp`. Both write the direction registers of the bus ports themselves before they go by the flags of the bus objects: three more port writes before TEST* is released, and one more after the bus is taken. The first part has no Model I because a bus that is driven while the Model I owns it is what must not happen.
- **Result:**

### `activateTestSignal()` while WAIT* is held

- **Commit:** `fix: activateTestSignal() refuses while this board holds WAIT*`
- **Set-up:** A running Model I with the TEST modification, and a sketch with a logger. First part: `Model1.activateWaitSignal()`, then `Model1.activateTestSignal()`, then print `Model1.isMutable()`; after that `Model1.deactivateWaitSignal()` and `Model1.activateTestSignal()` again. Second part, for the reason behind the refusal: with WAIT* held by `Model1.activateWaitSignal()`, pull TEST* low with `Model1LowLevel::writeTEST(LOW)` and `Model1LowLevel::configWriteTEST(OUTPUT)`, which make no bus pin an output, hold it for a second and release both lines. A scope on TEST*, WAIT*, one address line and BUSACK, pin 23 of the Z80.
- **Expected:** First part: the first `activateTestSignal()` logs `Model1: activateTestSignal(): WAIT* is active and the CPU cannot give up the bus; call deactivateWaitSignal() first`, TEST* stays high, `isMutable()` is `false` and the Arduino drives no address line; the second one takes the bus. Second part: BUSACK stays high for as long as WAIT* is low, and the Model I goes on driving the address line. A BUSACK that goes low there means that the reason does not hold and the refusal is not needed.
- **Source:** `Model1Class::activateTestSignal()` in `src/Model1.cpp`, and [The WAIT Signal Has to Be Released First](../../docs/TESTMod.md#the-wait-signal-has-to-be-released-first). That a waiting CPU does not grant the bus is read from the timing diagrams of the Z80; it was not seen on a Model I.
- **Result:**

### An SH1106 at another I2C address

- **Commit:** `feat: Display_SH1106 takes an I2C address`
- **Set-up:** An SH1106 panel of 128 x 64 on I2C, on J5 of the shield (SCL 21, SDA 20; the lines carry 5 V, see [Shield Headers](../../docs/PinMapping.md#shield-headers)). `examples/UI/Screen/SimpleScreen` with its SH1106 lines in place of the ST7789 ones. First the panel at its address 0x3C and the sketch with `Display_SH1106 displayProvider;`, then the panel strapped to 0x3D and the sketch with `Display_SH1106 displayProvider(false, 0x3D);`. With a second SH1106 at hand, one panel at each address: the second in a `DisplayRenderTarget` added with `M1Shield.addDisplay(target, -1, -1)`.
- **Expected:** The screen appears on the panel in both runs, as it did at 0x3C before this change, and `begin()` returns `true`. With the address of the sketch and the strap not matching, `begin()` returns `false`. With two panels, both show the screen.
- **Source:** `Display_SH1106::create()` in `src/Display_SH1106.h`, which sends the display-off command and the driver's `begin()` to the address given. Compiled only; no SH1106 at 0x3D was at hand.
- **Result:**

### `triggerInterrupt()` lets go of the data bus before the stack write

- **Commit:** `fix: triggerInterrupt() answers with interrupts off, frees D0-D7 in time`
- **Set-up:** A Model I that runs Level II BASIC with interrupts enabled. The interrupt part of `examples/Model1/Model1/ComprehensiveModel1`, which releases TEST* and requests six interrupts. A logic analyzer or a scope on INT* (edge pin 21), INT_ACK* (edge pin 14) and one data line, D0 (edge pin 30), triggered on INT_ACK* going low; WR* (edge pin 13) on a fourth channel if there is one. A scope shows two drivers on D0 as a level between the two logic levels.
- **Expected:** Each request made with TEST* released is reported as acknowledged, INT_ACK* goes low once for it, and INT* is let go within about 1.5 us after INT_ACK* went low, to rise as fast as the pull-ups on the line allow. D0 carries the bit of the byte from 0.5 us after the poll that saw the acknowledge, and the Arduino lets go of it at most 1.44 us after that poll began: before WR* goes low for the CPU's first write to the stack, with no level between high and low on D0 around that write. Note the time from INT_ACK* rising to the release and from the release to WR* going low, and whether the byte was on D0 when INT_ACK* rose.
- **Source:** `Model1Class::triggerInterrupt()` in `src/Model1.cpp`, and [Interrupt Control](../../docs/Model1.md#interrupt-control). The cycle counts are read from the compiled code of `ComprehensiveModel1`: from the start of the poll, the data bus is driven after 8 processor cycles, the INT* pin is an input after 13, the pins of the data bus are inputs again after 19, or after 23 when INT_ACK* still reads low at the poll that follows, and INT* has its pull-up on 6 cycles after that. How long INT_ACK* lasts and when the CPU writes to the stack is read from the timing diagrams of the Z80; nothing was measured.
- **Result:**

### `readIO()` samples 1.25 us after its strobes

- **Commit:** `fix: readIO() waits for the data bus to settle`
- **Set-up:** A running Model I and `examples/Model1/Cassette/ComprehensiveCassette`, and a sketch that takes the bus and calls `Model1.readIO(0xFF)`, the cassette port, ten thousand times in a row, comparing every result with the first and counting those that differ. A scope on IN* (edge pin 19), CAS* (edge pin 3) and D6 (edge pin 24), the mode bit the cassette port reads, triggered on IN* going low.
- **Expected:** No result differs from the first. CAS* stays low for about 1.44 us and IN* for about 2 us, 1.25 us of each the wait, and D6 is at its final level well before CAS* rises again. The cassette sketch reads the mode and the input as before.
- **Source:** `Model1Class::readIO()` in `src/Model1.cpp`. The wait, `asmWait(1)`, is 20 processor cycles in the compiled code, the same as `writeIO()` holds its strobes. That 1.25 us is enough for every device on the bus, and that the read was too early without it, was not measured; the reads of `Cassette::update()` and `Cassette::readRaw()` go through this cycle.
- **Result:**

### The sound setting and the activity dot of ComprehensiveContent

- **Commit:** `fix(examples): ComprehensiveContent's sound setting clicks, dot blinks`
- **Set-up:** `examples/UI/ContentScreen/ComprehensiveContent` on a TFT at least 240 pixels high, which has the status panel. Open Settings and switch Enable Sound on and off a few times. With it on, move through both lists with UP and DOWN, held and tapped, and open a mode with SELECT. Then set Refresh Rate to each of 250, 500 and 1000 ms, go back to the main menu, and watch the dot at the right of the status panel for some seconds at each rate.
- **Expected:** While Enable Sound is on, every move of a list selection and every activation gives one short sound of the buzzer, also the press that switches the sound on, and the press that switches it off is the last that sounds. With it off the buzzer is silent. The list keeps up with a held button. The dot is lit for one refresh period and dark for the next: it changes every 250, 500 and 1000 ms, also at 1000 ms, where it used to stand still. Note what the 20 ms of `buzz(20)` sound like on the buzzer fitted.
- **Source:** `_playClick()`, `_executeCurrentOption()` and `loop()` in `examples/UI/ContentScreen/ComprehensiveContent/ComprehensiveContent.cpp`, and `M1ShieldClass::buzz()` in `src/M1Shield.cpp`. Compiled only. No example drove the buzzer before; the repository does not say which buzzer the shield carries, and that a high pin for 20 ms makes a sound that can be heard was not tried.
- **Result:**

### A line from flash on the console of an OLED

- **Commit:** `feat: console print(F()) and println(F()) write in chunks`
- **Set-up:** `examples/UI/ConsoleScreen/SimpleConsole` on an SSD1306 or SH1106 on J5 (`Display_SSD1306 displayProvider(false);` or `Display_SH1106 displayProvider;`) and, for comparison, on a TFT. Add a line that times one `println(F("..."))` of 30 characters with `micros()` and prints the time on `Serial`. Run it once built from the commit before this one and once from this one.
- **Expected:** Before, the line takes 31 pushes of the whole 1 KB framebuffer, one for each character and one for the line end; after, one push. The time on the OLED drops to about a thirtieth, and the text appears as a whole line instead of character by character. What the console shows is the same in both builds. Note both times and the panel.
- **Source:** `ConsoleScreen::_printFlash()` in `src/ConsoleScreen.cpp`. The draw calls were compared on the host: the screen-layer trace with a console scenario printing from flash gives every display the same calls before and after, with 31 pushes for such a line before and 1 after. How long a push takes on a panel was not measured.
- **Result:**

### An empty ROM slot reads the same before and after a write

- **Commit:** `fix: the data bus clears its direction before its pull-ups on release`
- **Set-up:** A Model I with an empty ROM socket, or one where nothing answers from 0x3000 to 0x37DF. A sketch that takes the bus, prints the bytes it reads from 16 addresses of that range, writes 0xA5 to video memory at 0x3C00 with `Model1.writeMemory()`, prints the 16 bytes again and then `examples/Model1/ROM/SimpleROM`. Run it on this commit and, for comparison, on the commit before it.
- **Expected:** On this commit both prints show the same bytes, and the checksum of the empty slot is one of the two values `romChecksumIsEmpty()` knows. On the commit before, the second print may show the bits of 0xA5 where the first showed the level the Model I leaves. Note the bytes of both prints on both commits.
- **Source:** `DataBus::_configurePort()` in `src/DataBus.cpp`, and the empty slot in [ROM](../../docs/ROM.md). That a latch bit of 1 on an input pin switches the pull-up on is the ATmega2560 data sheet; what a Model I returns where nothing answers was not measured.
- **Result:**

### The strobes rest high from `begin()` on, and no pull-up stays on after `end()`

- **Commit:** `fix: strobe and bus-port latches idle before take-over, clear on end()`
- **Set-up:** Two parts. First, the shield without a Model I on its edge connector: a 100 kOhm resistor from J1 pin 2 (RAS*) to ground and a voltmeter across it, and a sketch that calls `Model1.begin()`, waits ten seconds, calls `Model1.end()` and waits again. Second, a running Model I with the TEST modification: a sketch that calls `Model1.begin()` and then `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()` a thousand times with a pause of 10 ms. A scope on TEST* (edge pin 23), RAS* (edge pin 1) and RD* (edge pin 15), triggered on TEST* going low.
- **Expected:** First part: about 3.5 V after `begin()`, the pull-up of the Mega against the resistor, and 0 V after `end()`. Second part: RAS* and RD* stay high through the 5 us after TEST* goes low and until the Arduino drives them, without a dip or a slow edge, and the Model I runs on after each release.
- **Source:** `Model1Class::begin()`, `Model1Class::end()` and `Model1Class::_clearBusSignalLatches()` in `src/Model1.cpp`, and `BusBase::_release()` in `src/BusBase.h`. That the strobes floated in those 5 us is reasoned from the circuit of the TEST modification, which switches the buffers of the Model I off; it was not seen on a scope.
- **Result:**

### `begin()` and a control line that another device holds low

- **Commit:** `fix: end() goes by TEST* direction, begin() warns of lines held low`
- **Set-up:** A sketch with a `SerialLogger` that calls `Model1.begin()` and prints `Model1.hasActiveTestSignal()`, `hasActiveWaitSignal()` and `hasActiveInterruptRequestSignal()`. Three runs: the shield on a running Model I; the shield on a Model I that is switched off; the shield without a Model I, with a 1 kOhm resistor from J1 pin 34 (WAIT*) to ground. A voltmeter on WAIT* in the third run.
- **Expected:** First run: no warning of lines read low. Second run: one warning that names TEST*, WAIT* and INT*; note any line that the switched-off Model I lets the pull-up lift. Third run: one warning that names WAIT* alone, and WAIT* at about 0.1 to 0.25 V after `begin()`: the pull-up of the Mega (20 to 50 kOhm) against the 1 kOhm resistor, since `fix: INT*, WAIT* and TEST* are never driven high` leaves WAIT* an input. Note the voltage. A reading near 5 V means that the Mega drives WAIT* high, which it must never do: report it as [SECURITY.md](../../SECURITY.md) says.
- **Source:** `Model1Class::_findControlLinesHeldLow()` and `Model1Class::_logBeginWarnings()` in `src/Model1.cpp`. The 50 us that the pull-ups are given is ten times the time constant of 50 kOhm on 100 pF, an estimate for the cable and the inputs of the Model I that was not measured.
- **Result:**

### A refresh timer without its interrupt function

- **Commit:** `fix: begin(1|2) without a refresh ISR falls back to no refresh`
- **Set-up:** A running Model I and two sketches with a `SerialLogger`, each calling `Model1.begin(2)`, printing `Model1.getRefreshTimer()` and then calling `Model1.activateTestSignal()`, `Model1.readMemory(0x3C00)` and `Model1.deactivateTestSignal()`: the first defines `ISR(TIMER2_COMPA_vect)` with `Model1.nextUpdate()` in it, the second defines none. A scope on RAS* (edge pin 1) while the bus is held.
- **Expected:** First sketch: the warning `Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), ...`, `2` printed, and RAS* pulsing about every 5.6 us while the bus is held. Second sketch: the error `Model1: begin(): timer 2 has no ISR(TIMER2_COMPA_vect); define one that calls Model1.nextUpdate(); memory refresh is disabled`, `-1` printed, no refresh pulses, the read and the release done, and no restart of the sketch.
- **Source:** `refreshInterruptDefined()` and `Model1Class::begin()` in `src/Model1.cpp`. It compares the jump target in the vector table with the word address of `__bad_interrupt`. In two sketches built for this check the table held `jmp __vector_13` with the function and `jmp __bad_interrupt` without it, and `begin()` compared against 0x0331, the word address of `__bad_interrupt` there; that was read from the compiled code and not run on a board.
- **Result:**

### INT*, WAIT* and TEST* are pulled up, never driven high

- **Commit:** `fix: INT*, WAIT* and TEST* are never driven high`
- **Set-up:** Two parts. First, the shield without a Model I on its edge connector: a 10 kOhm resistor from J1 pin 24 (TEST*) to ground and a voltmeter across it, and a sketch that calls `Model1.begin()`, `Model1.activateTestSignal()`, `Model1.deactivateTestSignal()` and `Model1.end()` with a pause of five seconds after each. The same for WAIT* on J1 pin 34 with `activateWaitSignal()` and `deactivateWaitSignal()`, and for INT* on J1 pin 22 with `activateInterruptRequestSignal()` and `deactivateInterruptRequestSignal()`. Second, a running Model I and `examples/Model1/Model1/ComprehensiveModel1`, with a scope on TEST* (edge pin 23), WAIT* (edge pin 33) and INT* (edge pin 21).
- **Expected:** First part, each line: about 1.1 V after `begin()`, the pull-up of the Mega against the resistor and nowhere near 5 V; 0 V while the signal is asserted; about 1.1 V again after the release; 0 V after `end()`. Second part: the three lines rest high, TEST* goes low for each take-over and back up after it, INT* goes low for each interrupt request, and the sketch prints what it printed before. Note the rise time of each line after a release: it shows whether the Model I has pull-ups of its own on these lines.
- **Source:** `_setTestSignal()`, `_setWaitSignal()`, `_setInterruptRequestSignal()`, `_initExternalControlSignals()` and `_releaseExternalControlSignals()` in `src/Model1.cpp`. The pull-up of the Mega is 20 to 50 kOhm by its data sheet. The refusal of `activateTestSignal()` when TEST* does not read low after 5 us cannot be provoked safely: it takes a driver that overpowers the output of the Mega.
- **Result:**

### A viewer page keeps 512 bytes of heap free beside it

- **Commit:** `fix: one heap-headroom probe guards the browser and both viewers`
- **Set-up:** A 480 x 320 panel and `examples/UI/FileBrowser/ComprehensiveFileBrowser` with a logger on Serial, a card with a text file of a few hundred lines and a binary file of a few KB. A line in the sketch's `loop()` that prints `freeMemory()` once a second. Open the text file, page through it, open the binary file, page through it.
- **Expected:** With each viewer open, `freeMemory()` stays at 512 bytes or more after the page was read, and no page shows stray characters after a few turns. Where the heap cannot spare that, the viewer shows "Out of memory" in place of the page instead.
- **Source:** `heapHasRoom()` in `src/utils.cpp`, called by `TextFileViewer::_loadCurrentPage()` and `BinaryFileViewer::_loadCurrentPage()` before they allocate the page, and by `FileBrowser::_loadDirectoryContents()` for its listing. That 512 bytes cover the deepest drawing and logging path is reasoned from the buffers in the code, not measured; the largest text page is 2430 bytes on this panel.
- **Result:**

### The file browser after a card swap

- **Commit:** `fix: FileBrowser opens folders via SDCard.open(), closes what it opened`
- **Set-up:** `examples/UI/FileBrowser/SimpleFileBrowser` with a logger on Serial and a line in `loop()` that prints `freeMemory()` every few seconds. A FAT16 card with folders two levels deep and an empty folder, and a FAT32 card. In a subfolder: pull the card, put it back, then enter a folder; again, then go up with `..` to the top folder. Pull the card and enter a folder. With the FAT32 card pulled, go up to the top folder ten times.
- **Expected:** After a swap the folder is entered, and the top folder lists all its entries with the folder that was left selected. With the card pulled the notification says "No SD card", and after it is put back the next move works. `freeMemory()` is the same after the ten attempts on the pulled FAT32 card as before them. Entering the empty folder shows "Folder is empty", a little later than another folder.
- **Source:** `FileBrowser::_navigateToDirectory()` and `FileBrowser::_loadDirectoryContents()` in `src/FileBrowser.cpp`, and `SDCardClass::open()` in `src/SDCard.cpp`. That the top folder of a FAT16 card answers from the cached block, and that the SD library allocates a block for a top folder it cannot open, is read from the SD library 1.3.0 and modelled in the host test; no swap was made on a board.
- **Result:**

### The SD card deselected before the panel starts

- **Commit:** `fix: M1Shield.begin() deselects the SD card before any panel traffic`
- **Set-up:** `examples/UI/FileBrowser/ComprehensiveFileBrowser` with a card in the slot. A scope or a logic analyser on pin 49 (J3 pin 6) and on SCK (pin 52), triggered by the reset of the Mega. Press the reset button of the Mega ten times, then upload the sketch again five times, without taking the card out.
- **Expected:** Pin 49 rises from the level of an input to HIGH before the first edge on SCK, and does not go LOW until the SD library selects the card for its first command. The browser lists the card after every reset and every upload. Before this change, a card that kept its power could fail that first listing.
- **Source:** `M1ShieldClass::begin()` in `src/M1Shield.cpp`, and the nets of `Shield/TRS80_Model_I_Arduino_Mega_Shield.kicad_pcb`: pin 49 goes straight to J3, SCK and MOSI reach J3 directly and the display through dividers. The order was checked on the host only; whether a card took display bytes before was not seen on a board.
- **Result:**

### OLED panels after a power cycle (issue #19)

- **Commit:** `docs: what to do when an OLED stays blank after a power cycle`
- **Set-up:** An SSD1306 and an SH1106, each on I2C and, where the board allows, on SPI, with `examples/UI/Screen/SimpleScreen` and the provider lines for the panel and its bus: `Display_SSD1306 displayProvider(false);` and `Display_SH1106 displayProvider;` for I2C on J5, `Display_SSD1306 displayProvider;` and `Display_SH1106 displayProvider(true);` for SPI on J4. Four runs per panel: the Arduino and the panel switched on together; the panel plugged in after the Arduino has started; the panel unplugged and plugged in again while the sketch runs; the same with a button that calls `M1Shield.begin(displayProvider)` and then `refresh()` on the screen.
- **Expected:** The panel shows the screen after a cold start, and after a call of `begin(displayProvider)` once it has power again. Note for each run whether the panel stays blank, and how long after power-up `begin()` has to wait for it: that time and the steps of `Display_SH1106::create()` on I2C (half a second, display off, one second more) decide the one power-up step both providers are to run (plan item PF-10).
- **Source:** `Display_SH1106::create()` and `Display_SSD1306::create()` in `src/Display_SH1106.h` and `src/Display_SSD1306.h`, and the entry for monochrome panels in [Troubleshooting](../../docs/Troubleshooting.md#the-display-stays-blank). Issue #19 reports panels that do not start after they were unplugged and plugged in again; no fix was tried on a panel.
- **Result:**

### Demo screens draw over the old picture

- **Commit:** `fix(examples): demo screens redraw only what changed`
- **Set-up:** An SPI TFT of 320x240 (ST7789 or ILI9341), and an SSD1306 for the last part, on J5 with `Display_SSD1306 displayProvider(false);` or on J4 with `Display_SSD1306 displayProvider;`. Five sketches in turn: `SimpleScreen` with UP held down; `ComprehensiveContent` in Data Display, Chart View and System Info at a refresh rate of 250 ms; the Advanced Settings bar of `ComprehensiveButtonScreen` with Debug off and then on; `ComprehensiveRenderTargets` with UP and DOWN pressed in turn; the input demo of `ComprehensiveScreen` with the joystick moved in circles.
- **Expected:** No black flash of the screen, the content area, the button bar or the joystick band. Only what changes is drawn: the values, the chart lines, the dot of the joystick and the Debug value; the bar of Advanced Settings is not drawn at all while Debug is off. The memory gauge of the status panel of `ComprehensiveContent` (System Info, on a display 240 rows high) is cleared inside at every refresh and may blink; note whether it does. On the SSD1306 the same screens leave no marks behind: no stale digit, old dot or old chart line.
- **Source:** `SimpleScreen::_drawValues()`; `ComprehensiveContent::loop()` with `_drawOverOld`, `_drawChart()` and `_drawSparkline()`; `SettingsButtonScreen::loop()`; `TargetsScreen::actionTaken()`; `InputDemoScreen::_updateJoystickVisual()` and `_drawStatusArea()`. The flicker of the clears was reasoned from the code (a `fillScreen()` of 320x240 takes about 150 ms at 8 MHz SPI, longer than the key repeat of 120 ms), and so was its absence after the change: neither was seen on a panel.
- **Result:**

### The ILI9325 bus and the HX8357 mounting

- **Commit:** `docs(examples): panel-selection blocks describe ST7735, ILI9325, HX8357`
- **Set-up:** `examples/UI/Screen/SimpleScreen` with `Display_ILI9325` selected and an ILI9325 panel on the display header of the shield (chip select 9, data/command 8, reset 38, and MOSI 51 and SCK 52); then the same sketch with `Display_HX8357` and an HX8357D panel. Note how each panel is wired and how it sits in its mounting.
- **Expected:** The ILI9325 panel shows the screen at 320x240 when it is wired to those pins alone; if it needs a parallel bus instead, it stays blank, and the comment "pins as the SPI panels" holds for the provider but not for the panel. The HX8357 panel shows the screen upright at 320x480; note whether the mounting the panel is meant for is portrait, which is the reason the comment should give.
- **Source:** `src/Display_ILI9325.h` creates `Adafruit_ILI9325(cs, dc, rst)`, the three-pin form of the SPI drivers; the driver header `Adafruit_ILI9325.h` is not published and was not read, so the bus is not settled by the code. `src/Display_HX8357.h` sets rotation 0 and reports 320x480; no file says why.
- **Result:**

### What SupportReport prints

- **Commit:** `feat(examples): SupportReport sketch`; the joystick and button lines: `feat(examples): SupportReport prints input levels and the ROM pointer`; the clock and board lines: `feat(examples): SupportReport prints the clock and the board, and its version in one line`
- **Set-up:** `examples/M1Shield/SupportReport` on a Mega 2560 with the shield and an ST7789 320x240 panel, Serial Monitor at 115200 baud. Four runs: no card and no Model I; a FAT32 card in the slot; the Model I connected and switched off; the Model I switched on in the power order. In each run press SELECT once. Then one run with an unformatted card, and one with the provider of another panel selected than the one fitted. Then one run with the stick fitted, in which SELECT is pressed once with the stick at rest and once with it held fully left; one on a shield without a stick, with SELECT pressed three times; and one with DOWN held through reset.
- **Expected:** `MCU signature: 1E 98 01`. `Library version` as in `library.properties`, `Compiler: avr-gcc 7.3.0` with the AVR core 1.8.7, then `Clock: 16000000 Hz` and `Board: Arduino Mega or Mega 2560` with the Mega 2560 board entry. `Display: ST7789 320x240, begin() returned true`, and `Report on Serial` at the top left of the panel with `[S] Print again` below it; with the wrong provider still `true` and a blank or garbled panel. `SD card:` reads `no card`, `card mounted` and `no FAT volume` in the matching runs. `Model I powered: no` without the Model I and with it off, `yes` with it on, and the last `Model1: State` line ends in `PWR<0>` or `PWR<1>` to match. `Model1.begin()` warns that TEST*, WAIT* and INT* read low while the Model I is off. SELECT prints the same report again. With the stick fitted and at rest both values of `Joystick: X <n>, Y <n>` lie between 100 and 155, and X is near 0 while it is held left; without a stick the values may be anything and change between reports. `Buttons down: none` in the report at start, `Buttons down: SELECT` in each report SELECT asked for, and `Buttons down: DOWN` at start while DOWN is held through reset.
- **Source:** `examples/M1Shield/SupportReport/SupportReport.ino`. The signature is read with `boot_signature_byte_get()` from avr-libc at the addresses 0, 2 and 4; the values and the output were not seen on a board. The joystick and button lines read the pins through `getJoystickX()`, `getJoystickY()` and the `is...Pressed()` queries of `src/M1Shield.cpp`. Whether the pull-ups `Model1.begin()` switches on can lift edge pin 39 of a Model I that is off is the open check [DETECT_5V and `Model1.isPowered()`](#detect_5v-and-model1ispowered).
- **Result:**

### ROMDumper on a card

- **Commit:** `feat(examples): ROM dumper to SD`
- **Set-up:** `examples/Model1/ROM/ROMDumper` on the shield with a FAT32 card, a Model I with Level II ROMs switched on in the power order, Serial Monitor at 115200 baud. Run it twice without taking the card out, then once with the Model I switched off, once without a card, and once on a Model I without a ROM D if one is at hand. Read the files on a computer.
- **Expected:** Six `written` lines. `ROMS.BIN` has 13312 bytes, `ROMA.BIN` to `ROMC.BIN` 4096 each, `ROMD.BIN` 1024 and `VIDEO.BIN` 1024; `ROMA.BIN`, `ROMB.BIN` and `ROMC.BIN` one after the other are byte for byte the first 12288 bytes of `ROMS.BIN`, and `ROMD.BIN` its last 1024. The second run replaces the files: the sizes stay the same and no second copy appears. With the Model I off the sketch prints the `Pin 17 reads LOW: waiting` line, 10 seconds later the `Pin 17 still reads LOW` line, and writes nothing. Without a card each dump says `not written` after about four seconds, with `cannot mount the SD card (no card)` in the log. Without a ROM D, `ROMD.BIN` holds one byte value throughout. The Model I runs on after the dumps.
- **Source:** `ROM::_dumpToSD()` in `src/ROM.cpp` and `Model1Class::dumpMemoryToSD()` in `src/Model1.cpp`, which removes an existing file before it writes. No dump to a card was run for this sketch; the sizes and the order follow from the code.
- **Result:**

### Auto-paging when the card is pulled

- **Commit:** `fix: auto-paging stops probing a missing card, retries a failed recount`
- **Set-up:** `examples/UI/TextFileViewer/ComprehensiveTextFileViewer` showing a log on the card, with auto-paging switched on with SELECT. Pull the card and press buttons for ten seconds; put it back and press DOWN. Then, with the card in, have the sketch delete the file it shows and write it again a few seconds later.
- **Expected:** Within about three seconds of pulling the card the viewer shows "No SD card" in place of the page, and from then on every press is taken at once. After the card is back DOWN shows the page again. With the file deleted the viewer shows "Cannot open file" and takes every press at once; once the file is written again its last page shows within a second or two.
- **Source:** `TextFileViewer::loop()` and `TextFileViewer::_checkFileUpdate()` in `src/TextFileViewer.cpp`. That the SD library waits two seconds for an empty slot is read from its `SD_INIT_TIMEOUT` and modelled in the host test; nothing was timed on a board.
- **Result:**

### A text viewer opened before the card

- **Commit:** `fix: UP and DOWN retry a text file that never loaded`
- **Set-up:** `examples/UI/TextFileViewer/SimpleTextFileViewer` started without a card in the slot. Once "No SD card" shows, put the card in and press DOWN; start again and press UP instead.
- **Expected:** The footer shows `[^v] Retry` beside `[S] Auto` while "No SD card" shows. The first press after the card is in shows the first page of the file, about two seconds later than a page turn when the slot is still empty at the press.
- **Source:** `TextFileViewer::actionTaken()` and `TextFileViewer::_readAgain()` in `src/TextFileViewer.cpp`. Checked in the host test against a modelled card only.
- **Result:**

### What the file screens log of a card that fails

- **Commit:** `fix: the file screens log the path and card status of a failure`
- **Set-up:** `examples/UI/FileBrowser/ComprehensiveFileBrowser` with a `SerialLogger logger;` set by `M1Shield.setLogger(logger)` in `setup()`, and the Serial Monitor at the sketch's speed. Start without a card and press SELECT twice; put in a card without a FAT volume and press SELECT; put in a FAT card, open a text file and a binary file, and pull the card in each before pressing DOWN.
- **Expected:** Opening the browser without a card logs a debug line with the folder, `FileBrowser[File Browser]: _showDirectory(): '/' is not listed`, and the warning `ContentScreen[File Browser]: _setErrorState(): 'No SD card' is shown in place of the content`, about two seconds after the press. Each SELECT logs the same two lines again about two seconds later, and with the card without a FAT volume the warning names "Card not FAT16/32". No line starts with `SD card status`: the warning names the cause. Each viewer logs a debug line with the whole path of its file, `/DIR/NAME.EXT`, beside the warning. The display shows the text that the warning names.
- **Source:** `mountCard()` and `FileBrowser::_showDirectory()` in `src/FileBrowser.cpp`, `ContentScreen::_setErrorState()` in `src/ContentScreen.cpp`, `TextFileViewer::_showProblem()` in `src/TextFileViewer.cpp` and `BinaryFileViewer::_showCurrentPage()` in `src/BinaryFileViewer.cpp`. Checked in the host test with a modelled card answer for an empty slot, a card that fails and one without a volume; what a real card that fails or lacks a volume answers was not tried, and what `getStatus()` reads for them comes from `SDCard.cpp`.
- **Result:**

### A line about a failed allocation stays out of the heap

- **Commit:** `fix: a failed allocation is logged only while the stack has room`, and for the bus classes `fix(model1): bus allocation failures log only with stack to spare`
- **Set-up:** An ST7789 panel and a sketch with a `ContentScreen` whose logger is a `CompositeLogger` that writes to the adapter of a `LoggerScreen` and to a `SerialLogger`. Fill the free SRAM with a known byte at the start of `setup()`. Allocate blocks of 16 bytes until `freeMemory()` is just under 800, then call `notify()` with a text longer than the room left and `setTitle()` once; free the blocks, allocate until a block fails with more than 800 bytes free (a block of 600 bytes, say), and call `notify()` again. Count the bytes of the paint that were overwritten.
- **Expected:** Under 800 bytes no `cannot allocate` line appears and the sketch runs on: blocks freed afterwards can be allocated again, and the screen draws as before. The next failure that is logged is preceded by `utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: 2`. The deepest overwrite of the paint lies within 800 bytes of the top of the stack, about 670 for the logging path.
- **Source:** `canLogAllocFailure()` in `src/utils.cpp`, called by `Screen::_logAllocFailure()`, `logNoTextMemory()` in `src/ContentScreen.cpp`, the lines about a file name that `FlashBuffer` could not copy in `Video`, `ROM` and `Model1`, and the `cannot allocate` lines of `Model1Class::readMemory()`, `getState()`, `getVersion()` and `printMemoryContents()`, `Video::read()` and `BusBase::_getState()` in `src/BusBase.h`, which the `getState()` of `AddressBus` and `DataBus` share. Since 2.5.0 also the line of `M1Shield.setScreen(nullptr)` and that of a panel that cannot be created in `M1ShieldClass::_initPanel()` in `src/M1Shield.cpp`; and, through `hasAllocFailureLogStack()` and without a count, the info line of a notification that says "Out of memory" in `ContentScreen::_notify()`. For those, fill the heap until `Model1.getState()` fails with less than 800 bytes free, then free memory and call it again. `ALLOC_FAILURE_LOG_STACK` is 800: the 670 bytes of the deepest logging path, added up from the stack frames in the compiled code and not measured, and a margin.
- **Result:**

### Printed dumps while the refresh runs

- **Commit:** `docs: Model1 page: refresh CPU share, undriven-bus note, tone() comment`
- **Set-up:** A running Model I with Level II ROMs. A sketch with `Model1.begin(2)` and its interrupt function, Serial Monitor at 115200 baud. With the bus taken, time with `micros()` a fixed loop that makes no bus cycle, `Model1.printMemoryContents(Serial, 0x3C00, 1024)` and `rom.printROMContents(Serial, 0)`; time the loop once more with TEST* released.
- **Expected:** The loop takes about 4.7 times as long while TEST* is held, as the refresh leaves the sketch 19 of every 90 processor cycles. The dump of 1024 bytes takes at least 0.4 seconds and the dump of ROM A at least 1.5 seconds; note how much longer each takes.
- **Source:** [DRAM Refresh While the TEST Signal Is Active](../../docs/Model1.md#dram-refresh-while-the-test-signal-is-active) and the dump times in `docs/Model1.md` and `docs/ROM.md`. The 71 cycles of the interrupt are counted in the compiled code of the examples, against `CTC_TRIGGER` = 89 in `src/Model1.cpp`; the dump times count the serial line alone.
- **Result:**

### Panels on the shield and edge pin 39 by revision

- **Commit:** `docs: Compatibility covers Model I revisions and fitting a panel`
- **Set-up:** The shield, revision 1.5, with `examples/UI/Screen/SimpleScreen`. For every module at hand, the provider of its controller selected and the module on J4 (SPI) or J5 (I2C); a monochrome module needs its bus named in the constructor: `Display_SSD1306 displayProvider(false);` for an SSD1306 on J5, `Display_SH1106 displayProvider(true);` for an SH1106 on J4; note its controller, its variant (the tab color of an ST7735, HX8357B or HX8357D, whether an ST7789 has a CS pin) and its supply. Then `examples/M1Shield/SupportReport` on a Model I of each revision at hand, switched on, with the line `Model I powered`.
- **Expected:** A module of the variant in the table under [Fitting a Panel](../../docs/Compatibility.md#fitting-a-panel) shows the screen upright with the right colors; write each one that ran into the column "Run on the shield". `Model I powered: yes` on revisions A, D and E, `no` on revision G, and on a revision G the warning of `activateTestSignal()` that the Model I appears to be off.
- **Source:** The `create()` of each provider in `src/Display_*.h`; the J4 and J5 nets of `Shield/TRS80_Model_I_Arduino_Mega_Shield.kicad_pcb`; edge pin 39 from RetroStack's board files as [Power and Ground](../../docs/PinMapping.md#power-and-ground) quotes them. Nothing of it was run for this entry.
- **Result:**

### The hex viewer's first frame

- **Commit:** `fix: BinaryFileViewer shows Loading... before its first page`
- **Set-up:** `examples/UI/BinaryFileViewer/SimpleBinaryFileViewer` with `firmware.bin` on the card, once on a TFT of 320 x 240 and once on a 128 x 64 OLED on J5 (`Display_SSD1306 displayProvider(false);` or `Display_SH1106 displayProvider;`). Reset the Mega a few times and watch the content area while the screen opens.
- **Expected:** "Loading..." shows in the middle of the content area before the first page of the dump replaces it, on both panels. On the OLED the screen is pushed once more than before; note whether that shows as a flicker, which decides whether reading the page before the first frame (UI-74) is worth a later change.
- **Source:** `BinaryFileViewer::_drawContent()` in `src/BinaryFileViewer.cpp`. Checked in the host test and the draw-call trace, where the first frame of each hex scenario now has the note; nothing was looked at on a panel.
- **Result:**

### The joystick at the edge of the center and as it springs back

- **Commit:** `fix: the joystick has hysteresis`
- **Set-up:** `examples/UI/MenuScreen/SimpleMenu`, which activates the joystick, on any panel. First, push the stick slowly left until the selection moves once, and hold it there, at the edge, for ten seconds. Second, push the stick fully down, let go of it so that it snaps back, twenty times; then fully left on a row whose item opens a screen, and let go of it so that it snaps back, twenty times. Third, add a line to `loop()` that prints `M1Shield.getJoystickX()` over Serial every 5 ms, and let go of the stick from LEFT once.
- **Expected:** At the edge the selection moves once, then once after 400 ms and every 120 ms after that as for any held direction, never in between. Each release from DOWN moves the selection by no step back UP; no release from LEFT opens the item that RIGHT would. The printed readings pass the center and come back within 50 ms of the first reading inside 110 to 145.
- **Source:** `inputPoll()` in `src/InputKernel.cpp`: `JOYSTICK_HELD_MIN` and `JOYSTICK_HELD_MAX`, 110 and 145, and `JOYSTICK_REBOUND_TIME`, 50 ms. The band and the time are chosen, not measured: how far a stick of the shield wavers at rest and how long its spring carries it past the center are not known.
- **Result:**

### A step in a menu draws two rows

- **Commit:** `fix: MenuScreen redraws only the two rows a step changes`
- **Set-up:** `examples/UI/MenuScreen/ComprehensiveMenu` on a 320 x 240 panel and on a 480 x 320 panel (ST7796), built from the commit before this one and from this one. Add to the sketch a line that prints `micros()` before and after `M1Shield.loop()` over Serial whenever the two are more than 1 ms apart, then press DOWN once on the first page and hold DOWN for five seconds.
- **Expected:** With this commit a step that stays on the page takes a fraction of the time it took before, which redrew every row; a step onto the next page takes as long as before. Watched by eye, the rows that do not change no longer blank and come back on each press, and a held DOWN moves the selection at the repeat rate of 120 ms rather than at the speed of a full redraw.
- **Source:** `MenuScreen::_drawContent()` and `MenuScreen::actionTaken()` in `src/MenuScreen.cpp`. The host trace counts the draw calls of a step on the page, 38 to 63 before and 16 to 25 after across the geometries, but not the time each one takes on an SPI panel.
- **Result:**

## Checks Owed by 2.3.0 Changes

2.3.0 compiles the SD code of the library only into a sketch that brings the SD library in, and holds the chip select of the card high through a constant of `M1Shield.cpp` in place of `SDCard`. The native tests compile every file with the stand-ins of the SD library and the display, so neither path without them has run on a board.

### The dumps to a card after the SD code was gated

- **Commit:** `perf(sd): build the SD code only into a sketch that includes SD`
- **Set-up:** `examples/Model1/ROM/ROMDumper`, which includes `SDCard.h`, with a FAT card in the slot and a Model I switched on. Then a sketch of your own that includes `SDCard.h` and calls `Model1.dumpMemoryToSD(0x3C00, 1024, "VIDEO.BIN")`, makes a `Video video;` and calls `video.captureToSD("SCREEN.TXT")`.
- **Expected:** `ROMS.BIN` and `ROMA.BIN` to `ROMD.BIN` with the sizes and checksums the sketch prints, as before 2.3.0; `VIDEO.BIN` of 1024 bytes and `SCREEN.TXT` with the rows of the screen. The same sketch without `#include <SDCard.h>` does not link, and the error names `sketch_needs_include_SDCard_h_for_the_SD_card()`.
- **Source:** the `#if __has_include(<SD.h>)` gates in `src/Model1.cpp`, `src/Video.cpp` and `src/SDCard.cpp`. CI checks the link error of the dump and of the capture with `extras/ci/must-fail.sh`, and a build with the include was checked with arduino-cli; no dump was run on a card for this entry.
- **Result:**

### The display with a card in the slot, in a sketch without the SD library

- **Commit:** `perf(sd): build the SD code only into a sketch that includes SD`
- **Set-up:** `examples/UI/ContentScreen/SimpleContent`, which includes no SD header, on the ST7789 320 x 240 with a FAT card in the slot, and again with the slot empty.
- **Expected:** The screen draws the same with and without the card: no stripes, no missing rows, no garbled colors. Pin 49 reads high on a meter or a logic probe from the end of `M1Shield.begin()` on.
- **Source:** `M1ShieldClass::begin()` in `src/M1Shield.cpp`, which deselects pin 49 through `PIN_SD_SELECT` in every build; a `static_assert` ties the constant to `SDCardClass::SELECT_PIN` in a build with the SD library. The deselect was checked by reading the code; no panel ran with a card in the slot for this entry.
- **Result:**

## Checks Owed by 2.4.0 Changes

2.4.0 changes what the Arduino does on the bus when it starts, takes and releases it, what the examples do before they take it, how the stick steps a list and answers a dialog, and what a panel, the card and the file screens report. The host tests cover what they can model; none of these changes was run on a Model I, a panel or a card for the release. Each entry names the subject of its commit, so that a change which fails its check can be found with `git log --grep` and reverted.

### The Model1 examples wait for pin 17

- **Commit:** `feat(examples): Model1 examples wait for the Model I to power up`
- **Set-up:** `examples/Model1/Model1/SimpleModel1`, the Serial Monitor at 115200 baud and a voltmeter or a scope on TEST* (edge pin 23, J1 pin 24). First run, from both machines off: the shield on a Model I with +5V on edge pin 39; switch the Arduino on and the Model I 5 seconds later. Second run: the shield without a Model I on J1, with J1 pin 40 (edge pin 39, DETECT_5V) to ground through 10 kOhm; switch the Arduino on, and off again once `Pin 17 still reads LOW` has appeared and TEST* has gone LOW. No Model I is on the bus that is taken, so the run keeps to the [Power Order](../../docs/PinMapping.md#power-order). Where a Model I with ground on edge pin 39 (revision G) is at hand, a third run on it, switched on right after the Arduino. Repeat the first run with `examples/Model1/RAM/ComprehensiveRAM`, which attaches a logger.
- **Expected:** First run: `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on`; TEST* stays HIGH until about 2 seconds after the Model I is switched on, then the banner and the demonstrations follow and succeed without a reset. Second and third run: the same first line, and 10 seconds later `Pin 17 still reads LOW: ...`, then TEST* goes LOW, as before this commit; on revision G the demonstrations succeed. ComprehensiveRAM prints the first line only and takes the bus without the library's warning that pin 17 reads low.
- **Source:** `setup()` of the 14 Model1 examples that take the bus; ROMDumper has waited the same way since 2.5.0, and refuses after the 10 seconds. When pin 17 crosses the HIGH threshold of the Mega as the supply of a Model I comes up, and whether 2 seconds more cover its power-on reset and the start of its ROM, were not measured. The Patchbay benches beside these sketches have a Model I of revision E that is on from the start, so pin 17 reads HIGH at once there and the sketches do not wait.
- **Result:**

### A card after an unreadable one, after a superfloppy, and after a pull during a write

- **Commit:** `fix(sd): a new card mounts without the old card's block cache`
- **Set-up:** A Mega with the shield, the Serial Monitor at 115200 baud, and four cards: a blank one (every byte 0, as `dd` or a card eraser leaves it), a partitioned FAT32 card, a FAT16 card formatted without a partition table (a superfloppy, `mkfs.fat -I` on Linux), and a partitioned FAT16 card. Three runs. First, `examples/Logger/SDCardLogger` with the blank card in the slot; once `begin()` has failed, swap in the FAT32 card and call `sdLogger.begin()` again, from a button or a serial command. Second, a sketch that polls `M1Shield.isSDCardInserted()` once a second with the superfloppy in the slot; swap in the partitioned FAT16 card without a reset and write a file with `SDCard.open("TEST.TXT", FILE_WRITE)`. Third, with a Model I switched on, a sketch with that logger that calls `Model1.dumpMemoryToSD(0x0000, 65536, "MEM.BIN")` with the FAT32 card in the slot; pull the card halfway through the dump, put the same card back and call `sdLogger.begin()`. Check every card on a PC afterwards.
- **Expected:** First run: the second `begin()` succeeds without a reset and the lines land on the FAT32 card. Second run: `TEST.TXT` lands on the partitioned card, which a PC reads without errors. Third run: `begin()` succeeds, and a PC finds no errors on the card beyond a short or missing `MEM.BIN`.
- **Source:** `SDCardClass::remount()` and `SDCardClass::getStatus()` in `src/SDCard.cpp`. That `SD.begin()` reads block 0 through the one block the SD library keeps and never empties it, and that emptying it writes a changed block back first, is read from the SD library 1.3.0 and modelled in the host test; no card was swapped on a board.
- **Result:**

### The bus latches after a take and a release

- **Commit:** `fix(model1): releasing TEST* clears the latches the bus pins kept`
- **Set-up:** Two parts. First, the shield without a Model I on its edge connector: a 100 kOhm resistor from J1 pin 5 (A13) to ground and another from J1 pin 29 (D0) to ground, a voltmeter across each, and a sketch that calls `Model1.begin()` and `Model1.activateTestSignal()`, writes 0x00 to 0xFFFF with `Model1.writeMemory()`, writes 0xFF to the data bus with `Model1LowLevel::configWriteDataBus(0xFF)`, `Model1LowLevel::writeDataBus(0xFF)` and `Model1LowLevel::configWriteDataBus(0x00)`, calls `Model1.deactivateTestSignal()` and prints `PORTA`, `PORTC` and `PORTF` in hex; then, with the bus released, calls `Model1LowLevel::writeDataBus(0xFF)` and `Model1.activateTestSignal()` and prints `PORTF` again. Second, a running Model I with nothing in the ROM D slot: `examples/Model1/ROM/SimpleROM`, then a sketch that runs the `writeToMemory()` sample of [Model1LowLevel](../../docs/Model1LowLevel.md) with 0xFF to 0x3C00, releases and takes the bus again and prints `getChecksum(3)` of a `ROM` object.
- **Expected:** First part: after the release `PORTA`, `PORTC` and `PORTF` print 0 and both meters read 0 V, where they read about 3.5 V on the commit before; after the take `PORTF` prints 0. Second part: the checksum of ROM D is the one SimpleROM printed, 0xFC00 or 0, and the Model I runs on after each release.
- **Source:** `Model1Class::activateTestSignal()` and `Model1Class::deactivateTestSignal()` in `src/Model1.cpp`, which clear the latches after the pins become inputs: four port writes, one before the strobes are driven and three before TEST* is released. That a latch bit of 1 on an input pin switches the pull-up on is the ATmega2560 data sheet; the compiled order of the writes was read with avr-objdump, not seen on a scope.
- **Result:**

### `activateTestSignal()` when TEST* or WAIT* is held low

- **Commit:** `fix(model1): taking the bus warns when TEST* or WAIT* reads low`
- **Set-up:** A sketch with a `SerialLogger` that calls `Model1.begin()`, then `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()` twice, and prints `Model1.isMutable()` after each take. Four runs: the shield without a Model I and with a 1 kOhm resistor from J1 pin 34 (WAIT*) to ground; the same with the resistor on J1 pin 24 (TEST*); the same with both resistors; the shield on a running Model I with nothing else on the bus. No run takes the bus of a Model I that is off: that a switched-off Model I holds TEST* and WAIT* low is read with `begin()` alone, in the second run of [`begin()` and a control line that another device holds low](#begin-and-a-control-line-that-another-device-holds-low). A scope on TEST* and on one address line in the first run.
- **Expected:** First three runs: one warning, at the first take only, that names WAIT*, TEST* or both (both with both resistors), and `isMutable()` is `true` after each take; in the first run TEST* goes low after the second read, 50 microseconds, and the warning, and the address line is driven 5 microseconds after TEST*, as without the resistor. Fourth run: no warning, and TEST* goes low as soon as before this commit.
- **Source:** `Model1Class::activateTestSignal()` in `src/Model1.cpp`. The two lines are read only with a logger, before TEST* is asserted, and read again after `PULL_UP_SETTLE_US` when one reads low; the take itself is unchanged in the compiled code. Whether a Model I that is off reads low on TEST* and WAIT* follows from the 2.2.0 notes and was not measured.
- **Result:**

### A second panel without a data/command pin, or with a pin given twice

- **Commit:** `fix(display): a panel is refused a missing or doubled pin`
- **Set-up:** `examples/UI/RenderTargets/ComprehensiveRenderTargets` with its primary panel on the shield, Serial Monitor at 115200 baud. Set `SECOND_PANEL_PRESENT` to `true`, and replace `Display_ST7735.h` and `Display_ST7735 secondPanelProvider;` with `Display_SSD1306.h` and `Display_SSD1306 secondPanelProvider;`, which is on SPI, with no panel wired to it. Run it with `SECOND_PANEL_CS` and `SECOND_PANEL_DC` set to `-1`, then once more with both set to `5`.
- **Expected:** The first run logs `M1Shield: addDisplay(): display 'SSD1306 128x64 SPI' not added; cannot create the panel`, the second `... not added; pin 5 is given twice`, each followed by "Second panel not added (reason above)". In both runs the primary panel on pins 9, 8 and 38 comes up and draws the screen as before, and the LEDs, the buttons and the Model I bus behave as without a second panel.
- **Source:** `create()` of the SPI providers in `src/Display_*.h` and `M1ShieldClass::addDisplay()` in `src/M1Shield.cpp`. The refusal of a pin given twice is checked in the host test; the providers were only compiled, and what the drivers wrote with `-1` before was read from their source, not seen on a board.
- **Result:**

### A `SerialLogger` without `Serial.begin()`

- **Commit:** `fix(SerialLogger): a Serial never started no longer hangs the sketch`
- **Set-up:** A Mega, with or without the shield, and two sketches. The first creates a `SerialLogger`, never calls `Serial.begin()`, logs `logger.infoF(F("early"))` and then three lines of 80 characters, and switches the LED on pin 13 on with `pinMode()` and `digitalWrite()` as the last statement of `setup()`. The second is the first with `Serial.begin(115200)` and `logger.infoF(F("started"))` after the three lines, and the serial monitor open.
- **Expected:** First sketch: the LED comes on. Second sketch: the LED comes on, and the monitor shows `[INFO] early` and `[INFO] started`, with none of the long lines.
- **Source:** `SerialLogger::_logFormatted()` and `SerialLogger::write(uint8_t)` in `src/SerialLogger.cpp`, which ask `Serial.availableForWrite()` while the transmitter of USART0 is off. That the core keeps 64 bytes for a port that is off, one in UDR0 and 63 in its ring, that `availableForWrite()` tells the room in the ring, that the write behind a full ring does not return and that the kept bytes go out with the first write after `Serial.begin()` is read from `HardwareSerial.cpp` of the AVR core 1.8.7 and modelled in the host test; it was not seen on a board. The first sketch of the entry on `Serial` without `Serial.begin()` above tells whether the core stops there at all.
- **Result:**

### An empty graphics cell 0xC0 in a capture

- **Commit:** `fix(utils): the empty graphics cell 0xC0 reads as a space`
- **Set-up:** A Model I with the lower-case modification and a card in the shield. A sketch with `#include <SDCard.h>` that takes the bus, calls `video.clsRaw(0xC0)`, writes the four codes 0x80, 0xC0, 0xC1 and 0xBF with `video.writeRaw(0, 0, codes, 4)`, prints `Model1.readMemory(0x3C01)` in hex and the string of `video.read(0, 0, 4, false)` (then frees it), and calls `video.captureToSD("CAP.TXT")`. Read `CAP.TXT` on a PC.
- **Expected:** `readMemory(0x3C01)` prints 0xC0. The screen is blank but for one block in the third cell and a full cell in the fourth. The read prints two spaces and `##`, and `CAP.TXT` holds the same first row followed by rows of spaces, where it held rows of `#` on the commit before.
- **Source:** `videoCharacterToLocal()` in `src/utils.cpp`. That bit 6 of a graphics code draws no block and that the lower-case modification keeps it in video memory is how the machine and the modification are described; neither was seen on a Model I for this library.
- **Result:**

### A FAT16 card pulled below the top folder

- **Commit:** `fix(FileBrowser): a pulled card shows No SD card at the top folder`
- **Set-up:** `examples/UI/FileBrowser/SimpleFileBrowser` with a FAT16 card (2 GB or less, formatted FAT16) that has a folder at its top. Enter the folder, pull the card and press SELECT on `..`; then put the card back and press SELECT once more.
- **Expected:** "No SD card" in place of the listing, with `[S] Retry` in the footer, and the header still names the folder. With the card back, SELECT lists that folder again; SELECT on `..` then lists the top folder.
- **Source:** `FileBrowser::_showDirectory()` in `src/FileBrowser.cpp`. That the top folder of a FAT16 card opens and is peeked at from the block the SD library still holds is read from the SD library and modelled in the host test; no card was pulled on a board.
- **Result:**

### A direction held through a dialog is not repeated after it

- **Commit:** `fix(input): a direction held through a dialog is not repeated after it`
- **Set-up:** `examples/UI/MenuScreen/ComprehensiveMenu` on a panel of the shield, with `M1Shield.activateJoystick();` added to `setup()` after `M1Shield.begin()`: the sketch does not activate the joystick. Three runs: select "Reset to Demo", open its confirmation with RIGHT and keep RIGHT held, answer with LEFT (Cancel) and keep RIGHT held for 2 seconds more; open it with the stick pushed right and hold the stick there in the same way; and `examples/UI/ConsoleScreen/ComprehensiveConsole` in `PAGING_WAIT_BOTH`, with DOWN held from before a page fills until 2 seconds after it was turned by its timeout.
- **Expected:** In each run the held button or direction does nothing after the dialog was answered or the page was turned: the confirmation does not open again, and the console gets no Down. Let go and pressed again, it acts once, as before. Up or Down pressed for the first time while the confirmation shows moves the selection once the confirmation is answered.
- **Source:** `ContentScreen::alert()`, `ContentScreen::confirm()` and `ConsoleScreen::_waitForPagingIfNeeded()`, which call `M1Shield.dropHeldInput()` as their wait begins and as it ends. Checked in the host test with the buttons and the stick on the tape; not tried with a real stick and real buttons.
- **Result:**

### A slightly off-axis push of the stick steps a menu once

- **Commit:** `fix(input): an off-axis stick push steps a list once`
- **Set-up:** `examples/UI/MenuScreen/SimpleMenu` with the joystick active and a `SerialLogger`, then `examples/UI/ButtonScreen/SimpleButtonScreen`. Push the stick up and down about 20 to 30 degrees off vertical and let it spring back, ten times each way, at the speed of a thumb, then the same quickly; on the row of buttons push left and right about 20 to 30 degrees off horizontal. Then hold the stick off-axis for 2 seconds.
- **Expected:** Every push and release moves the selection by one item, where before this commit it could move two or three. The stick held off-axis moves it once and then repeats after 400 ms and every 120 ms, as a straight push does. A push straight into a diagonal right after one that went up moves the selection once more.
- **Source:** `ContentScreen::_itemStepOf()` and `ContentScreen::loop()` in `src/ContentScreen.cpp`, which take a turn to the neighbouring direction within one push as no step and end the push when `M1Shield.isJoystickCentered()` says the stick is at the center. The readings were played through the kernel in the host test; whether a real stick at the speed of `M1Shield.loop()` crosses into the diagonal, and how often, was not measured.
- **Result:**

### A started Serial2 at `Model1.begin()`

- **Commit:** `feat(model1): begin() warns when a serial port holds bus pins`
- **Set-up:** The shield, without a Model I on its edge connector, and a sketch with a `SerialLogger` set on `Model1`. First run: `Serial.begin(115200)`, `Serial2.begin(9600)`, then `Model1.begin()`. Second run: the same without `Serial2.begin()`. Third run: `Serial2.begin(9600)`, `Model1.begin()`, and only then `Model1.setLogger(logger)`. A meter or a scope on pin 16 (MUX) in the first run.
- **Expected:** The first and the third run log `Model1: begin(): Serial2 is started, and its pins 16 and 17 carry MUX and DETECT_5V; call Serial2.end()`, once, and pin 16 sits high, driven by the transmitter, although `begin()` made it an input. The second run logs no such line.
- **Source:** `Model1Class::_logBeginWarnings()` in `src/Model1.cpp`, which reads TXEN and RXEN in UCSR1B, UCSR2B and UCSR3B. That a transmitter that is on drives its TX pin and a receiver that is on holds its RX pin an input, whatever DDR says, is read from the data sheet of the ATmega2560; it was not seen on a board.
- **Result:**

### An SSD1306 on I2C that does not answer

- **Commit:** `feat(display): Display_SSD1306 on I2C fails when no panel answers`
- **Set-up:** A sketch that gives a `SerialLogger` to `M1Shield.setLogger()`, calls `M1Shield.begin(displayProvider)` with `Display_SSD1306 displayProvider(false);` and prints what it returns, Serial Monitor at 115200 baud. Three runs: an SSD1306 of 128 x 64 at 0x3C on J5 (SCL 21, SDA 20; the lines carry 5 V, see [Shield Headers](../../docs/PinMapping.md#shield-headers)); nothing on J5; the same panel at 0x3C and the sketch with `Display_SSD1306 displayProvider(false, 0x3D);`.
- **Expected:** First run: `true`, the log line `M1Shield: begin(): display 'SSD1306 128x64 I2C' initialized (128x64), ...`, and the panel shows what the sketch draws, as before this change. Second and third runs: `false` and `M1Shield: begin(): display 'SSD1306 128x64 I2C' not added; cannot create the panel; library <version>` (before 2.5.0 without the version), and the sketch runs on. Note how long `begin()` takes in each run.
- **Source:** `Display_SSD1306::create()` in `src/Display_SSD1306.h`, which asks the address with an empty transmission after the driver's `begin()`, the call that pulses the reset pin. That `Wire.endTransmission()` returns 2 for an address that nobody acknowledges is read from `twi.c` of the AVR core 1.8.7. Compiled only; no SSD1306 was at hand.
- **Result:**

### The bus features the Comprehensive examples show

- **Commit:** `feat(examples): bus features without a demo get one`
- **Set-up:** A Model I with Level II ROMs and its screen, switched on in the power order, and Serial Monitor at 115200 baud. Run `examples/Model1/Video/ComprehensiveVideo` to its seventh step; `examples/Model1/Keyboard/ComprehensiveKeyboard`, holding SHIFT through one of its diagnostics; `examples/Model1/Cassette/ComprehensiveCassette` with a recorder on the remote and its earphone output on the cassette input, once with a tape playing and once without; `examples/Model1/Model1/ComprehensiveModel1`, `examples/Model1/RAM/ComprehensiveRAM` and `examples/Model1/ROM/ComprehensiveROM` to their region, diagnostics and content steps; and `examples/Model1/ROM/ROMDumper` with a FAT32 card, reading `VIDEO.BIN` on a computer.
- **Expected:** ComprehensiveVideo: the screen is blank but for row 8, which shows the 64 graphics characters from the empty cell to the full block, and Serial prints `Raw codes in row 8: 80 81 82 83 84 85 86 87` and `The same cells as text: ' #######'`. ComprehensiveKeyboard: `Key matrix, rows 0-7: 00 00 00 00 00 00 00 00` with no key down; with SHIFT held the last row reads `01`, `Row 7, SHIFT in bit 0: 0x01` and `SHIFT down now: yes`, and no press or release is missed around the print. ComprehensiveCassette: the motor runs for about 100 ms, `Remote active: yes while on, no after deactivateRemote()`, and `Cassette input:` counts set reads with the tape playing; note the count without it. ComprehensiveModel1: `TEST* pin: LOW, WAIT* pin: HIGH`; in `Line levels` bit 28 (TEST\*) is 0 and in `Line directions` it is 1. ComprehensiveRAM: `Quick test (256 bytes): PASS` for the three regions, and video memory as it was afterwards. ComprehensiveROM: `Walked ROM A in 64 blocks: 4096 bytes, sum 0xB078, as getChecksum() gives it` for Level II 1.3. ROMDumper: six `written` lines; `VIDEO.BIN` has 1024 bytes, the codes of the screen as it was, 64 to a row.
- **Source:** the seven sketches. The bus cycles in the three sketches the bus gate builds are the same instructions as on the commit before. The Patchbay benches of the seven sketches printed the lines above, apart from SHIFT, the recorder and the tape, which the benches do not drive: 0 of 6273 reads were set there. Nothing was run on a Model I.
- **Result:**

### The log lines of a Model I that is off, and of WAIT* in an interrupt request

- **Commit:** `fix(model1): log lines name the held lines, WAIT* and an empty ROM A`
- **Set-up:** A Model I with Level II ROMs and Serial Monitor at 115200 baud. First run: `examples/Model1/ROM/ComprehensiveROM` with the Model I switched off, past its wait for pin 17. This run takes the bus of a Model I that is off, which the [Power Order](../../docs/PinMapping.md#power-order) forbids, because the line about an empty ROM A needs a take: keep it short, switch the Arduino off as soon as the two lines have appeared, and do not switch the Model I on while the sketch runs. Second run, with the Model I switched on: a sketch with a `SerialLogger` set on `Model1` that calls `Model1.begin()`, `Model1.activateTestSignal()`, `Model1.activateWaitSignal()`, `Model1.deactivateTestSignal()`, `Model1.triggerInterrupt(0xFF)` and then `Model1.deactivateWaitSignal()`.
- **Expected:** First run: `Model1: begin(): read low on the pull-up: TEST* WAIT* INT*; held low by another device, or the Model I is off`, and `ROM: identifyROM(): ROM A reads the same byte at every address (A=0xF000); no ROM answered: is the Model I on and the shield seated?`, with A=0xF000 or A=0x0000, and no warning that names four checksums. Second run: `Model1: triggerInterrupt(): no INT_ACK* within 1000 polls; WAIT* is active and holds the CPU`, and `triggerInterrupt()` returns `false`.
- **Source:** `Model1Class::_logBeginWarnings()` and `Model1Class::triggerInterrupt()` in `src/Model1.cpp`, and `ROM::identifyROM()` in `src/ROM.cpp`. That a Model I that is off holds the three lines low and reads one byte at every ROM address, and that a CPU held in a wait state never acknowledges, is read from the schematic and the Z80 timing diagrams; neither was measured. The poll loop of `triggerInterrupt()` is the same instructions as on the commit before.
- **Result:**

### The stick answers a confirmation

- **Commit:** `feat(ContentScreen): the stick's left and right answer confirm()`
- **Set-up:** `examples/UI/MenuScreen/ComprehensiveMenu` on a panel of the shield, with `M1Shield.activateJoystick();` added to `setup()` after `M1Shield.begin()`, and Serial Monitor at 115200 baud. On "Reset to Demo" open the confirmation with Select, once per run, and answer it: push the stick left and let it spring back; push it right; push it straight up and straight down, then press Left; push it up-left, and in another run down-right; push it left a little off the axis, so that it leans into up-left or down-left on its way. Then open the confirmation with the stick pushed right and hold the stick there for 2 seconds before you let it spring back and push it left. Last, run "Feedback demo" and push the stick in each direction while each of its alerts shows.
- **Expected:** Left and up-left answer Cancel (`Reset cancelled by user`), right and down-right answer Reset (the alert `Reset. Three items are now disabled.`), each at the moment of the push. Up and down leave the confirmation waiting until Left answers it. The off-axis push answers once and does not act on the menu afterwards. The stick held right since it opened the confirmation does not answer it; pushed left after it was let go, it answers Cancel. No direction of the stick dismisses an alert; any button, and the push of the stick, does. Note whether a diagonal push answers every time.
- **Source:** `ContentScreen::confirm()` and `ContentScreen::_pollStickSide()` in `src/ContentScreen.cpp`, which read the stick through `M1Shield.wasJoystickMoved()`, and since 2.4.1 through the step of the kernel for sides alone, see the 2.4.1 entry below. The readings were played through the kernel in the host test; not tried with a real stick.
- **Result:**

### The last input in the title bar, and the last frame of a target switched off

- **Commit:** `fix(examples): M1Shield and render-target demos show current state`
- **Set-up:** `examples/M1Shield/ComprehensiveM1Shield`, once with the ST7789 320x240 provider and once with `Display_SSD1306 displayProvider(false);` and the SSD1306 128x64 on J5 (the lines carry 5 V, see [Shield Headers](../../docs/PinMapping.md#shield-headers)): press each button and push the stick into each direction while `DIAGNOSTICS MODE` and while `PERFORMANCE MODE` is up. Then `examples/UI/RenderTargets/ComprehensiveRenderTargets` with Serial Monitor at 115200 baud: select the serial mirror, switch it off with SELECT and wait 5 seconds for its last frame. Last, with `SECOND_PANEL_PRESENT` set to `true` and a second panel wired as the README of the sketch says, switch the first panel off.
- **Expected:** ComprehensiveM1Shield: after `setup()` the title bar shows `Last: -` on 320x240 and `-` on the OLED, and each press or direction at once, on every page: `Last: Select`, `Last: Joy ^<` and so on, on the OLED `Select`, `Joy ^<`. Nothing overlaps the title, `M1Shield Comprehensive Analysis` on 320x240 and `M1 Analysis` on the OLED, or the status dot. ComprehensiveRenderTargets: the last mirror frame on Serial shows the row of the mirror with `[ ]`. The first panel, switched off, keeps a picture in which its own row reads `[ ]`, and the second panel shows the same.
- **Source:** `analyzeInputs()`, `drawAdvancedInterface()` and `drawLastInput()` in `ComprehensiveM1Shield.ino`, and `TargetsScreen::actionTaken()` and `TargetsScreen::_drawContent()` of `ComprehensiveRenderTargets`. The places in the title bar are worked out from characters of 6 pixels for the widths of the providers in the sketch, 128, 160, 240, 320 and 480; compiled only, not seen on a panel.
- **Result:**

### A text viewer and a console on a 1-bit panel with a background that lights the pixels

- **Commit:** `fix(TextFileViewer): text stays visible on a 1-bit panel` and `fix(ConsoleScreen): text stays visible on a 1-bit panel`
- **Set-up:** `examples/UI/TextFileViewer/SimpleTextFileViewer` with its SSD1306 lines in place of the ST7789 ones, written `Display_SSD1306 displayProvider(false);` (I2C at 0x3C; without `false` the provider is on SPI), an SSD1306 of 128 x 64 on J5 and `readme.txt` on the card, with `viewer->setBackgroundColor(0x4208);` in place of `0x0000`. Turn to a page with a line longer than the display, then press RIGHT. A second run with `viewer->setTextColor(0x0000);` and the background left at `0x0000`. A third run with `examples/UI/ConsoleScreen/SimpleConsole` on the same panel, `Display_SSD1306 displayProvider(false);` selected and `setConsoleBackground(0x4208);` in place of `0x0000` in `SimpleConsole.cpp`: let it print until a status message shows, press RIGHT, then MENU.
- **Expected:** First run: the content area is lit and the text, the status line at the bottom and the `<` marks in the left margin after RIGHT are dark on it. Before this change the area was one lit block. Second run: the text is lit on the dark area. Third run: the console area is lit, and every line is dark on it, in whichever color the sketch prints it: the welcome text, the tag of a status message, which on this panel has neither the gray time nor a line under it, and the `USER:` line after RIGHT, and again after MENU has cleared the console. Before this change the area was one lit block. In every run the header and the rest of the screen look as they do with the colors of the sketch.
- **Source:** `ContentScreen::_visibleTextColor()` in `src/ContentScreen.cpp`, with `rgb565TextColorOn()` of `src/utils.cpp`, as `TextFileViewer::_drawContent()` in `src/TextFileViewer.cpp` and `ConsoleScreen::write()` in `src/ConsoleScreen.cpp` take it. Checked in the host test on the 128 x 64 1-bit fake display only; not seen on a panel.
- **Result:**

### An empty card in a file browser

- **Commit:** `feat(FileBrowser): an empty top folder offers to read the card again`
- **Set-up:** `examples/UI/FileBrowser/SimpleFileBrowser` with a FAT32 card that holds nothing: formatted on Windows or with the formatter of the SD Association, since a Mac writes `.fseventsd` onto every card it mounts, which lists as `FSEVEN~1`. Press SELECT on "Folder is empty"; then pull the card, copy a text file onto it on a computer, put it back and press SELECT again. Then `examples/UI/FileBrowser/ComprehensiveFileBrowser`, item Logs, on a card whose folder `/logs` is empty.
- **Expected:** The empty card shows "Folder is empty" with `[S] Retry` in the footer as soon as it is listed. The first SELECT reads the card: the progress bar moves and the row stays. After the file was copied, SELECT lists it, with `[S] Open` in the footer. In ComprehensiveFileBrowser the empty `/logs` shows `[M] Back` and `[S] Retry`, and SELECT reads the card again. In an empty folder with a `..` entry the footer shows `[S] Open` and SELECT goes up, as before this commit.
- **Source:** `FileBrowser::_canReadAgain()`, `FileBrowser::actionTaken()` and `FileBrowser::_updateMenuItems()` in `src/FileBrowser.cpp`. The host test plays these steps on the fake card of `extras/test`; nothing was run on a board.
- **Result:**

### A card in the slot that the browser cannot use

- **Commit:** `feat(FileBrowser): an unreadable card is told from an empty slot`
- **Set-up:** `examples/UI/FileBrowser/SimpleFileBrowser` with the Serial Monitor at 115200 baud and its timestamps on. Four runs, each from a reset: an empty slot; an exFAT card, as an SDXC card of 64 GB or more comes from the shop; a card without a partition table or a file system; a FAT32 card. In each run press SELECT once the browser shows its message. In the exFAT run, then put the FAT32 card in and press SELECT again.
- **Expected:** Empty slot: "No SD card" about 2 seconds after the start, and each SELECT shows it again after about 2 seconds, not 4. exFAT card and card without a file system: "Card not FAT16/32", again after SELECT; after the swap to the FAT32 card SELECT lists its top folder, without a reset. FAT32 card: the listing as before. No run logs a line with `SD card status`; the warning `ContentScreen[File Browser]: _setErrorState(): '...' is shown in place of the content` names the text. "SD card not working" needs a card that answers and fails its initialisation: note it if a damaged card shows it.
- **Source:** `mountCard()` and `FileBrowser::_showDirectory()` in `src/FileBrowser.cpp`, and `SDCardClass::getStatus()` in `src/SDCard.cpp`. The host test plays the four states with a modelled card answer; what a real exFAT card or one without a file system answers to `Sd2Card::init()` and `SD.begin()` was not tried.
- **Result:**

### The bus classes log a failed allocation only with room on the stack

- **Commit:** `fix(model1): bus allocation failures log only with stack to spare`
- **Set-up:** The bus part of [A line about a failed allocation stays out of the heap](#a-line-about-a-failed-allocation-stays-out-of-the-heap), under Checks Owed by 2.2.0 Changes: with a logger on `Model1`, fill the heap until `Model1.getState()` fails with less than 800 bytes free, then free memory and call it again.
- **Expected:** As that entry says: no `cannot allocate` line under 800 bytes, and the next line about a failure that is logged comes behind the count of those that were skipped.
- **Source:** The `cannot allocate` lines of `Model1Class::readMemory()`, `getState()`, `getVersion()` and `printMemoryContents()`, `Video::read()` and `BusBase::_getState()`, guarded by `canLogAllocFailure()`. The check is filed under 2.2.0, whose entry names the sites; this entry gives the 2.4.0 change its place in this list.
- **Result:**

## Checks Owed by 2.4.1 Changes

2.4.1 closes items 2.4.0 left open: where the footer places hints that would nearly touch, how the stick answers a dialog when it leans from straight up or down into a diagonal, and the hints a display without a footer shows in an empty top folder. The host tests cover what they can model; none of these changes was run on a panel, a stick or a card for the release. Each entry names the subject of its commit, so that a change which fails its check can be found with `git log --grep` and reverted.

### The hex viewer's hints on a footer 240 pixels wide

- **Commit:** `fix(utils): footer labels that would nearly touch take equal slots`
- **Set-up:** `examples/UI/BinaryFileViewer/ComprehensiveBinaryFileViewer` with `Display_ST7789_240x240` selected in the sketch and the ST7789 of 240 x 240 on the shield. Pull the card and open a file from the menu, so that the viewer shows "No SD card".
- **Expected:** The footer shows `[M]Back`, `[^v]Page`, `[<>]Ends` and `[S]Retry`, each whole, with a gap of about two characters between neighbors. Before this change the last three touched, so that they read as one word. On the ST7789 of 320 x 240 the footer shows the four hints in full, as before.
- **Source:** `footerLabelSlot()` in `src/utils.cpp`, which `ContentScreen::_drawFooterHints()` uses for every row of hints and labels. The places are worked out in the host test on a fake panel of 240 x 240; not seen on a panel.
- **Result:**

### A push of the stick that leans from straight up or down into a diagonal

- **Commit:** `fix(input): a stick push that leans from straight up or down into the diagonal beside it answers confirm() and turns a console page`
- **Set-up:** `examples/UI/MenuScreen/ComprehensiveMenu` on a panel of the shield, with `M1Shield.activateJoystick();` added to `setup()` after `M1Shield.begin()`, and Serial Monitor at 115200 baud. On "Reset to Demo" open the confirmation with Select, once per run, and answer it: push the stick straight up and then lean it into up-left without letting go; in another run push it straight down and lean it into down-right; in a third push it up and hold it there while you open the confirmation, then lean it into up-left, let it go and press Left. Then `examples/UI/ConsoleScreen/ComprehensiveConsole` with the same line added, at a page that waits for its turn: push the stick up and lean it into up-right.
- **Expected:** Up leaned into up-left answers Cancel (`Reset cancelled by user`) at the lean, and down leaned into down-right answers Reset at the lean; straight up or down alone still leaves the dialog waiting. The stick held up since before the dialog does not answer it when it leans; Left then answers Cancel. Nothing of a push acts on the menu after the dialog has closed. On the console page, up leaned into up-right turns the page at the lean.
- **Source:** `inputStickStep()` with `sidesOnly` in `src/InputKernel.cpp`, which `M1ShieldClass::_wasJoystickMovedAside()` in `src/M1Shield.cpp` calls for `ContentScreen::_pollStickSide()`. The readings were played through the kernel and the screens in the host test; not tried with a real stick, whose path from straight up into a diagonal may cross the center band on the way.
- **Result:**

### The hints of an empty top folder on a small display

- **Commit:** `feat(FileBrowser): a display without a footer shows the hints of an empty top folder`
- **Set-up:** `examples/UI/FileBrowser/SimpleFileBrowser` with its SSD1306 lines in place of the ST7789 ones, written `Display_SSD1306 displayProvider(false);` (I2C at 0x3C; without `false` the provider is on SPI), and an SSD1306 of 128 x 64 on J5 (the lines carry 5 V, see [Shield Headers](../../docs/PinMapping.md#shield-headers)), with a FAT32 card that holds nothing (formatted on Windows or with the formatter of the SD Association; a Mac writes `.fseventsd` onto it). Press SELECT once the browser shows its row; then pull the card, copy a text file onto it on a computer, put it back and press SELECT again. Then `examples/UI/FileBrowser/ComprehensiveFileBrowser` on the same panel, with the same `Display_SSD1306 displayProvider(false);`, item Logs, on a card whose folder `/logs` is empty.
- **Expected:** SimpleFileBrowser shows "Folder is empty" and, on the line under it, `[S]Retry`, both readable, the line not cut. The first SELECT reads the card and the two lines stay. After the file was copied, SELECT lists it and the line of hints is gone. In ComprehensiveFileBrowser the empty `/logs` shows `[M]Back [S]Retry` under its row, and SELECT reads the card again.
- **Source:** `FileBrowser::_drawEmptyTopHints()` in `src/FileBrowser.cpp`, with `MenuScreen::ROW_SMALL_HEIGHT`; since 2.5.0 `FileBrowser::_drawFooter()` draws the line again when its hints change. The host test draws it on fake panels of 128 x 64 and 160 x 128; not seen on a panel.
- **Result:**

## Checks Owed by 2.5.0 Changes

2.5.0 comes from the fifth review of the whole library. The host tests cover what they can model; none of these changes was run on a Model I, a panel, a stick or a card when it was made. Each entry names the subject of its commit, so that a change which fails its check can be found with `git log --grep` and reverted.

### A log buffer keeps 512 bytes between its lines and the stack

- **Commit:** `fix(LoggerScreen): a kept log line leaves the stack its headroom`
- **Set-up:** `examples/UI/LoggerScreen/SimpleLoggerScreen` on a panel of the shield, with Serial Monitor at 115200 baud and the sketch changed: the logger kept in a global, `logger->setLogBufferSize(200);` in `setup()` before `M1Shield.setScreen(logger);`, and in `loop()` a line of 80 characters with a running number logged every 50 ms, every 100th line followed by a print of `freeMemory()` (declared in `utils.h`) and `getLogBufferCount()`. Let it run for 2,000 lines.
- **Expected:** `freeMemory()` falls while the buffer fills and stays above 512 bytes from then on, `getLogBufferCount()` stops growing below 200 (200 lines of 81 bytes do not fit the 8 KB), and the sketch keeps running: no reset, no garbled line on the panel. Before this change the buffer took lines until `freeMemory()` was below 128, and the drawing of a line could overwrite the block it had just kept.
- **Source:** `LoggerScreen::_addToBuffer()` and `setLogBufferSize()` in `src/LoggerScreen.cpp`, with `heapBlockClearOfStack()` and `heapHasRoom()` in `src/utils.cpp`. The host test plays the room between the heap and the stack; where the blocks land on the ATmega, and how deep the drawing of a line reaches, was not measured.
- **Result:**

### `activateTestSignal()` while the CPU of a Model I that is on is in reset

- **Commit:** `fix(model1)!: activateTestSignal() refuses while a powered Model I holds SYS_RES*`
- **Set-up:** `examples/Model1/Model1/ComprehensiveModel1`, which attaches a logger to `Model1`, with Serial Monitor at 115200 baud and a logic analyser on A0 to A3 (Mega pins 22 to 25) and TEST* (Mega pin 47). First without a Model I: J1 pin 40 (edge pin 39, DETECT_5V) to +5V through 1 kOhm, and J1 pin 1 (edge pin 2, SYS_RES*) to ground through 1 kOhm, so that pin 17 reads HIGH and SYS_RES* LOW; then the same with SYS_RES* to +5V through 1 kOhm. Then on a Model I with the TEST modification: a sketch that calls `Model1.begin()`, waits until `Model1.isPowered()` is `true`, and then calls `Model1.activateTestSignal()` every millisecond until it returns `true`, printing `millis()` at each refusal. Switch the Arduino on and the Model I right after it; the sketch takes no bus while pin 17 reads LOW.
- **Expected:** With SYS_RES* low the sketch logs `Model1: activateTestSignal(): SYS_RES* is active and the CPU is in reset; call it again once the Model I runs`, the call returns `false`, and TEST* and the address lines do not move. With SYS_RES* high the call takes the bus as before. On the Model I the refusals start once pin 17 reads HIGH and end with the reset, about 100 ms later; the take that follows finds the Model I running, and the Model I runs on after `deactivateTestSignal()`. Patchbay's Model I drives SYS_RES* HIGH whenever it is on, has its ROM images and is out of reset, so the Model1 benches still take the bus; it holds SYS_RES* LOW for 91 ms after power-on, while its RESET button is pressed and for 42 ms after, while its CPU is halted and, without ROM images, always.
- **Source:** `Model1Class::activateTestSignal()` in `src/Model1.cpp`, which reads pin 17 and then SYS_RES* after the warnings and before TEST* is asserted. That a CPU in reset gives no /BUSAK follows from the Z80 manual; that SYS_RES* is low exactly while the CPU is in reset, and how long the reset at power-on lasts on a Model I, was not measured.
- **Result:**

### ROMDumper waits for the Model I, then refuses

- **Commit:** `fix(examples)!: ROMDumper waits for the Model I like the other Model1 sketches, then refuses rather than dump an unpowered bus`
- **Set-up:** `examples/Model1/ROM/ROMDumper` on the shield with a FAT32 card that holds the six files of an earlier run, and Serial Monitor at 115200 baud. First run, from both machines off: the shield on a Model I with Level II ROMs and +5V on edge pin 39; switch the Arduino on and the Model I 5 seconds later, and open the Serial Monitor before the Model I is on. Second run: the shield without a Model I on J1, with J1 pin 40 (edge pin 39, DETECT_5V) to ground through 10 kOhm; switch the Arduino on and leave it for 15 seconds. Read the card on a computer after each run.
- **Expected:** First run: `Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on`, then about 2 seconds after the Model I is switched on the six `written` lines, without a reset, and the files hold the ROMs as in "ROMDumper on a card". Second run: the same first line, and 10 seconds later `Pin 17 still reads LOW: the Model I appears to be off, unless pin 17 is not wired to edge pin 39 or this Model I has no +5V there. Nothing is dumped; switch the Model I on and press reset.`; no line follows, and the six files are those of the first run, with their sizes and times. Before this change the first run printed the refusal at once and dumped nothing until a reset.
- **Source:** `setup()` of `examples/Model1/ROM/ROMDumper/ROMDumper.ino`, which waits as the other Model1 examples do and returns before `Model1.begin()` where they take the bus. When pin 17 crosses the HIGH threshold of the Mega, and whether 2 seconds cover the start of a Model I, were not measured, as for those examples. The Patchbay bench of the sketch has a Model I of revision E that is on from the start, so the sketch does not wait there.
- **Result:**

### A dump and a capture after a card that could not be mounted

- **Commit:** `fix(model1, video): a dump or a capture goes on once the card status has mounted the card`
- **Set-up:** A Model I switched on, the shield with a blank card or an exFAT card without a partition table, a FAT32 card at hand and Serial Monitor at 115200 baud. A copy of `examples/Model1/ROM/ROMDumper` whose `loop()` runs the six dumps again for every character that arrives on Serial, and a sketch of your own that takes the bus with a `SerialLogger` on `Model1` and calls `Video video; video.captureToSD("SCREEN.TXT")` for every character. Run each sketch with the blank card, send a character, swap in the FAT32 card without a reset and send another. Repeat with `Model1.setLogger(logger)` removed from both. Send a third character to the capture sketch.
- **Expected:** With the blank card every call fails, with `cannot mount the SD card (no FAT volume)` in the log where a logger is set. After the swap the first run writes all six files and the capture writes `SCREEN.TXT`, with a logger and without; the line `cannot mount the SD card (card mounted)` never appears. The third capture appends to `SCREEN.TXT` after an empty line. Before this change the first call after the swap failed with `(card mounted)` where a logger was set, and every call failed until reset where none was.
- **Source:** `Model1Class::dumpMemoryToSD()` in `src/Model1.cpp` and `Video::captureToSD()` in `src/Video.cpp`, with `SDCardClass::getStatus()` in `src/SDCard.cpp`. That `SD.begin()` fails on every card while the SD library holds block 0 of a card it could not mount follows from the SD library's code and the host test of `getStatus()`; it was not seen on a card for these two calls. The bus cycles of the dumps are the same instructions as before.
- **Result:**

### The hints of an error on a small display

- **Commit:** `fix(screens): the hint line under an error or an empty folder keeps whole hints and shows them all on small panels`
- **Set-up:** `examples/UI/FileBrowser/SimpleFileBrowser` with the SSD1306 provider selected, a 128x64 SSD1306 on the shield and a FAT32 card that holds a file of more than one page and one with lines longer than 21 characters. Open the first file in the hex viewer and pull the card, press DOWN, and read the panel. Then post a notification over it: a copy of the sketch that calls `notify("Saved", 10000)` on the open viewer when a character arrives on Serial. Repeat with the text viewer: scroll right, pull the card, press DOWN. Where a 160x128 ST7735 is at hand, the same on it.
- **Expected:** On 128x64 the hex viewer shows `No SD card`, and under it `[M]Back [^v]Page` over `[<>]Ends [S]Retry`, each centred, no hint cut and no `...`. While the notification shows, the line reads `[M]Back [S]Retry` above the band, and the two lines stand again when it goes. The text viewer shows `[M]Back [^v]Page` over `[<>]Scroll [S]Auto`. On 160x128 the hex viewer shows `[M]Back [^v]Page [<>]Ends` over `[S]Retry`. Every line is readable and clear of the message and of the band.
- **Source:** `ContentScreen::_drawHintLine()` in `src/ContentScreen.cpp`, with `hintTexts()` in `src/utils.cpp`. The host test draws the lines on fake panels of 128 x 64 and 160 x 128; not seen on a panel.
- **Result:**

### Menu on a console page that waits for its timeout

- **Commit:** `fix(ConsoleScreen): Menu ends a timed page wait, and a button held through a wait stays out`
- **Set-up:** `examples/UI/LoggerScreen/SimpleLoggerScreen` with its SSD1306 lines in place of the ST7789 ones, written `Display_SSD1306 displayProvider(false);` (I2C at 0x3C; without `false` the provider is on SPI), and an SSD1306 of 128 x 64 on J5 (the lines carry 5 V, see [Shield Headers](../../docs/PinMapping.md#shield-headers)); where none is at hand, the ST7789 320x240. The sketch changed: `setPagingMode(PAGING_WAIT_TIMEOUT)` and `setBackScreen()` with a factory that builds a `MenuScreen`, and in `loop()` a line logged every 100 ms, so that the page fills and the prompt counts down. Tap MENU while the prompt shows `Next in 5s`. Then remove the back screen, fill the page again, press DOWN during the countdown and hold it until a second after the page has turned.
- **Expected:** The tap of MENU leads to the menu within one pass of `loop()`, well before the countdown ends, and no line is drawn on the cleared console before the menu comes. Without a back screen MENU does nothing and the page turns at the end of the countdown; the DOWN held past it does nothing on the next page, and acts again once it has been let go and pressed anew.
- **Source:** `ConsoleScreen::_pollPaging()`, `write()` and `loop()` in `src/ConsoleScreen.cpp`. The host test plays the buttons on a tape; not seen on a panel.
- **Result:**

### Console examples on a 128x64 OLED

- **Commit:** `fix(examples): the console sketches fit the 128x64 and 160x128 panels`
- **Set-up:** `examples/UI/ConsoleScreen/SimpleConsole`, `examples/UI/ConsoleScreen/ComprehensiveConsole` and `examples/UI/ButtonScreen/ComprehensiveButtonScreen`, each with its SSD1306 lines in place of the ST7789 ones, written `Display_SSD1306 displayProvider(false);` (I2C at 0x3C; without `false` the provider is on SPI), and an SSD1306 of 128 x 64 on J5 (the lines carry 5 V, see [Shield Headers](../../docs/PinMapping.md#shield-headers)). SimpleConsole: let the welcome text run, wait for six statuses, then press each button. ComprehensiveConsole: let the intro move on, then step through the modes with DOWN. ComprehensiveButtonScreen: open Audio and press UP twice, then MENU; open Info, then MENU; open About. Where a 160x128 ST7735 is at hand, the same on it.
- **Expected:** No fixed text breaks inside a word. SimpleConsole: the welcome text waits two times for its five seconds; then each status is one tagged line without a timestamp, a full page is cleared by the next line without a prompt, and every button prints its line at once. ComprehensiveConsole: the first text waits two times; each heading and its first lines fit their rows, the palette stands on four rows; the running lines take two or three rows. ComprehensiveButtonScreen: Audio shows `Audio Settings`, `Status: ON`, `[^v] Toggle` and `[M] Back` without a prompt, and each UP shows the new status at once; Info shows `Current settings:`, the six settings on three lines and `[M] Back` on one page, and MENU leaves at once; About shows its three lines and `[M] Back`. On 160x128 the same, with fewer pages.
- **Source:** `_showWelcomeMessage()`, `_addStatusMessage()` and `loop()` in `SimpleConsole.cpp`; `_executeOnce()`, `_showModeMenu()` and `_showColorPalette()` in `ComprehensiveConsole.cpp`; `InfoScreen`, `SettingsScreen` and `AboutScreen` of ComprehensiveButtonScreen. Counted against the 21 columns and five lines of a page with a model of the console's line breaks; no bench has an OLED, and none was run on a panel.
- **Result:**

### A String without text in the bus layer

- **Commit:** `fix(model1, rom, video): a String without text is logged as a failed allocation behind isSet()`
- **Set-up:** A Model I that is on, with the TEST modification, a FAT32 card in the slot and Serial Monitor at 115200 baud. A sketch with `#include <SDCard.h>` and a `SerialLogger` given to `Model1`, a `Video` and a `ROM`, that takes the bus and calls each of the six `String` forms once with `String((const char *)nullptr)` and once with `String("DUMP.BIN")`: `Model1.dumpMemoryToSD(0x3C00, 16, s)`, `rom.dumpROMToSD(0, s)`, `rom.dumpAllROMsToSD(s)`, `video.cls(s)`, `video.print(0, 0, s)` and `video.captureToSD(s)`, printing what each returns. A second run fills the heap with blocks of 16 bytes until one is refused, calls `Model1.dumpMemoryToSD(0x3C00, 16, String("SCR") + 1 + ".BIN")`, whose name then finds no memory, frees the blocks and calls it with `String((const char *)nullptr)`.
- **Expected:** First run: each call with the empty `String` returns `false` and logs one line, such as `Model1: dumpMemoryToSD(): a String argument has no text, as when it found no memory` and `Video: print(): a String argument has no text, as when it found no memory`, and no line that ends in `is null`; the bus and the card are not touched for it. Each call with a name returns as before this change. Second run: the first call returns `false`, logs nothing and the sketch runs on; the line of the call after the blocks were freed comes behind `utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: 1`.
- **Source:** `Model1Class::_logNoStringText()` and `dumpMemoryToSD(String)` in `src/Model1.cpp`, `dumpROMToSD(String)` and `dumpAllROMsToSD(String)` in `src/ROM.cpp`, `cls(String)`, `print(x, y, String)` and `captureToSD(String)` in `src/Video.cpp`. No example calls these forms: a scratch sketch built with and without a logger, and the objdump of its bus functions, show that only these forms and the three name copies of the `F()` forms changed; it was not run on a board.
- **Result:**

### A followed file in the top folder of a FAT16 card

- **Commit:** `fix(TextFileViewer): auto-paging notices a pulled card when the file sits in the top folder of a FAT16 card`
- **Set-up:** `examples/UI/TextFileViewer/ComprehensiveTextFileViewer` on the ST7789 320x240, and a FAT16 card of 2 GB or less with `DEBUG.LOG` in its top folder, written by `SDCardLogger` (8.3 name, no long-name entry), among the first 16 entries of the folder. Open "View DEBUG.LOG", which follows the file with auto-paging on, and wait 2 s. Pull the card and wait 5 s. Put it back after appending a line to `DEBUG.LOG` on a PC, press DOWN and wait 2 s.
- **Expected:** `No SD card` in place of the page within about 3 s of the pull: the check that reads a byte of the file fails, and the remount that names the cause takes its 2 s. Nothing more is drawn while the card is out. With the card back, DOWN reads it again, and the next check shows the last page with the new line. Before this change the viewer kept the old last page with the card out, and did not show the new line.
- **Source:** `TextFileViewer::_checkFileUpdate()` in `src/TextFileViewer.cpp`. The host test models a FAT16 card that does not answer and still finds the entries of its top folder; that the SD library 1.3.0 does so from the block it holds was read in its source (`SdFile::openRoot()`, `SdVolume::cacheRawBlock()`), not seen on a card.
- **Result:**

### A text viewer and a hex viewer on a card they cannot use

- **Commit:** `feat(files): the viewers ask the card what it is, as the browser does`
- **Set-up:** `examples/UI/TextFileViewer/SimpleTextFileViewer` and `examples/UI/BinaryFileViewer/SimpleBinaryFileViewer`, each with the Serial Monitor at 115200 baud and its timestamps on, and the files the sketches read on a FAT32 card. Four runs of each, each from a reset: an empty slot; an exFAT card, as an SDXC card of 64 GB or more comes from the shop; a card without a partition table or a file system; the FAT32 card. In the empty-slot run, press DOWN (text viewer) or SELECT (hex viewer) once the message shows. In the exFAT run and in the run without a file system, put the FAT32 card in once the message shows and press DOWN or SELECT.
- **Expected:** Empty slot: "No SD card" about 2 seconds after the start, and again about 2 seconds after each press, not 4. exFAT card and card without a file system: "Card not FAT16/32"; after the swap to the FAT32 card the press shows the first page of the file, without a reset. FAT32 card: the file as before. Before this change both viewers said "No SD card" for the exFAT card and the card without a file system, and after the swap every press said it again until reset. "SD card not working" needs a card that answers and fails its initialisation: note it if a damaged card shows it.
- **Source:** `TextFileViewer::_openFile()` in `src/TextFileViewer.cpp`, `BinaryFileViewer::_loadCurrentPage()` in `src/BinaryFileViewer.cpp`, `cardStatusText()` in `src/utils.cpp` and `SDCardClass::getStatus()` in `src/SDCard.cpp`. The host test plays the states with a modelled card answer and a fake card whose `SD.begin()` fails until `SdVolume::cacheClear()` runs; what a real exFAT card or one without a file system answers was not tried with the viewers.
- **Result:**

### A screen that is not on the heap

- **Commit:** `feat(M1Shield): setScreen() never deletes a screen that is not on the heap`
- **Set-up:** A copy of `examples/UI/MenuScreen/SimpleMenu` with a `SerialLogger` on `M1Shield` (attached before `begin()`), the Serial Monitor at 115200 baud, and its menu made as a global object, `SimpleMenu mainMenu;`, handed over with `M1Shield.setScreen(&mainMenu)`. An item of the menu sets a screen made with `new (std::nothrow)` whose MENU returns `&mainMenu` through `setScreen()` again, and `loop()` prints `freeMemory()` every 2 s. Switch between the two screens 50 times.
- **Expected:** Each `setScreen(&mainMenu)` logs `M1Shield: setScreen(): screen 'Simple Menu' is not on the heap: it is taken and never deleted, and a local one is gone once its function returns; make screens with new`. The menu opens again after each switch, its items intact; the free memory goes back to the same figure each time the menu shows, and the sketch does not hang or reset. Before this change the first switch away from the menu handed its global address to `free()`, after which the heap was corrupt.
- **Source:** `M1ShieldClass::setScreen()`, `M1ShieldClass::_deleteScreen()` and `isHeapBlock()` in `src/M1Shield.cpp`, which reads avr-libc's `__malloc_heap_start` and `__brkval`. The host test names a block as not on the heap through a seam of the stub; the bounds of the heap on the board were not tried.
- **Result:**

### A panel starts blank

- **Commit:** `feat(M1Shield): begin(provider) and addDisplay() start a panel blank`
- **Set-up:** `examples/M1Shield/SimpleM1Shield`, which reads the card status before it draws, with the ST7789 320x240 and an empty card slot; `examples/UI/LoggerScreen/ComprehensiveLoggerScreen`, which waits 2 s before its first screen, with an I2C SSD1306 selected; and `examples/Model1/ROM/ROMDumper`, which starts the display only to hold its chip select and never draws. Run each after a cold start, and again after the reset button while it shows a picture. A copy of `examples/UI/RenderTargets/ComprehensiveRenderTargets` with a second panel added with `addDisplay()` five seconds after `setup()` has drawn the first.
- **Expected:** Each panel is black within a moment of `begin(provider)`, with no noise after the cold start and no frozen picture of the run before the reset, until the first screen draws; ROMDumper's panel stays black. The added panel turns black when it is added, and shows the screen with the next pass. Note how much longer the start takes on the TFT (about 150 ms expected) and on the OLED.
- **Source:** `DisplayRenderTarget::begin()` in `src/DisplayRenderTarget.cpp`, which `M1ShieldClass::_initPanel()` in `src/M1Shield.cpp` calls. The host test checks the fill and the push after the panel is created; what a panel shows between power-up and that push, and the time the fill takes, were not seen on a board.
- **Result:**

### A muted logger does not use up the warnings of `activateTestSignal()`

- **Commit:** `fix(model1): activateTestSignal() spends its once-per-begin warnings only on a logger that takes them`
- **Set-up:** The shield without a Model I on J1, with J1 pin 40 (edge pin 39, DETECT_5V) and J1 pin 34 (edge pin 33, WAIT*) each to ground through 10 kOhm, and Serial Monitor at 115200 baud. A sketch with a `SerialLogger` given to `Model1` that calls `Model1.begin()` (no refresh timer), then `logger.mute()`, `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()`, then `logger.unmute()`, `Model1.activateTestSignal()` and `Model1.deactivateTestSignal()`, and a third take and release after that. A second run with `logger.setMinimumLevel(ILogger::LOGGER_LEVEL_ERROR)` in place of `mute()` and `logger.setMinimumLevel(ILogger::LOGGER_LEVEL_INFO)` in place of `unmute()`.
- **Expected:** In both runs `begin()` warns of WAIT* as before, the first take logs nothing, and the second logs the three warnings of `activateTestSignal()` once each: `read low on the pull-up: WAIT*`, `no memory refresh` and `DETECT_5V (pin 17) reads low`; the third take logs none of them. Before this change the second take logged none either, as the first had used them up.
- **Source:** `Model1Class::activateTestSignal()` in `src/Model1.cpp`, which asks `ILogger::accepts()` for a warning before it reads the lines and sets the warning's bit. The objdump of the take from `_setTestSignal(true)` on is unchanged; the sketch was not run on a board.
- **Result:**

### Selection steps of the demo lists draw over the old picture

- **Commit:** `fix(examples): demo lists redraw only the rows that change`
- **Set-up:** An SPI TFT of 320x240 (ST7789 or ILI9341), and an SSD1306 for the last part, on J5 with `Display_SSD1306 displayProvider(false);` or on J4 with `Display_SSD1306 displayProvider;`. Three sketches in turn, each with UP or DOWN held down for a few seconds, then pressed one step at a time: the list of demos of `examples/UI/Screen/ComprehensiveScreen`; the Main Menu and the Settings of `examples/UI/ContentScreen/ComprehensiveContent`; the Advanced Settings bar of `examples/UI/ButtonScreen/ComprehensiveButtonScreen` with LEFT and RIGHT.
- **Expected:** No black flash of the screen or of the content area at a step. The `>>` and `<<` of ComprehensiveScreen move from one row to the other, and nothing else of the screen is drawn again. In ComprehensiveContent the highlight moves from the row it leaves to the next, the other rows, the heading and the status panel below the content stay, and the "Option n of m" line counts; with Enable Sound on, the click comes with each step as before. In Advanced Settings the name behind `Selected:` changes, and nothing else of the content area is drawn again. On the SSD1306 the same steps leave no marks behind: no stale `<<`, no part of the old highlight band, no last letter of a longer name (`Network` to `View`).
- **Source:** `ComprehensiveScreen::_drawDemoRows()` and `actionTaken()`; `ComprehensiveContent::_stepTo()`, `_beginOptionRow()`, `_drawMainMenu()` and `_drawSettings()`; `SettingsButtonScreen::_drawContent()`. The 2.2.0 entry "Demo screens draw over the old picture" left these three steps out. Reasoned from the code: the rows are padded to the widest one and the band of the row left is filled with the background; none was run on a panel.
- **Result:**

### The stack of a line logged through an SDCardLogger

- **Commit:** `docs(files): the SD and logger pages say what a pull, a full card and a short name do`
- **Set-up:** A FAT32 card with a folder `LOGS`, and a sketch that fills the free SRAM with a known byte at the start of `setup()`, as in "Stack of the deepest logging path", and logs one `F()` line at the info level four times, the count of overwritten bytes printed after each: through an `SDCardLogger` alone with its file in the top folder (`stack.log`) and in the folder (`LOGS/STACK.LOG`), and through a `CompositeLogger` that holds a `SerialLogger` and that `SDCardLogger`, for each file again. Fill the SRAM again before each line.
- **Expected:** Four figures, each the bytes of stack below the call that logged: roughly 650 to 700 for the file in the top folder, about 90 more in the folder, a few more through the composite. Note them all. A figure above 640, the bytes a viewer page or a listing leaves free below the call that allocated it (512 of `HEAP_HEADROOM_BYTES` and 128 of avr-libc's margin), means that a line logged to the card while a viewer follows its file can reach the page: `HEAP_HEADROOM_BYTES` is then to be raised, or the page to say how much more free SRAM a sketch that logs to the card needs.
- **Source:** `HEAP_HEADROOM_BYTES` and `heapHasRoom()` in `src/utils.cpp`, `SDCardLogger::_append()` in `src/SDCardLogger.cpp`, and the Stack note of [SDCardLogger](../../docs/SDCardLogger.md#notes). The 650 to 700 bytes were added up from the frames of the SD library and the logger compiled without link-time optimisation, not measured; link-time optimisation can merge frames.
- **Result:**

### Cards the SD library reads

- **Commit:** `docs(support): Compatibility and Troubleshooting cover SD cards, panel variants, machine differences, hangs and the board guard`
- **Set-up:** `examples/UI/FileBrowser/SimpleFileBrowser` with the Serial Monitor at 115200 baud, and three cards: an SDXC card of 64 GB or more as it is sold; the same card formatted as FAT32 in an MBR partition (on a Mac, Disk Utility with MS-DOS (FAT) and the scheme Master Boot Record; on Linux, `mkfs.vfat -F 32` on its first partition), with a few files and a folder; and a card that Disk Utility erased as MS-DOS (FAT) with the scheme GUID Partition Map, with the same files. One run with each card, each from a reset.
- **Expected:** The card as sold: "Card not FAT16/32". The card in FAT32: its files and the folder listed, and a text file opens. The card with the GUID scheme: "Card not FAT16/32". Note the make and the size of each card, and add them to [SD Cards](../../docs/Compatibility.md#sd-cards) with what they showed.
- **Source:** [SD Cards](../../docs/Compatibility.md#sd-cards), read from the source of the SD library 1.3.0: `SdVolume::init()` (the first partition or none, sectors of 512 bytes) and `SdFile::openRoot()` (no FAT12). No card of these kinds was tried with the library.
- **Result:**
