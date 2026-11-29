# Native Tests

Host-compiled tests for the parts of this library that do not touch hardware.

```sh
make -C extras/test
```

`make -C extras/test SANITIZE=1` builds and runs the same tests with AddressSanitizer and UndefinedBehaviorSanitizer. They stop a test at a write past a buffer, at memory used after it was freed and at undefined arithmetic, none of which a comparison of results has to notice: a `FlashBuffer` that allocates one byte too few passes every check of the plain run and fails this one. CI runs the tests both ways. Going from one to the other builds every test again: the `Makefile` keeps the flags of the last build in `build.flags`.

## The Tests

Most of `src/` reaches AVR registers or the Arduino core and can only be compile-checked. What does not is compiled here as it is and run, and so are `M1Shield` and the screens, on a board that the test plays. `make` builds ten binaries and runs them in this order, every one of them whether or not one before it failed. It names the binaries that failed in a last line, `--- failed: ...`, and fails when there is one:

| Binary | Built from `src/` | What it covers |
| --- | --- | --- |
| `test_RenderManager` | `RenderManager.cpp`, `RenderTarget.h` | The registry of render targets, the render pass, and what a target answers by default |
| `test_utils` | `utils.cpp` | The arithmetic and layout the screens share, and the paths of `FileBrowser` |
| `test_version` | `M1Version.h` | The version in the source against the one in `library.properties` |
| `test_SDCard` | `SDCard.cpp`, `FlashBuffer.cpp` | The mount helper, with a card the test supplies |
| `test_UITheme` | `UITheme.h`, `utils.cpp` | The palette: readable on a 1-bit panel, pinned on a color panel; the chrome of each display |
| `test_hardware` | `utils.cpp`, `KeyboardChangeIterator.cpp`, `ROMSignatures.h`, `M1MemoryMap.h` | What the hardware classes compute before they touch a register |
| `test_input` | `InputKernel.cpp` | The buttons and the stick as a state machine on plain values |
| `test_loggers` | `SerialLogger.cpp`, `SDCardLogger.cpp`, `CompositeLogger.cpp`, `ILogger.cpp`, `SDCard.cpp`, `FlashBuffer.cpp`, `utils.cpp` | The three loggers, with a serial port and a card the test supplies |
| `test_text` | `utils.cpp` | Binary strings, status characters, line ends, `FlashBuffer` and the smallest path buffers |
| `test_screens` | `M1Shield.cpp`, `Screen.cpp`, `ContentScreen.cpp`, `MenuScreen.cpp`, `ButtonScreen.cpp`, `ConsoleScreen.cpp`, `LoggerScreen.cpp`, `InputKernel.cpp`, `RenderManager.cpp`, `DisplayRenderTarget.cpp`, `SDCard.cpp`, `ILogger.cpp`, `FlashBuffer.cpp`, `utils.cpp` | The screen layer on a board the test plays: what the displays record and what `M1Shield` does with its pins |

These sources run on the host because of what they depend on:

- `RenderManager` depends solely on the `RenderTarget` interface.
- The free helpers in `utils` operate on plain types, so the logic they carry runs on the host even though their callers cannot.
- `SDCard` depends on the SD library alone, and the test puts a card of its own behind that interface.
- `UITheme.h` is constants and selection between them, with no dependency at all. `ROMSignatures.h` and `M1MemoryMap.h` are a table with its search and constants.
- `InputKernel` is handed the level of every button, the readings of the stick and the time, and reads no pin and no clock itself.
- The loggers depend on `Print`, `String`, the SD library and `millis()`. The stubs stand in for the first three, and the test is the clock.
- `KeyboardChangeIterator` works on two snapshots of eight bytes each and needs a `String` for the name of a key.
- `M1Shield` and the screens depend on pins, the clock, `Adafruit_GFX` and `Model1`. `stub/FakeShield.cpp` is the pins and the clock, the `Adafruit_GFX` of the stub records what is drawn instead of drawing it, and `stub/Model1Stub.cpp` answers the two things `M1Shield` asks of `Model1`. `Model1.cpp` itself, the bus classes, `Cassette`, `Video`, `Keyboard` and `ROM` drive the Model 1 through registers and timers and stay off the host.

## What Is Covered - `test_RenderManager.cpp`

`test_RenderManager.cpp` exercises the render-target registry and the render-pass state:

