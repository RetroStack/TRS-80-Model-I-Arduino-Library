# Native Tests

Host-compiled tests for the parts of this library that do not touch hardware.

```sh
make -C extras/test
```

`make -C extras/test SANITIZE=1` builds and runs the same tests with AddressSanitizer and UndefinedBehaviorSanitizer. They stop a test at a write past a buffer, at memory used after it was freed and at undefined arithmetic, none of which a comparison of results has to notice. CI runs the tests both ways. Going from one to the other builds every test again: the `Makefile` keeps the flags of the last build in `build.flags`.

Most of `src/` reaches AVR registers or the Arduino core and can only be compile-checked. Five parts are exceptions and are tested here:

- `RenderManager` depends solely on the `RenderTarget` interface.
- The free helpers in `utils` operate on plain types, so the logic they carry runs on the host even though their callers cannot.
- `SDCard` depends on the SD library alone, and the test puts a card of its own behind that interface.
- `UITheme.h` is constants and selection between them, with no dependency at all.
- `InputKernel` is handed the level of every button, the readings of the stick and the time, and reads no pin and no clock itself.

## What Is Covered - `test_RenderManager.cpp`

`test_RenderManager.cpp` exercises the render-target registry and the render-pass state:

- Registration: add, duplicate rejection, null rejection, capacity limit
- Removal: index shifting, non-member removal, `clearRenderTargets()`
- Pass state: `beginRenderPass()` / `endRenderPass()`, `inRenderPass()`, `getPassTarget()`
- `getActiveTarget()` falling back to the primary outside a pass
- The primary remaining the layout authority while disabled
- `displayAll()` pushing only enabled targets
- Removing the *active* target ending the pass, so a pass can never point at a target that is gone

## What Is Covered - `test_utils.cpp`

`chunkLength()`, `normalizePath()` and `pathIsWithin()` exist so that logic which used to sit inline in `Model1` and `FileBrowser` — where nothing could execute it — can be tested:

- Chunked walks of a 65535-byte range terminate and cover every byte exactly once. A `uint16_t` offset stepping by the chunk size wraps to 0 at 65536 and restarts the range; the tests pin the boundary cases that exposed it.
- Path normalization collapses `.` and `..`, squeezes repeated separators, and clamps a climb above root instead of escaping it. A result that fills its buffer exactly is accepted, one character more is refused, and the bytes behind the buffer are checked to be untouched.
- Containment compares whole path components, so `/logs` does not contain `/logsecret`. Nothing is within an empty root.
- `normalizeRootPath()` normalizes the folder a `FileBrowser` is confined to, and refuses what `normalizePath()` resolves or clamps: an empty path, a `..` segment and a result that does not fit come back as a failure with an empty result, never as `/`, which would confine the browser to the whole card. The edge of the buffer is pinned at the exact fit and one character past it.
- `normalizeRootPath()` and `pathIsWithin()` take a dot for part of a name. A restricted `FileBrowser` given `/GAMES.OLD` keeps that path whole as its root, where splitting it as a file name confined the browser to the top folder; and while the card has not said whether such a path is a folder or a file, nothing lies within the root but the path itself.

The same file tests the fixed-width arithmetic the UI shares. An `int` is 16 bits on the ATmega, so `uint16_t - uint16_t` stays unsigned there and wraps to about 65,000, where a host promotes to a 32-bit `int` and goes negative. The host cannot reproduce that, so the helpers never form a difference that could be negative, and the tests pin the boundaries: equal operands, one either side, 0, 255/256 and 65535.

