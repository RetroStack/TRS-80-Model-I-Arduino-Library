# Troubleshooting

What to check when something does not work, sorted by what you see. Each section goes from the symptom to the checks and to the fix, and names the page that has the details. The log lines quoted here are the ones the library writes.

## Table of Contents

- [Attach a Logger First](#attach-a-logger-first)
- [The Display Stays Blank](#the-display-stays-blank)
- [The Picture Is Shifted, Garbled or in Wrong Colors](#the-picture-is-shifted-garbled-or-in-wrong-colors)
- [The Buttons or the Joystick Do Nothing](#the-buttons-or-the-joystick-do-nothing)
- [Nothing on the Serial Monitor](#nothing-on-the-serial-monitor)
- [The Sketch Hangs or Starts Over](#the-sketch-hangs-or-starts-over)
- [No Log Lines](#no-log-lines)
- [SD Card Problems](#sd-card-problems)
- [A Screen Shows a Message](#a-screen-shows-a-message)
- [The Model I Does Not Answer or Crashes](#the-model-i-does-not-answer-or-crashes)
- [The Model I Screen Shows Capitals or Wrong Letters](#the-model-i-screen-shows-capitals-or-wrong-letters)
- [The Sketch Builds Another Copy of the Library](#the-sketch-builds-another-copy-of-the-library)
- ['Keyboard' Does Not Name a Type](#keyboard-does-not-name-a-type)
- [Undefined Reference to sketch_needs_include_SDCard_h_for_the_SD_card](#undefined-reference-to-sketch_needs_include_sdcard_h_for_the_sd_card)
- [Undefined Reference into This Library from Another Library](#undefined-reference-into-this-library-from-another-library)
- [Multiple Definition of __vector_13](#multiple-definition-of-__vector_13)
- [The Library Requires an Arduino Mega 2560](#the-library-requires-an-arduino-mega-2560)
- [Missing Binary Operator Before Token "("](#missing-binary-operator-before-token-)
- [Low Memory](#low-memory)
- [A Display Driver Is Missing](#a-display-driver-is-missing)
- [Asking for Help](#asking-for-help)

## Attach a Logger First

The library says why it refuses something, but only to a logger. Without one, nothing is reported. This sketch attaches one to both halves of the library:

```cpp
#include <Display_ST7789_320x240.h> // The provider of your panel
#include <M1Shield.h>
#include <Model1.h>
#include <SerialLogger.h>

Display_ST7789_320x240 displayProvider;
SerialLogger logger;

void setup()
{
    Serial.begin(115200);

    // Before the begin() calls, so that what they report is logged
    M1Shield.setLogger(logger);
    Model1.setLogger(logger);

    if (!M1Shield.begin(displayProvider))
    {
        Serial.println(F("Display failed to initialize. Check the display provider and the wiring."));
    }
    Model1.begin();
}

void loop()
{
    M1Shield.loop();
}
```

Open the serial monitor at 115200 baud and reset the board.

## The Display Stays Blank

1. **Check the result of `M1Shield.begin(displayProvider)`.** `false` means that the panel was not created or not registered. A logger that was attached before the call gets one error line with the name of the provider and the reason:
   - `M1Shield: begin(): display '...' not added; cannot allocate the render target; library <version>`
   - `M1Shield: begin(): display '...' not added; cannot create the panel; library <version>`
   - `M1Shield: begin(): display '...' not added; no room for another render target; library <version>`
   - `M1Shield: begin(): display '...' not added; its provider draws another render target already; give each panel a provider of its own; library <version>`: a panel added with `addDisplay()` uses that provider object; declare one for each panel

   `M1Shield.addDisplay()` logs a panel it does not add in the same words, with `addDisplay()` in place of `begin()` and without the version, and has reasons of its own, such as `it is registered already` for a target it holds already; [addDisplay()](M1Shield.md#bool-adddisplaydisplayrendertarget-target-int8_t-cs-int8_t-dc-int8_t-rst---1) lists them.

   When memory is nearly gone, with less than 800 bytes between the heap and the stack, the line about the render target is skipped, and so is the one of a panel that cannot be created, which may have found no memory for its driver or its framebuffer, and the next line about a failed allocation that has room comes behind `utils: canLogAllocFailure(): lines about a failed allocation skipped for want of memory: N`.

   Each ends in the version of the library that was built; include the line when you ask for help. After a `true` the line is `M1Shield: begin(): display '...' initialized (320x240), library <version>`, with the size of the panel and the version of the library.
2. **Check the provider against the panel.** The providers of the color TFTs, and `Display_SSD1306` and `Display_SH1106` on SPI, cannot notice a panel that is missing, and no provider notices one of another kind: their `create()` fails only when there is no memory for the driver or no data/command pin, and `begin()` gives it pin 8, so `begin()` returns `true` all the same. Only those two monochrome providers on I2C notice a missing panel, by asking its address (see step 4). Use the class for the controller and the size of your panel; [Compatibility](Compatibility.md#display-providers) lists them. Check its variant as well: [Fitting a Panel](Compatibility.md#fitting-a-panel) says which variant of its controller each provider sets up, and a module of another variant may stay blank, show its picture shifted or show wrong colors ([below](#the-picture-is-shifted-garbled-or-in-wrong-colors)).
3. **Check the pins.** `begin(provider)` creates the panel on chip select 9, data/command 8 and reset 38, on the SPI pins of the Mega. [Pin Mapping](PinMapping.md#m1shield-pins) has every pin of the shield, and [Compatibility](Compatibility.md#shield-revisions) says how to tell a shield that was made for other pins.
4. **On a monochrome panel (`Display_SSD1306`, `Display_SH1106`):**
   - Nothing appears before `M1Shield.display()`: drawing fills a buffer, and `display()` sends it to the panel. The screen classes call it after they have drawn. Code that draws through `M1Shield.getGFX()` has to call it itself.
   - The bus is chosen in the constructor. `Display_SSD1306` is on SPI unless it is constructed with `false`, which selects I2C at address 0x3C; a second argument gives another address. `Display_SH1106` is on I2C at address 0x3C unless it is constructed with `true`, which selects SPI; on I2C a second argument gives another address.
   - On I2C both providers ask whether a panel answers at their address. With nothing on J5, or with the panel at the other address, `begin()` returns `false` and the log says `M1Shield: begin(): display 'SSD1306 128x64 I2C' not added; cannot create the panel; library <version>`. Try the other address: `Display_SSD1306 displayProvider(false, 0x3D);`.
   - A panel on SPI needs its data/command pin, and `Display_SSD1306` its chip select as well. A second panel added with `M1Shield.addDisplay(target, -1, -1)` while its provider is on SPI is not created, and the log says `M1Shield: addDisplay(): display 'SSD1306 128x64 SPI' not added; cannot create the panel`.
   - The panel needs 1024 bytes of heap for its framebuffer when `begin()` starts it. Without them `begin()` returns `false` with `cannot create the panel`; free memory first ([Low Memory](#low-memory)). With Adafruit SH110X older than 2.1.15, `Display_SH1106` goes on without the buffer and the sketch can hang right in `begin()`: update the driver.
   - A color with a luminance below 32 of 255 is an unlit pixel there. Pure blue (`0x001F`, luminance 18) is one.
   - A color must be converted once. The screen classes take raw RGB565 colors and convert them when they draw. `setTextColor(M1Shield.convertColor(0xFFFF))` on a `ConsoleScreen` converts white twice, and it comes out as an unlit pixel.
   - A panel that was unplugged and plugged in again, or that lost its power while the Arduino kept it, stays blank: `begin(provider)` started it once, and a panel without power forgets that. Call `M1Shield.begin(displayProvider)` again once the panel has power, for instance from a button: it gives up the old panel, resets it and starts it anew, and the screen is drawn again with the next `setScreen()` or `refresh()`. On I2C, `Display_SH1106` waits half a second for the panel, switches it off and waits another second before its driver starts it; `Display_SSD1306` starts it at once, so give that panel some time after it gets power before you call `begin()`. Panels that stay blank after a cold start or after being plugged in again are [issue #19](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/19); which start-up step cures them has not been tried on a bench.
5. **Check that the display exists before it is drawn to.** Before `begin(provider)`, and after one that returned `false`, `M1Shield.getGFX()` hands out a stand-in of 0 by 0 pixels that draws nothing, and the log has, once: `M1Shield: getGFX(): no display; a stand-in that draws nothing is used until begin(provider) has succeeded`, or the same line of `display()` or `getDisplayProvider()` when that was called first
6. **A screen of your own calls the `open()` of its parent class first.** Only `Screen::open()` makes a screen active, and a screen that is not active draws nothing. An `open()` that returns `true` without that call leaves it so, and the log says `M1Shield: setScreen(): screen '...' is not active; its open() has to call the open() of its parent class first`.

[DisplayProvider](DisplayProvider.md) describes the providers, and [M1Shield](M1Shield.md) the display methods.

## The Picture Is Shifted, Garbled or in Wrong Colors

Each provider sets up one variant of its controller, the one [Fitting a Panel](Compatibility.md#fitting-a-panel) names. A module of another variant can draw, among other things:

- **A stripe of noise along two edges, the picture shifted, or red and blue swapped**, on an ST7735 of the green or the red tab, or on a 128 x 128 or a 160 x 80 ST7735 module: `Display_ST7735` sets up the black tab at 160 x 128.
- **A squeezed picture, or half of it**, on a 128 x 32 SSD1306: `Display_SSD1306` sets up 128 x 64.
- **Nothing, or noise**, on an ST7789 that needs another SPI mode than the mode 0 of the three ST7789 providers, as some modules without a chip select pin do. Such a module does not fit J4 as it comes: see [Shield Headers](PinMapping.md#shield-headers) for the order of its pins.

A picture that is upside down or turned on a module that otherwise draws well is the module mounted another way, not another variant.

The fix is a provider of your own, derived as [Adding a Display](DisplayProvider.md#adding-a-display) shows, whose `create()` sets the module up with the call of its driver: for example `initR(INITR_GREENTAB)`, `initR(INITR_REDTAB)`, `initR(INITR_144GREENTAB)` or `initR(INITR_MINI160x80)` for an ST7735, `init(240, 280, SPI_MODE0)` for a 240 x 280 ST7789, `Adafruit_SSD1306(128, 32, ...)` with a height of 32 for the OLED, or another `setRotation()` for a module mounted the other way. None of these was tried on the shield, and the screens of the library have not been tried on a panel 32 pixels high. Once a module runs, a [hardware report](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/new?template=hardware_report.yml) adds it to [Fitting a Panel](Compatibility.md#fitting-a-panel).

## The Buttons or the Joystick Do Nothing

The buttons and the stick reach a screen through `M1Shield.loop()`, which reads them and hands what they amount to to the screen's `actionTaken()`. Go through these in order:

1. **The board has the pin map of this library.** Before you press any button on a board that is not revision 1.5 of the shield and that you have not compared with [Checking a Board](Compatibility.md#checking-a-board), check it. A board wired for the map before 1.4.0 has MENU on pin 10 and LEFT, RIGHT, DOWN and UP on 7, 6, 5 and 4, which the library does not read: its buttons do nothing, or seem to act by themselves where the pins the library reads lead to LEDs. Pin 10 is the blue LED output, held HIGH while the LED is off, and pin 4 the buzzer, so a press of MENU, or of UP while the buzzer sounds, shorts a driven output to ground ([Shield Revisions](Compatibility.md#shield-revisions)).
2. **`M1Shield.loop()` runs in every pass of the sketch's `loop()`.** A screen gets the inputs only while it runs: they are read then, and otherwise only by a `was...Pressed()` or `is...Pressed()` method that the sketch calls, which reads the pins itself. A `delay()` or another wait in `loop()` stops them for its length, see [Input Timing](M1Shield.md#input-timing).
3. **A screen is set.** Without one, `M1Shield.loop()` returns before it reads a button or the stick. A screen that `new (std::nothrow)` could not create is refused: `M1Shield.setScreen()` returns `false` and logs `M1Shield: setScreen(): screen is null; the current screen stays`, while 800 bytes are free between the heap and the stack. A screen that was not made with `new` is taken with the error `M1Shield: setScreen(): screen '...' is not on the heap: ...`: a local one of `setup()` is gone once `setup()` returns, and the screen then acts on memory that holds something else. Make it with `new (std::nothrow)`. A screen of your own whose `open()` does not call the `open()` of its parent class first is not active and takes no input; the log says `M1Shield: setScreen(): screen '...' is not active; its open() has to call the open() of its parent class first`.
4. **The joystick is active.** The stick and its push button reach the screen only after `M1Shield.activateJoystick()`. Until then the screen gets neither, and the offsets that `actionTaken()` receives are 0.
5. **The button was let go after the screen changed.** A button, or a direction of the stick, that is still held when a new screen takes over sends nothing to that screen. It acts once it has been let go (the stick: has been at the center) and is pressed again. A `FileBrowser` does the same when it changes folders. The other way round, a button held while the board resets reaches the first screen that `setup()` opens as a press; see [Input Timing](M1Shield.md#input-timing).
6. **MENU has somewhere to lead.** On the screens of the library MENU leads back only where a back screen has been set with [`setBackScreen()`](ContentScreen.md#back-navigation). A screen without one gives MENU another job or none: a [FileBrowser](FileBrowser.md#states-and-input) goes to the folder above, and does nothing at its top.
7. **The stick acts by itself, or never.** Print `M1Shield.getJoystickX()` and `M1Shield.getJoystickY()`, or run [SupportReport](../examples/M1Shield/SupportReport/README.md), which prints both and the buttons held: each axis reads from 0 to 255, and 100 to 155 is the center. The axis pins have no pull-up, so on a shield without a stick fitted they float. Leave the joystick inactive there.
8. **A sketch without a screen reads the buttons itself**, with `is...Pressed()` for the level of a button and `was...Pressed()` for one report per press, see [Button Input](M1Shield.md#button-input). A press that `M1Shield.loop()` has sent to a screen is not reported by `was...Pressed()`, and the other way round: for one button, use the one or the other.

## Nothing on the Serial Monitor

- **The sketch has to start the port.** The library never calls `Serial.begin()`. Call `Serial.begin(115200)` in `setup()`, before the first line is printed or logged.
- **A port that was not started can stop the sketch.** The Arduino core keeps what is written to a `Serial` that `Serial.begin()` has not started: 64 bytes at the most, none of which is sent, and the call that brings one byte more does not return. A sketch that prints more than that with `Serial.print()` without `Serial.begin()` hangs in that call, with nothing on the monitor. A [SerialLogger](SerialLogger.md#constructor) does not hang there: until the port transmits it writes a line only when all of it fits in the room the core has left, drops the other lines whole, and drops printed text that finds no room. An [SDCardLogger](SDCardLogger.md#initialization) writes its error lines to `Serial` only while the port transmits, so it does not hang there: its `begin()` then returns `false` without a word. This is read from the code of the core, version 1.8.7, and was not tried on a board.
- **The serial monitor has to be at 115200 baud.** That is the rate of every example sketch.
- **`SerialLogger` writes to `Serial` only**, the USB port of the Mega. Do not start `Serial1`, `Serial2` or `Serial3`: their pins carry bus signals of the Model I, see [Pins Shared with Mega Peripherals](PinMapping.md#pins-shared-with-mega-peripherals).

If the sketch's own lines arrive and the library's do not, go on with [No Log Lines](#no-log-lines).

## The Sketch Hangs or Starts Over

A board that stops, or that starts the sketch again by itself, most often has one of these causes. Go through them in order:

1. **A screen that was not just made with `new (std::nothrow)`.** `M1Shield` keeps every screen it is given until the next one takes over, and deletes one that lies on the heap. A local screen of `setup()` is gone once `setup()` returns, and the log says `M1Shield: setScreen(): screen '...' is not on the heap: ...` when it is handed over; a screen that the sketch deleted itself is deleted a second time. See [Screen Management](M1Shield.md#screen-management) and [Navigation](Screen.md#navigation).
2. **An object that `M1Shield` or a screen keeps a pointer to, declared inside a function.** The display provider and a logger have to exist for as long as they are used: declare them as globals of the sketch, see [`begin(provider)`](M1Shield.md#bool-begindisplayprovider-provider) and [Logging](Screen.md#logging).
3. **The stack runs into the heap.** Print `freeMemory()` at the deepest point of the sketch, as [Low Memory](#low-memory) shows: 0 or less means that the stack has reached the heap. A build whose global variables leave little SRAM says `Low memory available, stability problems may occur.`
4. **Memory that is never given back.** The block form of `Model1.readMemory()` without a buffer, `Model1.getState()` and `Model1.getVersion()` return memory that the sketch has to `free()`. Called again and again without it, they use the heap up a little at a time ([Low Memory](#low-memory)).
5. **`Serial.print()` before `Serial.begin()`.** The call hangs once 64 bytes wait to be sent ([Nothing on the Serial Monitor](#nothing-on-the-serial-monitor)).
6. **An SH1106 with Adafruit SH110X older than 2.1.15.** Without the memory for its framebuffer that driver draws through a null pointer, and the sketch can hang in `begin()`: update it ([The Display Stays Blank](#the-display-stays-blank), step 4).
7. **A restart each time the Serial Monitor opens.** Opening the port resets the Mega ([The Model I Does Not Answer or Crashes](#the-model-i-does-not-answer-or-crashes), step 4).

## No Log Lines

1. **A logger has to be set, and there are two places to set one.** They do not reach each other:

   | Call                    | Who then logs to it                                                                 |
   | ----------------------- | ----------------------------------------------------------------------------------- |
   | `M1Shield.setLogger()`  | `M1Shield`, and every screen that has no logger of its own                          |
   | `Model1.setLogger()`    | `Model1`, and every `Video`, `ROM`, `Keyboard` and `Cassette` object without its own |

2. **Set the logger before the call you want to hear about.** What the code does today:
   - `M1Shield.begin(provider)` logs its result to the logger that is set at that moment. Set after the call, the logger has missed that line.
   - `Model1.begin()` keeps what it has to report when no logger is set, and `Model1.setLogger()` logs it: an invalid refresh timer, a refresh timer without its interrupt function (an error), the note on the refresh timer it selected, and TEST*, WAIT* or INT* read low on their pull-ups. `Model1.setLogger()` after `begin()` also warns of a `Serial1`, `Serial2` or `Serial3` that is started then. For all of these the calls can come in either order.
   - Everything else is logged when it happens and is lost without a logger.
   - A screen takes the logger of `M1Shield` when it is constructed and when it is passed to `setScreen()`; the screen that is active takes it when `M1Shield.setLogger()` is called. A screen that has a logger keeps it.
3. **Check that the logger is not muted.** `mute()` drops every line, and `setMinimumLevel()` drops the lines below a level. A new logger is not muted and passes every level. See [ILogger](ILogger.md#muting-and-minimum-level).
4. **A `SerialLogger` needs `Serial.begin(115200)`**: before it, a line gets through only while it fits in the 64 bytes the core keeps, see above.
5. **An `SDCardLogger` needs a `begin()` that returned `true`.** After one that returned `false` it accepts every call and drops every line. It says why on `Serial` if `Serial.begin()` came before it, for example `SDCardLogger: begin(): cannot mount the SD card (no card)`. `isFailed()` tells at any time whether it has stopped, also after a card that was pulled later. `write to ... failed` means that the card opened the file but did not take the line: it is full (the logger never empties its file, and dumps may share the card), it was pulled after the open, or it no longer takes writes. The path of its file has at most 31 characters and 8.3 names. See [SDCardLogger](SDCardLogger.md).

## SD Card Problems

Ask the card what is wrong. `M1Shield.getSDCardStatus()` and `SDCard.getStatus()` return the same value. Include `SDCard.h`: it names the values, and it brings the SD library into the build, without which `getSDCardStatus()` does not link ([below](#undefined-reference-to-sketch_needs_include_sdcard_h_for_the_sd_card)).

```cpp
#include <M1Shield.h>
#include <SDCard.h>

void setup() {
    Serial.begin(115200);
    Serial.println(SDCard.getStatusText(M1Shield.getSDCardStatus()));
}

void loop() {
}
```

| Value                          | Printed as      | Meaning                                                                 | Fix                                                                                                                                                                                                                                                                                                                                                                                            |
| ------------------------------ | --------------- | ----------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `SD_CARD_STATUS_OK`            | `card mounted`  | A card is mounted                                                       | The card is fine. Look at the file name, see below                                                                                                                                                                                                                                                                                                                                             |
| `SD_CARD_STATUS_NO_CARD`       | `no card`       | Nothing answers the first command                                       | Put a card in. Without the shield, check the wiring of the slot                                                                                                                                                                                                                                                                                                                                |
| `SD_CARD_STATUS_CARD_ERROR`    | `card error`    | Something answers, but the card does not get through its initialization | Take the card out and put it back; try another card                                                                                                                                                                                                                                                                                                                                            |
| `SD_CARD_STATUS_NO_FAT_VOLUME` | `no FAT volume` | The card works, but the SD library finds no FAT16 or FAT32 volume on it | After a card was pulled while it was written, reset the board first: the card may be fine ([Card Swaps](SDCard.md#card-swaps)). Otherwise format the card as FAT32, or FAT16 for a small one, in the first partition of an MBR partition table: exFAT, the GUID scheme of a Mac and FAT12 are not read, and a card of 64 GB or more is sold with exFAT ([SD Cards](Compatibility.md#sd-cards)) |

- **File names are 8.3.** The SD library opens names of up to 8 characters, a dot and up to 3 more, for the file and for every folder in its path: `notes.txt`, not `my_notes.text`. Every folder in the path has to exist; nothing creates it. A file or folder that a computer wrote under a long name, such as `my notes.txt`, is on the card under a short name as well, such as `MYNOTE~1.TXT`; the system that wrote it chooses the short name, and a [FileBrowser](FileBrowser.md#the-listing) lists it. A path has to use that short name. A file that does not open is logged as `cannot open my_notes.text for writing (8.3 names only, in a folder that exists)` by `Model1.dumpMemoryToSD()`, `Video::captureToSD()` and `SDCardLogger`, as the SD library does not say which of the two it was. An `SDCardLogger` that was writing logs the same line when the card is pulled, with a name that is fine.
- **Entries that nobody put there.** A card a Mac has written lists `FSEVEN~1`, often `TRASHE~1`, and a twin of each file and folder copied to it, such as `_NOTE~2.TXT` beside `NOTES.TXT`. They are `.fseventsd`, `.Trashes` and the `._` files in which the Mac keeps what it knows about a file. The SD library lists them by their 8.3 short names, which have no dot in front, see [The Listing](FileBrowser.md#the-listing). In the Terminal of the Mac, before you eject the card, with the name of your card in place of `CARD`; a card without a label mounts as `NO NAME`, and the quotes keep a name with a space in one piece:

  ```sh
  dot_clean -m "/Volumes/CARD"
  rm -rf "/Volumes/CARD/.fseventsd" "/Volumes/CARD/.Trashes"
  ```

  `dot_clean -m` deletes every `._` file. The Mac writes `.fseventsd` again whenever it mounts the card, and a twin comes with each file it copies there; a [`_isValidFile()`](FileBrowser.md#virtual-bool-_isvalidfileconst-string-filename) filter can leave the twins out. Tried on a FAT16 disk image under macOS 15, not on a card.
- **The chip select pin is 49.** It is `SDCardClass::SELECT_PIN` in `src/SDCard.h`, and `SDCard.getSelectPin()` and `M1Shield.getSDCardSelectPin()` return it. `src/M1Shield.cpp` names it again as `PIN_SD_SELECT`, so a rewired shield changes both. The card shares the SPI pins of the Mega (50, 51, 52) with the display.
- **An empty slot takes time.** The SD library waits two seconds for a card, and `getStatus()` asks the card only when nothing is mounted. Call it when you are about to tell the user what is wrong, not in a loop.
- **A card that was swapped** is mounted again by the next `SDCard.open()`. Before listing a folder, or before using the SD library directly, call `SDCard.remount()`. A `File` kept open across the swap has to be closed and opened again: it would write into the new card. After a card was pulled during a write, put the same card back before `M1Shield.getSDCardStatus()` or `SDCard.getStatus()` is called, or a dump or a capture to the card is made, or reset the board.
- **A good card reads as `No SD card` after a blank or an exFAT card.** The SD library still holds the first block of the card before. `M1Shield.getSDCardStatus()` or `SDCard.getStatus()` empties it and mounts the card in the slot; so do `SDCardLogger::begin()`, `Model1.dumpMemoryToSD()` with the ROM dumps and `Video::captureToSD()`, a `FileBrowser` that mounts the card from nothing, when it opens or SELECT reads the card again, and a `TextFileViewer` or a `BinaryFileViewer` that opens its file with nothing mounted, when it opens or a button reads the card again. Otherwise reset the board. [Card Swaps](SDCard.md#card-swaps) has the details, and what to do after a card was pulled during a write.
- **What the screens show:** [A Screen Shows a Message](#a-screen-shows-a-message) has every text and its cause.

[SDCard](SDCard.md#card-status) has the details and what each call costs.

## A Screen Shows a Message

The screens of the library say what stands in their way with the texts of `src/UITexts.h`. A message takes the place of the content and stays until the screen has something to show; a notification shows for a moment and goes by itself. Each time a message takes the place of the content, the screen writes a warning with the text to its logger: `ContentScreen[...]: _setErrorState(): '...' is shown in place of the content`.

A `FileBrowser`:

| Text                  | Shown as                               | Cause                                                                                                                                                                                                                                                                                                                                                              |
| --------------------- | -------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `Loading...`          | In place of the rows                   | The card is read for the folder: before the first listing, and after a message, while SELECT reads the card again                                                                                                                                                                                                                                                  |
| `No SD card`          | A message, or a notification on a move | No card answers. Where the card was mounted before, and in the notification of a move, any card that cannot be mounted, see [SD Card Problems](#sd-card-problems)                                                                                                                                                                                                  |
| `SD card not working` | A message                              | The card answers and gives up in its initialization: take it out and put it back, or try another card                                                                                                                                                                                                                                                              |
| `Card not FAT16/32`   | A message                              | The card works and holds no FAT16 or FAT32 volume that the SD library reads, as an exFAT, an unformatted card or one with the GUID scheme of a Mac: format it as FAT32 in an MBR partition ([SD Cards](Compatibility.md#sd-cards)). After a card was pulled while it was written, reset the board first: the card may be fine ([Card Swaps](SDCard.md#card-swaps)) |
| `Cannot open folder`  | A message, or a notification on a move | The card has no folder of that name, the name is that of a file, the path is too long, or the folder could not be listed. A folder with a long name is found by its 8.3 short name only, see [SD Card Problems](#sd-card-problems)                                                                                                                                 |
| `Invalid root folder` | A message                              | The root of a restricted browser cannot be used: an empty path, a path with a `..` segment or one of more than 127 characters, or a path with a dot in its last part that the card has nothing for, see [Restricting the Browser to a Folder](FileBrowser.md#restricting-the-browser-to-a-folder)                                                                  |
| `Outside root folder` | A notification                         | `navigateToDirectory()` named a folder outside the root of a restricted browser; the browser stays where it is                                                                                                                                                                                                                                                     |
| `Folder is empty`     | A gray row                             | The folder has no entry to list                                                                                                                                                                                                                                                                                                                                    |
| `No matching files`   | A gray row                             | The folder has files and no folder, and `_isValidFile()` of a subclass left out all of its files, see [Filtered files](FileBrowser.md#the-listing)                                                                                                                                                                                                                 |
| `Out of memory`       | A message, or a notification           | No memory for the path of the root or of the folder, for a single entry of it or for the rows; as a notification, no memory for the path of the folder to enter, of the folder above or of the entry to open, or for its viewer                                                                                                                                    |
| `Showing 120 of 300`  | A notification                         | Memory had room for 120 of the 300 entries of the folder, `..` not counted; the rows that are shown work as always, see [How Many Entries Fit](FileBrowser.md#how-many-entries-fit)                                                                                                                                                                                |
| `Not all files shown` | A notification                         | The same where the number that is missing is not known: a filter left files out as well, or memory ran out while the rows were made                                                                                                                                                                                                                                |

A `TextFileViewer` or a `BinaryFileViewer`:

| Text                  | Shown as             | Cause                                                                                                                                                                                                                                                                                                                                                                                  |
| --------------------- | -------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `Loading...`          | In place of the page | The file is read and there is nothing to show yet                                                                                                                                                                                                                                                                                                                                      |
| `No SD card`          | A message            | A file is named and no card answers. Where the card was mounted before, any card that cannot be mounted, see [SD Card Problems](#sd-card-problems)                                                                                                                                                                                                                                     |
| `SD card not working` | A message            | A file is named and the card answers and gives up in its initialization: take it out and put it back, or try another card                                                                                                                                                                                                                                                              |
| `Card not FAT16/32`   | A message            | A file is named and the card works and holds no FAT16 or FAT32 volume that the SD library reads, as an exFAT, an unformatted card or one with the GUID scheme of a Mac: format it as FAT32 in an MBR partition ([SD Cards](Compatibility.md#sd-cards)). After a card was pulled while it was written, reset the board first: the card may be fine ([Card Swaps](SDCard.md#card-swaps)) |
| `Cannot open file`    | A message            | The card is mounted and has no file of that name, or no file is named. A file with a long name is found by its 8.3 short name only, such as `MYNOTE~1.TXT` for `my notes.txt`, see [SD Card Problems](#sd-card-problems)                                                                                                                                                               |
| `Cannot read file`    | A message            | The file was opened and a read failed, for example because the card was pulled                                                                                                                                                                                                                                                                                                         |
| `Out of memory`       | A message            | No memory for a page: the heap has no room for it with 512 bytes to spare, or, in a `TextFileViewer`, the page has more than 4096 bytes                                                                                                                                                                                                                                                |
| `File is empty`       | A message            | `TextFileViewer`: the file has no lines; UP and DOWN count it again                                                                                                                                                                                                                                                                                                                    |
| `File is empty`       | In place of the page | `BinaryFileViewer`: the file has no bytes. It is a note, as `Loading...` is, and no warning is logged; SELECT reads the file again                                                                                                                                                                                                                                                     |
| `Page is empty`       | In place of the page | `TextFileViewer` only: the page has no line, because the file is shorter than it was when its lines were counted                                                                                                                                                                                                                                                                       |
| `Auto-paging on`      | A notification       | `TextFileViewer` only: SELECT or the press of the stick switched on following the file, see [Following a File](TextFileViewer.md#following-a-file)                                                                                                                                                                                                                                     |
| `Auto-paging off`     | A notification       | `TextFileViewer` only: SELECT or the press of the stick switched it off                                                                                                                                                                                                                                                                                                                |

Any screen:

| Text            | Shown as                                | Cause                                                                                                                                                           |
| --------------- | --------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `No items`      | In place of the items of a `MenuScreen` | The menu has no items: none were set, `setMenuItems()` got a null array or a count of 0, or `clearMenuItems()` emptied it. Nothing can be selected or activated |
| `Out of memory` | In place of the items of a `MenuScreen` | No memory for the list of its items                                                                                                                             |
| `Out of memory` | A message                               | A message the screen was to copy could not be copied, and this text stands in for it                                                                            |
| `Out of memory` | A notification after MENU               | A back screen factory that was given a context built nothing; the screen stays, without a way back                                                              |

The [Read Errors](TextFileViewer.md#read-errors) of the text viewer and those of the [binary viewer](BinaryFileViewer.md#read-errors) say which buttons read the card again.

## The Model I Does Not Answer or Crashes

With the shield, check the cable first when a sketch cannot reach the Model I, as when lines read low on their pull-ups (step 10), no ROM answers (steps 11 and 12) or TEST* does not read low (step 14). Its Model I end has no key: the red side of the ribbon has to be at the "1" marked on the board of the Model I ([The Shield's Cable](PinMapping.md#the-shields-cable)).

A Model1 example without a logger prints `The bus was not taken; attach a logger to see why (docs/Troubleshooting.md)` where `Model1.activateTestSignal()` refuses the bus. Attach one as [Attach a Logger First](#attach-a-logger-first) shows: the line it then logs is that of step 3, 13, 14, 15 or 16.

1. **Power order.** Connect the cable only while both machines are off. Switch the Arduino on first and the Model I right after it, and switch the Model I off first ([Power Order](PinMapping.md#power-order)). A Model I that is on feeds a Mega that has no power through the lines of the bus. One of them is a supply: the shield wires edge pin 39 straight to Mega pin 17, without a resistor, so a Model I with +5V on that pin feeds the Mega through it. That follows from the schematic of the shield and was not measured. A sketch that took the bus before the Model I was on has read nothing valid: reset the Arduino once the Model I runs.
2. **Reads return 0 and the log says `Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first`.** The line names the class and the method that was refused. The bus is locked until the sketch takes it. Every read and write is refused while it is: one error in the log, no bus cycle, and `0`, `false` or `nullptr` as the result. Call `Model1.begin()` and then `Model1.activateTestSignal()`, and `Model1.deactivateTestSignal()` when the accesses are done. `Model1.isMutable()` asks without a line in the log.
3. **`Model1: activateTestSignal(): not initialized; call begin() first`.** `activateTestSignal()` is refused before `Model1.begin()` and after `Model1.end()`. So are `deactivateTestSignal()`, `triggerInterrupt()`, `activateInterruptRequestSignal()` and `activateWaitSignal()`, each with its own name in the line: until `begin()` the pins of TEST*, INT* and WAIT* are inputs and assert nothing.
4. **The Model I crashes or resets when the sketch takes the bus.** A Model I does not wait for its CPU to end the current machine cycle when TEST* is asserted. [TEST Signal Modification](TESTMod.md) describes the fault and the change to the main board that removes it. Opening the Serial Monitor, or a terminal on the port, resets the Mega, and so does every upload: a sketch that takes the bus as it starts then takes it again, wherever the CPU is in its program. The Model1 examples take it at once where pin 17 reads HIGH. Open the monitor before the Model I is switched on, or leave it open.
5. **The Model I has lost its RAM contents after the sketch held the bus.** With the default `Model1.begin()` the library runs no memory refresh while TEST* is active, and the log says so once: `Model1: activateTestSignal(): no memory refresh, so dynamic RAM loses its contents while TEST* is held; begin(1) or begin(2) selects a refresh timer`. Release the bus quickly, or select a refresh timer and define its interrupt function:

   ```cpp
   #include <Model1.h>

   // Timer 2: TIMER2_COMPA_vect. After Model1.begin(1) it is TIMER1_COMPA_vect.
   ISR(TIMER2_COMPA_vect) {
       Model1.nextUpdate();
   }

   void setup() {
       Model1.begin(2);
   }

   void loop() {
   }
   ```

   `begin(1)` and `begin(2)` log which function is needed: `Model1: begin(): timer 2 runs memory refresh; its ISR(TIMER2_COMPA_vect) has to call Model1.nextUpdate(), ...`.
6. **The RAM is lost after `begin(1)` or `begin(2)`, and the log says `Model1: begin(): timer 2 has no ISR(TIMER2_COMPA_vect); define one that calls Model1.nextUpdate(); memory refresh is disabled`.** The interrupt function of step 5 is missing. `begin()` found no function for the timer's interrupt and selected no refresh, which keeps the sketch from hanging at the first `activateTestSignal()`. Define the function as step 5 shows. See [Model1](Model1.md#initialization).
7. **The RGB LED no longer dims after `begin(1)` or `begin(2)`.** The LED channels on the pins of the refresh timer are switched on and off instead: green and red with timer 1, blue with timer 2. See [Refresh Timers, PWM and the RGB LED](Model1.md#refresh-timers-pwm-and-the-rgb-led).
8. **`Model1.isPowered()` is `false` although the Model I is on, or the log warns that `DETECT_5V (pin 17) reads low`.** `isPowered()` reads Arduino pin 17, which the shield wires to edge pin 39. It is `true` only on a Model I that supplies +5V on that pin, connected through the shield. On a machine with ground on pin 39 it is always `false`, and with direct wiring, or with a shield that is not plugged in, the pin floats and the answer can be either. `activateTestSignal()` logs the warning once after each `begin()` and takes the bus all the same. See [Power Detection](Model1.md#power-detection); the levels there follow from the schematic and were not measured.
9. **`Serial1`, `Serial2` or `Serial3` is started.** Their pins are IN*, RD*, MUX, OUT* and WR*. With a logger, `Model1.begin()` warns of each one that is started, for example `Model1: begin(): Serial1 is started, and its pins 18 and 19 carry IN* and RD*; call Serial1.end()`. See [Pins Shared with Mega Peripherals](PinMapping.md#pins-shared-with-mega-peripherals).
10. **The log warns `Model1: activateTestSignal(): read low on the pull-up: TEST* WAIT*; held low by another device, or the Model I is off; TEST* is activated anyway`.** The line names TEST*, WAIT* or both: each read low before the bus was taken and again 50 microseconds later. Switch the Model I on before the sketch takes the bus, or find the device on the bus that holds the line. A WAIT* that is held keeps the CPU in a wait state, and a Model I with the TEST modification then does not let go of its bus while the Arduino drives it ([The WAIT Signal Has to Be Released First](TESTMod.md#the-wait-signal-has-to-be-released-first)). The warning comes once after each `begin()`, and only with a logger that takes warnings. `Model1.begin()` warns in the same way, with INT* as well, for example `Model1: begin(): read low on the pull-up: TEST* WAIT* INT*; held low by another device, or the Model I is off`: that is expected where `begin()` runs before the Model I is switched on, as it does under the power order in a sketch that calls it at once, such as the one of [Attach a Logger First](#attach-a-logger-first), and it does not keep `activateTestSignal()` from taking the bus.
11. **The log warns `ROM: identifyROM(): ROM A reads the same byte at every address (A=0xF000); no ROM answered: is the Model I on and the shield seated?`.** Every read of ROM A returned the same byte, 0xFF or 0x00, as it does where nothing answers on the bus, and no ROM A of the table reads so. Check the power order of step 1, the seat of the shield and the edge connector. SimpleROM, which attaches no logger, prints `No ROM answered: is the Model I on, the shield seated and the edge connector clean?` in its place. A set that answers and is not in the table gets the warning of step 12. See [identifyROM()](ROM.md#const-__flashstringhelper-identifyrom-const).
12. **The log warns `ROM: identifyROM(): no known ROM set has the checksums A=0x.... B=0x.... C=0x.... D=0x....; clean the edge connector and read again, then send them in a hardware report on GitHub`.** The four checksums match no set of the library's table, and SimpleROM prints `Unknown ROM combination`. A bus line that does not connect gives this warning on a Model I whose ROMs are in the table: a dirty or badly seated contact of the edge connector, a cable that is not fully home, or with direct wiring an open wire or one on the wrong pin. Before you report the set:
    - With both machines off, clean the edge connector of the Model I, seat the shield or the cable again, and read again. With direct wiring, do the [continuity test](PinMapping.md#2-continuity-testing). A stuck or open address line gives the same checksums on every run and no error in ComprehensiveRAM, so only this step rules it out.
    - Run ComprehensiveROM: its Integrity check prints `UNSTABLE` for a ROM whose checksum changes between reads, which points to a contact that comes and goes.
    - Run ComprehensiveRAM: errors that gather on one data bit point to that data line.

    A Model I whose ROM version you know, from the labels of the chips or from its sign-on, and that reads as unknown points to the connection as well. A set that reads the same after the first check belongs in a [hardware report](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/new?template=hardware_report.yml), with the four checksums and what you know of the ROMs; it can then join the table.
13. **`Model1: activateTestSignal(): SYS_RES* is active and the CPU is in reset; call it again once the Model I runs`.** Pin 17 read HIGH, so the Model I is switched on, and SYS_RES* read LOW, so its CPU is in reset and gives the bus to nobody: the call took no bus and returned `false`. Call it again once the Model I has started. A refusal on a Model I that runs means a SYS_RES* that reads LOW all the same: with direct wiring, check that SYS_RES* (Mega pin 45) is wired, as an open input floats. See [The Model I Has to Be Out of Reset](TESTMod.md#the-model-i-has-to-be-out-of-reset).
14. **`Model1: activateTestSignal(): TEST* does not read low after 5 us, so another device drives it high; TEST* released, bus not taken`.** The Mega drove TEST* (Mega pin 47, edge pin 23) low, and 5 microseconds later the line still read high: the call released it at once, drove no other line and returned `false`. Besides the refusal of step 13, it is the one the Model1 examples can meet after `begin()`, as they use neither `Model1LowLevel` nor WAIT*. Something on the line holds it high. With both machines off, measure edge pin 23 against +5V for a short, take every other device off the edge connector, and seat the shield or the cable again; with direct wiring, do the [continuity test](PinMapping.md#2-continuity-testing). If the refusal stays with nothing on the edge connector, the Mega does not pull its pin 47 low: try another one. See [TEST Signal Control](Model1.md#test-signal-control).
15. **`Model1: activateTestSignal(): WAIT* is active and the CPU cannot give up the bus; call deactivateWaitSignal() first`.** The sketch holds WAIT* with `Model1.activateWaitSignal()`, and a CPU in a wait state does not give up its bus. Call `Model1.deactivateWaitSignal()` before `activateTestSignal()`. See [WAIT Signal Control](Model1.md#wait-signal-control).
16. **`Model1: activateTestSignal(): TEST* was asserted through Model1LowLevel and the bus is not taken; call deactivateTestSignal() first`.** TEST* was set low through `Model1LowLevel` alone, so `Model1` has not taken the bus pins over. Call `Model1.deactivateTestSignal()`, then `activateTestSignal()`. See [Taking the Bus First](Model1LowLevel.md#taking-the-bus-first).

## The Model I Screen Shows Capitals or Wrong Letters

Text that a sketch writes with `Video` comes out in capitals, or its lower-case letters come out as other characters. The library does not ask the hardware whether the Model I has the lower-case modification; the sketch says so with [`setLowerCaseMod()`](Video.md#void-setlowercasemodbool-haslowercasemod):

- **All capitals** is the default, `false`: `Video` writes each lower-case letter as its capital, as a Model I without the modification shows it. On a machine with the modification, call `video.setLowerCaseMod(true)`.
- **Other characters in place of lower-case letters** come from `true` on a machine without the modification, whose video RAM does not keep bit 6. Leave the setting at `false` there. This is reasoned from the circuit, not seen.

## The Sketch Builds Another Copy of the Library

The symptom is a sketch that fails on names this documentation describes, or a change to the library that has no effect. A copy of the library in the Arduino `libraries` folder is built in place of the one you mean.

- **Read which copy was built.** Compile with verbose output. The output has the line `Using library TRS-80 Model1 at version ... in folder: ...`, with the version and the folder of the copy that was compiled.
- **Let the sketch check.** `M1_VERSION` is one comparable number, major x 10000 + minor x 100 + revision. A copy from before `M1Version.h` existed does not define it, and an undefined name counts as 0 here:

  ```cpp
  #include <Model1.h>

  #if M1_VERSION < 20100
  #error "This sketch needs version 2.1.0 or later of the TRS-80 Model1 library"
  #endif

  void setup() {
  }

  void loop() {
  }
  ```

- **Ask at run time.** `Model1.getVersionMajor()`, `getVersionMinor()` and `getVersionRevision()` return the version of the copy that was compiled.
- **Fix:** replace or remove the copy in the `libraries` folder; the Arduino IDE builds what is there. With `arduino-cli`, `--library <folder>` names the copy to build, as [CONTRIBUTING.md](../CONTRIBUTING.md) shows.

Once the new copy is the one that is built, a sketch written for an earlier version may stop compiling. [Migration](Migration.md) maps each compiler message to the change behind it.

## 'Keyboard' Does Not Name a Type

The Arduino IDE 2 installs a library of its own named Keyboard, for boards that act as a USB keyboard, and its header is `Keyboard.h` too. A sketch whose first include is `<Keyboard.h>` gets that library:

```cpp
#include <Keyboard.h>
#include <Model1.h>

Keyboard keyboard;

void setup() {
    Model1.begin();
}

void loop() {
}
```

Built for the Mega 2560 by the arduino-cli 1.4.1 that comes with the IDE, next to its Keyboard library 1.0.6, the sketch above stops with this, the folders shortened:

```text
In file included from .../KeyboardFirst/KeyboardFirst.ino:1:0:
.../Arduino15/libraries/Keyboard/src/Keyboard.h:29:2: warning: #warning "Using legacy HID core (non pluggable)" [-Wcpp]
 #warning "Using legacy HID core (non pluggable)"
  ^~~~~~~
.../KeyboardFirst/KeyboardFirst.ino:4:1: error: 'Keyboard' does not name a type
 Keyboard keyboard;
 ^~~~~~~~
Multiple libraries were found for "Keyboard.h"
  Used: .../Arduino15/libraries/Keyboard
  Not used: .../libraries/TRS-80_Model1
```

**Fix:** include `Model1.h` before `Keyboard.h`. Once `Model1.h` has brought this library into the build, `Keyboard.h` is found in it, and the other library is not looked for. The examples and [Keyboard](Keyboard.md#example) include them in that order.

## Undefined Reference to sketch_needs_include_SDCard_h_for_the_SD_card

The sketch compiles, and the link stops with lines such as:

```
<file>.cpp:<line>: undefined reference to `sketch_needs_include_SDCard_h_for_the_SD_card()'
collect2: error: ld returned 1 exit status
```

The file is `Model1.cpp`, `M1Shield.cpp` or `Video.cpp` of the library, whichever holds the method the sketch calls, and the line moves from version to version.

The sketch calls a method that writes to or asks the SD card, such as `Model1.dumpMemoryToSD()`, `ROM::dumpROMToSD()`, `Video::captureToSD()` or `M1Shield.isSDCardInserted()`, but no header of the sketch brings the SD library into the build. Since 2.3.0 the library compiles its SD code only into a sketch that does, so that every other sketch is about 3.6 KB of flash and 609 bytes of SRAM smaller.

**Fix:** add `#include <SDCard.h>` to the sketch, beside its other includes. [The SD Library in a Build](SDCard.md#the-sd-library-in-a-build) lists the headers that do the same and the methods that need one.

**The error stays after the include was added.** arduino-cli, the Arduino IDE 2 and the CI of this repository build the library again when the set of libraries in the build changes. An older builder, such as that of the Arduino IDE 1.8, can keep the library files it compiled without the SD library: delete the build folder, or close the IDE and open it again, and build once more.

## Undefined Reference into This Library from Another Library

A sketch that uses a library of another author, one that is built on this library, compiles, and the link stops with lines that name a file of that other library and a name of this one. Built for the Mega 2560 with the bundled arduino-cli 1.4.1, a sketch whose `Model1.h` comes before the header of a scratch library `M1Other`, whose `.cpp` makes a `ROM` object, stops with this, the folders shortened:

```text
.../ld: ROM.cpp.o: plugin needed to handle lto object
.../M1Other/src/M1Other.cpp:7: undefined reference to `ROM::ROM()'
.../M1Other/src/M1Other.cpp:8: undefined reference to `ROM::getChecksum(unsigned char)'
collect2: error: ld returned 1 exit status
```

Since 2.3.0 this library is linked from an archive, as `dot_a_linkage=true` in `library.properties` asks: the linker takes from it only what the files before it on the command line use. The build lists the libraries in the order it finds them through the includes of the sketch, so a library whose header comes after the headers of this one is linked after the archive, and a part of this library that only that library uses is missing ([Compatibility](Compatibility.md#dependencies)).

**Fix:** include the header of the other library before the headers of this one. The build then finds that library first, and the archive is linked after it: the sketch above links with `#include <M1Other.h>` as its first line. A sketch that uses the same part itself, here a `ROM` object of its own, links as well.

## Multiple Definition of __vector_13

The sketch compiles, and the link stops with lines such as these, from a sketch named `Vector13` built with the bundled arduino-cli 1.4.1, the folders shortened:

```text
Tone.cpp.o (symbol from plugin): In function `timer0_pin_port':
(.text+0x0): multiple definition of `__vector_13'
.../sketch/Vector13.ino.cpp.o (symbol from plugin):(.text+0x0): first defined here
collect2: error: ld returned 1 exit status
```

`__vector_13` is the interrupt of Timer 2 that `ISR(TIMER2_COMPA_vect)` defines. A sketch that calls `Model1.begin(2)` defines it for the memory refresh, and the Arduino `tone()` function, which runs on Timer 2 on the Mega, brings a definition of its own.

**Fix:** refresh with Timer 1: `Model1.begin(1)`, and `ISR(TIMER1_COMPA_vect)` in place of `ISR(TIMER2_COMPA_vect)`. Timer 1 then takes the green and red channels of the RGB LED off PWM instead of the blue one ([Refresh Timers, PWM and the RGB LED](Model1.md#refresh-timers-pwm-and-the-rgb-led)). Or sound the buzzer of the shield with `M1Shield.buzz()`, which does not use `tone()` ([Buzzer](M1Shield.md#buzzer)).

## The Library Requires an Arduino Mega 2560

The compile stops with this line, once for each file of the library that includes `port_config.h`, the folders shortened:

```text
.../src/port_config.h:15:2: error: #error "The TRS-80 Model I library requires an Arduino Mega 2560 (ATmega2560)."
```

The build is for another board or another processor. In the Arduino IDE choose Tools > Board > Arduino Mega or Mega 2560, and then Tools > Processor > ATmega2560 (Mega 2560): the same board with the processor ATmega1280 stops with this error as well. With arduino-cli the board is `arduino:avr:mega`, or `arduino:avr:mega:cpu=atmega2560`; `arduino:avr:mega:cpu=atmega1280` gives the error. [Compatibility](Compatibility.md#board-and-core) says which boards build the library and why only the Mega 2560 is supported.

## Missing Binary Operator Before Token "("

The compile stops at the first file of the library that tests for the SD library or the Adafruit GFX Library, with a line such as:

```text
.../src/<file>.cpp:<line>:<column>: error: missing binary operator before token "("
```

The compiler is older than GCC 5 and does not know `__has_include`, the test with which these files ask whether the sketch brought that library in. Arduino AVR Boards ships avr-gcc 5.4.0 from version 1.6.22 on and 7.3.0 from 1.8.1 on.

**Fix:** update "Arduino AVR Boards" in the Boards Manager of the Arduino IDE, or with `arduino-cli core install arduino:avr`. The version the build of this repository uses is in [Board and Core](Compatibility.md#board-and-core).

## Low Memory

The Mega has 8 KB of SRAM for variables, heap and stack together. `freeMemory()` from `utils.h` returns the bytes that are free between the heap and the stack at the moment of the call:

```cpp
#include <utils.h>

void setup() {
    Serial.begin(115200);
    Serial.print(F("Free memory: "));
    Serial.println(freeMemory());
}

void loop() {
}
```

- **Read it where memory is tight**, for example after a screen was opened. The answer is smaller when the call comes from deep inside nested functions, and memory that was freed inside the heap is not counted. 0 or less means that the stack has reached the heap.
- **What the library does when memory runs out:** a screen shows `Out of memory`; a display is `not added; cannot allocate the render target`; `Model1` logs `cannot allocate ... bytes`, while 800 bytes are free between the heap and the stack, and returns `nullptr`; `M1Shield.setScreen()` refuses a screen that `new (std::nothrow)` could not create, with `M1Shield: setScreen(): screen is null; the current screen stays` in the log under the same condition.
- **Keep text in flash.** Use the `F()` forms (`setTitleF()`, `drawTextF()`, `infoF()`); a plain string literal takes SRAM for the whole run.
- **Free what you were given.** The block form of `Model1.readMemory()` without a buffer, `Model1.getState()` and `Model1.getVersion()` return memory from `malloc()` that the sketch has to `free()`; `Model1.readMemory()` and `video.read()` with a buffer of the sketch allocate nothing.

## A Display Driver Is Missing

The compiler stops at a line such as `fatal error: Adafruit_ILI9341.h: No such file or directory`. Each provider header includes the header of one driver, and that driver is a library of its own. Install the one that has the missing header with the Library Manager:

| Missing header                                                 | Library Manager package            |
| -------------------------------------------------------------- | ---------------------------------- |
| `Adafruit_GFX.h`                                               | Adafruit GFX Library               |
| `Adafruit_I2CDevice.h`, `Adafruit_SPIDevice.h`                 | Adafruit BusIO                     |
| `Adafruit_ST7789.h`, `Adafruit_ST7735.h`, `Adafruit_ST7796S.h` | Adafruit ST7735 and ST7789 Library |
| `Adafruit_ILI9341.h`                                           | Adafruit ILI9341                   |
| `Adafruit_HX8357.h`                                            | Adafruit HX8357 Library            |
| `Adafruit_SSD1306.h`                                           | Adafruit SSD1306                   |
| `Adafruit_SH110X.h`                                            | Adafruit SH110X                    |
| `SD.h`                                                         | SD                                 |

`Adafruit_ILI9325.h`, which `Display_ILI9325.h` includes, is in none of these packages, and this repository does not say where to get it. The build of this repository leaves that provider out for that reason.

A sketch that includes `M1Shield.h`, a screen header or a display provider needs the first two; one that uses only `Model1` and the classes of the Model I needs neither. SD is needed by a sketch that includes `SDCard.h`, `SD.h` or a header of the library that uses the card ([The SD Library in a Build](SDCard.md#the-sd-library-in-a-build)). Beyond that a sketch needs the driver of the provider it includes and no other. [Compatibility](Compatibility.md#dependencies) has the versions the library is built with.

## Asking for Help

Open an issue at <https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues>. The bug report form asks for what is needed. A report that the library ran on a panel, a shield or a Model I, or the checksums of a ROM set that SimpleROM does not name, goes in the [hardware report form](https://github.com/RetroStack/TRS-80-Model-I-Arduino-Library/issues/new?template=hardware_report.yml) instead. The [SupportReport](../examples/M1Shield/SupportReport/README.md) example prints part of it on the serial monitor: the library version, the compiler, the clock and the board the sketch was built for, the chip, free memory, the display provider and what `begin()` returned, the SD card, the joystick readings and the buttons held, whether the Model I is on, and the state of the bus lines. It never takes the bus, so it cannot read the ROMs: [SimpleROM](../examples/Model1/ROM/SimpleROM/README.md) names the ROM set and prints the checksum of each ROM. Have this ready:

- **The library version**: the `Using library TRS-80 Model1 at version ... in folder: ...` line of a verbose compile, or the version SupportReport prints. Between releases `main` keeps the number of the last release, so if you installed from `main`, add the commit: `git rev-parse --short HEAD` prints it in a clone, and `unzip -z` prints it for the downloaded ZIP; or else give the date of the download.
- **The tools**: what you build with, the Arduino IDE 2 or 1.8, `arduino-cli`, PlatformIO or Patchbay, and its version, and the version of the "Arduino AVR Boards" core. The builders do not all treat the library's SD and GFX tests alike ([Builders](Compatibility.md#dependencies)).
- **The board**: the library supports the Arduino Mega 2560 only. Say whether yours is an original or a clone.
- **The shield revision**, or `direct wiring`. See [Compatibility](Compatibility.md#shield-revisions).
- **The display provider and the panel**: the `Display_...` class in the sketch, and the controller, resolution and bus of the panel.
- **The Model I**, if the bus is involved: board revision, the ROM level as SimpleROM prints it, whether the [TEST modification](TESTMod.md) is fitted, the RAM (4 KB or 16 KB), whether the lower-case modification is fitted, an Expansion Interface or another device on the edge connector, and what edge pin 39 carries: the `Model I powered:` line of SupportReport with the Model I switched on, or +5V or ground measured. Also the order in which the two were switched on, and whether the Mega runs from USB or a supply of its own.
- **The SD card**, if it is involved: its capacity and make, how it was formatted (FAT16, FAT32 or exFAT, and the partition scheme), the `SD card:` line of SupportReport, and whether another card behaves the same.
- **The log**: the serial monitor at 115200 baud with a logger attached as shown at the top of this page, from reset on.
- **The smallest sketch that shows the problem**, and whether the nearest example sketch shows it as well.

A defect that can damage a Model I or the shield, or that corrupts memory, is not reported in a public issue. [SECURITY.md](../SECURITY.md) says how.