- Registration: add, duplicate rejection, null rejection, capacity limit
- Removal: index shifting, non-member removal, `clearRenderTargets()`
- Pass state: `beginRenderPass()` / `endRenderPass()`, `inRenderPass()`, `getPassTarget()`
- `getActiveTarget()` falling back to the primary outside a pass
- The primary remaining the layout authority while disabled
- Ordered insert keeping the layout authority at index 0: `insertRenderTarget()` at index 0 makes the new target the primary and moves the others along, which is what `M1Shield.begin()` needs when it is called a second time; a duplicate and a null pointer are refused, and an index past the end appends
- `displayAll()` pushing only enabled targets
- Removing the *active* target ending the pass, so a pass can never point at a target that is gone
- `displayAll()` reporting a failure when one enabled target fails and still pushing the targets behind it; no target, or none that is enabled, is not a failure
- The ends of the registry: a target inserted between two others, a full manager refusing a ninth target at every index, the first and the last of eight removed, and a pass that goes on when a target other than the one being drawn is removed
- What a `RenderTarget` answers when it does not say otherwise: `isSmallDisplay()` up to 128 pixels on either side and not from 129, `isMonochrome()` false and `getProvider()` null

## What Is Covered - `test_utils.cpp`

`normalizePath()` and `pathIsWithin()` exist so that logic which used to sit inline in `FileBrowser`, where nothing could execute it, can be tested:

- Path normalization collapses `.` and `..`, squeezes repeated separators, and clamps a climb above root instead of escaping it. A result that fills its buffer exactly is accepted, one character more is refused, and the bytes behind the buffer are checked to be untouched.
- Containment compares whole path components, so `/logs` does not contain `/logsecret`. Nothing is within an empty root.
- `normalizeRootPath()` normalizes the folder a `FileBrowser` is confined to, and refuses what `normalizePath()` resolves or clamps: an empty path, a `..` segment and a result that does not fit come back as a failure with an empty result, never as `/`, which would confine the browser to the whole card. The edge of the buffer is pinned at the exact fit and one character past it.
- `normalizeRootPath()` and `pathIsWithin()` take a dot for part of a name. A restricted `FileBrowser` given `/GAMES.OLD` keeps that path whole as its root, where splitting it as a file name confined the browser to the top folder; and while the card has not said whether such a path is a folder or a file, nothing lies within the root but the path itself.

The same file tests the fixed-width arithmetic the UI shares. An `int` is 16 bits on the ATmega, so `uint16_t - uint16_t` stays unsigned there and wraps to about 65,000, where a host promotes to a 32-bit `int` and goes negative. The host cannot reproduce that, so the helpers never form a difference that could be negative, and the tests pin the boundaries: equal operands, one either side, 0, 255/256 and 65535.