- `saturatingSubtract()` and `centeredOffset()` give 0 where the plain expression wraps, such as 16-pixel text in a 10-pixel band.
- `overlayTextY()` gives `ContentScreen` the line the text of an alert or confirmation is drawn on. Text higher than its band starts at the top of the band, where the expression in the screen came to a line some 32,000 pixels away once it was taken as the `int16_t` a cursor is set with; every band and text height up to 40 pixels is checked for that and for even margins.
- `confirmLayout()` gives the region the message of a confirmation is centered in. It lies between the two labels and 6 pixels clear of each, for every pairing of labels up to 30 characters on the panel widths in use; centered on the panel instead, it ran into the longer label. Labels that leave no room, up to widths that pass 16 bits, give a region of no width that still starts on the panel.
- `stepIndex()` wraps at both ends of a list, refuses an empty list instead of naming item 0 or 255, and brings back an index left past the end of a list that shrank.
- `findEnabledIndex()` and `stepEnabledIndex()` move a selection past disabled items, as `MenuScreen` and `ButtonScreen` do. An empty list and a list of disabled items have nothing to select: both are refused with the index left alone, where the screens used to answer item 0, the start or 255. The list is never asked about an item it does not have, and every list of up to 6 items is compared, from every start and in both directions, with a walk written out item by item.
- `pageCount()`, `pageOfIndex()` and `pageFirstIndex()` agree with one another up to the largest 32-bit total, do not divide by zero, and are not cut to 8 or 16 bits.
- `pageItemCount()` and `pageClamp()` answer for a page that lies past the end, which is where a viewer stands after its file was truncated: such a page holds nothing instead of an end-minus-start that wraps to billions, the pages of a list hold every item exactly once, and with no pages left the position returns to page 0.
- `listPageOf()` gives `MenuScreen` the rows of a page. A panel asks with its own rows per page, so a second panel of another height shows the selected item as well; given the page number of the primary it showed other items. The last page of 255 items ends after the last item, where a `uint8_t` row index that kept counting came back to items 0 and 1.
- `listWindowOf()` gives `ButtonScreen` the buttons a footer shows. The window holds the selected button and moves only when it has to. A start left behind when the buttons were replaced comes back inside the list, where `count - start` went below zero and became 255 cells; a narrower second panel gets a window of its own, and no buttons or no room for one show nothing.
- `hexViewLayout()` gives `BinaryFileViewer` the rows and bytes per row it both pages and draws by. On the content area of every supported panel, each row of a page lies inside the area and no further row would, a row ends before the right edge, and paging through files of sizes around one page shows every byte on exactly one page. The layout of each panel is pinned, as are the address widths at 64 KB and 16 MB, and every area up to 700 by 300 pixels is checked for the same properties.
- `rgb565Luminance()` and `rgb565IsMonoForeground()` are compared with the floating-point formula in the monochrome display providers for all 65,536 colors, in 32-bit float as the ATmega evaluates it and in 64-bit double. Every color lights the same pixel; the luminance itself differs by at most 1, and the test prints for which colors.
- `pageWaitStep()` gives `ConsoleScreen` the next step of a page that waits to be turned, for the blocked `print()`, for `loop()` and for a button that arrives through `actionTaken()` alike. Each paging mode is pinned for every button, at the millisecond before the timeout and at the timeout, and with the timeout held. A mode that waits for neither a timeout nor a button turns the page whatever else holds: a page left waiting when such a mode was chosen used to wait forever.
- `pinUseOf()` tells `M1Shield.addDisplay()` whether a pin a second panel asks for has a use already, and which. Both ends of a run of pins are in use and the pins next to it are free. A negative pin stands for a line that is not connected: it is never in use, and -1 is not taken for pin 255, whose bits it has. Where runs overlap the first one answers, and a run that ends before it starts holds no pin. The numbers from 70 to 127, which a pin argument can hold and the Mega 2560 has no pin for, are closed by a run of their own, as the table of the shield closes them: none of them is free.
- `consoleCharStep()` lays the text of `ConsoleScreen` out one character at a time: where a character is shown, where a newline, a tab and the end of a line take the cursor, and when the page has no room left. A full page takes no character that needs room, a fresh page takes every character however small it is, and sums that pass 16 bits do not come back small and look as if they fitted.
- `pageFullStep()` says what `ConsoleScreen` does about a full page: a paging mode that waits shows its prompt at once, and one that waits for nothing keeps the page until a character needs room. A model console runs both helpers the way `ConsoleScreen::write()` does. Exactly one page of lines is still all there afterwards, where clearing the page with the newline that filled it erased the last line as it was drawn; of 1 to 12 lines on a page of 4 the last `((N - 1) mod 4) + 1` are shown, line by line and in one piece.

## What Is Covered - `test_SDCard.cpp`

`SDCard.cpp` is compiled unchanged against `stub/SD.h`, and the test file supplies the card behind that header. The card models the three properties of the SD library the helper depends on: a card answers nothing until `begin()` has initialised it, the library keeps the one block it read last and answers from it without asking the card, and `peek()` on a file that never opened returns 0.

- A mount is made once and reused; `mount()` does not touch the card while one is remembered, and `remount()` always does.
- A card pulled and put back between two operations is mounted again by the next `open()`, whichever block the library still holds, for reading and for writing.
- A card swapped for one without the file does not open the file from memory.
- A null or empty path, which is what a `String` that could not be allocated hands over, opens nothing and leaves the card and the remembered mount alone. The SD library would read through the null pointer and open the top folder for the empty path.
- A missing file, an empty file and a missing card each cost one fresh mount and no more, and leave no file open.

## What Is Covered - `test_loggers.cpp`

`SerialLogger.cpp`, `SDCardLogger.cpp` and `CompositeLogger.cpp` are compiled unchanged against `stub/Print.h` and `stub/SD.h`; the test file supplies the serial port and the card, and defines `INFO`, `WARN`, `ERR` and `DEBUG` as macros before it includes them, as a sketch may.