- `saturatingSubtract()` and `centeredOffset()` give 0 where the plain expression wraps, such as 16-pixel text in a 10-pixel band. `centeredOffset()` also places the title in the header at each size it can have: 5, 9 and 13 pixels down in a header of 34, 2 and 6 in one of 20, 1 in one of 10.
- `overlayTextY()` gives `ContentScreen` the line the text of an alert or confirmation is drawn on. Text higher than its band starts at the top of the band, where the expression in the screen came to a line some 32,000 pixels away once it was taken as the `int16_t` a cursor is set with; every band and text height up to 40 pixels is checked for that and for even margins.
- `confirmLayout()` gives the region the message of a confirmation is centered in. It lies between the two labels and 6 pixels clear of each, for every pairing of labels up to 30 characters on the panel widths in use; centered on the panel instead, it ran into the longer label. Labels that leave no room, up to widths that pass 16 bits, give a region of no width that still starts on the panel.
- `stepIndex()` wraps at both ends of a list, refuses an empty list instead of naming item 0 or 255, and brings back an index left past the end of a list that shrank.
- `findEnabledIndex()` and `stepEnabledIndex()` move a selection past disabled items, as `MenuScreen` and `ButtonScreen` do. An empty list and a list of disabled items have nothing to select: both are refused with the index left alone, where the screens used to answer item 0, the start or 255. The list is never asked about an item it does not have, and every list of up to 6 items is compared, from every start and in both directions, with a walk written out item by item.
- `pageCount()`, `pageOfIndex()` and `pageFirstIndex()` agree with one another up to the largest 32-bit total, do not divide by zero, and are not cut to 8 or 16 bits.
- `pageItemCount()` and `pageClamp()` answer for a page that lies past the end, which is where a viewer stands after its file was truncated: such a page holds nothing instead of an end-minus-start that wraps to billions, the pages of a list hold every item exactly once, and with no pages left the position returns to page 0.
- `listPageOf()` gives `MenuScreen` the rows of a page. A panel asks with its own rows per page, so a second panel of another height shows the selected item as well; given the page number of the primary it showed other items. The last page of 255 items ends after the last item, where a `uint8_t` row index that kept counting came back to items 0 and 1.
- `listWindowOf()` gives `ButtonScreen` the buttons a footer shows. The window holds the selected button and moves only when it has to. A start left behind when the buttons were replaced comes back inside the list, where `count - start` went below zero and became 255 cells; a narrower second panel gets a window of its own, and no buttons or no room for one show nothing.
- `listWindowOf()` also says at which ends of the window the list goes on, which is where `ButtonScreen` draws a mark: before it exactly when it does not start with the first item, after it exactly when it does not end with the last, for every start, list and row tried, and at neither end of a list that fits the row or of a row without a cell.
- `formatListPosition()` writes the position `MenuScreen` shows in its header, and `ButtonScreen` on a bar of one button. Every index of every list of up to 255 items on nine page sizes is the item and the count as `snprintf()` writes them, `1/20` to `255/255`, in 8 bytes and with its length returned; a list the page holds whole, and an empty one, have no position; an index past the end is the last item.
- `headerSplit()` shares the header line between the title and that position. The room is that of the longest position, `N/N`, so the title does not move with the selection; a title that is a character clear of the room when centered in the line stays there, and any other is centered in, and cut to, what is left. On every line up to 480 pixels the title as it is drawn ends before the room, a line shorter than the room shows the title alone, and a title whose width is past 16 bits is too long and not as short as its low bits.
- `headerRefreshOf()` decides what a header draws again when its screen refreshes its content: the position alone after a move, the whole header when the list has another length, and nothing when the text to show is the one shown, as it is on a display whose page holds the list. Over 11 values of each argument something is drawn exactly when the position is another text, and the whole header whenever the room for it is another.
- `headerTextSize()` picks the text size of the title in that header: the largest, from the one the display has for its title down to 1, at which the title is whole in the part of the line `headerSplit()` gives it. On every line up to 480 pixels, for titles of up to 90 characters with and without a position beside them, the title is whole at the size chosen unless that is size 1, it is not whole at any larger size, and a title that is whole at the largest size keeps it, which is the header as it was drawn when it had one size. A title whose width is past 16 bits is too long at every size.
- `hexViewLayout()` gives `BinaryFileViewer` the rows and bytes per row it both pages and draws by. On the content area of every supported panel, each row of a page lies inside the area and, beside the status line, no further row would, a row ends before the right edge, and paging through files of sizes around one page shows every byte on exactly one page. The layout of each panel is pinned, as are the address widths at 64 KB and 16 MB, and every area up to 700 by 300 pixels is checked for the same properties.
- `hexViewLayout()` also says whether the last row of the area is the status line: it is where 8 rows fit, which is every supported panel but 128x64, and a page then has the rows before it. On every area up to 700 x 300 pixels the rows of a page and the status line fit, and no further row would.
- `formatTextViewerStatus()` and `formatHexViewerStatus()` write the status lines of the two file viewers into a buffer on the stack: page and pages, the first column shown or the bytes shown and the size of the file, in the full and the compact form. The longest of each fits `VIEWER_STATUS_SIZE`; a buffer that is shorter loses whole parts from the end, so that a line never ends inside a page count or a range, and nothing is written past its size.
- `pathBaseName()` gives the viewers the title they start with: the name behind the last slash, the path itself where it has none, and an empty text for a path that ends in a slash, is empty or is null.
- `textPageIndexNote()` and `textPageIndexFind()` are the sparse index `TextFileViewer` finds a page by: 32 page starts for a file of any length. A page start is taken when it is the next one in order; a full index gives up every second one and doubles its step. For files of 1 to 300000 pages a page is found from a page at or before it, less than one step away, with 17 to 32 page starts held once there are more pages than that and a step under a 16th of the file.
- `textPageIndexCount()` counts lines as the viewer shows them, one for each line feed and one for text behind the last, and notes the start of every page, whatever the size of the blocks the file is read in. A file counted at any length and then at its full one gives the count of one pass and reads again less than a line, and a last line that gets its line feed later is not counted twice. `textPageIndexContinues()` refuses a file that got shorter, and `textPageIndexSetLayout()` forgets the page starts of another layout and keeps the lines. Offsets and line counts past 65535 are pinned.
- `percentOf()` is the progress of a read through a file of up to 4 GB: exact where `position * 100` wrapped at 42 MB, never more than 100, and 0 of nothing.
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
- `open()` with a `String` and `openF()` with a flash string behave as `open()` with a C string: they mount once and reuse the mount, pass the mode on, mount again after a swap and forget the mount without a card. An empty `String`, an empty flash string and a null one open nothing and leave the card and the remembered mount alone.

## What Is Covered - `test_loggers.cpp`

`SerialLogger.cpp`, `SDCardLogger.cpp` and `CompositeLogger.cpp` are compiled unchanged against `stub/Print.h` and `stub/SD.h`; the test file supplies the serial port and the card, and defines `INFO`, `WARN`, `ERR` and `DEBUG` as macros before it includes them, as a sketch may.

- A muted logger writes nothing through `print()`, `println()` and `write()` either, and reports 0. A line ends in one CR LF whether it was handed a line feed or a CR LF.
- `SDCardLogger::begin()` fails without a card and for a name the card does not open, the logger keeps its own copy of the name, a line or a `println()` is one open of the file, and after a failed write the card is left alone until `begin()` succeeds again.
- `CompositeLogger` refuses itself, two composites that hold each other pass a line on once, and a line reaches every logger formatted once, one that implements the level methods alone included.
- Its list at both ends: no logger is neither removed nor found, a logger is removed by pointer from between two others, from the end and as the only one, a removed logger takes no further line and is accepted again, and a list of eight that was cleared, or that lost one, has exactly that room again.
- `write()` with a buffer that is not there, on `SerialLogger`, `SDCardLogger` and `CompositeLogger`, takes nothing and leaves the port, the card and the other loggers alone. `SerialLogger` read from the missing buffer.
- `SerialLogger.write()` sends a buffer of 70000 bytes once, each line feed as CR LF. Its count was 16 bits, which is every size there is on the ATmega and never reached the end of this one.
- Every level is dropped below the minimum level of a logger and passes from it up, muting silences the level methods and the print path alike, a line that is dropped is not formatted, and timestamps put `formatElapsedTime()` in front of a line, with one session marker in a file.
- `logLineIndent()` and `logRowLength()` lay the lines of `LoggerScreen` out. They are pinned for the panels in use and at the ends of their ranges: a prefix of 200 columns doubles to 400 and not to what 8 bits leave of it, and a row of 256 columns takes 256 characters.

## What Is Covered - `test_hardware.cpp`

The hardware classes reach AVR registers and cannot run here. What they compute before they touch a register sits in `utils`, or in a source that needs nothing but the stub, and is tested in this file.