- A muted logger writes nothing through `print()`, `println()` and `write()` either, and reports 0. A line ends in one CR LF whether it was handed a line feed or a CR LF.
- `SDCardLogger::begin()` fails without a card and for a name the card does not open, the logger keeps its own copy of the name, a line or a `println()` is one open of the file, and after a failed write the card is left alone until `begin()` succeeds again.
- `CompositeLogger` refuses itself, two composites that hold each other pass a line on once, and a line reaches every logger formatted once, one that implements the level methods alone included.

## What Is Covered - `test_hardware.cpp`

The hardware classes reach AVR registers and cannot run here. What they compute before they touch a register sits in `utils`, or in a source that needs nothing but the stub, and is tested in this file. The file supplies what such a source uses of the Arduino core that `stub/Arduino.h` does not have: two ways to read flash, and a `String` with the few operations `KeyboardChangeIterator::keyName()` needs.

- `chunkLength()` walks all 65536 bytes of the Model 1 address space, one more than a 16-bit length can name: the walk `Model1.dumpMemoryToSD()` makes ends after exactly 65536 bytes and 1024 chunks of 64, the last chunk is full, and a 16-bit total walks as before.
- `copyOverlapsAhead()` tells `Model1.copyMemory()` when a copy has to run from the last byte down. The test copies on a 64 KB array in the order the helper asks for and compares the result with a copy made from a snapshot: a line moved right by one keeps every character, where a copy that always ran upwards smeared the first one across the line. Ranges that run past 0xFFFF are covered, which a sum of address and length misses because it wraps; so is every copy of 1 to 12 bytes over up to 14 bytes in both directions. A range longer than half the address space that overlaps itself at both ends is recognized, and refused, because neither direction copies it.
- `textPartLength()` cuts the text of `Model1.getState()` into the parts `Model1.logState()` logs. The 220 characters of a state become three parts that each fit a log line, end between two fields and together are the whole text, where one line through the logger was cut after 127 characters. With every limit from 1 to 230 the parts fit and lose nothing but separators, and an empty text, a missing text and a limit of 0 end the walk.
- `clampIndex()`, `nextCursorRow()` and `advanceCursor()` move the cursor of `Video`. The cursor stays a cell of the viewport: after the last cell it rests at the start of the last row and reports that there is no next cell, where the arithmetic in `Video` left it one row below the viewport until a scroll brought it back, and a scroll that was cut short did not. A cursor left outside by a smaller viewport comes back to its last row or column, an empty range gives 0 where `width - 1` gave 255, and for every viewport up to 64x16 a cursor passes every cell once and is inside after a step from any of the positions tried, in and out of the viewport.
- `findROMName()` searches the table of `ROMSignatures.h` that `ROM.identifyROM()` uses. The checksums of System-80 ROM-4 are ROM-4, where the first entry that matched won and the ROM-5 entry, which leaves ROM D open, stood before it. Every entry is found by its own checksums, so no entry hides another, with one exception that is pinned as it is: System-80 ROM-1 and ROM-2 carry the same checksums and both answer as ROM-2. Checksum B is compared even where the table holds 0 for it.
- `busStatus16()` reports the direction of the address bus for `AddressBus.getState()`. Of all 65536 values only 0xFFFF is `o` and only 0 is `i`; a bus with one half as outputs is `?`, where the 8-bit `busStatus()` it used to go through saw the low byte alone.
- `toneHalfPeriod()`, `toneCycles()` and `isExactMicrosecondDelay()` time `Cassette.play()`. 440 Hz and 1 kHz keep their numbers: 1136 and 500 us per half period, left to `delayMicroseconds()`, 440 and 1000 periods in a second; so does every tone from 31 Hz up. Below that half a period is more than the 16383 us `delayMicroseconds()` waits exactly, which is told apart for every frequency from 1 Hz to 65535 Hz, where every half period went to `delayMicroseconds()` and 20 Hz came out near 58 Hz. A tone shorter than one period is one period, where it was none.
- `noteDurationMs()` gives `Cassette.playSong()` the length of a note. A tempo or a fraction that is 0 or negative gives 0 instead of a division by zero and a conversion from float that is undefined, and a duration past 32 bits gives the largest value.
- `KeyboardChangeIterator` is compiled into the test and walked over snapshots. The loop the documentation gives, read and then `next()`, visits every change once, the first included. Past the last change every accessor answers 0, false or an empty name and `next()` stays there, where they read beyond the snapshots and the lookup tables. A key released in the scan in which shift changes reports the value it was held with. The limit is pinned as well: a release one scan after shift went up reports the unshifted value. The nine keys without a character report their `KEY_*` constant and their name.

## What Is Covered - `test_UITheme.cpp`