- `chunkLength()` exists so that the chunked loops of `Model1`, which sat inline where nothing could execute them, can be tested. Chunked walks of a 65535-byte range terminate and cover every byte exactly once. A `uint16_t` offset stepping by the chunk size wraps to 0 at 65536 and restarts the range; the tests pin the boundary cases that exposed it.
- `chunkLength()` walks all 65536 bytes of the Model 1 address space, one more than a 16-bit length can name: the walk `Model1.dumpMemoryToSD()` makes ends after exactly 65536 bytes and 1024 chunks of 64, the last chunk is full, and a 16-bit total walks as before.
- `copyOverlapsAhead()` tells `Model1.copyMemory()` when a copy has to run from the last byte down. The test copies on a 64 KB array in the order the helper asks for and compares the result with a copy made from a snapshot: a line moved right by one keeps every character, where a copy that always ran upwards smeared the first one across the line. Ranges that run past 0xFFFF are covered, which a sum of address and length misses because it wraps; so is every copy of 1 to 12 bytes over up to 14 bytes in both directions. A range longer than half the address space that overlaps itself at both ends is recognized, and refused, because neither direction copies it.
- `textPartLength()` cuts the text of `Model1.getState()` into the parts `Model1.logState()` logs. The 220 characters of a state become three parts that each fit a log line, end between two fields and together are the whole text, where one line through the logger was cut after 127 characters. With every limit from 1 to 230 the parts fit and lose nothing but separators, and an empty text, a missing text and a limit of 0 end the walk.
- `clampIndex()`, `nextCursorRow()` and `advanceCursor()` move the cursor of `Video`. The cursor stays a cell of the viewport: after the last cell it rests at the start of the last row and reports that there is no next cell, where the arithmetic in `Video` left it one row below the viewport until a scroll brought it back, and a scroll that was cut short did not. A cursor left outside by a smaller viewport comes back to its last row or column, an empty range gives 0 where `width - 1` gave 255, and for every viewport up to 64x16 a cursor passes every cell once and is inside after a step from any of the positions tried, in and out of the viewport.
- `tabSpaces()` counts the spaces `Video` writes for a tab. A tab ends on the next stop, every 4 columns, or with its row: from column 8 of a viewport of 10 columns it is 2 spaces, where the 4 that were written ran into the next row. From every column of every width up to 255 a tab writes 1 to 4 spaces and ends on a stop or at the end of the row, and a column past the row has nothing to fill.
- `videoCharacterToLocal()` is the conversion behind `Video::convertModel1CharacterToLocal()`, which `captureToSD()` and a `read()` that is not raw use. The codes below 0x80 come out as before, those below 0x20 as `@` to `_`. Of the 128 codes from 0x80 on, the graphics cells, the empty cell 0x80 is a space and the 127 others are `#`, where bit 7 was cleared and 0x80 came out as `@`, 0x81 as `A`, the full block 0xBF as `?` and 0xA0 as a space. No code gives a byte below a space or with bit 7 set.
- `findROMName()` searches the table of `ROMSignatures.h` that `ROM.identifyROM()` uses. The checksums of System-80 ROM-4 are ROM-4, where the first entry that matched won and the ROM-5 entry, which leaves ROM D open, stood before it. Every entry is found by its own checksums, so no entry hides another, with one exception that is pinned as it is: System-80 ROM-1 and ROM-2 carry the same checksums and both answer as ROM-2. A 0 in the table stands for any checksum for B as it does for C and D: "LI v1.0" and the diagnostic ROM are found by their A whatever B reads, where B was compared even then and the two were found only when it read 0.
- `romChecksumIsEmpty()` tells the ROM sketches a slot that reads the same byte at every address. A slot of 0xFF bytes sums to 0xF000 in the 4 KB of ROM A, B and C and to 0xFC00 in the 1 KB of ROM D, and those values and 0 are empty for their own length only; a checksum one off is not, and no checksum of the ROM table is. For every length from 0 to 65535 the sum of 0xFF bytes, carried in 32 bits and cut to 16 as `ROM.getChecksum()` cuts it, and 0 read as empty.
- `toneHalfPeriod()`, `toneCycles()` and `isExactMicrosecondDelay()` time `Cassette.play()`. 440 Hz and 1 kHz keep their numbers: 1136 and 500 us per half period, left to `delayMicroseconds()`, 440 and 1000 periods in a second; so does every tone from 31 Hz up. Below that half a period is more than the 16383 us `delayMicroseconds()` waits exactly, which is told apart for every frequency from 1 Hz to 65535 Hz, where every half period went to `delayMicroseconds()` and 20 Hz came out near 58 Hz. A tone shorter than one period is one period, where it was none.
- `toneCycles()` counts the microseconds of a tone in 32 bits. A duration past 4294967 ms, 71 minutes, counts as 4294967 ms, where the low bits of its microseconds were taken and 4294968 ms of 1 kHz came out as one period. Half a period of 0x80000000 us or more is one period, where its double was 0, a division by zero, or a few microseconds. At every frequency from 1 Hz to 65535 Hz a longer duration is never fewer periods, and the count is what 64 bits give.
- `noteDurationMs()` gives `Cassette.playSong()` the length of a note. A tempo or a fraction that is 0 or negative gives 0 instead of a division by zero and a conversion from float that is undefined, and a duration past 32 bits gives the largest value.
- `KeyboardChangeIterator` is compiled into the test and walked over snapshots. The loop the documentation gives, read and then `next()`, visits every change once, the first included. Past the last change every accessor answers 0, false or an empty name and `next()` stays there, where they read beyond the snapshots and the lookup tables. A key released in the scan in which shift changes reports the value it was held with. The limit is pinned as well: a release one scan after shift went up reports the unshifted value. The nine keys without a character report their `KEY_*` constant and their name, and `specialKeyName()` gives each of them that name by its value and no other of the 256 values a name.
- The whole keyboard matrix is walked key by key. Each of the 43 keys with a character reports it and is named by it, lower-case letters without shift and upper-case letters and the upper symbols with it. The 12 positions without a key each report a value of their own and are named by it in hex, and no two of the 64 positions share a value. All 64 keys changing in one scan are 64 changes in the order of their index. The iterator keeps the snapshots it was given, so the arrays can be reused at once, and `isShiftPressed()` is the state of shift in the current snapshot, whichever change the iterator stands on.
- `ledChannelDrive()` tells `M1Shield` which channels of its LED give up PWM: only one on the timer that memory refresh runs from, at every intensity, and only for timer 1 or 2.
- The names of `M1MemoryMap.h` are compared with the numbers they replaced for all 65536 addresses: every address lies in exactly one range, and the ROMs, the keyboard rows and the cells of the screen start where they did.
- The same helpers at the ends of their ranges: `chunkLength()` up to the last byte of 32 bits, `toneCycles()` from 1 Hz to 65535 Hz and up to the longest duration whose microseconds fit 32 bits, and `noteDurationMs()` for a fraction that is infinite or not a number and for a duration past 31 bits. `freeMemory()` answers 0, as it says it does where there is no AVR to measure.

## What Is Covered - `test_UITheme.cpp`

`UITheme.h` holds the character cell and the palette every screen draws with, and `rgb565TextColorOn()` picks the text of a notification. A monochrome panel shows a color as a lit or an unlit pixel, so text is readable there only when it and its background fall on different sides of `rgb565IsMonoForeground()`.

- Every background and text pair the screens draw is readable on a monochrome panel: header, footer, progress bar, alert, confirmation, paging prompt, content-area messages, viewer and logger text, and menu rows and footer buttons in every combination of selected, enabled and alternate.
- On such a panel the selected row is the inverse of the others, and a disabled row is light on dark.
- The palette color panels get is pinned value by value, so changing a color is a decision.
- Every color the theme calls a gray is one: red and blue are equal and green is twice that, its lowest bit aside. Each color of the palette is a gray or has every channel fully on or off, and the two grays of the footer buttons are a lit pixel on a monochrome panel, as `0xCCCC` and `0x4444` are.
- `uiChrome()` gives 128x64, 128x160, 160x128, 240x240, 320x170, 320x240 and 480x320 their header, title size, footer, progress bar and padding, and the content height, menu rows and console lines that leaves are checked for each. A display that is not small has the header of 20 pixels up to a height of 199 and that of 34 from 200 on, the title always fits its header, and footer, progress bar and padding do not depend on the height.
- The notification text is black on the default yellow, white below half luminance, and shows on all 65,536 backgrounds on a monochrome panel.
- `uiMonoColors()` is asked directly: a row or button is white on black, the selected one black on white, and a disabled one is not drawn as selected when the selection stands on it. Menu rows and footer buttons use that pair in every state.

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
- A state that is all zero is a shield nobody touches: passes with no button down and the stick at rest send nothing and leave it all zero, at any reading of the clock. The eighth bit of the buttons stands for no button, and with every bit set seven buttons are pressed, six while the joystick is not active.

## What Is Covered - `test_version.cpp`

`M1Version.h` is the version a sketch and `Model1.getVersion()` see; `library.properties` is the version the Arduino tooling sees. The test fails when the two differ, so a release cannot bump one and forget the other.

## What Is Covered - `test_text.cpp`

The helpers in `utils` that write or carry text: the state texts of the bus classes, the line ends of the loggers and the flash strings of the screens.