`UITheme.h` holds the character cell and the palette every screen draws with, and `rgb565TextColorOn()` picks the text of a notification. A monochrome panel shows a color as a lit or an unlit pixel, so text is readable there only when it and its background fall on different sides of `rgb565IsMonoForeground()`.

- Every background and text pair the screens draw is readable on a monochrome panel: header, footer, progress bar, alert, confirmation, paging prompt, content-area messages, viewer and logger text, and menu rows and footer buttons in every combination of selected, enabled and alternate.
- On such a panel the selected row is the inverse of the others, and a disabled row is light on dark.
- The palette color panels get is pinned to the values the screens carried before they shared the header, so changing a color is a decision.
- The notification text is black on the default yellow, white below half luminance, and shows on all 65,536 backgrounds on a monochrome panel.

## What Is Covered - `test_input.cpp`

`M1Shield.loop()` reads seven buttons, the stick and the clock, and `InputKernel` decides what they amount to: which press is new, where the stick points, when a held direction or direction button repeats and whether the screen is told. The tests play inputs into the kernel pass by pass, as `loop()` does, and compare what was sent, and when, with a list written out in the test.

- All 65,536 pairs of stick readings fall in the region a table gives them: a dead zone from 100 to 155 on both axes, four sides and four corners.
- A press is reported once however long the button is held, each button reports itself alone, and the button of the stick is polled only while the joystick is active.
- A button counts as pressed for 40 ms from its press whatever it reads, so contacts that bounce as it goes down are the same press.
- After those 40 ms the button is let go once it has read up for 40 ms since it last read down. Contacts that bounce as it comes up are not a second press, whether it was held for 250 ms or for 65 s. Taps 60 ms apart are all reported, down to 40 ms between two of them; let go for 39 ms, they are one press.
- A held LEFT, RIGHT, UP or DOWN is sent on its press, again after 400 ms and then every 120 ms, on passes that find it down, and stops when it is let go: the delay and the rate of the stick. Each held button repeats from its own press. MENU, SELECT and the button of the stick are sent once.
- `inputButtonStep()`, which the `was...Pressed()` methods call, and the pass over all buttons work on the same state: a press is reported to whichever asks first. Asked on its own, a held button is one press and never a repeat, and a press that was taken there does not repeat in the pass.
- Each of the eight directions is sent on the pass that finds it, again after 400 ms and then every 120 ms. Turning to another direction or touching the center starts over, and buttons pressed meanwhile neither send the direction again nor delay its repeat.
- A pass with no press and no direction is not for the screen. A stick held right for a second has it called six times; it used to be called on the other 994 passes as well, with no action.
- `inputDropHeld()`, which `M1Shield` calls when a screen takes over, silences the direction the stick is held in at that moment. It does not repeat, and turning the stick elsewhere sends nothing either, until it has been at the center. A button that is held at that moment does not repeat and is not pressed anew; its next press, after it was let go for 40 ms, is sent and repeats.
- The offsets are the readings less 127, stop at +127, and are 0 while the joystick is not active.
- Times are 16 bits of milliseconds. A hold of 65.6 s, a window and a repeat of the stick or of a button with the clock wrapping inside them behave like any other.

## What Is Covered - `test_version.cpp`

`M1Version.h` is the version a sketch and `Model1.getVersion()` see; `library.properties` is the version the Arduino tooling sees. The test fails when the two differ, so a release cannot bump one and forget the other.

## Stubs

`stub/Arduino.h` and `stub/Adafruit_GFX.h` provide the minimum the headers need — fixed-width integer types, and an empty polymorphic `Adafruit_GFX` that the manager never calls through. The stubs grow only when a test needs them; `utils.cpp` guards its inline AVR assembly behind `#ifdef __AVR__` so the translation unit compiles on the host untouched.

`stub/SD.h` declares the part of the SD library that `SDCard.cpp` and `SDCardLogger.cpp` call and defines none of it. `test_SDCard.cpp` and `test_loggers.cpp` each supply the definitions, so the behavior of the card is in the test that depends on it. `stub/Print.h` is the `Print` and `String` the loggers build on.

## Adding a Test

Add `test_<Thing>.cpp`, list `test_<Thing>` in `TESTS` in the `Makefile`, and give it a rule like the others: its sources as prerequisites and `$(call build,...)` as the recipe. Keep the binary named after its source and without an extension. `.gitignore` ignores every `extras/test/test_*` that has none, so a new binary stays out of `git status` with nothing more to list. Run the new test with `SANITIZE=1` as well; CI does.

Include `check.h` instead of defining the harness again: `CHECK(condition, "what is expected")` prints one line per expectation, and `main()` ends with `return checkSummary();`, which is non-zero on failure so `make` and CI stop.