- `uint8ToBinary()` and `uint16ToBinary()` write the bits `DataBus.getState()` and `AddressBus.getState()` report. For all 256 and all 65536 values the string is 8 or 16 digits that read as the value, most significant bit first, and the 16-bit string is that of its high byte followed by that of its low byte. The buffer handed in is returned, ends after the last digit and is not written behind its 9 or 17 bytes; without a buffer there is no string.
- `uint8ToHex()` and `uint16ToHex()` write a value as the example sketches print it in hex. For all 256 and all 65536 values the string is 2 or 4 upper-case digits, zero-padded, as `Serial.print(value, HEX)` writes them with zeros in front, and the 16-bit string is that of its high byte followed by that of its low byte. The buffer handed in is returned, ends after the last digit and is not written behind its 3 or 5 bytes; without a buffer there is no string.
- `pinStatus()` is `o` for an output and `i` for an input. Of the 256 values `busStatus()` can be asked about, 0xFF alone is `o` and 0 alone is `i`, and it agrees with `busStatus16()` for a bus whose two bytes are set alike.
- `busStatus16()` reports the direction of the address bus for `AddressBus.getState()`. Of all 65536 values only 0xFFFF is `o` and only 0 is `i`; a bus with one half as outputs is `?`, where the 8-bit `busStatus()` it used to go through saw the low byte alone.
- `needsCarriageReturn()` is the state machine `SerialLogger` and `SDCardLogger` end their lines with. A line feed gets a carriage return unless it follows one, also when the two arrive in separate calls. Of all 256 characters only a line feed can need one and only a carriage return sets the state. Every text of up to 7 characters out of a letter, CR and LF is sent whole and cut in two at every place: each line feed sent follows a carriage return, nothing else is added, and the pieces come out as the whole.
- `FlashBuffer` copies a flash string for the length of a scope: the copy holds the text and is not the flash string itself, an empty string is a copy and not a failure, no string is no copy, and 1000 characters arrive whole. The `SANITIZE=1` run is what looks at the size of the copy and, where the host checks for leaks, at its release.
- `normalizePath()` refuses a path only when what it comes to does not fit. A name that a later `..` removes takes no room: `/a/..` is the top folder in 2 bytes and `/a/bb/../c` is `/a/c` in 5, where both were refused because the name on the way did not fit. All 19530 paths of up to six segments out of three names, `.` and `..` are normalized into buffers of 2 to 14 bytes and compared with the same path worked out on a list of names. `normalizeRootPath()` takes the same paths into the same buffers: one with a `..` segment is never a root and leaves no path behind, whether its result would fit or not.
- `normalizePath()` into the smallest buffers: the top folder fits 2 bytes and a name of one character needs 3, a buffer of no size is refused without being written to, and a dot is a segment of its own only when it is the whole segment.

## What Is Covered - `test_screens.cpp`

`M1Shield.cpp` and the screen classes are compiled unchanged and run on the board of `stub/FakeShield.h`. The test sets what the pins read and when, and reads back what was written to them and what the displays recorded. The checks pin what the code does today: a later change to that behavior changes the one check that states it.

- A display records each call as one line, `A fillRect 0 208 320 20 07FF`: the name of the display, the call, its arguments as the `int16_t` the driver takes and a color in hex. Characters written one after the other are one line, `A print "File Browser"`, and a push is a line as well, `A display`. All displays record into one list, so the order of the calls across two panels is kept.
- Time passes only in `delay()` and when the test advances the clock. An input the test put on the tape arrives inside the `delay()` that reaches its time, which is how a button gets to a dialog that blocks; a wait that no input ends stops the run as a failure after 120 s of that time.
- `M1Shield.begin(provider)` resets and creates the panel on pins 9, 8 and 38, makes the seven buttons inputs with a pull-up and leaves the LEDs off. A panel that cannot be created leaves `M1Shield` without a display, and what is drawn then goes nowhere.
- The LED is driven by PWM, and a channel on the timer memory refresh runs from is switched through its port instead. The activity LED is lit while TEST* is an output that reads low. A held button is pressed once, the stick is its two readings scaled to 0 to 255, and `isSDCardInserted()` mounts the card each time it is asked.

## Stubs

The files under `stub/` stand in for the Arduino core, the two libraries the sources above include, and the hardware behind them. Every name in them is used by a source that a test builds and runs; they grow only when a test needs more.

- `stub/Arduino.h` has the fixed-width integer types, and flash strings as what they are on a host, ordinary pointers: `PROGMEM` is nothing, `F()` is a cast, and `strlen_P()`, `strcpy_P()`, `memcpy_P()`, `pgm_read_byte()`, `pgm_read_word()` and `snprintf_P()` are their plain equivalents. `HEX` is the base 16, and `malloc()` and `free()` are there by their plain names, for `FlashBuffer`. It defines `__AVR_ATmega2560__`, which `port_config.h` insists on, and declares what `M1Shield` uses of the board: the pin and timing functions with their constants, the pin table of the core and the registers of the ports the bus is on. They are declarations alone. The test that links a caller defines them, as with `stub/SD.h`.
- `stub/Adafruit_GFX.h` is an `Adafruit_GFX` that draws nothing and records each call as a line of text, under the name it was given. One without a name records nothing, which is the one `RenderTarget` returns a reference to in the tests of `RenderManager`.
- `stub/FakeShield.h` and `stub/FakeShield.cpp` are the board for `test_screens`: the definitions of those pin and timing functions and of the SD library, answering from a `FakeBoard` and a `FakeCard` that the test sets and reads, the tape of inputs, and `FakeDisplay`, a display provider that records under its name. Each pin is a port of its own there, so that a write through `portOutputRegister()` is seen on the pin. A pin the board does not have ends the run as a failure.
- `stub/Model1Stub.cpp` defines the global `Model1` and the three members `M1Shield` and the test reach: the refresh timer `begin()` was given, and `hasActiveTestSignal()` as `Model1.cpp` reads it from the port. A source that needs more of `Model1` does not link.
- `stub/WString.h` is the one `String` of the tests: the loggers take it, and `KeyboardChangeIterator::keyName()` builds the name of a key in it. It is made from a C string, a flash string, a character or a number in a base, grows by `+=`, and hands its text out through `c_str()`. `stub/Print.h` includes it, as `Print.h` does on the board.
- `stub/Print.h` is the `Print` the loggers, the console and the `Adafruit_GFX` of the stub derive from. Text leaves it the way the AVR core sends it: a flash string one character per `write()`, a C string in one `write()`, a line end as CR LF. Its `vsnprintf_P()` counts the messages formatted from flash, which is how a test shows that a dropped line was never formatted. Like `snprintf_P()` it reads `%S`, a string in flash, as the ordinary string that is on a host, where the C library would take it for a wide one.
- `stub/SD.h` declares the part of the SD library that `SDCard.cpp` and `SDCardLogger.cpp` call and defines none of `File` and `SDClass`. `test_SDCard.cpp` and `test_loggers.cpp` each supply the definitions, so the behavior of the card is in the test that depends on it. `Sd2Card`, the card below the file system that `SDCard.getStatus()` asks, is whole in the header and answers what the test sets.

What one test alone needs is defined in that test: `test_loggers.cpp` has the `Serial` port and its own `millis()`.

`utils.cpp` guards its inline AVR assembly behind `#ifdef __AVR__`, so the translation unit compiles on the host untouched.

## Adding a Test

Add `test_<Thing>.cpp`, list `test_<Thing>` in `TESTS` in the `Makefile`, and give it a rule like the others:

```make
test_Thing: test_Thing.cpp ../../src/Thing.cpp
	$(call build,$(filter %.cpp,$^))
```

The prerequisites are the sources, and `build` compiles all of them in one run of the compiler. A second run writes `test_Thing.d` with the headers of every source, so that a change to a header in `src/` builds the test again. A test that includes a `.cpp` of `src/` itself, as `test_hardware.cpp` and `test_loggers.cpp` do to compile it below the `String` of the stub or their own serial port, hands its sources to `build` by name instead of through `$(filter ...)`: the `.d` file lists the included file as a prerequisite, and that file cannot be compiled by itself.

Keep the binary named after its source and without an extension. `.gitignore` ignores every `extras/test/test_*` and takes back those with an extension (`!extras/test/test_*.*`), so a new binary stays out of `git status` with nothing more to list; the `.d` files, `build.flags` and the `.dSYM` folders of a sanitizer build are ignored as well, and `make clean` removes them all.

Include `check.h` instead of defining the harness again: `CHECK(condition, "what is expected")` prints one line per expectation, and `main()` ends with `return checkSummary();`, which is non-zero on failure so `make` and CI fail. The failures are kept in one place for all sources of a binary, and the summary lists them again below their count, so that a failure does not have to be searched for among the `ok` lines. Under GitHub Actions, where `GITHUB_ACTIONS` is set, each of them is an `::error::` line, which the run shows as an annotation.

Run the new test with `SANITIZE=1` as well; CI does.
