# TRS-80 Model1 - Changelog

## Unreleased

### Docs

- `2.2.1` has a tag, on its release commit `7551221`: the TRS-80 Model I
  Test Harness is built against that commit, and its install steps take
  the tag's archive. README's Installation names it with the other tags.

## 2.5.0 - 13 December 2026 - Fifth Sweep: Heap and Bus Safety, Small Panels, Consistency

A fifth review of the whole library, after the ones that produced 2.0.0,
2.1.0, 2.2.0 and 2.4.0: the heap kept clear of the stack, the bus kept
from a Model I in reset, the hints and texts of small panels, fixes
across the screens, files and loggers, and the docs made to agree with
the code. This entry lists every change a user can notice.

Two changes are breaking (under Breaking): `activateTestSignal()` is
refused while a Model I that is switched on holds its CPU in reset, and
ROMDumper waits for the Model I as the other Model1 examples do, and
refuses only then. docs/Migration.md has a section for them. A bullet
that ends with "Bench check owed." describes a change only a Model I, a
panel, a stick or a card on the bench can confirm; extras/bench/README.md
lists each one under Checks Owed by 2.5.0 Changes, with its set-up and
the reading to expect.

The 41 example sketches take 1,232,296 bytes of flash and 32,016 of SRAM
together, where they took 1,217,606 and 32,048. SimpleModel1 takes 5,934
and 217, where it took 5,924 and 217. extras/sizes/README.md has the
figures per sketch, measured with the library versions CI pins.

### Breaking

- **Model1:** `activateTestSignal()` is refused while pin 17 reads HIGH
  and SYS_RES* reads LOW: the Model I is switched on and its CPU is in
  reset. It took the bus there. A CPU in reset grants the bus to nobody,
  so a Model I with the TEST modification kept its buffers on, and the
  address lines the library drove 5 microseconds after TEST* fought
  them. The call now logs `Model1: activateTestSignal(): SYS_RES* is
  active and the CPU is in reset; call it again once the Model I runs`,
  returns `false` and drives no bus line. SYS_RES* is read only where pin
  17 reads HIGH, so a Model I that is off is not refused for it, and the
  check does not help where pin 17 cannot tell (revision G, pin 17 not
  wired) or where TEST* is already held when the Model I is switched on;
  `docs/TESTMod.md` says so. Every sketch that takes the bus grows by 16
  to 20 bytes of flash, one with a logger on `Model1` by 106 to 114;
  SimpleModel1 by 16, of which the shorter warnings under Changed take 6
  back. Bench check owed.
- **Examples:** `ROMDumper` waits for the Model I as the other Model1
  examples do. It read pin 17 once as it started and refused while it read
  LOW, so under the power order, with the Model I switched on after the
  Arduino, it dumped nothing until a reset. It now waits up to 10 seconds
  for pin 17 to read HIGH and 2 seconds more while the Model I starts up.
  Where pin 17 still reads LOW after the 10 seconds it refuses, now 10
  seconds later and with `Pin 17 still reads LOW`, where the other
  examples take the bus all the same: a dump of a Model I that is off
  would replace the files with the bytes of an empty bus. `CHECK_POWER =
  false` still skips the check, and the wait with it. The sketch grows by
  126 bytes of flash. Bench check owed.

### Fixed

- **LoggerScreen:** the log buffer kept the stack no room. Every line it
  kept took a block of the heap wherever `malloc()` placed it, up to the
  128 bytes avr-libc leaves below the stack, and the line was drawn right
  after its copy, deeper on the stack than that: the drawing could
  overwrite the block and its header, and freeing it later corrupted the
  heap. A line is now kept only where its block ends 512 bytes or more
  below the stack, and is drawn all the same where it is not; a line that
  takes the place of a line given up low in the heap is kept, so a full
  buffer near the stack goes on cycling. `setLogBufferSize()` makes the
  buffer only where the heap has room for it and 512 bytes more, as the
  viewer pages do. `utils.h` has `heapBlockClearOfStack()` for the check.
  Sketches with a `LoggerScreen` grow by 72 to 98 bytes of flash. Bench
  check owed.
- **Examples:** `ComprehensiveVideo` and `ComprehensiveViewPort` say why
  the bus was refused. They gave their logger to `Video` only and ignored
  what `Model1.activateTestSignal()` returned, so a refused bus was never
  explained, and every later call of `video` logged that the sketch should
  call `activateTestSignal()` first, which it had. They now give the
  logger to `Model1` as well, as `ComprehensiveModel1`, `ComprehensiveROM`
  and `ComprehensiveRAM` do, so the library logs the reason, and stop with
  `The bus was not taken; the log line above says why`. Their own line
  about a pin 17 that still reads LOW gives way to the library's warning,
  as in those three, and their output starts with the `[WARN]` notice of
  `begin(2)` and the `[DBUG]` line of the take. The two sketches take 28
  and 32 bytes less flash.
- **Examples:** `ComprehensiveViewPort` names the last cell of its main
  window. It printed `getEndX()` and `getEndY()`, which are one past the
  viewport, as the cell the window ends with: `(5,2) to (59,14)` for a
  window whose last cell is (58,13). The comments of both getters in
  `Video.h` and Code-Structure.md now say that they are one past the last
  column and row, that of `getRowAddress()` that its row is one of the
  viewport and its address that of column 0 of the screen, and that of
  `convertModel1CharacterToLocal()` what it makes of the codes below 0x20.
  The sketch takes 94 bytes less flash.
- **Model1, Video:** a dump or a capture goes on once the question for
  the reason has mounted the card. After a mount that failed,
  `Model1.dumpMemoryToSD()`, and with it the ROM dumps, and
  `Video::captureToSD()` asked `SDCard.getStatus()` why, but only with a
  logger, and then failed whatever it answered: a good card after a blank
  or an exFAT card failed once with `cannot mount the SD card (card
  mounted)`, and without a logger every dump failed until reset.
  `SDCardLogger::begin()` was fixed for the same case in 2.2.0; the 2.2.0
  review named these two sites as well. Both now always ask, as
  `SDCardLogger::begin()` does, and go on when the answer is a mounted
  card; the capture then looks for its file on that mount. Without a
  card in the slot a call without a logger now fails after about four
  seconds where it took two, and a card pulled during a write whose block
  the card in the slot refuses now leaves every mount failing until reset
  also in a sketch without a logger, as `docs/SDCard.md` describes.
  ROMDumper grows by 32 bytes of flash. Bench check owed.
- **Video:** `video.print(code, true)` with the code in a `uint8_t` or an
  `int`, such as `video.print(0x80, true)`, wrote the number of the code
  in decimal, `128`, where the raw form writes the code itself. The call
  matched `print(char, bool)` and the number forms of `Print` equally
  well; avr-g++ took `Print`'s, with `true` as base 1, and only warned,
  which the Arduino IDE hides at its default setting. `Video` now has
  inline `print(uint8_t, bool)` and `print(int, bool)`, which take the raw
  form, and `print(char, int)`, which writes the number of a character in
  a base as `Print` did, so that `video.print('A', HEX)` still writes `41`
  and no longer draws the warning. A sketch that printed a code this way
  now gets the character where it got its number. A `long` or an
  `unsigned int` with `true` still goes to `Print`. The forms are inline
  and change no example.
- **Screens:** on a display without a footer, the hints under an error
  message were cut in the middle of a hint: on 128x64 the hex viewer
  showed `[M]Back [^v]Page [...`, without `[S]Retry`, and the text viewer
  `[M]Back [^v]Retry ...`. The line now holds whole hints only, as many
  as fit, and the rest stand on a second centred line under it where the
  content area has room, rows 52 to 60 on 128x64: every hint of the
  viewers shows on 128x64 and 160x128. Where the lines do not hold them
  all, as on 128x64 while a notification takes those rows, hints are left
  out whole, those that help least first: `[S]Auto`, `[<>]Scroll`,
  `[<>]Ends`, `[S]Select`, `[S]Open`, `[^v]Move`, `[^v]Page`; `[M]Back`,
  `[M]Up`, `[^v]Retry` and `[S]Retry` stay to the last. The line under an
  empty top folder of a `FileBrowser` follows the same rule. Every sketch
  with a screen grows by 262 to 306 bytes of flash. Bench check owed.
- **Screens:** the hints under an error message on a display without a
  footer did not follow a back screen set while a notification showed:
  the notification was drawn again in place of the footer and the line
  kept its hints, also after the notification had gone. Nor where a
  second display, which a pass draws before the primary one, took the
  change first. `_refreshFooter()` now compares each such display with
  the hints its line shows and draws the line also under a notification,
  which it draws again over the bottom rows. The line under an empty top
  folder of a `FileBrowser` on a small display follows a back screen set
  while it shows at once, where it waited for the next drawing of the
  rows. Sketches with a screen grow by 56 to 70 bytes of flash, the two
  `FileBrowser` examples by 126.
- **ConsoleScreen:** in `PAGING_WAIT_TIMEOUT` a page that waited polled
  only Left and Right, so a tap of Menu was lost, though the docs say Menu
  leads back there, and a Down held through the wait reached
  `actionTaken()` afterwards as a new press and repeated. A waiting page
  now polls every button in every mode, and in `PAGING_WAIT_TIMEOUT` Menu
  ends the wait where a back screen is set: the page is cleared, the rest
  of the text of that `print()` and whatever is printed after it are not
  shown, and the next `loop()` goes to the back screen. `LoggerScreen`
  follows. `ConsoleScreen` and `LoggerScreen` take one byte more each;
  sketches with a console grow by 70 to 96 bytes of flash.
  Bench check owed.
- **Examples:** `ComprehensiveConsole` broke lines in the middle of a
  word on a 320x240 display, where a line holds 53 columns: the fifth
  value of every Data Stream line went to a row of its own behind the
  timestamp and the tag, so the tab columns the sketch teaches never
  showed, and the Color Demo lines, the palette and the Paging Demo lines
  from 100 s on ran past the edge. The data line now starts with the
  values, in columns of 8; a color line reads `#3 RGB565 0x841F`, a
  paging step `Step 12 of 20`, and the palette takes two rows. The sketch
  takes 28 bytes less flash.
- **Examples:** the console sketches did not fit the 128x64 and 160x128
  displays they offer, where a page holds 21 or 26 columns and, while a
  page waits, five or thirteen lines. Their texts broke inside words, and
  pages that filled waited five seconds each: `SimpleConsole` spent most
  of its time behind the prompt, every status filling most of a page, and
  in `ComprehensiveButtonScreen` the Audio and Debug consoles hid
  `[M] Back` behind a waiting page after every toggle, while Info took
  three pages and used up MENU on the first of them. Every fixed text now
  fits 21 columns, and the welcome texts leave out their blank lines on a
  small display. `SimpleConsole` writes a status there as one tagged line
  without the timestamp and the sample line, and once its welcome text is
  written it uses `PAGING_AUTO_CLEAR`, so its buttons answer at once; the
  next status follows three seconds after the last one was written, not
  after it began. Audio and Debug take four lines on every display, Info
  shows two settings to a line on a small one, and About splits its
  banner. `SimpleConsole` grows by 64 bytes of flash; `ComprehensiveConsole`
  takes 438 less and `ComprehensiveButtonScreen` 66 less. Bench check
  owed.
- **Examples:** `CompositeLogger` switched the timestamps of its
  `LoggerScreen` on for every display, so on a 128x64 display a message
  kept 8 of the 21 columns and every line of a scan took several rows. It
  no longer switches them on, as `ComprehensiveLoggerScreen` did before:
  a small display keeps its default, `[I] message` without the time, and
  the messages their room. The sketch takes 12 bytes less flash.
- **Screens, M1Shield:** three log lines that come right after a failed
  allocation were written without the stack guard of the lines about a
  failed allocation, so their frames could run into the newest blocks of
  the heap: the info line of an "Out of memory" notification, which a
  `FileBrowser` without memory for a viewer and a back screen that is not
  built show; `M1Shield.setScreen(nullptr)`, nullptr being what
  `new (std::nothrow)` gives without memory for a screen; and `cannot
  create the panel` of `begin(provider)` and `addDisplay()`, as the panel
  may have found no memory for its driver or its framebuffer. The last two
  now go through `canLogAllocFailure()`, skipped and counted while less
  than 800 bytes are free between the heap and the stack; the notification
  line goes through `hasAllocFailureLogStack()`, skipped without a count.
  The other reasons a panel is not added are logged as before. Sketches
  with a logger grow by 2 to 114 bytes of flash, those without one shrink
  by up to 60 bytes, as the lines now fold away there.
- **Model1, ROM, Video:** the six `String` forms of the bus layer,
  `Model1.dumpMemoryToSD()`, `ROM::dumpROMToSD()` and `dumpAllROMsToSD()`,
  and `Video::cls()`, `print(x, y, ...)` and `captureToSD()`, handed a
  `String` without text, as one that found no memory has, to their C-string
  form, which logged `filename is null` or `str is null`, a null the sketch
  never passed, without the stack guard of a line about a failed
  allocation. They now refuse it with one error, `<Class>: <function>(): a
  String argument has no text, as when it found no memory`, as the screens
  do since 2.4.0, skipped and counted while less than 800 bytes are free
  between the heap and the stack. The three `F()` forms that copy a file
  name test for a logger before they ask `canLogAllocFailure()`, as every
  other such line does. No example calls a `String` form; `ROMDumper`
  grows by 16 bytes of flash. Bench check owed.
- **TextFileViewer:** auto-paging never noticed a pulled or swapped card
  while the file it followed sat in the top folder of a FAT16 card. Its
  check opens the file on the remembered mount, and the SD library finds
  such a file, with its size, in the block of the top folder it holds, so
  from the second check on no check reached the card: the old last page
  stayed with the card out, and lines added on a PC never came. A check now
  reads one byte of a file that has bytes, which lies in another block, and
  a file whose byte cannot be read is opened through `SDCard.open()` as one
  that does not open: `No SD card` shows. Sketches with a `TextFileViewer`
  grow by 40 to 42 bytes of flash. Bench check owed.
- **ConsoleScreen:** an auto-forward that a subclass's `actionTaken()`
  handled as Menu itself, without passing it on, stayed marked as running,
  so the next input the subclass passed on was taken for it: it logged that
  the auto-forward leads nowhere, did not cancel a delay that
  `setAutoForward(true)` had started again, and did not turn a waiting
  page. The mark now ends when the call returns. An auto-forward was also
  lost for good when `_executeOnce()` returned in the millisecond `millis()`
  read 0, once in 49.7 days, and one switched on in that millisecond went
  ahead at once; its delay now counts from that millisecond or the one
  before. Sketches with a console grow by 10 to 18 bytes of flash.
- **ConsoleScreen:** a page that text turned, in `PAGING_AUTO_CLEAR` or
  after a wait, was cleared and pushed to every display in a pass of its
  own before the text was drawn and pushed in the next, so an OLED showed
  an empty page for a moment and transferred one frame more for every
  turn: every six lines of a `LoggerScreen` on a 128x64 display. The
  cleared page is now pushed once, with the text; `cls()` and
  `continuePaging()` called by a sketch still push at once. `LoggerScreen`
  follows. `ConsoleScreen` and `LoggerScreen` take one byte more each, 103
  and 121; sketches with a console grow by 28 to 32 bytes of flash.
- **MenuScreen:** while an error state stood, its message in place of the
  rows, a menu that kept its items still offered `[^v] Move` and `[S]
  Select`, in the footer or on the line under the message, UP and DOWN
  moved a selection nobody could see and drew the message again each time,
  and SELECT, the push of the stick, LEFT and RIGHT activated the hidden
  item. Under an error state these inputs now do nothing and the two hints
  are left out; MENU acts as before. A subclass that offers SELECT there
  handles it before it calls `MenuScreen::actionTaken()`, as `FileBrowser`
  does for its retry, so the browser, which has no rows under an error,
  works as before. Sketches with a menu grow by 36 to 42 bytes of flash.
- **ButtonScreen:** every redraw of the bar, at each LEFT and RIGHT and
  each `refreshButtons()`, first painted the whole bar black and then each
  button in its cell, so on a TFT, which shows what is drawn at once, the
  selected yellow button and a gray disabled one went black for a moment:
  twice a second in the Debug mode of `ComprehensiveButtonScreen`. The bar
  now clears only the part no cell covers, 2 pixels on a 320-pixel panel
  and the whole bar where there is no button, and each button is painted
  once. A label is still drawn again over its cleared cell. Sketches with
  a `ButtonScreen` grow by 16 bytes of flash.
- **M1Shield:** a `setScreen()` made while the current screen was being
  deleted, by its destructor or by the function that frees its back
  context, switched screens at once, inside that delete: the half-deleted
  screen was closed and deleted a second time, its back context freed
  twice, and the heap corrupted. The delete now counts as a call into the
  screen, as the close does, so the screen asked for waits and opens once
  the delete is done, and the screen it overtakes is deleted unopened.
  Sketches with a screen take 4 to 12 bytes less flash.
- **M1Shield:** with the panel of `begin(provider)` taken out of the
  registry, as by `getRenderManager().clearRenderTargets()`, `getGFX()`,
  `isDisplayInitialized()` and the other display accessors still answered
  for it and drew on it, but `display()` did not push it: it returned
  `false` and logged that there was no display and a stand-in was used,
  neither of which was true. `display()` now pushes that panel, as the
  accessors answer for it, and returns what the push returns. Sketches with
  a display grow by 12 to 38 bytes of flash.
- **M1Shield:** `addDisplay()` and `begin(provider)` took a provider that
  another render target drew through already. A provider owns one driver,
  and the second `create()` took it from the first panel: with one
  `Display_ST7789_320x240` object for the shield panel and an added one,
  the shield panel froze on its last picture and the added one got every
  frame twice, and nothing was logged. Both now refuse such a provider
  before the panel is touched, with `M1Shield: addDisplay(): display '...'
  not added; its provider draws another render target already; give each
  panel a provider of its own` (or `begin()`); `begin(provider)` given
  again the provider of the panel it replaces is taken as before. The
  headers of `DisplayProvider` and of the providers call them providers,
  not factories, and name the size and bus of their panels. Sketches with
  a display grow by 44 to 60 bytes of flash, those with a logger on
  `M1Shield` by 102 to 146, as they keep the new line.
- **LoggerScreen:** the colors of the levels were the same on every
  console background, so on a light one set with `setBackgroundColor()`
  an info line was white on white and could not be seen, and warnings and
  debug lines, yellow and cyan, could hardly be read. On a background of
  half luminance or more the lines now take a dark set: info black,
  warnings dark yellow (`0x8400`), debug dark cyan (`0x0410`); errors stay
  red and the time gray. `UITheme.h` names the set
  `UI_COLOR_LOG_INFO_ON_LIGHT_FG`, `UI_COLOR_LOG_WARN_ON_LIGHT_FG` and
  `UI_COLOR_LOG_DEBUG_ON_LIGHT_FG`. The default black background keeps
  its colors. Sketches with a `LoggerScreen` grow by 50 to 70 bytes of
  flash and take 8 bytes less SRAM, as the level colors moved from a table
  in SRAM to one in flash.
- **TextFileViewer:** a viewer that a sketch closed on a later page and
  opened again while the file could not be counted, as with the card
  out, kept the page it was closed on: once the card was back, DOWN
  showed that page rather than the first, and UP stepped down through
  pages without reading the card until it reached the first one.
  `getCurrentPage()` of a closed viewer read that page of 0 pages.
  `open()` now starts at the first page before the count, and `close()`
  forgets the page with the count. Sketches with a text viewer grow by 8
  to 10 bytes of flash.
- **BinaryFileViewer:** a page turn or a `goToPage()` to the offset at
  which a file that had become shorter now ended showed an empty dump
  under the old page count, `Page 3/4` without a range, and a turn to
  the first page of a file emptied meanwhile an empty `Page 1/4` with no
  note and SELECT doing nothing. The seek to the end of a file succeeds
  and reads nothing, so only an offset past the end was taken for a
  shorter file. An offset at the end now is as well: the viewer reads
  the new size and shows the last page, or "File is empty" with `[S]
  Retry`, as the text viewer does. The file browsers grow by 2 bytes of
  flash.
- **TextFileViewer, BinaryFileViewer:** the first frame of a viewer, which
  says "Loading..." while the file is counted or its first page read as the
  screen opens, showed the hints of the footer, `[M] Back` and `[S] Auto`,
  though no button is read then and a press is lost. That frame now names
  no button, as a `FileBrowser` that reads the card names none; the hints
  follow once the page is shown, so a display with a footer draws it once
  more as the viewer opens. Sketches with a viewer grow by 6 to 18 bytes
  of flash.
- **FileBrowser:** the file a browser was given to select was used up only
  by a listing of `open()` or `reloadDirectory()`. Where the first listing
  that succeeded was made by a move, MENU to the folder above or
  `navigateToDirectory()` after the browser opened without a card, the
  file stayed, and a later `reloadDirectory()` with nothing selected, as
  after a missing card, selected a file of that name in another folder.
  Any listing that succeeds now uses it up, as `docs/FileBrowser.md`
  says. Sketches with a browser take 26 to 28 bytes less flash.
- **FileBrowser:** a list of text extensions that grew, for an extension
  added past its room, copied the extensions it had into the larger list.
  A copy that found no memory left its extension without text, and the old
  list was freed, so an extension such as `log` was lost while
  `addTextExtension()` returned `true` and logged nothing. The extensions
  are now moved, which allocates nothing; an extension that finds no
  memory is not added, with its warning, as before. Sizes are unchanged.
- **Model1:** the three warnings that `activateTestSignal()` gives once
  after each `begin()` (no memory refresh, pin 17 reads low, TEST* or
  WAIT* reads low on its pull-up) were used up by a logger that was set
  but muted, or whose minimum level was above warnings: the call read the
  lines and set the warning's bit, and the logger dropped the line, so a
  sketch that muted its logger while it started never heard them in that
  run. They are now read and spent only for a logger that takes warnings,
  as `ILogger::accepts()` asks. Sketches without a logger are unchanged;
  those with a logger on `Model1` grow by 18 to 22 bytes of flash. Bench
  check owed.
- **FileBrowser:** `addTextExtension()` logged an extension it could not
  store, for want of memory or as a 256th, and `setTextExtensions()` the
  entries it could not store, as warnings, though a refused call and a
  failed allocation are errors, as the browser's own constructor logs the
  same loss; a logger set to errors only showed the count of skipped lines
  but never the lines it counted. Both are errors now, with the same texts
  and the same guard.
- **FileBrowser:** a path the browser could not copy or build for want of
  memory was taken for a path problem: a folder named by a path whose copy
  failed said "Cannot open folder", the folder above whose copy failed
  "Cannot open folder" or, in a confined browser, "Outside root folder", a
  folder entry whose path could not grow by its name listed the same folder
  again without a word, a file entry opened the folder itself in a viewer,
  and a confined browser whose root could not be copied said "Invalid root
  folder". Each now says "Out of memory" and the browser stays where it
  was, the root without a retry and without `[M] Up`. The browser sketches
  grow by 46 to 56 bytes of flash.
- **FileBrowser:** a browser built again on the way back from a viewer set
  its title and its button labels before it took the logger it carried,
  so an error about a title or labels that found no memory went to the
  logger of `M1Shield`, or nowhere, rather than to the browser's own. The
  logger now comes first. SimpleFileBrowser takes 2 bytes more flash.
- **TextFileViewer:** a followed file whose last page could not be read
  or held, as a page of more than 4096 bytes on a large panel, logged a
  warning and a debug line and drew the whole screen again at every
  growth the once-a-second check found; with an `SDCardLogger` on that
  file each warning made it grow again. The page is now said once, as a
  count that fails is, and tried again at each check without a line or a
  redraw until it loads. A card pulled or a file gone meanwhile is still
  said in its place. Sketches with a text viewer take 10 to 14 bytes more
  flash.
- **SDCardLogger:** a logger whose file name was missing or longer than
  31 characters said so only in `begin()`. One used without `begin()`, on
  a card that something else had mounted, as the page allows, dropped
  every line without a word. It now says so once on `Serial` at its first
  log line or printed text: `[ERR ] SDCardLogger: the file name is
  missing or longer than 31 characters; no line is written`. Its page and
  a comment also said that `isFailed()` is `false` before the first
  `begin()`, which holds only for a name the logger keeps. Sketches with
  an `SDCardLogger` take 80 bytes more flash, 21 of them text; the two
  lines share the rest of their text.
- **Screens:** the `String` forms of `setMenuItems()` and
  `setButtonItems()` and the `String` constructor of `LoggerScreen` took a
  `String` without text, as one that found no memory, for `nullptr`
  without a word: a row or a label stayed empty, and a logger screen had no
  title and logged as `Unknown`, while `setTitle()`, `notify()` and the
  other `String` forms log one error since 2.4.0. They now log the same
  error, `<Class>[<screen>]: <function>(): a String argument has no text,
  as when it found no memory`, once per call, skipped and counted while
  less than 800 bytes are free between the heap and the stack; the rows,
  labels and title are as before. No example uses these forms; a sketch
  with a logger that does takes about 46 to 48 bytes of code and the 90
  bytes of the line for each, one without a logger nothing.
- **SimpleROM:** a Model I that did not answer, as one that is off or a
  shield that is not seated, got `Unknown ROM combination` and `This may
  be a modified or custom system`, and a set that is not in the library's
  table got no next step, though the hardware report form asks for what
  SimpleROM prints. When ROM A reads the same byte at every address it now
  prints `No ROM answered: is the Model I on, the shield seated and the
  edge connector clean? (docs/Troubleshooting.md)`, also below `Warning:
  No valid ROMs detected`. An unknown set keeps its line and asks to clean
  the edge connector and read again, then to send the checksums and the
  version of the library it prints in a hardware report on GitHub, as
  `identifyROM()` asks a logger since this release. SimpleROM takes 244
  bytes more flash.
- **ComprehensiveModel1 and SimpleRAM:** ComprehensiveModel1 labelled
  the TEST signal `Bus control` and the system part of RAM at 0x4000 `User
  RAM`, as its probe list no longer does; it prints `TEST signal:`, `RAM
  test (0x4000):` and `0x4000-0x7FFF: RAM of a 16 KB machine`, and its
  README and `docs/Compatibility.md` say that its probe of 0x7000 assumes
  16 KB. SimpleRAM said `DRAM refresh working correctly` after a 5-second
  hold that a RAM may survive without refresh; it now says `Pattern kept
  for 5 seconds with refresh on`, or that the pattern was lost and refresh
  may not be working. ComprehensiveModel1 takes 10 bytes more flash,
  SimpleRAM 42.
- **ComprehensiveLoggerScreen:** the sketch logged the free memory as a
  warning that warns of nothing, and after the screen opened it said that
  the buffer was replayed and keeps the last 15 without asking the screen,
  also where the buffer found no memory. The free memory is an info line
  now, the replay is named only where the buffer kept a line, and the last
  line prints the size the screen reports. The sketch takes 50 bytes more
  flash.
- **File examples:** the SDCardLogger example spelled `DEMO.LOG` in its
  constructor and in two messages, which a renamed file left naming the
  old one; the name is now an array in flash, and the messages take it
  from the logger with `getFilename()`, as `docs/SDCardLogger.md` teaches.
  ComprehensiveBinaryFileViewer printed `page 1 of 0` for an empty file
  and the file size in decimal beside a hex offset; it prints `empty file`
  and the size in hex. The Serial summaries of SimpleTextFileViewer and
  ComprehensiveBinaryFileViewer list the Retry hints their footers show.
  SDCardLogger takes 30 bytes more flash and 8 less SRAM,
  ComprehensiveBinaryFileViewer 94 bytes more flash, SimpleTextFileViewer
  76.
- **ComprehensiveFileBrowser:** the sketch passed its `F()` extensions to
  `addTextExtension()`, which takes them through its `String` form, where
  the library names `addTextExtensionF()` as the form for `F()` and its
  page uses it; it calls `addTextExtensionF()` now, as its README shows.
  Its Serial list named four of its six configurations otherwise than the
  menu rows; each line now starts with the name of its row. The sketch
  takes 158 bytes less flash.
- **Examples:** three texts ran past the 21 columns of the 128x64
  displays the examples offer. `SupportReport` wrote
  `Support report on Serial`, which such a panel cut to
  `Support report on Ser`; it writes `Report on Serial` and, below it,
  `[S] Print again`. Both consoles of `ComprehensiveConsole` were titled
  `Comprehensive Console`, which the header cut to
  `Comprehensive Con...`; they are titled `Console Demo`. The input demo
  of `ComprehensiveScreen` put a space behind the letter of each lit
  button on a small display, so with all seven lit the `J` was cut; the
  letters now stand side by side. `SupportReport` takes 40 bytes more
  flash, `ComprehensiveConsole` 18 less and `ComprehensiveScreen` 8 less.
- **Examples:** three demo lists still cleared and drew again at every
  step, the flash that 2.2.0 removed from the other demo screens: the list
  of `ComprehensiveScreen` the whole screen at every UP or DOWN, the Main
  Menu and the Settings of `ComprehensiveContent` both content areas, and
  the Advanced Settings bar of `ComprehensiveButtonScreen` its content area
  at every LEFT or RIGHT; with a button held, at the key repeat. A step
  now draws over the old picture: `ComprehensiveScreen` its two rows,
  padded to the widest; `ComprehensiveContent` the row it leaves, with its
  band filled with the background, the row it selects and the
  `Option n of m` line, and in the data modes, where UP and DOWN move
  nothing, what their refresh draws; Advanced Settings the selected name,
  in a field as wide as `Network`. `ComprehensiveScreen` no longer claims in its comments
  and on Serial to show all the features of `Screen`; it shows the main
  ones. `ComprehensiveScreen` takes 178 bytes more flash,
  `ComprehensiveContent` 142 more and `ComprehensiveButtonScreen` 190 less.
  Bench check owed.
- **Examples:** the mirror of `SimpleRenderTargets` showed the first
  line of its console cut to `This text is drawn on`: the console breaks
  its lines for the panel, 53 columns on 320x240, and the mirror of 128
  pixels shows the first 21 columns of each. The console writes four
  lines of at most 21 characters now, which both show whole. The sketch
  takes 10 bytes more flash.
- **Examples:** the LED test of `ComprehensiveM1Shield` showed red,
  green and blue for 50 ms each, too short to check by eye; it shows each
  for half a second and names it on Serial as it shows it, so `setup()`
  takes about 1.35 s longer. `SimpleM1Shield` read the buttons every
  100 ms, so a quick tap could fall between two reads and go unreported;
  it reads them about every 10 ms, and still prints only a change.
  `ComprehensiveM1Shield` takes 38 bytes more flash, `SimpleM1Shield` the
  same.
- **File examples:** the READMEs of the file sketches said that their
  screens show their hints in the footer, which the 128x64 and 160x128
  panels they offer do not have, and `ComprehensiveTextFileViewer` and
  `ComprehensiveFileBrowser` printed no controls on Serial, so on a small
  panel they were nowhere. Both print them at the start now, and the
  READMEs say where a small display shows hints. The
  `ComprehensiveTextFileViewer` README no longer lists the joystick press,
  which the sketch does not activate, for `[S] Auto`, and the
  `ComprehensiveFileBrowser` README says that an empty folder shows
  "Folder is empty", not "No matching files". The six READMEs, the
  examples overview and the workbench page point to
  `extras/workbench/cards/files/` as the card the viewer and browser
  sketches expect, and `ComprehensiveFileBrowser` names it on Serial.
  `ComprehensiveTextFileViewer` takes 208 bytes more flash,
  `ComprehensiveFileBrowser` 370 more.
- **Checkers:** `index-check.py` dropped a member with a braced
  initializer, such as `uint8_t x{5};`, and took a function template with
  a default template argument, such as `template <typename U = int> T
  f(U u);`, for a data member named after the parameter, so neither index
  was asked for it. `sig-check.py` kept a copy of the C++ scanner of
  `index-check.py` that had drifted from it, and read a
  `template <int N = sizeof(int)> struct` as a function; it now loads the
  scanner of `index-check.py`, so both read a declaration alike, and no
  longer asks a page to mention the name of a namespace, which
  `index-check.py` does not index either. Neither form is in `src/`
  today: both report what they reported before on the library.
- **Checkers:** the check of the docs pages let a link with a fragment on
  a folder pass, such as `../examples/Model1/Keyboard#controls`, which
  GitHub opens without the fragment, though `doc-check.py --links` and
  `readme-check.py` report it. The three checks are one now,
  `link_problems()` in `doc-check.py`, which `readme-check.py` loads, so
  every page follows one link rule. No page of the library has such a
  link.
- **Checkers:** the scripts of `extras/tools/` share one command line.
  `index-check.py` ran its full check on an option it did not know, such
  as `--help` or a mistyped `--dump`, and `readme-check.py` stopped with a
  Python traceback on one; both print their usage and exit 2 now, as the
  others do, and `doc-check.py`, `readme-check.py` and `sig-check.py`
  report a page or README that does not exist as a finding.
  `index-add.py` has its usage as its help, and an anchor that matches no
  line or several stops it with exit 2 before it writes, where a bare
  `assert` stood that `python -O` skips. `deps-check.py` stopped with a
  traceback on an empty entry of `depends=`, such as a comma too many; it
  reports it. The last line of every checker ends with `findings:` and
  the number, where five words stood. `sig-check.py` no longer lets six
  pages quote `utils.h` and `UIHints.h`, which none of them does, and
  reports a header of its list that no page needs.

### Added

- **BinaryFileViewer:** a small display, which has no footer, shows the
  hints of an empty file, `[S]Retry` and `[M]Back` where a back screen is
  set, on the line under the note that says the file is empty, as under an
  error, and the line follows a back screen set while the note shows. It
  showed no hint there, although SELECT reads the file again. The hex
  viewer examples take 78 bytes more flash, the file browser examples 84,
  other screen sketches 2 bytes less.
- **Text and hex viewers:** with nothing mounted, `TextFileViewer` and
  `BinaryFileViewer` ask the card what it is before they open their file,
  as `FileBrowser` does since 2.4.0. An exFAT or an unformatted card shows
  "Card not FAT16/32" and a card that fails "SD card not working", where
  both showed "No SD card", and a good card put in after a blank or an
  exFAT card is read on the next retry, where every retry failed until
  reset. An empty slot still costs its two seconds once. The status is
  turned into the text by `cardStatusText()`, new in `utils.h`, which the
  browser uses as well. The text viewer examples take 126 bytes more
  flash, the hex viewer examples 74 and 76, the file browser examples 144
  and 170. Bench check owed.
- **Screens:** every overload set of the screens that takes a text or an
  array of texts by its type also takes `nullptr`, which was ambiguous:
  `setMenuItems(nullptr, n)`, `setButtonItems(nullptr, n)`, the protected
  `_setErrorState(nullptr)`, and the constructors `TextFileViewer(nullptr)`,
  `BinaryFileViewer(nullptr)` and `LoggerScreen(nullptr)`. Each does what
  its C-string form does with a null pointer, as `FileBrowser(nullptr)`
  does since 2.4.0; the cast `(const char *)nullptr` still works. Sizes are
  unchanged: a form costs flash only where it is called.
- **M1Shield:** `setScreen()` never deletes a screen that does not lie on
  the heap, as a global one: it takes it, logs one error that says so and
  to make screens with `new`, closes it at the next switch and leaves it
  undeleted, also when a later screen overtakes it unopened. Its delete
  corrupted the heap. A local screen of `setup()` still stops existing
  when `setup()` returns. Screen sketches take 18 bytes more flash, most
  other sketches with `M1Shield` 32, and those with a logger on
  `M1Shield` about 290, most of it the text of the line. Bench check owed.
- **M1Shield:** a screen whose `open()` returns `true` without calling the
  `open()` of its parent class, which alone makes a screen active, gets an
  error in the log that names it and says what its `open()` has to do. It
  drew nothing and took no input without a word. The screen is left as it
  is. Sketches with a logger on `M1Shield` take 100 to 108 bytes more
  flash, screen sketches without one 6 bytes less.
- **M1Shield:** the errors of a `begin(provider)` that fails end in the
  version of the library, `; library 2.4.1`, so that the log of a display
  that did not come up, the one that is pasted, says which copy of the
  library wrote it. Only the line of a display that came up had it; the
  errors of `addDisplay()` stay as they were. Sketches with a logger on
  `M1Shield` take 34 to 36 bytes more flash.
- **LoggerScreen:** `attachLogger()` refused an adapter without a word.
  It now logs one error for each refusal but that of `nullptr`, which says
  what to do: `LoggerScreen[Log]: attachLogger(): that is not the adapter
  that waits; call it once setScreen() has deleted its screen`, the usual
  mistake of handing the adapter over before the old logger screen is
  gone, or, on a screen that has an adapter of its own, `...: this screen
  has its own adapter; call it before asLogger()`. The sample of
  `docs/LoggerScreen.md` tests what it returns. A sketch that calls
  `attachLogger()` takes about 80 bytes of code and 180 bytes of text more;
  no example calls it.
- **CI:** the example job checks the promise that a sketch which makes no
  logger object pays for no log code. `extras/ci/no-logger-cost.sh` reads
  the ELF file of every example, which `extras/ci/own-warnings.sh` now
  keeps in the folder `OWN_WARNINGS_ELF_DIR` names, and fails when a
  sketch without a logger holds a log line of the library, links a member
  of `ILogger` that formats one or `hasAllocFailureLogStack()`, or calls
  `canLogAllocFailure()` or `Screen::_logAllocFailure()`. The byte
  `ILogger::_anyCreated`, which a large sketch keeps, is allowed by name.
  It runs on a local build as well; `CONTRIBUTING.md` says how.
- **Checkers:** the link checks follow a link to a file of this
  repository on GitHub, `.../blob/main/<path>#<anchor>`, into the working
  copy, and `.../issues/new?template=<form>` to the issue form, so a
  renamed heading, page or form breaks them in CI as it would a relative
  link. `doc-check.py --links` also reads the issue forms (the Markdown
  links of their texts and their `url:` values) and the READMEs of
  `Shield/` and `Case/`, which the readme and docs pages send builders
  to, and reports a relative link in the pull request template or an
  issue form, where GitHub shows it outside the tree. The pull request
  template's link to the draw-call trace, which led to a missing page in
  a new pull request, links the file on GitHub now.
- **Checkers:** `sig-check.py` compares the signatures that a page gives
  as a list item, `` - **`void begin(int refreshTimer = -1)`** - ... ``,
  with the header, as it did those of declaration blocks and headings:
  52 on `docs/Model1.md`, where it compared 3 signatures before, 58 on
  `docs/Model1LowLevel.md`, where it compared none, and 3 on
  `docs/ILogger.md`. A bold span of a bare name, such as
  `` - **`setTextSize()`** ``, stays a reference. It reads a header as
  `index-check.py` does, with the generator of `Model1LowLevel` expanded,
  so the page has to name all 48 signal accessors, and its three
  allowances for the generator go. Every bullet matched its header.
- **Checkers:** the list of display providers is checked against
  `src/Display_*.h`. `panels-check.py` reports a provider that the
  panel-selection block of the examples, the provider job of the
  workflow, the tables Display Providers and Fitting a Panel of
  `docs/Compatibility.md` or Available Providers of `docs/DisplayProvider.md`
  leaves out, and a column "In the CI provider job" that disagrees with
  the job; `Display_ILI9325` stays out of the job on purpose, as before.
  `deps-check.py` compares the versions of the AVR core, `arduino-cli`
  and Arduino Lint that the workflow sets with the Board and Core table
  of `docs/Compatibility.md`. `docs/Troubleshooting.md` and the comment
  in `platformio.ini` point to the workflow and that table instead of
  repeating the core version.
- **Sizes:** the size probe `extras/sizes/Sizes/Sizes.ino` also measures
  `ILogger`, the three loggers, `Video`, `Keyboard`,
  `KeyboardChangeIterator`, `ROM`, `Cassette` and the page index of a text
  viewer, `TextPageIndex`, whose sizes their pages quoted with nothing to
  measure them again; `extras/sizes/README.md` lists them with the others
  (5, 7, 106, 23, 17, 10, 19, 2, 4 and 145 bytes, each as its page says).
- **Checkers:** `doc-check.py` compares the object sizes that 23 pages of
  `docs/` quote "as the compiler counts them" with the Objects table of
  `extras/sizes/README.md`, and reports a page that quotes such a size
  without being in its list, so a new measurement names every page that
  still gives the old one. The nine pages of the loggers and the bus
  classes say "as the compiler counts them" too now. The comment of
  `Sizes.ino` showed `SizeIs<45, 2>` for `ContentScreen`, which is 46 bytes
  since 2.4.0; it names no size now.
- **CI:** `extras/ci/must-fail.sh` builds a sketch for each of the four
  SD functions whose call without `SDCard.h` ends in the link error that
  names the fix: besides `Model1.dumpMemoryToSD()` and
  `M1Shield.isSDCardInserted()` also `video.captureToSD()` and
  `M1Shield.getSDCardStatus()`, so a stub that stopped calling
  `sketch_needs_include_SDCard_h_for_the_SD_card()` fails the job.
- **CI:** both warning gates name a format that is not a literal and has
  no arguments, such as a file name logged as the format:
  `extras/ci/own-warnings.sh` passes `-Wformat-security` to every compile,
  and the `-O2` run of the native tests turns it into an error. No warning
  setting of the Arduino IDE adds it, as `docs/ILogger.md` now says.
  `CONTRIBUTING.md` says that `-Wformat` reads the format string forms
  only, and that the `F()` formats of the library's own lines are checked
  by review. The workflow's comment no longer counts `SimpleModel1` among
  the sketches that warn at "more".
- **Examples:** `SupportReport` prints the clock the sketch was built for,
  `Clock: 16000000 Hz` on a Mega, and its board entry, `Board: Arduino
  Mega or Mega 2560`, `Arduino Mega ADK` or `another board entry`: a build
  for another clock only warns, and the Arduino IDE hides that warning at
  its default setting. It prints the library version as
  `M1_VERSION_STRING`, in one call, and its README names the field of the
  bug form as the form does, "Builder, Arduino core and IDE or CLI
  version". The sketch grows by 54 bytes of flash.

### Changed

- **M1Shield:** `begin(provider)` and `addDisplay()` start every panel
  blank: once a panel is created it is filled in the background of the
  screens and pushed. Until the first screen drew it showed what its memory
  held, noise after power-up or the picture of the run before a reset, and
  a sketch that draws late, or never, as ROMDumper, kept it so. A start
  takes one fill of the whole panel longer, about 150 ms on a 320x240 TFT.
  `DisplayRenderTarget::begin()` does it, which both call. Display
  sketches take 68 to 74 bytes more flash. Bench check owed.
- **Screens:** the line of hints under an error message and the one under
  an empty top folder of a `FileBrowser`, both on a display without a
  footer, are drawn by one private helper of `ContentScreen`, and the size
  of a message's text is chosen in one place, where the line under an
  error repeated `_drawMessage()`'s rule. Nothing drawn changes. Screen sketches
  take 4 to 14 bytes less flash, the two `FileBrowser` examples 46.
- **Cassette:** the error of `playSong()` and `playSongPGM()` for a null
  array named both, `melody or durations is null`. It now names the one
  that is null, as every other null refusal of the bus layer does:
  `Cassette: playSongPGM(): durations is null`, and the melody when both
  are. Sketches without a logger are unchanged; one with a logger that
  plays songs grows by about 18 to 30 bytes of flash for each of the two
  functions it calls.
- **ROM:** the warning of `identifyROM()` for a set that is not in its
  table sent the checksums straight to a hardware report, though a bus
  line that does not connect gives the same warning on a Model I whose
  ROMs are in the table. It now ends `clean the edge connector and read
  again, then send them in a hardware report on GitHub`. Troubleshooting
  gets step 12 for the line, with the order of checks: clean and seat the
  connector first, as a stuck or open address line reads the same on
  every run, then ComprehensiveROM's Integrity check and ComprehensiveRAM;
  the hardware report form asks which of them were done. Sketches with a
  logger that call `identifyROM()` take 24 bytes more flash for the text.
- **Screens:** a back screen factory without a context that returns
  `nullptr`, the documented way to stay on a screen, was logged as an error
  about a failed allocation at every press of Menu, and counted among the
  lines skipped while less than 800 bytes are free between the heap and the
  stack. It is now a debug line with the same words, skipped there but not
  counted; a factory that took its context and built nothing is still that
  error, with "Out of memory" on the display. The refusals of the dialogs
  word their outcome alike, `'<text>' is not shown` on a screen that is not
  open and `it is not shown` without memory for the copy, and those of
  `confirm()` and `confirmF()` end in `; the left choice is answered`.
  Sketches without a logger are unchanged. With one, the examples whose
  screens lead back take 72 to 86 bytes more flash, CompositeLogger 142 as
  it links `debugF()` for the line; a sketch with dialogs about 40 bytes of
  code and 40 of text.
- **M1Shield:** `addDisplay()` kept the texts of why it refuses a pin,
  such as `on the Model I address bus`, in the flash of a sketch without a
  logger, about 300 bytes: its table of pins held their addresses. The
  table now holds the number of a text, which is looked up for the log
  line alone, and the line is unchanged. A sketch that calls
  `addDisplay()` without a logger takes 322 bytes less flash, one with a
  logger 16 bytes more. No example changes: ComprehensiveRenderTargets
  calls it only once `SECOND_PANEL_PRESENT` is set.
- **Loggers:** a large sketch without a logger, one the compiler splits
  into parts, still held log code of the library: ComprehensiveFileBrowser
  kept the two texts of `notify()` and `notifyF()` that say they found no
  memory, with the call that would log them, and three sketches kept
  `hasAllocFailureLogStack()`, which nothing called. `notify()` now tests
  for a logger before that call, and `canLogAllocFailure()` and
  `hasAllocFailureLogStack()` are each in a section of their own on the
  ATmega, as the `F()` forms of `ILogger` are since 2.4.1, so that the
  link drops them. ComprehensiveFileBrowser takes 228 bytes less flash,
  ComprehensiveTextFileViewer and ComprehensiveBinaryFileViewer 58, the
  other screen sketches without a logger 4; sketches with a logger take
  14 to 28 bytes more, for the test in `notify()`.
- **Video, ROM:** the two `read()` forms of `Video` cut a block to the
  viewport and read its cells through shared private helpers, and hold the
  warning for a position outside the viewport and the names `read` and
  `buffer` once; the two `printROMContents()` forms share their name, and
  the error for a null printer takes it as every other line of `ROM` does.
  The log lines and the bus cycles are unchanged. ComprehensiveVideo takes
  146 bytes less flash, ComprehensiveROM 16; no other sketch changes.
- **Model1:** the warnings of `begin()` and `activateTestSignal()` hold
  the words they share once: the names of the lines that read low, the end
  `; TEST* is activated anyway` and the name of the function. The error of
  `deactivateTestSignal()` for a bus that a cycle left undriven names the
  address bus outright, as a cycle makes the data bus writable itself and
  so never finds it not writable, and `triggerInterrupt()` no longer reads
  the status register once for nothing before its polls. Every line and
  every bus cycle is unchanged. Sketches with a logger that take the bus
  take 106 to 116 bytes less flash, SerialLogger and SupportReport 72 to
  74, the other sketches that take the bus 6.
- **Screens:** `_pollButtons()`, the wait of `alert()`, `confirm()` and a
  console page, reads the buttons through the shield's own table of them,
  by a private helper of `M1Shield`, rather than through seven polls
  written out. Each button named is polled once, as before. Sketches with
  a dialog or a console take 48 to 54 bytes less flash.
- **LoggerScreen:** the logger that `asLogger()` hands out is built on
  `FormatLogger`, as the loggers of the library are, instead of carrying
  its own copy of the four level methods with a format; it formats through
  its screen's guard as before. A sketch that has it beside another library
  logger, as CompositeLogger does, links the four methods once: the
  example takes 212 bytes less flash.
- **LoggerScreen, FileBrowser, CompositeLogger:** three tests and stores
  that what the classes guarantee already covers go: `replayLogBuffer()`
  tests the count of kept lines alone, as `open()` does, since a count
  above 0 comes only with a buffer; a `FileBrowser` whose root names a file
  no longer tests that root for a slash, which `normalizeRootPath()` always
  gives it; and `CompositeLogger` no longer clears the slots past its count,
  which nothing reads. Nothing a sketch sees changes. SDCardLogger takes 64
  bytes less flash, CompositeLogger 32, the `FileBrowser` examples 2 and
  12.
- **M1Shield:** `convertColor()` is `const`, as `isMonochrome()` and the
  other questions about the display being drawn are, so it can be asked of
  a `const M1ShieldClass &`. Calls are unchanged, and so is the code.
- **M1Shield:** on the board `M1ShieldClass` has no destructor, as
  `main()` never returns and the global `M1Shield` is never destroyed, and
  `RenderManager` has none at all: it unregistered targets it does not
  own from an object that was going away. A sketch no longer carries the
  destructor of the global, which could not run. A host build keeps the
  destructor of `M1ShieldClass` for the tests. A second object, which
  `docs/M1Shield.md` already tells a sketch not to create, no longer frees
  its screen or panel on the board when it goes out of scope. Every sketch
  with `M1Shield` takes 98 to 210 bytes less flash.
- **FileBrowser:** the path of an entry of the current folder, a folder to
  enter or a file to open, is built by one private helper, which copies
  the folder and adds the name, instead of in two places. A copy or an
  addition that finds no memory still shows "Out of memory" and leaves the
  browser where it is. The `FileBrowser` examples take 14 bytes less flash.
- **Utils:** the full-size row of the hex viewer takes the characters
  beside its bytes and those of each byte from the count of a row that
  `formatHexRow()` writes, rather than from the numbers 11 and 4 written
  out, and `findEnabledIndex()` starts from `clampIndex()`. The layout and
  the selection are unchanged. The hex viewer examples take 8 and 14 bytes
  less flash, the `FileBrowser` examples 10.
- **Examples:** ComprehensiveCassette, ComprehensiveModel1,
  ComprehensiveRAM, SimpleModel1 and SimpleRAM count their arrays with
  `sizeof` instead of writing out their lengths, as their neighbours do,
  and ComprehensiveCassette names its pseudo-random melody's 16 notes
  once; their output and code are unchanged. ComprehensiveKeyboard drops
  `updateModifierState()`, which could no longer change anything since
  each scan sets the state of SHIFT first, and takes 24 bytes less flash.
- **Repository:** `.editorconfig` gives the Python checkers four spaces
  per level and the CI scripts two, and leaves the files of the Patchbay
  cards as they are, which `.gitattributes` keeps byte for byte.

### Docs

- **Display providers:** the custom color TFT provider of
  `docs/DisplayProvider.md` made its driver without the test of the
  data/command pin that every SPI provider of the library has since
  2.4.0, so a provider copied from it and added with `addDisplay(target,
  cs, -1)` let the driver write through the pin tables of the core. The
  sample tests `dc < 0` first, the page says why and what a provider on
  SPI refuses, and the recipe for a provider of the library and the rule
  in `.github/copilot-instructions.md` name the test.
- **Model1LowLevel:** the samples of `docs/Model1LowLevel.md` called
  `Model1.activateTestSignal()` without testing what it returned and then
  made bus pins outputs, where a refused take leaves the Model I in charge
  of its bus and a call of `Model1LowLevel` drives against it. Every
  sample that drives a pin now does so only after the call returned
  `true`, the page says so as the first rule, and its list of what the
  call does starts with the refusals, the new one for SYS_RES* among
  them. `Model1LowLevel.h` and `Code-Structure.md` no longer offer OUTPUT
  or HIGH and LOW for SYS_RES* and INT_ACK*, which stay inputs.
- **Bench checks:** `extras/bench/README.md` had a tester take the bus
  of a Model I that is off in three owed checks, without a word; two of
  them now use a resistor in its place, and the third says why it does
  and keeps it short. Three checks put an SSD1306 on J5 but selected the
  provider line on SPI, and five more left the bus of an OLED open: each
  names its constructor. "The serial mirror and input" expected presses
  during a print to count, which the sketch README says they do not, on
  a sketch without controls; it uses ComprehensiveRenderTargets and
  expects what the READMEs say. The bus-class allocation check of 2.4.0
  gets its entry under Checks Owed by 2.4.0 Changes, as the 2.4.0 entry
  promises, and How to Read an Entry names the Commit field.
- **Buttons:** the troubleshooting steps for buttons that do nothing
  never mentioned the pin map, though a board wired for the map before
  1.4.0 shows exactly that, and a press of its MENU shorts the blue LED
  output. The steps now start with the board check of Compatibility,
  and the README's installation steps and the hardware requirements of
  the M1Shield and UI examples name the shield with the current pin map.
- **SD card:** `docs/SDCard.md` said that reads and writes on a file
  left open across a card pull fail. They do only until a card is
  mounted again, which many calls do on their own; from then on the old
  `File` writes into the card in the slot and damages it, and a write
  can report success before that. The page says so and what to do, and
  `M1Shield.isSDCardInserted()` and Troubleshooting warn of it. A card
  that refuses the block a pulled card left behind leaves every mount
  failing once `getStatus()` has run, and reads as `no FAT volume` and
  "Card not FAT16/32", whose fix said to format the card: the page lists
  the callers that lose the block, and the fixes say to reset first.
  `remount()` is documented as false also for a card that answers and
  cannot be mounted, and `SDCardClass::FOR_WRITING_HINT` as a `char`
  array that `print()` takes only cast and a log line only with `%S`.
- **Examples:** the panel block of the 26 sketches with a display did not
  say which bus the two OLED providers drive, though they differ:
  `Display_SSD1306` is on SPI, header J4, unless declared `(false)`, and
  `Display_SH1106` on I2C, header J5, unless declared `(true)`. An I2C
  SSD1306 on J5 selected as written came up blank while `begin()`
  returned `true`. The comments of the two entries now name the bus and
  the argument for the other one; `examples/M1Shield/README.md`,
  SupportReport's README, `docs/DisplayProvider.md` and
  `docs/Compatibility.md` point to them. No sketch changes in what it
  compiles to.
- **M1Shield:** the pages said that a button or a direction of the stick
  still held when a screen takes over never reaches it. That holds for
  what `M1Shield` has read, which for a screen asked for from a screen's
  `actionTaken()` or `loop()` is everything held. A screen opened from
  outside `M1Shield.loop()`, by a `setScreen()` in `setup()` or after
  sketch code that blocks, gets a button that went down since the inputs
  were last read, such as one held while the board resets, as a press,
  and a direction repeats. `docs/M1Shield.md`, `docs/Screen.md`,
  Troubleshooting and the comments of `dropHeldInput()` and
  `inputDropHeld()` now say so, and Input Timing says how a sketch rules
  it out: each `was...Pressed()` and `wasJoystickMoved()` once, just
  before that `setScreen()`.
- **Issue forms:** the bug report and the hardware report ask for the SD
  card when one is involved: its capacity, how it was formatted and the
  `SD card:` line of SupportReport. They ask for what tells one Model I
  from the next as well: the RAM, the lower-case modification, an
  Expansion Interface or another device on the edge connector, and what
  edge pin 39 carries; the bug report also asks in which order the two
  machines were switched on and how the Mega is supplied. Every form, and
  Asking for Help in `docs/Troubleshooting.md`, says that `main` keeps the
  number of the last release between releases and asks a report from
  `main` for its commit, or the date of the download. The hardware report
  carries the label `hardware report`.
- **Benches:** the 41 benches start with the banner Patchbay 1.0.0
  writes, `# A Patchbay bench: ...`, in place of the one of Arduino
  Workbench, so a save no longer rewrites their first line.
  `extras/workbench/README.md` says what Patchbay does with the cards:
  1.0.0 writes the changed files back when the bench closes, a later
  Patchbay holds what a sketch writes until Allow Write-Back on the card's
  tab, and a delete on that tab reaches the folder. It says how a new
  example gets its `.wbench` now that Patchbay names a new bench
  `.patchbay`, and no longer promises that a bench saved unchanged stays
  the same, which was not checked beyond the banner.
- **Model1:** the comments of `Model1.h` and `Video.h` said that a length
  of 0 is a warning and `true` before anything else is checked; a null
  pointer, and for `printMemoryContents()` a `bytesPerLine` outside 1 to
  60, is refused first, and the comments say so. `docs/Model1.md` and the
  comment of `end()` said that `begin()` logs no release line, which holds
  for a first `begin()` only: a later one logs what the `end()` it starts
  with logs. The comments and the page of `hasActiveTestSignal()`,
  `hasActiveWaitSignal()` and `hasActiveInterruptRequestSignal()` say
  alike that each reads the line, which another device, or a Model I that
  is off, pulls low as well. The level table of `docs/ILogger.md` and the
  contributor rules gave a warning only to a call with nothing to do or a
  corrected argument; they now name the hazards and requirements the bus
  layer warns of, the refresh notice of `begin(1)` and `begin(2)` among
  them, which stays a warning.
- **Video and ROM:** `docs/ROM.md` said that a dump file always holds
  exactly one image, and neither the page nor `ROM.h` said what `true`
  means: as for `Model1.dumpMemoryToSD()`, which the dumps run through, a
  dump that fails later has removed the old file, and the last block
  reaches the card in a close that reports nothing. Both say so now, and
  the page counts a line buffer without memory among the reasons
  `printROMContents()` returns `false`. `docs/Video.md` said that none of
  the address helpers checks its arguments, though `getAbsoluteX()` and
  `getAbsoluteY()` stop at the edge of the screen, which the header and
  the index now say too; `writeRaw()` with a length of 0 is a warning, as
  for its siblings; `print(x, y, str, length)` reads `length` bytes past
  any zero, where the header and the index spoke of a length limit; and a
  refused `print()` of a negative number or a `float` logs an error for
  each step it writes in.
- **Bus helpers:** no page named `uint8ToHex()`, `uint16ToHex()`,
  `uint8ToBinary()`, `uint16ToBinary()`, `pinStatus()`, `busStatus()`
  and `busStatus16()`, which `Model1.h` brings into every sketch and nine
  Model1 examples use. `docs/Model1.md` has a Text Helpers section with
  their buffer sizes and results, which `sig-check.py` compares with
  `BusText.h`, and `docs/README.md` points to it beside `freeMemory()`.
  The `romChecksumIsEmpty()` sample of `docs/ROM.md` includes the
  `utils.h` it needs. `busStatus()` was said to give `?` for an unknown
  direction; it gives it for a mix of inputs and outputs. The comments of
  `BusBase.h` say that only `DataBus` clears its latches when it makes its
  pins inputs, why `_release()` leaves the flag to `setAsReadable()`, and
  the index that `_release()` clears the latches. `docs/Cassette.md`
  gives `setLogger()` and `getLogger()` their Parameters and Returns, and
  its Methods section is Port and Sound Methods, as on the sibling pages.
- **Bus samples:** the full sketches of the bus class pages, of
  `docs/PinMapping.md`, `docs/SerialLogger.md` and the three of
  `docs/Model1LowLevel.md` took the bus at reset without the line on the
  power order that the two quick starts carry since 2.4.0; each has it
  now. The quick starts of `README.md` and `docs/README.md` and the
  samples of the bus pages, PinMapping and SerialLogger read and wrote
  after a take they did not test, so a refused bus read as zeros without
  a word: they test it and say where the reason is. The samples they
  touched are written in the Allman style with four spaces, and each was
  compiled. PinMapping's Troubleshooting names the TEST modification for
  a Model I that crashes when the bus is taken, no longer asks for
  "proper signal timing", which a sketch cannot set, and leads to
  Troubleshooting, which the See Also of every bus page lists as well.
- **Screen comments:** header comments and the index said less than the
  code does. The `ConfirmResult` values named the buttons of old: MENU
  answers left since 2.2.0, the stick both sides since 2.4.0, and
  `CONFIRM_LEFT` is also what a dialog that cannot be shown returns.
  `_drawScreen()` drew the first picture only, though every `refresh()`
  draws through it, once per render target; any button ended a page in
  `PAGING_WAIT_BOTH`, though LEFT holds its timeout; `UI_COLOR_STATUS_FG`
  was the text viewer's alone; `M1Shield` inserted a panel only when it
  replaced one, though `begin(provider)` and `addDisplay()` register
  every panel that way; the overlay band took the content area on any
  small display, though a `ButtonScreen` keeps a footer there;
  `PIN_TFT_RST` offered -1, which the shield's fixed reset pin does not
  take; and the push of the stick was polled only with the joystick
  active, which holds for `M1Shield.loop()` alone. The index's note on
  `ButtonScreen` gave a wrong reason for `setButtonItems()`, and its
  `_getHeaderText()` line left out the room of the list position and
  the 80 bytes.
- **Screens:** `docs/M1Shield.md` listed three states of the repeat of the
  stick, where 2.4.1 added a fourth, followed. The console pages said that
  a small display always shows size 1, and `LoggerScreen`'s that it shows
  no timestamps and one letter of the level; the primary display decides
  all of these for every display, as it lays out the lines and pages, and
  the pages and `ConsoleScreen.h` now say so. The `PromptScreen` sample of
  `docs/ContentScreen.md`, a wait of a screen's own, ends a notification
  that shows first and drops what is held as its wait begins and ends, as
  `alert()` does, and the `_pollButtons()` entry says why.
- **UI examples:** the Controls table of `examples/UI/README.md` left out
  the `[M] Up` of a browser without a back screen, and its joystick
  paragraph and the ConsoleScreen READMEs the stick on a console page
  that waits, which holds the timeout to the left and turns the page to
  the right. The frame every UI sketch shares, the sketch of Attach a
  Logger First in Troubleshooting and the `begin()` sample of
  `docs/M1Shield.md` print what the sketches print when
  `M1Shield.begin()` fails: `Display failed to initialize. Check the
  display provider and the wiring.`
- **SD card logging:** `docs/SDCardLogger.md` said that what was logged is
  on the card when the call returns; the SD library writes a line in the
  close of the file, which reports nothing, so a card pulled then loses
  the line without `isFailed()` saying so, and the page says that now.
  Its `logState()` sample said "No card" for an exFAT or a failing card
  in the slot; it says "Card not usable" and how to ask for the reason.
  The `write to ... failed` line names a full card among its causes, on
  the page, in Troubleshooting and in the SDCardLogger example's README.
  The Stack note and the comment of `HEAP_HEADROOM_BYTES` say what the 512
  bytes beside a viewer page or a listing leave for a line logged to the
  card, which has not been measured. `docs/FileBrowser.md` quotes the
  too-long warning with its class prefix, history words such as "as
  before" leave the FileBrowser, SerialLogger and SDCard pages, and
  `docs/CompositeLogger.md` describes its methods in prose like the other
  logger pages, its contents in page order. Bench check owed.
- **File classes index:** `Code-Structure.md` gave the return and failure
  cases of the file classes more briefly than their headers: the entries
  of `SDCard.open()`, of the loggers' `write()` and `begin()` and of the
  viewers' constructors now say what the headers say, among it that a
  muted logger takes nothing and that `SDCardLogger::begin()` reports a
  failure on Serial. The page methods and `refreshFile()` of both viewers
  say when they return `false` in the headers and the index, as their
  sources did, and the comment of `HEAP_HEADROOM_BYTES` gives avr-libc's
  margin in the words of the one above `canLogAllocFailure()`.
- **Support pages:** `docs/Compatibility.md` has a section on SD cards,
  read from the source of the SD library: FAT16 or FAT32 in the first
  partition of an MBR table or on a card without one, so a card of 64 GB
  or more as it is sold (exFAT), a card a Mac erased with the GUID scheme
  and FAT12 read as `no FAT volume`; it says how to format a large card.
  Troubleshooting, the SD pages and the READMEs that ask for a FAT16 or
  FAT32 card point to it. A new Troubleshooting section names the signs
  of a panel module of another variant and the provider of one's own that
  sets it up, and Compatibility names the common modules no provider sets
  up and that SPI mode 0 of the ST7789 providers needs a chip select pin.
  Further new sections cover a sketch that hangs or starts over by itself
  and text on the Model I screen in the wrong case; the Model I list of
  Compatibility names the lower-case modification, the ROM level and the
  RAM of an Expansion Interface, and `docs/Video.md` says what
  `setLowerCaseMod(true)` does on a machine without the modification.
  Opening the Serial Monitor resets the Mega, so a sketch takes the bus
  again; step 4 of the Model I section says so. `port_config.h` tests the
  processor, not the board: the Arduino Mega ADK and a core such as
  MegaCore build the library, so the README, Compatibility and the example
  READMEs now say that it supports no other board rather than that it
  builds for none. Bench check owed.
- **The cable:** no page said which cable joins J1 to the Model I or
  which way round it goes. `docs/PinMapping.md` now describes it: a
  40-pin ribbon cable of about 50 cm at most, keyed at J1, with a bare
  edge connector without a key at the Model I, the end to check; the
  red side of the ribbon goes to the "1" marked on each board, and pin 1
  of the Model I is taken from that marking, not by counting contacts.
  The README, `docs/README.md` and the Model I section of Troubleshooting
  point to it.
- **Troubleshooting messages:** the Model I section quotes the three
  refusals of `activateTestSignal()` after `begin()` that it lacked, each
  with its cure: `TEST* does not read low after 5 us`, which a Model1
  example can meet besides the SYS_RES* refusal, a WAIT* held by the
  sketch, and TEST* set through `Model1LowLevel` alone; it says where the
  examples' `The bus was not taken; attach a logger to see why` line
  leads, and that `begin()`'s `read low on the pull-up` warning is
  expected where it runs before the Model I is on. The `begin()` failure
  lines no longer list `it is registered already`, which only
  `addDisplay()` logs. The screen tables gain the `No items` of an empty
  menu, tell the text viewer's `File is empty` message from the hex
  viewer's note, which logs nothing, and lead `Cannot open file` and
  `Cannot open folder` to the 8.3 short name of a long one.
- **The standard:** `.github/copilot-instructions.md`, `CONTRIBUTING.md`
  and the pull request template write down the rules the sweeps decided,
  in the same words: every text overload set takes `nullptr` through a
  `decltype(nullptr)` form (the `print()` forwarders of `Video` take no
  text and need none), the null-safe `ILogger::log*F()` helpers and
  `FileBrowser::setTextExtensions()` have fewer forms on purpose, every
  new text is in flash, no warning is suppressed, where a printf format
  attribute stands, and what a log line may cost a sketch without a
  logger, `canLogAllocFailure()` behind `ILogger::isSet()`. The log-line
  exceptions are the `SDCardLogger` lines after `begin()` and the
  `Model1: State:` lines of `logState()`; four overrides call their
  parent later, `TextFileViewer::open()` among them; the standard's code
  samples are in Allman with four spaces. The pull request template,
  `RELEASING.md` and the standard name the `-O2` run of the native tests,
  and the second column of `keywords.txt` is its token in the template,
  `.editorconfig` and `index-check.py`, which reports a wrong one as
  `token`.
- **Releases and the description:** `CONTRIBUTING.md` and `RELEASING.md`
  say that a Breaking change that asks a sketch to change gets its lines
  in `docs/Migration.md` in the same commit, that a breaking release has
  its section and its row in Where to Start there, and that any other
  release joins the last row. `library.properties` describes the screen
  framework, the SD card tools and the loggers as well as the bus, and
  `docs/README.md` no longer promises real-time debugging and analysis:
  the library reads the bus lines at one moment or takes the bus, and
  nothing samples it while the Z80 runs.
- **Pages after the sweep:** `docs/Screen.md` said that `M1Shield`
  deletes every screen it is given, though it never deletes one that is
  not on the heap; it now says that such a screen is taken with an error
  and kept. `docs/ContentScreen.md`, `docs/ConsoleScreen.md` and
  `docs/M1Shield.md` say that a dialog or a waiting console page started
  from outside `M1Shield.loop()`, as from `setup()`, takes a button that
  went down since the inputs were last read as a press, as a screen
  opened there does. `examples/UI/README.md` says where a small display
  shows hints, `Code-Structure.md` writes the `actionTaken()` of
  `MenuScreen`, `ButtonScreen` and `ConsoleScreen` with its `override`,
  the comment of `FileBrowser::_settleRoot()` says that a folder that
  could not be copied leaves the root empty, and `RELEASING.md` and
  `CONTRIBUTING.md` name the `### Docs` section of an entry.
- **Hints on small displays:** `docs/ContentScreen.md` said that a
  display without a footer shows hints only under an error message; an
  empty top folder of a `FileBrowser` and the empty-file note of a
  `BinaryFileViewer` show theirs as well, and the page says so. The
  README of the menu examples says where a small display shows hints.

## 2.4.1 - 12 December 2026 - Open Items of the Fourth Sweep

The items 2.4.0 left open, closed in one revision. Nothing is breaking: a
push of the stick that leans from straight up or down into a diagonal now
answers a confirmation and turns a console page, the footer keeps hints
that would touch apart, a small display shows the hints of an empty top
folder, a text viewer opened again starts at its first column,
`formatDumpRow()` stays in its buffer, and a sketch without a logger no
longer carries the `F()` log methods. A bullet that ends with "Bench check
owed." describes a change only a panel, a stick or a card on the bench can
confirm; extras/bench/README.md lists each one under Checks Owed by 2.4.1
Changes, with its set-up and the reading to expect.

The 41 example sketches take 1,217,606 bytes of flash and 32,048 of SRAM
together, where they took 1,218,810 and 32,048. SimpleModel1 takes 5,924
and 217, where it took 6,064 and 217. extras/sizes/README.md has the
figures per sketch, measured with the library versions CI pins.

### Fixed

- **Utilities:** `formatDumpRow()` cuts a count above `perLine` to
  `perLine`. It wrote a character for each of `count` bytes behind the bar,
  so a count above `perLine` ran past the `4 * perLine + 10` bytes its
  declaration promises. `Model1.printMemoryContents()` never passed such a
  count.
- **TextFileViewer:** a viewer that was scrolled sideways, closed and opened
  again starts at the first column. `open()` kept the column it was
  scrolled to, in its first frame and on the page it loaded.
- **Footer:** labels and hints that would stand less than half a
  character apart take equal slots of the footer, as labels that would
  overlap already did, where each fits its slot whole; where one would not,
  they stay where they were, whole. On a footer 240 pixels wide the four
  compact hints of the hex viewer's error state touched and read as one
  word; they now stand 12 pixels apart at the closest. Bench check owed.
- **Joystick:** a push of the stick that starts straight up or down and
  leans into the diagonal beside it answers `confirm()` and turns a
  console page that waits, at the lean, by the side it leans to. The wait
  took straight up or down as the push and ignored the lean until the stick
  had been at the center. Straight up or down alone still does not answer,
  and a stick held since before the wait still does not answer it however
  it leans. `inputStickStep()` takes a new last parameter, `sidesOnly`,
  which defaults to `false` and leaves every call as it was. Bench check
  owed.

### Added

- **FileBrowser:** a small display, which has no footer, shows the hints
  of an empty top folder, `[S]Retry` and `[M]Back` where a back screen is
  set, on the line under the row that says the folder is empty or that no
  file matches. It showed the hints of an error state only, and none
  there, although SELECT reads the card again. `MenuScreen` names the
  height of its rows on a small display as the protected constant
  `ROW_SMALL_HEIGHT`. Bench check owed.

### Changed

- **Docs:** docs/Compatibility.md says why Adafruit SH110X 2.1.15 is the
  lowest version: in older ones the SH1106 driver goes on when it cannot
  allocate its framebuffer and draws through a null pointer, which can
  hang the sketch in `M1Shield.begin()`. docs/DisplayProvider.md and
  docs/Troubleshooting.md say that a panel without room for its 1024
  bytes is not created, and point to the driver update.
- **Loggers:** a sketch that makes no logger object no longer carries the
  `F()` log methods of `ILogger`. `infoF()`, `warnF()`, `errF()`, `debugF()`
  and `_formatFlash()` stayed in it with a format string of `Model1`,
  although nothing called them, because the link drops whole sections only.
  They are now defined in `ILogger.cpp`, each in a section of its own on the
  ATmega. SimpleModel1 takes 5,924 bytes of flash, where it took 6,064;
  this change alone makes 26 of the 41 examples smaller, by up to 246
  bytes, and none larger, and leaves the SRAM of every sketch as it was.

## 2.4.0 - 8 December 2026 - Fourth Sweep: Wiring Safety, Logger Guards, Consistency

A fourth review of the whole library, after the ones that produced 2.0.0,
2.1.0 and 2.2.0. The wiring pages and the examples gave a power order and
a wiring that could harm the hardware, lines about a failed allocation
were logged with too little stack for them, and the bus layer, the
screens, the files, the loggers, the tools and the docs had smaller
defects and drift; this entry lists every change a user can notice. A
sketch that moves here from the tag 1.3.2 meets the changes of every entry
since, and docs/Migration.md goes through them, from the compiler messages
on.

Four changes are breaking (under Breaking): the Model1 examples wait for
the Model I to be switched on, the graphics code 0xC0 reads as a space,
`Display_SSD1306` on I2C fails without a panel, and the joystick answers
`confirm()`. A bullet that ends with "Bench check owed." describes a
change only a Model I, a panel or a card on the bench can confirm;
extras/bench/README.md lists each one under Checks Owed by 2.4.0 Changes,
with its set-up and the reading to expect.

The 41 example sketches take 1,218,810 bytes of flash and 32,048 of SRAM
together, where they took 1,203,134 and 32,485. SimpleModel1, which now
says when the bus was refused and waits for pin 17, takes 6,064 and 217,
where it took 5,876 and 218. extras/sizes/README.md has the figures per
sketch, now measured with the library versions CI pins; the newer Adafruit
GFX Library, SSD1306 and SH110X among them change the size of no sketch.

### Breaking

- **Examples:** the Model1 examples that take the bus wait for the Model I.
  They took it as they started, while under the power order the Model I is
  switched on after the Arduino: they drove the bus of a machine that was off
  and held TEST* through its start. When pin 17 reads LOW, they now wait up
  to 10 seconds for it to read HIGH, and 2 seconds more while the Model I
  starts up. Where pin 17 cannot tell, on a Model I with ground on edge pin
  39 or without the shield, they start 10 seconds later than before and then
  take the bus as before. `ComprehensiveModel1`, `ComprehensiveROM` and
  `ComprehensiveRAM` read pin 17 for this as well. Bench check owed.
- **Video:** the graphics code 0xC0 reads as a space, where it read as `#`,
  in the readable `captureToSD()`, in a `read()` that is not raw and from
  `convertModel1CharacterToLocal()` and `videoCharacterToLocal()`. A
  graphics cell draws its blocks from bits 0 to 5 and nothing from bit 6,
  which a Model I with the lower-case modification keeps: there 0xC0 is the
  same empty cell as 0x80, and a blank area held as 0xC0 came out as a field
  of `#`. The codes above 0xC0 stay `#`. On a Model I without the
  modification, which does not keep bit 6, captures and reads are as
  before. Bench check owed.
- **Displays:** `Display_SSD1306` on I2C fails when no panel answers at its
  address. Its driver reports success unless its framebuffer finds no
  memory, so with nothing on J5, or with the panel at 0x3D where the sketch
  says 0x3C, `M1Shield.begin(displayProvider)` returned `true` and the
  sketch drew into a framebuffer no panel showed. `create()` now asks the
  address with an empty I2C transmission once the driver has started the
  panel and pulsed its reset pin, and returns `false` without an
  acknowledge, as `Display_SH1106` does: `begin()` and `addDisplay()` then
  return `false` and log `cannot create the panel`. On SPI nothing changes.
  A sketch with the provider takes about 40 bytes of flash more. Bench check
  owed.
- **ContentScreen:** the joystick answers `confirm()` toward the label it is
  pushed to. The dialog draws `<Cancel` at the left and `OK>` at the right,
  but pushed to either side the stick did nothing, and to a user who drives
  the shield with it the dialog looked frozen: only its push answered, with
  the right choice. While the joystick is active, a direction on the left
  side, the diagonals included, now answers `CONFIRM_LEFT` and one on the
  right `CONFIRM_RIGHT`, so a nudge of the stick answers a confirmation; up
  and down still do not. Only a direction the stick newly enters answers: a
  stick held to one side as the dialog opens answers only after it has been
  at the center, and a push that turns into the diagonal beside it answers
  once. `ConsoleScreen` shares its reading of the stick through the new
  protected `_pollStickSide()`. `alert()` stays acknowledged by the buttons
  and the push alone. A sketch with `confirm()` takes about 120 bytes of
  flash more. Bench check owed.

### Fixed

- **Docs:** the README files of eleven Model1 examples and the index of
  the Model1 examples said to switch the Model I on first, the reverse of the
  power order of `docs/PinMapping.md`: a Model I that is on feeds a Mega
  without power through the lines of the bus and, on the shield, through edge
  pin 39 to pin 17. They say to switch the Arduino on first and the Model I
  right after it. The first bus samples of `README.md` and `docs/README.md`
  take the bus at reset and say so in a comment: press reset once the Model I
  runs. Neither `docs/README.md` nor `docs/PinMapping.md` calls the shield
  safe any more: it routes the lines and adds no protection.
- **Examples:** the nine Model1 examples without a logger ignored what
  `Model1.activateTestSignal()` returned. When it refused the bus nothing
  said so, and every read after it returned 0: `SimpleROM` reported its ROMs
  as empty or faulty and `SimpleModel1` printed `FAILED`, as a hardware fault
  would. They now print that the bus was not taken, and that a logger says
  why, and stop; `SimpleRAM` skips that demonstration and tries again on the
  next pass.
- **Docs:** pages that tell a user what to wire, measure or run left out
  what could go wrong. `ComprehensiveRenderTargets` gave the wiring of
  a second panel on Mega pins without saying that they carry 5 V: its README
  and the comment in the sketch say that a 3.3 V panel needs a divider or a
  level shifter on every line and a 3.3 V supply. `docs/Compatibility.md`
  and `docs/Migration.md` add that the wrong pin map shorts a driven output
  at a button press, with or without a Model I, and Compatibility names
  `src/SDCard.h` for the SD card select. The bench check of what flows while
  one machine is off fed the Mega through pin 17 with no current limit; it
  uses a 1 kOhm resistor or a limited supply now. Another bench check
  expected WAIT* driven high, which the library never does; it expects the
  pull-up's 0.1 to 0.25 V. The macOS card clean-up in
  `docs/Troubleshooting.md` quotes its paths, as a card without a label
  mounts as `NO NAME`. `SupportReport` and the bug report form say that the
  sketch is for a shield with the current pin map, as it drives pins 4, 10
  to 13, 38 and 49.
- **MenuScreen:** `setMenuItems()` and `_setMenuItems()` read freed memory
  when given the texts `_getMenuItem()` returns, as a subclass does that
  rebuilds its list with one item changed: the labels came out garbled or
  empty. A text that points into one of the current items is now copied
  before those items are freed, as `setTitle()` and `setButtonItems()` do.
  Any other list is still freed before the new one is copied, so the two
  are never on the heap together.
- **SD card:** the SD library keeps the last block it read across a mount
  and a card swap. After a blank card, or an exFAT card without a partition
  table, no other card mounted until reset, and `FileBrowser` showed "No SD
  card"; a FAT16 card without a partition table left its layout behind, so
  a card swapped in for it could be mounted with that layout and writes
  landed in the wrong places. A mount that succeeds now empties that block,
  and `SDCard.getStatus()`, which `M1Shield.getSDCardStatus()` and
  `SDCardLogger::begin()` call, empties it and mounts once more when the
  card answers and the mount fails. A block not yet written when a card is
  pulled during a write is still written to the next card that mounts: put
  the same card back, or reset before another card goes in
  (`docs/SDCard.md`, Card Swaps). Bench check owed.
- **Loggers:** `docs/ILogger.md` called the `_logFormatted()` override of a
  logger of your own optional, and offered `_format()` for its level
  methods. A logger that took both recursed on its first line until the
  stack overflowed: `_format()` hands the message to `_logFormatted()`,
  whose default hands it back to the level method. The page and the
  comments in `ILogger.h` now say that a logger that calls `_format()`
  overrides `_logFormatted()` as well.
- **Model1:** `deactivateTestSignal()` made the pins of both buses inputs
  and left their latches as they were. The address bus kept the last
  address it drove, and with it the pull-up of every address line where
  that address had a 1, until `end()`. A byte written to the data bus
  through `Model1LowLevel` stayed in its latch through the release and the
  next `activateTestSignal()`, and pulled up every read that followed: an
  address where nothing answers read back that byte. `deactivateTestSignal()`
  now clears the latches of both buses, and `activateTestSignal()` those of
  the data bus, right after the pins become inputs. Bench check owed.
- **Model1:** seven lines about a failed allocation in the bus classes were
  logged however little memory was left, against the rule that such a line
  is logged only while 800 bytes are free between the heap and the stack:
  `readMemory()` with a length, `getState()`, `getVersion()`, both buffers
  of `printMemoryContents()`, `Video::read()` and the `getState()` of
  `AddressBus` and `DataBus`. A small block, as the 12 to 255 bytes of
  most of them, fails when the heap has nearly met the stack, and the
  frames of the line ran into the heap; `getState()` then freed the blocks
  they may have overwritten. These lines now go through
  `canLogAllocFailure()` as well: they are skipped and counted, and the next
  line that has room reports the count. The function is declared in
  `BusText.h`, which `utils.h` includes. Bench check owed.
- **Docs:** Model1.md says that 0x37E0 to 0x37FF hold the registers of the
  Expansion Interface, whose interrupt and disk-controller flags a read
  clears, and its sample no longer dumps the whole address space with them.
  Model1.md and Video.md say that `true` from `dumpMemoryToSD()` and
  `captureToSD()` means the SD library took every byte: the last block and
  the size of the file reach the card in `close()`, which reports nothing,
  so the card has to stay in until the call has returned.
- **Model1:** `activateTestSignal()` went by the directions of its own
  pins alone and took the bus without a word when another device held TEST*
  or WAIT* low: a second bus master, or a CPU held in a wait state, in which
  a Model I with the TEST modification keeps driving its bus. With a
  logger it now reads both lines before TEST* goes low, reads a low line
  again after 50 microseconds and warns once after each `begin()`, in the
  words of the warning of `begin()`: `Model1: activateTestSignal(): read
  low on the pull-up: TEST* WAIT*; held low by another device, or the Model
  I is off; TEST* is activated anyway`. The bus is taken as before, and
  without a logger the lines are not read. Bench check owed.
- **Display:** a panel on SPI given `-1` for its data/command pin was
  created all the same, and so was `Display_SSD1306` on SPI, its default
  bus, given `-1` for its chip select. The Adafruit drivers look such a pin
  up in the pin tables of the Arduino core, which have no entry for it, and
  write to whatever address they find there, which can be RAM or a port.
  The seven color TFT providers, `Display_SH1106` on SPI and
  `Display_SSD1306` on SPI now refuse such a `create()`, so that
  `addDisplay(target, -1, -1)` with a provider on SPI returns `false` and
  logs `cannot create the panel`. `addDisplay()` also refuses a pin given
  twice in one call, a chip select that is the data/command pin or a reset
  pin that is either of them, and logs `pin 5 is given twice`; `-1` may
  still stand for any number of the three. Bench check owed.
- **Input:** `inputButtonStep()` of `InputKernel.h` wrote into the state
  for a button outside `InputButton`: `INPUT_BUTTON_COUNT` changed the
  repeat time of LEFT, and a larger value wrote up to about 500 bytes past
  the `InputState`, over whatever the sketch kept there. A value outside
  `InputButton` is now no press and leaves the state as it was. The
  library's own calls pass only valid buttons.
- **LoggerScreen:** a line logged to a `LoggerScreen` while `open()`
  replayed its buffer was kept, which freed the message being drawn when the
  buffer was full and moved the lines still to come. Such a line came from a
  render target or a display provider whose `display()` logs through
  `asLogger()`, or from the one-time push error of `M1Shield` with the
  screen as its logger. The rest of the message was read from freed memory,
  and a line could be replayed twice or not at all. A line logged during the
  replay is now drawn and not kept.
- **Screens and files:** since 2.2.0 a line about a failed allocation is
  logged only while 800 bytes lie between the heap and the stack, but
  `LoggerScreen::setLogBufferSize()`, `M1Shield.begin(provider)` and the
  text extensions of `FileBrowser` logged theirs without that guard, so
  that the frames of the line could run into the heap. They now go through
  `canLogAllocFailure()`: a line that is skipped is counted, and the next
  one that has room reports the count. The debug lines of `FileBrowser`
  and the two viewers, and the warning of an error state that says "Out of
  memory", are skipped in the same case without being counted, as the new
  `hasAllocFailureLogStack()` of `utils.h` tells. A 256th text extension is
  warned of as before. A sketch without a logger no longer carries the text
  of the guarded lines: SimpleContent takes 750 bytes of flash and 8 of SRAM
  less.
- **SerialLogger:** a sketch that logged before `Serial.begin()`, or after
  `Serial.end()`, could stop in the log call: the Arduino core keeps 64
  bytes for a port that does not transmit, and the write that brings one
  more waits for room without end. While the port does not transmit, a log
  line is now written only when all of it fits in the room the core has
  left, and is dropped whole otherwise; `print()` and `write()` drop what
  finds no room and count none of it. A short line logged before
  `Serial.begin()` is kept as before, and while the port transmits the
  output is the same as before. Bench check owed.
- **Loggers:** `SDCardLogger::write()` went on taking text after the card
  refused a line in the middle of the call: the rest of the text was held
  and written in front of the first line after the next `begin()` that
  succeeded, and counted in what `write()` returned. The call now ends at
  the failure and returns what it took up to there. A subclass of
  `CompositeLogger` that called `_logFormatted()` itself got its line
  forwarded while the composite was muted or the level lay below its
  minimum level; such a line is now dropped, as on the other loggers.
- **Utils:** `formatHexRow()` and `formatDumpRow()` wrote through a null
  buffer and read through null bytes, where the other helpers of `utils.h`
  that fill a buffer return at once. Without a buffer they now write
  nothing and return 0, every length 0 for `formatHexRow()`, and null bytes
  count as none: the row shows no bytes, whatever the count. Their comments,
  and that of `copyStringAt()`, say which pointers must be given.
- **Video:** a tab wrote its spaces through the inherited `print(char)`,
  dropped whether each one was written and returned `true` whatever came
  of them; a refused space would have been logged as `write()`. The spaces
  now take the path of every other character: the first one refused ends
  the tab with `false`, logged under the method that printed the tab. The
  cells a tab fills, the cursor and the scrolling are as before.
- **ROM:** `dumpROMToSD()` and `dumpAllROMsToSD()` refused a null file name
  but let an empty one through to the bus check. Without the bus the call
  was refused as `bus is not mutable`; with it, `Model1` refused the name in
  its own log and the ROM logged `ROM A not written to ` with no name. An
  empty name is now refused before the ROM number and the bus are checked,
  as `Model1.dumpMemoryToSD()` and `Video::captureToSD()` refuse it:
  `ROM: dumpROMToSD(): filename is empty`. The result is `false` as before.
- **ROM:** the table of `identifyROM()` had an entry "LI v1.2" that no
  machine could match: it named 0x5D0C for ROM A and 0x99C2 for ROM B, the
  checksums of the two 2 KB halves of Level I BASIC, while `identifyROM()`
  sums the 4 KB of ROM A, which hold both, and a Level I machine has no
  ROM B. Their sum is 0xF6CE, the ROM A of "LI v1.0" and of a Level I image
  that was checked. The entry is gone, the table holds 21 sets, and
  `docs/ROM.md` says that a v1.2 machine is reported as "LI v1.0", as it
  was. The name `L1V1_2` stays. "LI v1.1" waits for a reading of a v1.1
  machine.
- **Model1:** `activateTestSignal()` warned `TEST* is already active` and
  returned `false` when TEST* had been asserted through `Model1LowLevel`,
  which does not take the bus. Every bus call after it was refused with
  `call Model1.activateTestSignal() first`, and that call only repeated
  the warning. It now logs an error that says what happened and how to go on:
  `Model1: activateTestSignal(): TEST* was asserted through Model1LowLevel
  and the bus is not taken; call deactivateTestSignal() first`. The
  warning stays for a TEST* that an earlier call asserted with the bus
  taken, and both results are as before.
- **Examples:** `ComprehensiveKeyboard` printed a shifted key without
  `+SHIFT` when the key and SHIFT went down in the same scan: it learned of
  SHIFT only when the scan reached it, and SHIFT is the last key of the
  matrix. Each scan now reads SHIFT before it reports a key. The README
  shows what the two keys print in that case.
- **FileBrowser:** going up to the top folder of a FAT16 card that had been
  pulled showed "Cannot open folder", where 2.2.0 promised "No SD card".
  The top folder opens without the card, from the block the SD library
  still holds, and lists nothing; the mount that the empty listing asks for
  then fails. A listing that fails because the card could not be mounted
  again now says "No SD card", as a move to any other folder does. Bench
  check owed.
- **Files:** the debug lines with the path of `FileBrowser`,
  `TextFileViewer` and `BinaryFileViewer` handed `%s` a null pointer when
  the `String` that holds the path had no buffer: a viewer given
  `(const char *)nullptr`, or a path whose copy failed, and a browser whose
  copy of its folder failed. avr-libc then reads from address 0 and the
  line shows a stray byte where the path belongs; it now shows an empty
  path. "File is empty" in `TextFileViewer` wrote no debug line with the
  path, which `docs/TextFileViewer.md` promises for every message that
  takes the place of the text; it writes one now.
- **BinaryFileViewer:** a page turn that reached past the end of a file
  that had become shorter since its first page showed "Cannot read file",
  as a card that fails would, and UP and DOWN kept landing past the end.
  Such a turn now reads the new size of the file and lays the page out for
  it, as `refreshFile()` does, and shows its last page. A read that fails
  still says "Cannot read file".
- **TextFileViewer:** at a text size whose line does not fit above a status
  row of the same height, such as size 4 on a 128 x 64 display or size 8 on
  a 320 x 170 one, the viewer showed only the status line and no text,
  though its pages still turned one line at a time. The status line, which
  is drawn at size 1, now takes a row of 8 pixels under the line there.
  Where not even that fits, the line has the whole content area and there
  is no status line. The pages are laid out as before.
- **Screens:** `ContentScreen::_drawFooterHints()` went by
  `isSmallDisplay()` to decide whether there is a footer, where every other
  footer path asks the protected `_getFooterHeight()`. A class that gave a
  small display a footer by overriding it got the footer neither filled nor
  labelled, and a notification in it stayed after it ended; one that gave a
  large display no footer had its labels drawn off the panel, and the hints
  of an error state were not drawn again when they changed. It now asks
  `_getFooterHeight()` as well. On a display without a footer,
  `_syncFooterHints()`, which `MenuScreen::refreshMenu()` calls, left the
  line of hints under the message of an error state as it was when the hints
  changed; it now draws that line again, as `_drawFooterHints()` does.
- **FileBrowser:** a browser without a back screen did not show `[M] Up`
  after it entered a folder from one without a folder above, until the
  screen was drawn in full, and in a folder that showed it every step of the
  selection drew the same footer again and pushed the display a second time.
  `MenuScreen::refreshMenu()` compared the footer with the hints of the menu,
  which lacked the `[M] Up` of the browser. The new protected
  `MenuScreen::_setMenuButtonHint()` names the hint for MENU where no back
  screen is set, and the browser sets it with the rows of each folder: the
  footer now follows a change of folder in the frame of the press, and a
  step within a folder leaves it alone. A `MenuScreen` takes 1 byte more on
  the heap.
- **Screens:** a line feed in a text that the screens cut to its region, as
  a notification, a title, a footer label, a menu row, a button label, an
  error message or an answer of a confirmation, sent the rest of the text to
  the left edge of the panel a line further down, over the progress bar or
  the content, where nothing drew it over again. A carriage return drew
  nothing but moved the text off its center. Both are now drawn as a space;
  every other character is drawn as before.
- **ConsoleScreen:** `write()`, and with it every `print()`, and `cls()`
  pushed the display also when they were called inside a render pass, as a
  `LoggerScreen` is when a logger that draws writes to it from there. A
  buffered OLED then showed a frame the pass had not finished and was pushed
  twice. Inside a pass they now draw on its display and leave the push to
  the pass, as `refresh()` does.
- **Screens:** the `String` forms of `setTitle()`, `_setErrorState()`,
  `alert()`, `confirm()` and `notify()` took a `String` without text, as one
  that found no memory, for `nullptr` without a word: the title or the error
  state was cleared, a dialog or notification was not shown, and a
  confirmation returned the left choice or lost a label. They still do what
  `nullptr` does, since on the board such a `String` cannot be told from one
  made from `nullptr`, and now log one error that says that a `String`
  argument has no text. Like every line about a failed allocation, it is
  skipped and counted while less than 800 bytes are free between the heap
  and the stack.
- **Input:** a direction button or a direction of the joystick held through
  `alert()`, `confirm()` or a console page that waits inside `print()` was
  repeated by the next `M1Shield.loop()` and acted on the screen again: a
  RIGHT that activated a menu item which asked for a confirmation activated
  it a second time, and opened the dialog again, 400 ms after the answer.
  The dialogs and the page wait now drop what is held as their wait begins
  and as it ends, as a change of screens does: it sends nothing more until
  it has been let go. Up or Down pressed for the first time during a
  confirmation still reaches `actionTaken()` afterwards. Bench check owed.
- **Screens:** a push of the joystick a little off an axis stepped a menu,
  a `FileBrowser` or a row of buttons two or three times: on its way out the
  stick crossed into the diagonal beside its direction, and on its way back
  it left it again, and `M1Shield.loop()` sends each of these turns, which
  the screens took for a step each. Within one push such a turn is now no
  step: one push moves the selection once, a direction held on still
  repeats, and a push after the stick was back at the center steps again.
  `ContentScreen::loop()` notes the return to the center, and every
  `ContentScreen` takes 1 byte more on the heap. The kernel is unchanged: a
  sketch that reads the directions in its own `actionTaken()` still gets every
  turn. Bench check owed.
- **Examples:** `ComprehensiveFileBrowser` announced on Serial that its fifth
  item browses only documents, while it lists every file of `/docs`; the line
  now says what the item does. A sixth item, "Text only", opens
  `TextOnlyBrowser`, a subclass that lists the folders and only the `.txt`
  and `.log` files through `_isValidFile()` and comes back from a file viewer
  as itself through `_setBrowserFactory()`, as `docs/FileBrowser.md` shows.
- **Examples:** `ComprehensiveConsole`, `ComprehensiveContent` and
  `ComprehensiveMenu` claimed in their comments to show all the features of
  their class, and `ComprehensiveMenu` said so on Serial; they now claim the
  main ones. The paging demo of `ComprehensiveConsole` waits for a button up
  to step 10 and from step 11 under `PAGING_WAIT_TIMEOUT` with
  `setPagingTimeout(3000)`, and its color demo writes a text in black on
  yellow with `setTextColor(foreground, background)`.
- **Examples:** `ComprehensiveRAM` and `ComprehensiveModel1` named the RAM
  at 0x4000 "User RAM" and the RAM at 0x7000 "High RAM", where the library
  calls 0x4000 to 0x41FF the system part and higher memory starts at 0x8000.
  The regions are now named by where they are: `RAM @4000` and `RAM @7000`,
  and `RAM start` and `RAM 16K top`. `ComprehensiveModel1` prints its block
  rates in bytes/second like its other rates, and `ComprehensiveVideo` keeps
  its conversion test text in flash, 14 bytes less SRAM.
- **Examples:** `ComprehensiveLoggerScreen` printed "Rotational buffer
  configured for 15 entries" and "Buffer pre-filled with 10 historical
  entries" whether or not the screen had the buffer; it now prints the size
  that `getLogBufferSize()` reports, 0 when the buffer found no memory, and
  leaves the count to the `getLogBufferCount()` line. `ComprehensiveScreen`
  logged the launch of a demo before it created the demo screen, so a
  failed allocation left that line standing while the list stayed; it now
  logs the launch once the screen exists, and an error through
  `_logAllocFailure()` when it does not.
- **Examples:** the `SerialLogger` example said in a comment that its levels
  differ only by a different initial; the comment now says that the line
  starts with `[WARN]` or `[ERR ]` instead of `[INFO]` and that
  `setMinimumLevel()` can keep the lower levels out. Its warning "System is
  activated!" warned of nothing; it now says that TEST* is not active and the
  writes in `loop()` will be refused. `CompositeLogger` logged "1 devices need
  attention" when one device was offline; it logs "Devices that need
  attention: N".
- **Docs:** `Code-Structure.md` said that `Keyboard::update()` detects
  changes; it reports none, and what changed since the scan before is
  forgotten. Its entries for the bus classes say what their headers say: the
  0 or false that a refused `readMemory()`, `writeMemory()`, `readIO()`,
  `writeIO()`, `copyMemory()` and `fillMemory()` return, what
  `activateTestSignal()` and `triggerInterrupt()` need, and the 9 and 17
  bytes that `uint8ToBinary()` and `uint16ToBinary()` write. `docs/Model1.md`
  and the `SerialLogger` README said that `logState()` logs lines of up to
  100 characters; each line is the prefix `Model1: State: ` and up to 100
  characters of the state. The header comments of the SD methods of
  `Model1`, `ROM`, `Video` and `M1Shield` say that the sketch needs
  `#include <SDCard.h>`.
- **Docs:** the chip select pin of the SD card has two homes since 2.3.0,
  `SDCardClass::SELECT_PIN` in `src/SDCard.h` and `PIN_SD_SELECT` in
  `src/M1Shield.cpp`, with which `M1Shield.begin()` deselects the card in a
  build without the SD library, and most pages named only the first.
  `docs/PinMapping.md`, `docs/SDCard.md`, `docs/Troubleshooting.md` and
  `.github/copilot-instructions.md` name both, so that a rewired shield
  changes both: the `static_assert` that ties them runs only in a sketch
  with the SD library. PinMapping speaks of two buses on three ports, where
  it said three buses, and its two sample sketches keep their texts in
  flash with `F()`.
- **Examples:** the README files of the Model1 examples show what the
  sketches print. Their sample outputs start with the line about pin 17 of a
  start in the power order, and those of `ComprehensiveModel1`,
  `ComprehensiveRAM` and `ComprehensiveROM` show the `[WARN]` notice of
  `Model1.begin(2)` and the `[DBUG]` lines of each take-over and release of
  the bus, which their logger writes. `ROMDumper` says that each ROM file
  gets two log lines, one from `Model1` and one from `ROM`, and that a dump
  logs its progress every 4096 bytes, not every 256. The index of the Model1
  examples says that `ROMDumper` uses the SD card and the display, and that
  `SimpleVideo` and `SimpleViewPort` print a banner. A comment in
  `ComprehensiveROM` and `ComprehensiveRAM` gives the true reason why their
  `printMemoryContents()` call has all six arguments.
- **Docs:** `README.md` named a 2.3.0 tag that does not exist: only
  `0.92-alpha` and `1.3.2` are tagged, and the newest version is on `main`.
  `docs/Migration.md` and `RELEASING.md` point to that sentence instead of
  keeping lists of their own, and `RELEASING.md` describes a release as it
  is made, committed on `main` and pushed, with the tag as a later step of
  the owner's. The pull request template and `CONTRIBUTING.md` ask a change
  that keeps behaviour for the draw-call trace that proves it. The bug report
  form and "Asking for Help" ask which builder made the sketch, and the form
  asks for the ROM set as `SimpleROM` prints it. `docs/Compatibility.md` says
  that a sketch build with PlatformIO has not been tried, where it said that
  such a project builds and works, and `docs/Troubleshooting.md` quotes the
  start-up line of `M1Shield.begin()` with `<version>` in place of 2.3.0.
- **Docs:** each open hardware check of `extras/bench/README.md` has its
  Result line, as the page asks, and refers to the code as it is. The check
  of free memory expected about 7200 bytes, the reading before 2.3.0; an
  empty sketch leaves about 7990. The joystick check says that
  `getJoystickDirection()` has none of the hysteresis of `M1Shield.loop()`,
  the first frame of the hex viewer is expected to show "Loading...", two
  checks name the functions that took the place of removed ones, and three
  commit subjects are quoted as `git log` has them. `docs/Troubleshooting.md`
  and `docs/Migration.md` write `ROM::dumpROMToSD()` and
  `Video::captureToSD()`, and a bench check makes a `Video` object, where
  they called the methods on the class name, which does not compile.
- **Docs:** `docs/Troubleshooting.md` has a section for each build error
  that other pages explained and it did not: an undefined reference into
  this library from a library of another author built on it, which goes
  away when that library's header comes before the headers of this one;
  `multiple definition of __vector_13` from `tone()` beside
  `Model1.begin(2)`, which `begin(1)` with `ISR(TIMER1_COMPA_vect)` or the
  buzzer of the shield avoids; the `#error` of a build for another board,
  where Tools > Processor has to say ATmega2560 as well; and `missing binary
  operator before token "("` from a compiler older than GCC 5. Each message
  is quoted as the bundled arduino-cli prints it. The undefined reference of
  a sketch without `SDCard.h` names one of three files of the library, and
  `docs/Migration.md` lists the archive case with the linker messages, where
  it said that it had none.
- **Docs:** the examples offered a Patchbay bench for every sketch, and no
  page said where Patchbay comes from. `extras/workbench/README.md` and the
  index of the examples say that it is not published yet, and that the
  benches serve the maintainer until it is. The bench page also names a
  known limitation of Patchbay 1.0.0: a bench whose sketch sets a logger on
  `Model1` shows the warnings of `Model1.begin()` that `Serial1`, `Serial2`
  and `Serial3` are started, which a board does not show, as its simulator
  starts every USART at reset.
- **Docs:** pages on the Model I described what the code does not do.
  `docs/Model1LowLevel.md` said that the bus cycles of `Model1` leave alone
  a data bus direction set through `Model1LowLevel`, where a write cycle
  makes the pins inputs at its end, and that every function is one or two
  port accesses. `docs/Troubleshooting.md` listed two kinds of what
  `Model1.begin()` keeps for a logger set later; it lists all four now, the
  error of a refresh timer without its interrupt function and the warning
  of TEST*, WAIT* or INT* read low among them. `docs/Video.md` said that a
  `println()` on its own always logs an error, which it does not after a
  refused call while the bus is still not mutable. `docs/ROM.md` calls the
  argument a ROM number, as the log line does. `docs/Compatibility.md` gives
  the RAM size of a Model I, which ComprehensiveRAM assumes to be 16 KB, and
  says that a set-up with an Expansion Interface has not been tried.
- **Examples:** two demos showed a state that was not the current one.
  `ComprehensiveM1Shield` showed an input on the display only while its
  statistics page was up, 10 of every 30 seconds; the title bar now shows
  the last button pressed or direction of the stick on every page, as
  `Last: Select` or, on a small display beside a shorter title, `Select`.
  In `ComprehensiveRenderTargets` a target that SELECT switched off kept
  its last picture, in which its own row still read `[x]`, on; it now gets
  one more frame, with its row at `[ ]`, before it stops. Bench check owed.
- **Screens:** a `TextFileViewer` on a 1-bit panel, the SSD1306 or the
  SH1106, showed nothing but a lit block where the background color set
  with `setBackgroundColor()` lights the pixels, as a dark gray such as
  `0x4208` does: the white text and the gray status line and marks lit the
  same pixels. Where the text color comes out as the background does, the
  viewer now draws the text in black or white, whichever reads on that
  background, and so the status line and the `<` and `>` marks. A
  `ConsoleScreen`, and with it a `LoggerScreen`, lost its text in the same
  way on such a console background, and now draws it in black or white as
  well. Every combination that showed before, and every color panel,
  draws as before. Subclasses get the rule as the protected
  `ContentScreen::_visibleTextColor()`.
  Bench check owed.
- **Docs:** the pages on the display providers describe them as they are.
  `docs/Troubleshooting.md`, `docs/DisplayProvider.md`,
  `docs/DisplayRenderTarget.md` and the README of `SupportReport` implied
  that only a color TFT misses a panel that is not there; an SSD1306 or
  SH1106 on SPI misses it too, and only those two on I2C notice it.
  `ComprehensiveM1Shield` prints its hint about this for every provider, in
  words that hold for each. The provider rule in
  `.github/copilot-instructions.md` and `docs/DisplayProvider.md` names
  `DisplayProviderTFTCore` with a destructor of its own for a color panel
  and `_started()` for a monochrome one, where it named
  `DisplayProviderTFT` and `_reset()` for all. `CONTRIBUTING.md`,
  `src/Screen.h` and the comments of the gated sources say that `Screen.h`
  stays without `Adafruit_GFX.h`, because `utils.cpp`, which every sketch
  compiles, includes it. `docs/M1Shield.md` lists every header that
  `M1Shield.h` includes and says that it brings the GFX library into a
  build, and `Code-Structure.md` names `src/NullGFX.cpp`.
- **Docs:** the controls of the dialogs and the screens are given as the code
  reads them. Four example README files listed only LEFT, and RIGHT or SELECT,
  as the answers of a confirmation; they add MENU for the left label and the
  joystick press for the right one, and the index of the UI examples and the
  ContentScreen examples add the stick pushed to either side once the joystick
  is active, which no alert takes. `docs/MenuScreen.md`,
  `docs/ButtonScreen.md` and `docs/ConsoleScreen.md` say that the joystick
  press reaches `actionTaken()` only after `M1Shield.activateJoystick()`.
  `docs/Migration.md` said that 1.4.0 took LEFT and RIGHT from a `MenuScreen`
  and UP and DOWN from a `ButtonScreen`. The 1.4.0 entry below says so as
  well, but 1.4.0 as merged has them back beside SELECT, so a 1.3.2 sketch
  keeps its keys. `docs/M1Shield.md` named `LoggerScreen` as a logger for
  `setLogger()`, where only its `asLogger()` adapter is one, and asked for
  `M1Shield.loop()` in every sketch, which only a sketch with a screen, or one
  that shows TEST* on the activity LED, needs. `docs/ContentScreen.md` says
  that a dialog that cannot be shown is logged as an error, and that
  `alertF()` shows nothing without memory for its text. The bench check of a
  direction held through a dialog adds the `activateJoystick()` call that its
  sketch lacks.
- **Docs:** pages on the screens and the render targets describe the code as
  it is. `docs/MenuScreen.md` said that a `String()` item is an empty row that
  cannot be selected; on the board it has a buffer and is a row without a
  label that the selection stops on, and only a `String` without text, made
  from `nullptr` or out of memory, is skipped. The page also said that a
  disabled row on a 1-bit panel looks like any other, where it carries `-` in
  its selector column. `docs/Screen.md` and two README files gave the small
  display no footer without the exception of a `ButtonScreen`, which keeps its
  bar, and Screen.md called the ST7735 128x160 where it is 160x128.
  `docs/RenderTarget.md` and the RenderTargets README name all seven accessors
  that answer for the target being drawn, `isMonochrome()` among them, and the
  custom target of RenderTarget.md lights a pixel by
  `rgb565IsMonoForeground()`, the rule of the library's 1-bit panels, where it
  lit every color but black and so could light the background behind text the
  screens chose for it. `docs/M1Shield.md`, `docs/RenderManager.md` and the
  comment of `renderAll()` forbid what is taken outside the callable, a GFX
  reference, a size or a color, and no longer every capture by reference: a
  local that collects a result over the targets is safe. The `M1Shield` object
  is 61 bytes, 32 of them the input state, not 64 and 29, and the page index
  of a `TextFileViewer` 145 bytes, not 144, as the compiler counts them;
  `extras/sizes/README.md` names the pages that quote such sizes.
- **Docs:** comments in the headers of the screens and the shield say what the
  code does. `M1Shield.h` warned that CR1 and CR2 may be joined on some
  systems: they are the two contacts of the motor relay of every Model I and
  are joined whenever it closes. Its comment of `addDisplay()` adds the
  refusals of a pin given for two lines, of a target that is registered
  already and of a ninth target. `ContentScreen.h` names all that the
  destructor frees, and `DisplayRenderTarget.h` says that the class wraps a
  panel added with `addDisplay()` as well. `Code-Structure.md` names every
  user of the input kernel, `wasJoystickMoved()`, `dropHeldInput()` and a
  change of screen among them, and says that `DisplayProvider::create()` takes
  the pins of an I2C panel as well, which ignores cs and dc. The headers of
  two host tests no longer say that the rest of the library cannot run on the
  host.
- **Docs:** `SimpleFileBrowser` said on Serial that MENU does nothing in its
  browser; it names `[M] Up`, which goes to the folder above, as the footer
  does. The index of the FileBrowser examples, the index of the UI examples
  and `docs/FileBrowser.md` say that SELECT reads the card again after every
  message but a refused root and a folder path that could not be copied:
  "Out of memory" for a listing, and "Invalid root folder" for a confined
  root with a dot in its name that the card does not have, are read again
  too. The comments of `fileBrowserHints()` in `utils.cpp`,
  `viewerStatusSize()` and `normalizePath()` in `utils.h`, and of
  `FlashBuffer::c_str()` in `Code-Structure.md` say what the code does:
  `viewerStatusSize()` counts a character for each whole 6-pixel column, and
  `normalizePath()` also refuses a null argument and a buffer of less than 2
  bytes. The bench entry "What the file screens log of a card that fails"
  expects the lines the file screens log today, without `SD card status`.
- **Docs:** the pages on the card, the loggers and the viewers say what the
  code does. `docs/SDCard.md` says that the auto-paging check of
  `TextFileViewer` opens the file with `SD.open()` and goes through
  `SDCard.open()` only when it does not open, and with `docs/Compatibility.md`
  that `Model1.cpp`, `Video.cpp` and `M1Shield.cpp` gate only their SD
  functions, where both said every such file starts with the test.
  `docs/ILogger.md` cuts the `F()` forms at 254 characters on a logger that
  does not override `_format()`, and its `CountingLogger` example calls
  `_format()` in its level methods in place of a formatter of its own. The
  `SDCardLogger` example quotes its stop lines in full, `SimpleTextFileViewer`
  says that the progress bar moves only for a file of more than 16384 bytes,
  and `docs/TextFileViewer.md` that a byte from `0x80` up shows as a symbol
  of the font. The page and both text viewer examples call
  `setAutoPagingEnabled()`; `setAutoPaging()` stays. The comments of
  `TextFileViewer::setTextSize()` and `isFileLoaded()`,
  `FileBrowser::addTextExtension()`, `setTextExtensions()` and
  `navigateToDirectory()`, and `CompositeLogger::removeLogger()` say what
  they do and return, and `docs/README.md` no longer credits `FileBrowser`
  with detecting file types: it picks the viewer by the extension.
- **Docs:** stale claims swept after the release's changes, so that no page
  repeats what one of them made untrue. `docs/PinMapping.md` names the warning
  of `activateTestSignal()` about TEST* or WAIT* read low beside the one about
  pin 17, `docs/Video.md` says which line ending is refused without an error,
  and `docs/ConsoleScreen.md` that a text background of the text's own color
  is not drawn, on any panel. `docs/ContentScreen.md` says that the `String`
  forms of the dialogs copy nothing themselves and that `[S] Retry` reads the
  file again in a viewer, `docs/Troubleshooting.md` that `was...Pressed()` and
  `is...Pressed()` read the buttons without `M1Shield.loop()`, and
  `Code-Structure.md` that `Display_SSD1306` on I2C fails without a panel.
  `docs/README.md` and the project standard name `FormatLogger`, and the
  standard lists all that `test_version` compares. The README of
  `ComprehensiveLoggerScreen` names `replayLogBuffer()` and a buffer that
  found no memory, that of the ContentScreen examples the bar of a
  `ButtonScreen` as the place of the dialogs, and the timestamped sample of
  `docs/SerialLogger.md` no longer puts a refused read in the second of a
  warning that TEST* is active. The README files of both text viewer examples
  list `[^v] Retry` in their controls, and the `ROMDumper` bench check expects
  six files, `VIDEO.BIN` among them. `docs/SDCard.md`, `docs/ROM.md` and the
  notes of the native tests write `Video::captureToSD()` and the other methods
  of a class with `::`, where they called them on the class name, and
  `CONTRIBUTING.md` writes `Model1.dumpMemoryToSD()` on the object. The
  comments of `Keyboard::update()`, of the line ending in `Video.cpp` and of
  `UI_HINT_RETRY` say what the code does as well.

### Added

- **Keyboard:** `Keyboard::readState(state)` reads all eight rows of the
  matrix into an array of `KeyboardChangeIterator::ROWS` bytes in one call,
  and leaves the state that `changes()` compares with alone. It checks the
  bus once: a refusal is one error in the log, `false`, and the array as it
  was. Eight `readRow()` calls logged eight errors and returned rows of
  zeros, which read as a keyboard with no key down. Two states read with it
  can be compared with a `KeyboardChangeIterator` of the sketch's own.
- **Model1:** `Model1.readMemory(address, buffer, length)` reads a block
  into a buffer the sketch owns, an array on the stack or a global one, as
  the block writes take one. The block read allocated every time: a sketch
  had to test for `nullptr`, `free()` the buffer and live with a fragmented
  heap, or call the single-byte read in a loop, which checks the bus, and
  logs a refusal, for every byte. The new form checks the bus once and
  returns `false` when refused. A null buffer is an error, `Model1:
  readMemory(): buffer is null`, and a length of 0 a warning that returns
  `true`, as for the other block calls.
- **Video:** `video.read(x, y, buffer, length, raw)` reads the screen into a
  buffer the sketch owns and returns the number of cells read, without a
  terminator. It reads as `read(x, y, length, raw)` does, with the same cut
  at the end of the viewport and the same warnings, and returns 0 when
  refused or when there is nothing to read.
- **ROM:** `rom.printROMContents(rom, printer)` hands a ROM to a function of
  the sketch, of the type `ContentPrinter` that `ROM.h` declared without a
  method that took one. The ROM is read in blocks of up to 64 bytes on the
  stack, and the function gets each block in order with its length and its
  offset in the ROM: a sketch can sum, compare or send on a ROM without a
  4 KB buffer and without a bus check per byte. The bus is checked once; the
  call returns `false` when refused, and logs an error for a null function,
  `ROM: printROMContents(): printer is null`.
- **Model1:** `Model1.begin()` warns of a started `Serial1`, `Serial2` or
  `Serial3`, whose pins carry IN* and RD*, MUX and DETECT_5V, and OUT* and
  WR*: a transmitter that is on drives its pin against the Model I, and a
  receiver that is on keeps the library from driving its own, without a
  word in the log. With a logger set, one warning names each port that is
  started, such as `Model1: begin(): Serial1 is started, and its pins 18 and
  19 carry IN* and RD*; call Serial1.end()`; `setLogger()` after `begin()`
  reads the ports as well. Nothing is refused and no pin changes. A sketch
  without a logger does not read the ports and stays the same size. Bench
  check owed.
- **Version:** `M1_VERSION_STRING` in `M1Version.h` is the version as a
  string literal, made from the three numbers by the compiler:
  `Serial.println(F(M1_VERSION_STRING))` prints it in one call and without
  a buffer. `M1Shield.begin()` takes the version of its start-up line from
  it, with the same text as before, and `Model1.getVersion()` copies it into
  the 12 bytes it allocates, as before, instead of formatting the three
  numbers. A sketch without a logger that calls `getVersion()` no longer
  links the formatter of `snprintf_P()`: 1,512 bytes less in a sketch that
  only prints the version.
- **Loggers:** `SDCardLogger` takes its file name in flash as well,
  `SDCardLogger dumpLog(F("dump.log"));`, and copies it out of flash without
  the heap, with the rules of the C-string form: up to 31 characters, and no
  file for a null pointer. A name given as a literal stays in SRAM for the
  whole run beside the copy in the object; an `F()` name compiled only
  through a `String` made on the heap. `F()` cannot stand outside a
  function, so a global logger casts an array in `PROGMEM`, as
  `docs/SDCardLogger.md` shows. `SDCardLogger(nullptr)` compiles as before.
- **Loggers:** `SDCardLogger::getFilename()` returns the path the logger
  keeps, empty when the name given was missing or too long, and
  `getFailure()` tells why the logger stopped: `SD_LOGGER_NO_NAME`,
  `SD_LOGGER_NO_CARD`, `SD_LOGGER_NO_OPEN` or `SD_LOGGER_NO_WRITE`, and
  `SD_LOGGER_OK` while it writes. Only `isFailed()` could be asked, and the
  reason went to `Serial` alone, so a sketch without `Serial` could not tell
  an empty slot from a file that does not open. `isFailed()` answers as
  before, and the logger takes no more SRAM.
- **LoggerScreen:** `replayLogBuffer()` clears the page of an open logger
  screen and draws the newest buffered lines that fit it again, as `open()`
  does, with the timestamp, color and text size settings as they are now.
  The buffer was replayed only by `open()`, which runs once per screen, so
  `refresh()`, which `docs/RenderManager.md` names after enabling a target,
  left an open logger screen empty while its buffer held the lines, and
  `setTimestampEnabled()` never reached lines already shown. It does nothing
  on a screen that is not open or with an empty buffer.
- **LoggerScreen:** `attachLogger(adapter)` hands the adapter of a logger
  screen that is gone to a new one, which then gets every line logged
  through that pointer; `asLogger()` returns it from then on, and the
  adapter keeps its mute and minimum level. `M1Shield` deletes a screen
  when another takes over, so a sketch that built its logger screen again
  had to call `asLogger()` on each, register the new adapter again and
  leave the old one on the heap. One detached adapter waits for this at a
  time; `attachLogger()` refuses any other logger. `asLogger()` is
  unchanged. A sketch that links `LoggerScreen` takes about 20 bytes of
  flash and 2 of SRAM more.
- **Build:** `src/port_config.h` warns when the library is built for a clock
  other than 16 MHz, as a core such as MegaCore allows: every bus cycle, its
  waits and the refresh timer are counted for the 16 MHz of the Mega, and
  such a build went on without a word. It stays a warning, so the build
  still goes on. `docs/Compatibility.md` states the two floors: the 16 MHz
  clock, and avr-gcc 5 or later, which Arduino AVR Boards ships from 1.6.22
  on, for the `__has_include` tests of the `.cpp` files.
- **Loggers:** `ILogger::accepts(logger, level)` tells whether a line of a
  level would be logged: the pointer is set, the logger is not muted and the
  level is not below its minimum level. `isSet()` tests the pointer alone,
  so an argument that reads the card or takes time, put behind it, was
  still worked out for a muted logger or one above that level, and the test
  that also asks those was protected. It asks that logger alone, so the
  loggers in a `CompositeLogger` may still drop the line, and like
  `isSet()` it lets a sketch without a logger lose what stands behind it.
  `CompositeLogger::hasLogger()` takes a `const ILogger *` and a
  `const ILogger &`, so a logger held as const can be asked about without a
  cast; every call that compiled before compiles as it did.
- **ContentScreen:** the protected `_drawContentMessage()` takes a text in
  flash, `_drawContentMessage(F("..."))` or a text of `UITexts.h`, and draws
  it from where it lies; `_drawContentMessage(nullptr)` still compiles beside
  it. The menu, the file browser and both viewers no longer copy their notes
  onto the stack first. `UITexts.h` has `UI_TEXT_NO_ITEMS`, the "No items" of
  an empty menu, before `UI_TEXT_SHOWN_OF`, which stays last and is one
  higher.
- **MenuScreen:** the protected `_setMenuItems()` takes an array of `F()`
  texts, as `setMenuItemsF()` does, and copies them straight from flash: a
  subclass whose items are in flash sets them on an open menu with an item
  selected and draws the menu once. `_setMenuItems(nullptr, ...)` still
  compiles beside it.
- **FileBrowser:** the constructor, `addTextExtension()` and
  `navigateToDirectory()` have forms for a C string and for a text in
  flash, as the other classes that take text do: the constructor overloads
  by type, and `addTextExtensionF()` and `navigateToDirectoryF()` take
  `F()` texts. The browser still copies what it is given into `String`
  objects. `FileBrowser(nullptr)` compiles and starts at the top of the
  card, and a path without text, `nullptr` or a `String` that found no
  memory, makes `navigateToDirectory()` return `false`.
- **Files:** the viewers report what they show: `getFilename()` of
  `TextFileViewer` and `BinaryFileViewer` returns the path they were given,
  an empty text where its copy found no memory, and `TextFileViewer` has
  `getTotalLines()` and `getFileSize()`, the lines and the bytes of the file
  at its last count, as `BinaryFileViewer` has `getFileSize()`. A sketch
  that follows a log can show them beside the pages.
- **ContentScreen:** `restoreFooterHints()` hands the footer back to the
  hints of the screen once the sketch set or cleared its labels, which kept
  the footer for good: a menu, a `FileBrowser`, a viewer or a console that
  shows labels during a mode shows `[S] Open` or `[M] Back` again after it.
  On a `ButtonScreen`, which has no hints, it empties the bar, as
  `clearButtonItems()` does.
- **Examples:** `SupportReport` prints the two input lines that
  `docs/Troubleshooting.md` asks for: `Joystick: X <n>, Y <n>`, the readings
  of `getJoystickX()` and `getJoystickY()`, and `Buttons down:`, the buttons
  held at that moment, or `none`. Its README and Troubleshooting's "Asking
  for Help" name `SimpleROM` for the ROM level the bug report form asks for,
  which the report cannot read as it never takes the bus.
- **Examples:** the Model1 examples show bus features that no example
  compiled before, so CI builds them and a user can run them.
  `ComprehensiveVideo` draws the 64 graphics characters with `clsRaw()` and
  `writeRaw()` and reads them back with both forms of `read()`.
  `ComprehensiveKeyboard` prints the key matrix from `readState()`,
  `readRow()` and `isShiftPressed()` in its diagnostics.
  `ComprehensiveCassette` polls the cassette input with `readRaw(level)`
  while the remote is on and prints `isRemoteActive()`.
  `ComprehensiveModel1` prints `getStateData()` and `getStateConfigData()`
  and the TEST* and WAIT* pins as `Model1LowLevel` reads them.
  `ComprehensiveRAM` keeps the copy for its quick test in an array that
  `readMemory(address, buffer, length)` fills, `ComprehensiveROM` sums ROM
  A through `printROMContents(rom, printer)`, and `ROMDumper` writes the
  video memory to `VIDEO.BIN` with `Model1.dumpMemoryToSDF()`. Bench check
  owed.
- **FileBrowser:** a browser names the paths it refuses, and logs what it
  loses for want of memory. Its constructor logs an error that names a root
  it refuses, such as `FileBrowser(): '/A/../B' cannot be a root folder;
  nothing is listed`, and a warning that names a path too long for an
  unrestricted browser, which starts at `/`; both go to the logger of
  `M1Shield`. A folder that `navigateToDirectory()` or an entry does not
  enter, outside the root, not on the card or too long, writes a debug line
  with its path, `_navigateToDirectory(): '/NOPE' is not entered`, in front
  of the notification. An error line says when there was no memory for the
  viewer of a file, for the way back from it, or for the built-in text
  extensions; it is skipped and counted while less than 800 bytes are free
  between the heap and the stack, as every line about a failed allocation
  is.
- **Screens:** two outcomes that left nothing in the log now log a line. A
  `ConsoleScreen` whose auto-forward runs out without a back screen warns
  `ConsoleScreen[...]: actionTaken(): the auto-forward leads nowhere; no
  back screen is set`, once. A screen asked for with `M1Shield.setScreen()`
  that a later request overtakes before it opened is named in an info line,
  `M1Shield: setScreen(): screen 'A' is deleted unopened; 'B' was asked for
  after it`, a common cause of a screen that never appears.
- **Loggers:** `FormatLogger`, declared in `ILogger.h`, is an abstract
  `ILogger` whose `info()`, `warn()`, `err()` and `debug()` format a line
  with the formatter of `ILogger` and hand it to `_logFormatted()`, which
  it declares pure again. `SerialLogger`, `SDCardLogger` and
  `CompositeLogger` are built on it, so a sketch links one copy of these
  four methods where it linked one for each logger class: the
  `SDCardLogger` example, which makes all three, takes 432 bytes less
  flash and the `CompositeLogger` example 216, with SRAM unchanged. A
  logger of a sketch can be built on it as well and then implements
  `_logFormatted()` and the two `write()` methods alone; `docs/ILogger.md`
  shows how.
- **Utils:** `copyDirection(source, destination, length)` in `utils.h` says
  which way a copy of a range has to run so that it reads every byte before
  it overwrites it: `CopyDirection::COPY_FORWARD`, `COPY_BACKWARD`, or
  `COPY_REFUSED` for ranges of more than half the address space that
  overlap at both ends. `Model1.copyMemory()` copies in the direction it
  gives, and the native tests check that same decision.
- **Project:** a hardware report form collects what ran, or did not, on which
  panel, shield and Model I, the checksums of a ROM set that `SimpleROM`
  does not name, which the warning of `identifyROM()` asks for in a hardware
  report on GitHub, and the readings of the checks of `extras/bench/README.md`
  from testers who cannot open a pull request. `docs/Compatibility.md`
  records what such reports say beside the bench tests of the owner, and
  `docs/Troubleshooting.md` and the bench page point to the form. The
  placeholder of its library version is one of the places `test_version`
  compares with `library.properties`.
- **Utils:** `freeStringList(list, count)` frees a list of texts that an
  owner keeps: each text, a block from `malloc()` or null, and then the
  list. `MenuScreen` frees its items and `ContentScreen` its button labels
  with it, so a sketch with a menu holds the loop once, about 40 bytes of
  flash less.
- **Viewers:** SELECT reads the file again in a `BinaryFileViewer` that
  shows an error in place of the dump, or the note that its file is empty,
  as `refreshFile()` does, and the footer names it `[S] Retry`, as the file
  browser names its own. SELECT did nothing there, and no button read an
  empty file again. A subclass that handles SELECT first, as the
  `HexDumpViewer` of the example does, keeps its own meaning. A
  `TextFileViewer` whose file has no page, because it could not be counted
  or is empty, names UP and DOWN `[^v] Retry` in place of `[^v] Page`, as
  they count the file again there; SELECT stays the switch of auto-paging.
  The new hint is `UI_HINT_REREAD`, right behind `UI_HINT_PAGE` in
  `UIHints.h`, so the hints behind it count one higher.
  `binaryViewerHints()` and `textViewerHints()` take a third and a fourth
  argument for them, which default to `false`. A sketch with a
  `BinaryFileViewer` takes about 120 bytes more flash.
- **Viewers:** `BinaryFileViewer` has `setTextSize()` and `getTextSize()`,
  as `TextFileViewer` has. The dump was fixed at size 1, glyphs of about
  1.2 mm on the 3.5-inch panels. At another size the page is laid out for
  the larger character: on 480 x 320 at size 2, rows of 8 bytes with a
  4-digit address and 14 rows on a page. The status line keeps size 1. A
  size of 0 is taken as 1 and one above 31 as 31; an open viewer reads the
  file again for the new layout. At size 1 the viewer draws as before. The
  object is one byte larger, 74 bytes, and a sketch with the viewer takes
  about 180 to 270 bytes more flash: the cell is no longer a constant the
  compiler folds into the layout and the drawing.
- **FileBrowser:** an empty top folder offers to read the card again. At
  the top of the card, or at the root of a confined browser, a folder with
  nothing in it shows "Folder is empty" and no entry for a folder above, so
  no button did anything there, and a card filled meanwhile was not listed
  before a reset. SELECT and the press of the stick now read the card again
  in that folder, as they do after a card error, and the footer shows
  `[S] Retry`, with `[M] Back` where a back screen is set. A folder with a
  `..` entry is as before. Bench check owed.
- **FileBrowser:** a folder whose files the filter left out says "No
  matching files". Where the `_isValidFile()` of a subclass left out every
  file of a folder that has no folder, the browser showed "Folder is
  empty", which sent the user looking for a fault of the card. A folder
  without entries still says "Folder is empty". `UITexts.h` has the text
  as `UI_TEXT_NO_MATCH`, before `UI_TEXT_SHOWN_OF`, which stays last. A
  sketch with a browser takes about 90 bytes of flash more; a `FileBrowser`
  stays 96 bytes, as the flag shares a byte with another.
- **FileBrowser:** a card in the slot that cannot be used says why. Every
  mount that failed showed "No SD card", so an exFAT or an unformatted card,
  the most common mistake, read as an empty slot. Where nothing is mounted,
  when the browser opens and when SELECT or `reloadDirectory()` reads the card
  again, the browser now asks the card with `SDCard.getStatus()`: "No SD card"
  for an empty slot, "SD card not working" for a card that gives up in its
  initialisation, and "Card not FAT16/32" for one without a FAT16 or FAT32
  volume. A good card put in after an exFAT or a blank one is listed then as
  well, where it read as "No SD card" until a reset or a call of
  `getStatus()`. An empty slot still costs its two seconds once; a card in the
  slot is initialised once more than before. The debug line `actionTaken():
  the card: ...` is gone: it asked the card a second time, two more seconds
  for an empty slot, for what the message now names. `UITexts.h` has the texts
  as `UI_TEXT_CARD_ERROR` and `UI_TEXT_NO_FAT`, before `UI_TEXT_SHOWN_OF`. The
  viewers say "No SD card" as before. Bench check owed.

### Changed

- **Model1:** `Model1.activateWaitSignal()` and
  `activateInterruptRequestSignal()` return `bool`, as `activateTestSignal()`
  does; they returned nothing. Each returns `true` when this board asserts
  the line, also when it already did, and `false` when it was refused
  because `begin()` has not run. A sketch could not tell the refusal apart:
  `hasActiveWaitSignal()` and `hasActiveInterruptRequestSignal()` read the
  line, which another device may hold low. A sketch that ignores the result
  compiles and runs as before, and `triggerInterrupt()` is unchanged.
- **FileBrowser:** the viewer of a file that a browser opens logs to the
  logger of the browser, set with `setLogger()`. It logged to the logger of
  `M1Shield`, or nowhere when `M1Shield` had none. What the constructor of
  the viewer logs still goes to the logger of `M1Shield`.
- **Return values:** four more methods that can refuse return `bool`, as
  their siblings do since 2.2.0: `TextFileViewer::resetHorizontalScroll()`
  and `FileBrowser::addTextExtension()`, `setTextExtensions()` and
  `resetTextExtensions()` returned nothing. Each returns `true` when it did
  its work and `false` when it did not: a page that cannot be read, an
  extension that is not added, fewer extensions stored than given or a null
  array, no memory for the built-in list. `addTextExtension()` returns `true`
  for an extension the list has already. A sketch that ignores the result
  compiles and behaves as before; the log lines are unchanged.
- **Model1:** three log lines say more. The warning of `begin()` about
  lines held low names them after the cause, `Model1: begin(): read low on
  the pull-up: TEST* WAIT*; held low by another device, or the Model I is
  off`, where two or three names were followed by "holds it low". When
  `triggerInterrupt()` times out while this board holds WAIT*, its error
  ends in `; WAIT* is active and holds the CPU`: a CPU in a wait state
  never acknowledges. `identifyROM()` warns `ROM A reads the same byte at
  every address` with the checksum of ROM A, and asks whether the Model I
  is on and the shield seated, where it named four checksums as for an
  unknown ROM set; the warning for an unknown set asks for its checksums in
  a hardware report on GitHub. Bench check owed.
- **SD card:** the log lines of `M1Shield` about the card name it as
  `Model1`, `Video` and `SDCardLogger` do: `M1Shield.isSDCardInserted()`
  logs `cannot mount the SD card` and `the SD card is mounted`, where it
  logged `cannot mount a card` and `a card is mounted`. Code that compares
  log text has to follow.
- **Log lines:** the line that counts the lines about a failed allocation
  that were skipped for want of memory starts with a class and a function,
  as every other line of the library does:
  `utils: canLogAllocFailure(): lines about a failed allocation skipped for
  want of memory: 2`, where it read `Lines about a failed allocation skipped
  for want of memory: 2`. `utils` stands for the helper functions, which no
  class has. Code that compares log text has to follow.
- **SD card:** the error line about a file that cannot be opened for
  writing names the two usual causes, which the SD library does not tell
  apart: `Model1: dumpMemoryToSD(): cannot open DUMP.BIN for writing (8.3
  names only, in a folder that exists)`, where it ended in `for writing`.
  `Video::captureToSD()` and `SDCardLogger` end theirs the same way,
  `SDCardLogger` also in the line about a card that was pulled while it
  wrote. The ending is one text in flash, `SDCardClass::FOR_WRITING_HINT`,
  which a sketch can log as well. Code that compares log text has to follow.
- **Screens:** six lines about a failed allocation say what follows from it
  in words that fit any count. `setButtonItems()`, `setMenuItems()` and
  `LoggerScreen::setLogBufferSize()` said `1 labels`, `1 items` and
  `1 entries`; they say `cannot allocate 1 of the labels`, `cannot allocate
  1 of the items` and `cannot allocate a buffer of size 1`. The lines of
  `asLogger()` and of the protected `_truncateText()` end with `it returns
  nullptr`, which the caller has to test for. That of `_setErrorState()`
  no longer spells out `Out of memory`: the warning that follows it names
  the text shown.
- **M1Shield:** `display()` outside `renderAll()` names the target whose
  push failed, `M1Shield: display(): cannot update render target 'ST7789
  320x240'`, where it said `cannot update a render target`; every enabled
  target is still pushed. Without a render target it logs the error of a
  missing display once in the life of the sketch, the line `getGFX()` and
  `getDisplayProvider()` log once, where it logged an error at every call:
  a sketch that draws through `getGFX()` and calls `display()` after each
  frame no longer fills its log when the panel did not come up. What
  `display()` returns is unchanged.
- **LoggerScreen:** the adapter of `asLogger()` formats a line only when its
  screen shows or keeps it, through the one formatter of `ILogger`, a line
  from `F()` as one from RAM. An `F()` line, as every line of the library
  is, was formatted into 255 bytes of stack and then dropped while the
  screen was closed without a buffer, and once the screen was gone and the
  adapter detached. The lines that are drawn and kept are unchanged.
- **FileBrowser:** the notification of a listing cut short, such as
  "Showing 254 of 300", is written without `snprintf_P()`, so a sketch with
  a `FileBrowser` and no logger no longer links the formatter: 1,362 bytes
  less flash in `ComprehensiveFileBrowser`. A sketch with a logger keeps the
  formatter for its log lines: `SimpleFileBrowser` is 2 bytes smaller. The
  notification reads as before.
- **Project:** `CONTRIBUTING.md` names `perf` and `build` among the commit
  types, as the commits of 2.3.0 use them. `.github/copilot-instructions.md`
  states the shape of a docs page and of an example README that
  `doc-check.py` and `readme-check.py` enforce, where it asked only for two
  sections of a README, and that a new helper that writes text takes its
  inputs first and the buffer and its size last, the size as `uint8_t` for a
  buffer of up to 255 bytes and as `size_t` above. The helpers of `utils.h`
  keep their signatures.
- **Project:** `SECURITY.md` counts a defect that corrupts the file system of
  an SD card, or removes or overwrites a file the sketch did not name, among
  those to report privately: the dumps, the captures and `SDCardLogger`
  write and replace files. A new section says that a report is answered
  within 14 days, as a best effort, and that a confirmed defect that can
  damage a Model I or the shield is warned of in `README.md` and
  `docs/Troubleshooting.md` before its fix is released. The e-mail address
  stays the way to report.
- **Project:** the workflow and `CONTRIBUTING.md` say why the check of the
  library's own warnings stays at `--warnings default`, and name the warning
  that `src/` gives at `more`: `-Wdelete-non-virtual-dtor` at the delete of
  the display driver in `DisplayProviderBase.h`, for each Adafruit driver
  without a virtual destructor. A comment there says why that delete is
  sound: the provider made the driver with its exact type. The warning is
  not suppressed.

## 2.3.0 - 6 December 2026 - Smaller Builds

Most of what the library cost a sketch came from how the Arduino build
links it, not from its own code: every sketch compiled the SD library and
the Adafruit GFX Library, with Wire, and linked their global objects and
interrupt handlers, and every log line of the library stayed in a sketch
without a logger. 2.3.0 compiles the SD code, the display code and the log
lines only into a sketch that uses them, links the library from an
archive and keeps one copy of the `renderAll()` loop.

The 41 example sketches take 1,203,134 bytes of flash and 32,485 of SRAM
together, where they took 1,452,646 and 53,975: 17% and 40% less.
SimpleModel1 takes 5,876 and 218, where it took 16,058 and 1,001; a UI
sketch without the card takes 3.5 to 8.3 KB of flash and about 610 bytes
of SRAM less. Three sketches that bring the SD library in and keep a
logger, ROMDumper, SDCardLogger and SupportReport, take about 350 bytes of
flash more: the price of the tests that let the other sketches drop their
log lines. extras/sizes/README.md has the figures per sketch.

A sketch that calls an SD method of `Model1`, `ROM`, `Video` or
`M1Shield` includes `SDCard.h` from now on (under Breaking). The two
checks this release owes a board are in extras/bench/README.md.

### Breaking

- **SD card:** the library compiles its SD code only into a sketch that
  brings the SD library in, by including `SDCard.h`, `SD.h` or one of
  `SDCardLogger.h`, `FileBrowser.h`, `TextFileViewer.h` and
  `BinaryFileViewer.h`. Every other sketch leaves out the SD library, with
  its global object and 512-byte block buffer: about 3.6 KB of flash and
  609 bytes of SRAM. A sketch that calls `Model1.dumpMemoryToSD()`, a ROM
  dump, `Video.captureToSD()`, `M1Shield.isSDCardInserted()` or
  `M1Shield.getSDCardStatus()` without such an include no longer links:
  the error names `sketch_needs_include_SDCard_h_for_the_SD_card()`. Add
  `#include <SDCard.h>` to the sketch, as ROMDumper now does
  ([SDCard](docs/SDCard.md#the-sd-library-in-a-build),
  [Migration](docs/Migration.md#230)). `M1Shield.getSDCardSelectPin()` and
  the deselect of pin 49 in `M1Shield.begin()` work in every sketch.

### Added

- **Loggers:** `ILogger::isSet(logger)`, whether a logger pointer is set.
  Testing a pointer with it in place of `if (logger)` lets the sketch's own
  log lines leave a build that has no logger, too.

### Changed

- **Build:** the library is linked from an archive (`dot_a_linkage=true` in
  `library.properties`). A sketch now links only the objects of the library
  it uses: `SerialLogger`, for one, no longer brings `Serial` along into a
  sketch that has no `SerialLogger`, and the `M1Shield` object stays out of
  a sketch that never names it.
- **Loggers:** `ILogger::_format()` is virtual. The `F()` forms reach the
  formatter through the logger object, so a sketch that makes no logger no
  longer links `vsnprintf()` and `vsnprintf_P()`, about 1.5 KB of flash; a
  sketch with a logger takes 44 bytes of flash and 2 of SRAM more. A logger
  of your own can override `_format()`. One that already declared a
  `_format(Level, const char *, va_list, bool)` of its own, which hid the one
  of `ILogger`, now overrides it and also receives the lines of the `F()`
  forms, with their format in flash
  ([ILogger](docs/ILogger.md#implementing-a-logger)).
- **Loggers:** a sketch that makes no logger object loses every log line of
  the library, with its text, at compile time: 2.9 KB of flash in
  SimpleModel1, 1.8 KB in SimpleScreen. `ILogger` notes in a new protected
  constructor that a logger was made, and the classes of the library test
  their logger pointer with the new `ILogger::isSet()`, which without a
  logger object is `false` for the compiler. A sketch with a logger, set or
  not, logs as before and takes 0.2 to 0.4 KB of flash more for the extra
  test.
- **M1Shield:** `renderAll()` keeps its loop in one function of
  `M1Shield.cpp`, which every caller reaches with its callable, where the
  template copied the loop into each of the ten callers in the library:
  0.5 KB of flash less in SimpleContent. What it does is unchanged,
  nested passes included.
- **Build:** the library compiles its display code, `M1Shield`, the
  screens, the render targets and the stand-in display, only into a sketch
  that brings the Adafruit GFX Library in, by including `M1Shield.h`, a
  screen header or a display provider. A sketch that uses only `Model1` and
  the classes of the Model I no longer compiles GFX, BusIO, Wire and SPI,
  and leaves out the interrupt handler and the buffers of Wire: 1.6 KB of
  flash and 113 bytes of SRAM. `ContentScreen.h` includes `Adafruit_GFX.h`,
  so that every screen header brings the library in
  ([Compatibility](docs/Compatibility.md#dependencies)).

## 2.2.1 - 2 December 2026 - Workbench Benches for the Examples

Every example sketch can now be run without the hardware, in Arduino
Workbench 0.3.0, a simulator of the Mega 2560, the M1Shield and the Model I.
The library's code is that of 2.2.0; only the version number moved, so the
sizes in extras/sizes/README.md still hold (the version string has the same
length).

### Added

- **Examples:** a bench beside every one of the 41 sketches,
  `<Sketch>.wbench`. Each has the Mega with the M1Shield, the ST7789 320x240
  on J4, the joystick on J6 and an SD card module on J3; the Model1 sketches,
  SerialLogger and SupportReport also have a 16K Model I, revision E, on the
  ribbon and cassette cables. The bench builds the sketch beside it against
  this library, not against an installed copy. The Model1 sketches but
  ROMDumper never start the shield, so on their benches the display stays
  dark.
- **Examples:** two SD cards in `extras/workbench/cards/`: `files/`, which
  the viewer and browser sketches open and no sketch writes to, and
  `written/`, which SDCardLogger and ROMDumper write to and of which git
  keeps only its `README.TXT`. `extras/workbench/README.md` says what the
  benches hold, how to open one, what the cards are for and what the
  Workbench leaves behind; the examples index points to it.

### Changed

- **Tools:** `readme-check.py` and `panels-check.py` no longer look into
  hidden folders. The Workbench window builds a sketch in `.build/` beside
  its bench, and the copies of the sketch and its README in there were
  checked as if they were examples. Git ignores `.build/`.

## 2.2.0 - 29 November 2026 - Third Sweep: Bus Safety, Card Recovery, Consistency

A third whole-codebase review, after the ones that produced 2.0.0 and 2.1.0.
Neither of those was tagged or published: a sketch that moves here from a
published version meets the changes of all three entries. A sketch written
for the tag 1.3.2 also meets the 1.4.0 entry, which moved pins of the bus
and of the shield: see docs/Compatibility.md, Checking a Board, before the
board is used. docs/Migration.md goes through all of it, from the compiler
messages on.

One break that 2.1.0 announced is lifted: a sketch's own `freeMemory()`
links again (under Changed). A bullet that ends with "Bench check owed."
describes a change only a Model I on the bench can confirm;
extras/bench/README.md lists each one with its set-up and the reading to
expect.

The 39 example sketches that 2.1.0 had take 1,384,452 bytes of flash and
51,366 of SRAM together, where they took 1,301,740 and 52,874; the two new
ones, SupportReport and ROMDumper, add 68,194 and 2,609.
ComprehensiveFileBrowser, the largest, takes 72,424 and 1,603, where it took
67,464 and 1,627. extras/sizes/README.md has the figures per sketch.

### Breaking

- **Loggers, console and Video:** `write("text")` now writes the text.
  `ILogger`, `SerialLogger`, `SDCardLogger`, `CompositeLogger`,
  `ConsoleScreen`, `LoggerScreen` and `Video` declared `write(uint8_t)` and
  `write(const uint8_t *, size_t)` and so hid the `write(const char *)` of
  `Print`: `logger.write("text")` compiled with no more than a warning and
  wrote one byte, the low byte of the address of the text. These classes now
  keep the forms of `Print` and have the four forms for a number that
  `Serial` has. `write("text")` writes the text, `write(buffer, size)` takes a
  buffer of `char` without a cast, and `write(0)`, `write('A')` and
  `write(65)` write one byte as before. A sketch that relied on the single
  byte gets the whole text. `write()` with a `float`, a `double` or a 64-bit
  number, which was cut to a byte, no longer compiles, as on `Serial`. A
  logger of your own that overrides the two `write()` methods adds
  `using ILogger::write;` to offer the other forms on its objects; through an
  `ILogger &` they are there without it.
- **Model1:** INT*, WAIT* and TEST* are never driven high. `begin()` made the
  three pins outputs at HIGH and a signal was asserted by writing its latch
  low, so from `begin()` to `end()` the Arduino drove all three lines high,
  against any other device that pulled one low and into a Model I that was
  still switched off. Released, the pins are now inputs with the Mega's
  pull-up on. Asserting writes the latch low, on every assert, and then makes
  the pin an output; releasing makes it an input and then switches the pull-up
  on. `activateTestSignal()` reads TEST* back after its 5 microseconds and,
  where the line does not read low, releases it and logs `Model1:
  activateTestSignal(): TEST* does not read low after 5 us, so another device
  drives it high; TEST* released, bus not taken` before any bus pin becomes an
  output. `hasActiveTestSignal()`, `hasActiveWaitSignal()` and
  `hasActiveInterruptRequestSignal()` still read the lines, and are `true` as
  well while another device pulls one low; the warnings about a signal that is
  already active or inactive go by what this board does. `end()` still leaves
  the three pins plain inputs, and the warning of `begin()` about a line that
  reads low no longer says that `begin()` drives it high. A sketch that
  asserts TEST* itself with `Model1LowLevel::writeTEST(LOW)` after `begin()`
  no longer asserts it: the write only switches the pull-up off. Follow it
  with `Model1LowLevel::configWriteTEST(OUTPUT)`, and release with
  `configWriteTEST(INPUT)` before `writeTEST(HIGH)`; the same holds for WAIT*
  and INT*. Inside the answer of `triggerInterrupt()` INT* is released by its
  direction alone, and its pull-up is switched on once D0-D7 are inputs again,
  before interrupts come back: the data bus is let go 1.19 microseconds after
  the poll that saw the acknowledge, or 1.44 when INT_ACK* still reads low, as
  in 2.1.0, and INT* is without its pull-up for 0.75 to 1 microsecond, while
  the CPU ignores it. Bench check owed.
- **Model1 and ROM:** `rom.printROMContents(Serial)` and
  `Model1.printMemoryContents(Serial, start)` no longer compile. With the ROM
  number or the length left out, the compiler took them for the logger
  forms and the `Print` for a number, through the `operator bool` of
  `Serial` or of an SD card `File`: ROM B went to the logger, or nowhere
  without one, and a closed file gave ROM A; the memory dump printed from
  address 1 with `start` as its length. Give the ROM number, or the start
  and the length: `rom.printROMContents(Serial, 0)`,
  `Model1.printMemoryContents(Serial, 0x3C00, 1024)`. Every other call
  compiles as before.
- **Model1 and the bus classes:** `Model1.h`, and with it `Video.h`, `ROM.h`,
  `Keyboard.h` and `Cassette.h`, no longer bring in `utils.h`. The bus
  headers include the new `BusText.h`, which holds the text helpers they
  need: `uint8ToBinary()`, `uint16ToBinary()`, `uint8ToHex()`,
  `uint16ToHex()`, `pinStatus()`, `busStatus()` and `busStatus16()`.
  Through `utils.h` every hardware sketch got about ninety global helpers
  and the hint and text tables of the screens, and a header that declares
  `extern "C" int freeMemory()`, as the MemoryFree library does, did not
  compile after `Model1.h`. A sketch that uses another helper of `utils.h`,
  such as `freeMemory()`, includes `<utils.h>` itself; none of the examples
  had to.
- **Screens:** `confirm()` takes the push of the joystick as Select and Menu
  as the safe answer. The push, which is Select in every menu and in
  `alert()`, did not answer a confirmation, so the dialog seemed frozen to
  someone who uses it as OK; it now gives the right choice, `CONFIRM_RIGHT`,
  also while the joystick is not active. Menu, the back key, gives the left
  choice, `CONFIRM_LEFT`, also together with another button, as Left does. A
  Menu press during a confirmation was left for the screen and reached
  `actionTaken()` after the dialog while the button was still down; it is the
  answer now and goes no further. A sketch that relied on either has to
  follow. `ContentScreen` has the protected `_confirmAnswerOf()`, the mapping
  `confirm()` reads its buttons with.
- **Displays:** `DisplayProviderTFTCore<TDisplay>`, in
  `DisplayProviderTFT.h`, is the color base without a destructor.
  `Display_ST7735`, `Display_ILI9341`, `Display_HX8357`, `Display_ST7796`
  and the three `Display_ST7789` providers derive from it and release their
  driver in a destructor of their own, so a sketch with one of them keeps
  no vtable of the base template: 26 bytes less SRAM. `DisplayProviderTFT`
  derives from the core and keeps its destructor, so `Display_ILI9325` and
  a provider written the way DisplayProvider.md shows work as before. A
  sketch that took one of the seven as a `DisplayProviderTFT<...>` names
  `DisplayProviderTFTCore<...>` instead.

### Fixed

- **Docs:** `docs/PinMapping.md`, `docs/README.md` and
  `docs/Troubleshooting.md` said to switch the Model I on first and to connect
  the Arduino to the running machine. A Model I that is on feeds a Mega
  without power through the bus lines and, on the shield, through edge pin 39,
  which goes to pin 17 without a resistor. The pages now name one order, under
  "Power Order" in `docs/PinMapping.md`: the cable is plugged and unplugged
  only while both machines are off, the Arduino is switched on first and the
  Model I right after it, and the Model I is switched off first. The test
  sketch of that page leaves the bus pins without pull-ups and no longer
  prints "Safe to connect". Bench check owed.
- **Docs:** `docs/PinMapping.md` and `docs/README.md` said that the shield has
  overcurrent and ESD protection built in. It has none: on revision 1.5 the
  bus lines run straight from the edge connector to the pins of the Mega, with
  no series resistors, no fuses and no ESD parts. Both pages say so now, and
  recommend the shield for its wiring.
- **Docs:** no page said that the display header of the shield works at 3.3 V
  and that no other pin does. `docs/PinMapping.md` has a section "Shield
  Headers" with the pin order, the supply and the signal levels of J2 to J6,
  read from the design files of revision 1.5: J4 supplies +3.3V, divides its
  five signals to about 3.0 V and has no MISO; J3 and J5 carry 5 V.
  `docs/DisplayProvider.md`, `docs/DisplayRenderTarget.md` and
  `docs/M1Shield.md` warn that a second panel on the pins `addDisplay()`
  leaves free gets 5 V on its inputs, which can damage a panel made for 3.3 V.
  The two-panel example of `docs/DisplayRenderTarget.md` wired an ST7735 that
  way without a word about it.
- **Loggers:** a line feed inside a log message went out bare. `info("a\nb")`
  on a `SerialLogger` or an `SDCardLogger` wrote `a`, a line feed, `b` and
  CR LF, while `print("a\nb")` on the same logger wrote CR LF in both places.
  The level methods now write a line feed that does not follow a carriage
  return as CR LF, as the Print path does, so a file from the card has one
  kind of line end. An `SDCardLogger` still opens its file once for the line.
- **Loggers:** `CompositeLogger::write()` returned the sum of what its loggers
  reported, so `print("ab")` on a composite with a `SerialLogger` and an
  `SDCardLogger` returned 4, and `println("ab")` returned 8. It now returns
  what it took from the caller, as `Print` expects: the size of the buffer, or
  1 for a single character, when at least one logger took any of it, and 0
  when none did. `SerialLogger::write()` and `SDCardLogger::write()` keep
  their results, which count the carriage returns they add.
- **Loggers:** `SDCardLogger::begin()` could fail with the line
  `SDCardLogger: begin(): cannot mount the SD card (card mounted)`. When its
  mount fails, it asks the card for the reason, and that question mounts a
  card that answers once more. Where the second mount worked, `begin()` still
  returned `false` and the logger dropped every line while the card was
  mounted. `begin()` now goes on to the name and the file in that case and
  returns `true` when the file can be written. A card that cannot be mounted
  is reported with its reason as before. Bench check owed.
- **Loggers:** an `SDCardLogger` could stop a sketch that never called
  `Serial.begin()`. It reports a failed `begin()` and a failed write on
  `Serial`, and the Arduino core keeps what is written to a port that was not
  started, 64 bytes at the most, and does not return from the write that
  brings one byte more. The line for an empty slot has 66 bytes, so `begin()`
  hung instead of returning `false`. The logger now writes these lines only
  while the transmitter of `Serial` is on, from `Serial.begin()` to
  `Serial.end()`; without it `begin()` returns `false` and a failed write
  stops the logger without a word. `docs/SDCardLogger.md` said that `begin()`
  needs nothing but `Serial`; it now says that the port has to be started for
  the line to appear, and `docs/Troubleshooting.md` says that a sketch which
  prints or logs to a `Serial` it never started can hang. Bench check owed.
- **ROM:** `identifyROM()` could not name a machine with Level I BASIC v1.0
  or with the ADB diagnostic ROM. The table holds 0 for ROM B of these two
  sets. A 0 for ROM C or D stood for any checksum, but the 0 for ROM B was
  compared as it is: the entry matched only if the 4 KB from 0x1000 to
  0x1FFF added up to exactly 0, and otherwise `identifyROM()` returned
  `nullptr` after the warning `no known ROM set has the checksums`. A 0 for
  ROM B now stands for any checksum as well, so "LI v1.0" and "ADB
  Diagnostic ROM" are found by ROM A alone. Of the entries that match, the
  one that names more of ROM B, C and D is reported, so every other set is
  named as before. The checksums of the Level I entries are unchanged and
  not confirmed: `docs/ROM.md` says what that means for a Level I machine.
  Bench check owed.
- **Video:** a tab ran past the right edge of a viewport. `\t` wrote the
  spaces up to the next tab stop without regard to the width, so in a
  viewport whose width is not a multiple of 4 they ran on into the next row:
  they overwrote its first cells, left the cursor up to 3 columns into it and
  off the tab stops, and from the last row they scrolled the viewport or,
  with auto-scroll off, went into the top row. A tab now ends with its row: in
  a viewport of 10 columns a tab from column 8 fills columns 8 and 9, and the
  cursor is at the start of the next row. `getAbsoluteX()` and
  `getAbsoluteY()` answered a position past the screen with 64, or 32 in the
  32-character layout, and with 16, which are one past the last column and
  row and no cells. They now give the last column and the last row: 63, or
  31, and 15. `utils.h` has `tabSpaces()`, which counts the spaces of a tab.
- **Video:** `setAutoScroll(false)` did not stop a scroll that was already
  owed. After the last cell of the viewport is written with auto-scroll on,
  the viewport scrolls when the next character arrives, and it did so even
  when auto-scroll had been switched off in between: fill the viewport, call
  `setAutoScroll(false)` and print one character, and the viewport scrolled
  and the character went to the start of the last row. `setAutoScroll(false)`
  now drops the scroll and moves the cursor to the top row, where it is when
  the last cell is written with auto-scroll off, so the character goes into
  the top left cell and nothing scrolls.
- **Examples:** the status report of `CompositeLogger` printed a success rate
  that measured nothing. "Successful connections" counted the times a device
  came back online and "Connection attempts" every poll of every device, so
  the rate sat at about 7% and "Low success rate detected" followed every
  report. Both counters and the percentage were `int`, which has 16 bits on
  the Mega: at 328 successes, after about two hours, the rate turned
  negative. A poll that finds its device online now counts as a success, the
  counters are `uint32_t` logged with `%lu`, and the rate is worked out in 32
  bits. The simulated CPU usage ran from 15 to 44 under a warning that needs
  more than 80; it runs from 15 to 94, and the warning shows in about one
  report out of six. The four invented errors, "Power fluctuation detected"
  among them, end in `(simulated)`. The comment at the end of the sketch that
  showed its output had the screen lines in a form `LoggerScreen` does not
  write; it is gone, and the sample output is in the README of the sketch.
- **Examples:** the M1Shield sketches printed the size of the panel twice,
  `SimpleM1Shield` as `Display: ST7789 320x240 (320x240)` and
  `ComprehensiveM1Shield` as `Controller: ST7789 320x240` above
  `Resolution: 320x240`: since 2.1.0 the name of a display provider carries
  the size. They print the name alone, the second sketch as `Provider:`.
  `SimpleM1Shield` said "Not detected or initialization failed" for every
  card it could not use. It prints the status as the library names it:
  `card mounted`, `no card`, `card error` or `no FAT volume`. `SDCardLogger`
  answered every failed `begin()` with "Insert a card and press MENU to try
  again", also for a card that is in the slot and cannot be used. Its hint is
  "Fix the card (see the error above), then press MENU to try again.", the
  error being the line of the logger that names the reason, and its line
  "SD log ready: lines go to DEMO.LOG." ends in a full stop as the other two
  do.
- **Examples:** `ComprehensiveM1Shield` counted a press whenever
  `is...Pressed()`, the level of the pin, read differently than 10 ms before.
  A button that bounced as it was let go added a press and a "Response" of
  about 10 ms to the statistics. The sketch counts with `was...Pressed()`,
  which the library debounces, and keeps `is...Pressed()` for the colour the
  LED has while a button is held. Neither M1Shield sketch showed an input on
  the display. `SimpleM1Shield` drew "Status: Ready" once; it now writes each
  input on that line as it prints it on Serial, and calls the button of the
  stick "Joy Button" in both places, so that the line fits a panel 128 pixels
  wide. `ComprehensiveM1Shield` showed a title bar for its first 10 seconds
  and then pages that were drawn once and stood still until they came round
  again 30 seconds later. It draws its first page, the statistics, in
  `setup()` and writes the lines of the page that is up again once a second;
  the pages change every 10 seconds as before. Bench check owed.
- **Examples:** `CompositeLogger` never seeded `random()`, so every board
  simulated the same events after every reset: the first poll took
  "Temperature Sensor" offline, and at least the first ten reports said "Low
  success rate detected", where its README showed a first scan in which no
  device changed. The sketch seeds the generator from the lowest bit of 32
  readings of A12, the joystick's X axis, so each start simulates other
  events. The README says how often its sample run and the warning come: a
  first scan that changes nothing in about one start in three, the warning in
  the first report of about four starts in ten.
- **Examples:** `ComprehensiveContent` opened an option with MENU and went
  back with LEFT. SELECT, which every menu of the library uses, did nothing,
  and nothing on the panel named MENU. SELECT, RIGHT and the joystick press
  open the selected option now, and MENU goes back to the main menu from
  every other mode and does nothing on the main menu; LEFT still goes back
  outside the interactive demo. The footer names the controls of each mode,
  as `[^v] Move`, `[S] Open`, `[S] Select` and `[M] Back`. The list of
  `ComprehensiveScreen` opens a demo with SELECT as well as with MENU, shows
  `[S] Launch demo`, and moves with the stick as well as with UP and DOWN.
- **Examples:** `ComprehensiveContent` drew its values, bars and gauges at
  fixed positions made for a panel 240 pixels wide. On the 128x64 and 160x128
  panels the bars were cut off, so that a bar half full looked full, and the
  values of the settings ran into "Show Timestamp". On the OLED the data
  display showed one sensor, the system information one row, and neither
  the chart nor the circle of the interactive demo appeared. Every position
  is taken from the content area now: a value column follows the longest
  label, bars and gauges reach to the right edge of the area and are left
  out where fewer than 20 pixels remain, and the OLED shows three sensors,
  three system rows, and a chart and a frame 21 rows high. The circle of the
  interactive demo starts in the middle of its frame and reaches all of it;
  the first DOWN moved it up, and most of a tall frame was out of its reach.
  The ten dots of the data summary sit below "Samples: 10" instead of over
  it.
- **Examples:** the setting "Enable Sound" of `ComprehensiveContent` was
  stored, shown and announced, and drove nothing. While it is on, the buzzer
  of the shield sounds for 20 ms through `M1Shield.buzz()` when the selection
  of a list moves and when an option is activated. The activity dot of the
  status panel took its phase from `millis() / 500` but was drawn only at
  each refresh, so at a refresh rate of 1000 ms it never changed. It goes on
  and off at every refresh now, at each of the three rates. Bench check owed.
- **Examples:** the second screen of `SimpleContent` drew its lines at rows
  40 to 125 of the content area, which has 114 rows on the 320x170 panel:
  "[v] Confirm" was left out and "[^] Notify" ran into the footer. The six
  lines below the title share the rows the content area has, 15 apart as
  before where they fit and 11 apart on that panel.
- **Examples:** the demos of `ComprehensiveScreen` showed figures that
  measured nothing. The animation demo gave "Min: 999.0", its starting
  value, until the first frame rate had been measured, and printed it on
  Serial when it was left that early; the three rates show `--` until then.
  It kept the top 80 rows of a large display empty and named its speed on
  Serial only; the title and `Speed n/5` stand on its top line, drawn again
  when UP or DOWN changes the speed, and the ball uses the rows below. The
  input demo showed "Last: 0 ms ago" after every input, the time from the
  input to its own drawing, and the uptime before the first. It shows
  "Since previous: N ms", the time between the last two inputs. The list
  logs in the form of the library's lines, such as
  `ComprehensiveScreen[Comprehensive Screen Demo]: open(): activation 1`,
  through `ILogger::logInfoF()`, and both demos call `Screen::open()` before
  they print anything.
- **Examples:** `SimpleScreen` showed the color of the LED as a number from
  0 to 7, which only its README explained. It names the color, from "Off"
  to "White", from a table in flash.
- **Examples:** demo figures measure what their labels say.
  `ComprehensiveModel1` started the clock of the block write before it
  allocated and filled the test pattern; it times the write alone.
  `ComprehensiveVideo` called a section "PERFORMANCE TEST" that times
  nothing; it is the auto-scroll test. The first press in
  `ComprehensiveKeyboard` showed the time since the board started as the time
  since the press before; it shows none, and the idle time of the
  diagnostics counts from the start. The "Activations" line of
  `ComprehensiveScreen` showed 0, drawn before the count went up, and could
  never pass 1; it counts every opening of the list since the start, as its
  log line does. `ComprehensiveM1Shield` reported a missing TFT panel as
  "Display test: PASS" and "Display Health: HEALTHY". It reports what it
  checks, "Display driver: started" or "not started", marks the repeated
  line "(from setup)", and with a color provider says once that a TFT cannot
  report a missing panel, with the section of the troubleshooting page to
  read.
- **Examples:** eleven of the fourteen bus sketches took the bus at reset
  without a word when the Model I was switched off: they attach no logger to
  `Model1`, so its warning about DETECT_5V never showed. They read
  `Model1.isPowered()` before `Model1.begin()` and, when pin 17 reads LOW,
  print one line that the Model I appears to be off, unless pin 17 is not
  wired to edge pin 39 or the Model I has no +5V there, that the bus is
  taken anyway, and to switch the Model I on and press reset. `SimpleVideo`
  and `SimpleViewPort` start `Serial` for that line. The READMEs point to
  the power order of the pin mapping page.
- **Examples:** the WAIT demo of `ComprehensiveModel1` printed "freezing
  Z80", "Z80 should be frozen" and "Memory read successful" while the TEST
  signal held the CPU off the bus, where it runs no machine cycles and does
  not look at WAIT*; the read worked because the bus was taken. The demo
  says that WAIT* has no effect while TEST* holds the CPU off the bus,
  reads the line back with `hasActiveWaitSignal()`, and calls the read a
  read with TEST* active.
- **Examples:** the RAM sketches said that the Model I "carries on
  unharmed" because every test writes back what it overwrote. That keeps the
  RAM as it was; without the TEST modification each take of the bus can
  crash or reset a running Model I, and `SimpleRAM` takes it three times a
  pass, `ComprehensiveRAM` five. Their comments and READMEs say so and point
  to the page on the modification. The two Cassette sketches hold the bus
  without refresh and wiped the Model I's RAM with no word on Serial; they
  print after their banner that the RAM is not refreshed and that the
  Model I wants a reset afterwards.
- **Examples:** `ComprehensiveRAM` and `ComprehensiveROM` printed their
  memory samples with a dump of their own that read every byte twice, once
  for the hex and once for the text. They call
  `Model1.printMemoryContents(Serial, start, length, BOTH, false, 8)`, which
  reads each byte once, so the sample lines have the library's form,
  `3C00: NN NN NN NN NN NN NN NN  |cccccccc|`, and the table heading above
  them is gone. Their READMEs show the new lines.
- **Examples:** the Model1 sketches printed hex padded and unpadded, often
  in one output: "ROM A: 0x0-0xFFF | Checksum: 0xB078", "Testing ROM at 0x0"
  and then "ROM @ 0x0000", "Expected 0x0", "Walking bit 0 (0x1)", and
  `SimpleKeyboard` gave a key without a name in decimal under its hex
  value. Every address, byte and checksum they print on Serial goes through
  `uint16ToHex()` or `uint8ToHex()` now, with four or two digits, the key
  code too. "Pattern 0101 Pattern (0x55)" lost its second "Pattern".
- **Examples:** `ComprehensiveVideo` copied video memory byte by byte into a
  global buffer of 1 KB, an eighth of the Mega's SRAM held for the whole
  run, to print it. It reads a row of 64 bytes at a time with
  `Model1.readMemory(address, length)`, prints it and frees the buffer, and
  needs 1024 bytes less static SRAM; the dump prints as before. Its
  "BOTTOM-RIGHT" label stopped one column short of the right edge and ends
  in the last column now.
- **Examples:** `ComprehensiveCassette` named its tones with their frequency
  twice, "Playing 1 kHz (1000 Hz)"; it prints the frequency and the note,
  "Playing 440 Hz (A4)", where there is one. "Actual play time" took in the
  60 ms pause after the tone; it times `play()` alone. The count in the
  melody table stood one column left of its heading, and the duration
  estimate copied the formula of the library; it adds up `noteDurationMs()`
  over the notes, as `playSongPGM()` times them. `ComprehensiveContent` and
  the settings screen of `ComprehensiveButtonScreen` clear their content
  area with `clearContentArea()` instead of a rectangle of their own.
- **Model1:** after a memory or I/O write the data bus kept the byte it had
  written in its port latch when its pins became inputs again. On an input
  pin a latch bit of 1 switches the pull-up on, so every later read had its
  lines pulled up where that byte had a 1: an address where nothing answers,
  an empty ROM slot among them, read back as the last byte written instead
  of what the Model I leaves on the bus. The data bus now clears its latches
  right after its pins become inputs, at the end of every write and when it
  is released; clearing them before would drive 0x00 for an instruction. A
  write cycle is one processor cycle longer, after its strobes have ended.
  Bench check owed.
- **Model1:** the strobes floated while `activateTestSignal()` waited for the
  Model I to let go of the bus. `begin()` made RAS*, CAS*, MUX, RD*, WR*, IN*
  and OUT* inputs and left their latches low, and their idle levels were
  written only when `activateTestSignal()` made them outputs, 5 microseconds
  after TEST* went low: in between nothing held them. `begin()` now writes
  the idle levels while the pins are inputs, so RAS*, CAS*, RD*, WR*, IN* and
  OUT* rest high on their pull-ups from `begin()` on. `end()` clears the
  latches of the strobes and of the address and data bus once the pins are
  inputs; they kept the idle levels, the last address and the last byte, and
  with them pull-ups on lines that the Model I drives. Bench check owed.
- **Examples:** `ComprehensiveMenu` lost every setting on a visit to its
  submenu, because the way back builds a new menu screen; the settings live
  outside the screen now and keep their values. Screen Timeout stopped at
  60 s, so the rule that lowers Brightness to 50% below 10 s could never
  run; it goes from 60 s back to 5 s. A disabled item shows why in place of
  its value ("No sound", "Short timeout", "Auto Save on"), and the alerts
  for activating a disabled item, which the menu never delivers, are gone.
- **Examples:** `ComprehensiveMenu` stopped twice for an alert that only
  said what came next, "Navigating to submenu..." and "Simulating file
  save..."; both are gone. Its feedback demo showed the "Gone in 4 seconds"
  notification right before a confirmation, which took its place at once;
  the notification comes where nothing follows it, on the path that skips
  the longer example. Settings that are on or off show as ON and OFF, as in
  the other sketches.
- **Examples:** The main screen of `ComprehensiveButtonScreen` showed no
  controls, and its second bar showed one of three in turn, so "[M] Back"
  first appeared after a minute. Both bars show every control they have on
  a fixed line at the bottom of the content area, "[<>] Move [S] Select"
  and "[M] Back" where the menu button leads back, on two lines on a small
  display. The Audio button of the main screen was disabled while audio was
  off, though its screen is where audio is switched on; it stays enabled
  and shows OFF.
- **Examples:** The result screen of `SimpleButtonScreen` caught the menu
  button itself and wrote its own "[M] Back" label, in the full form even
  on a narrow display; the button screen gives it a back screen with
  `setBackScreen()`, so the footer shows the library's hint, in its compact
  form below 264 pixels. The file menu of `ComprehensiveTextFileViewer`
  says "[S] Open", as the one of `ComprehensiveBinaryFileViewer` does. The
  button and menu sketches name the back index `ITEM_INDEX_BACK` instead of
  -1. `InfoScreen` of `ComprehensiveButtonScreen` still handles the menu
  button itself, as the README shows.
- **Examples:** `SimpleConsole` and `ComprehensiveConsole` gave the four
  log levels three different color schemes; their tags and timestamps take
  the colors of `LoggerScreen` from `UITheme.h`, through one `_printTag()`
  in each sketch. Pure blue text, which a monochrome display leaves unlit
  and which is hard to read on a color one, is gone: the debug tag of
  `SimpleConsole` is cyan, and the paging demo and color list of
  `ComprehensiveConsole` and the RIGHT button of the input demo of
  `ComprehensiveScreen` are light blue.
- **Examples:** `SimpleConsole` printed "- Automatic scrolling", but a
  console turns a full page; it prints "- Paging when the page is full", and
  its README no longer has to correct it. The console of
  `SimpleRenderTargets` said its text was "drawn once and pushed to every
  registered render target"; it says the text is drawn on every enabled
  render target and pushed to each, as the library does. The header of
  `ConsoleScreen` and the docs index describe the console as one that turns
  pages, and the comments of both console sketches say that
  `_executeOnce()` runs once the console has been open for 100 ms, not 1 s.
- **Examples:** `ComprehensiveConsole` wrote its introduction and list of
  modes under `PAGING_AUTO_CLEAR`, so on three of the six displays the first
  page was cleared before it could be read. The intro and the first text of
  every mode are written under `PAGING_WAIT_BOTH`, where a full page waits
  to be read, and every mode starts on a fresh page. Its auto-forward ran
  out on a console without a back screen and only printed a status line; a
  new intro console forwards to the demo after five seconds. The sketch
  turned the joystick on but ignored it, while a nudge still stopped the
  auto-forward; the joystick now changes the mode, clears and switches
  auto-mode like the buttons. Its message counters, the one of
  `SimpleConsole` and the bounce count of `ComprehensiveScreen` were 16-bit
  and went negative after hours; they are 32-bit.
- **TextFileViewer, BinaryFileViewer:** the page of a viewer is allocated
  only while the heap has room for it and 512 bytes more. The viewers took any
  block that fitted, and avr-libc keeps no more than 32 bytes free below the
  stack then: the redraw that followed, or a log line formatted in its buffer
  of up to 255 bytes, could grow the stack into the page and corrupt it.
  Without that room the viewer shows "Out of memory" in place of the page.
  `FileBrowser` asked the heap the same way before it read a folder; all three
  now ask through the new `heapHasRoom()` of `utils.h`. Bench check owed.
- **FileBrowser:** a card that was pulled and put back no longer strands the
  browser. Entering a folder trusted the mount remembered from before, so it
  said "Cannot open folder", and going up listed the top folder as empty with
  no way back but a reset. Folders are now opened through `SDCard.open()`,
  which mounts the card again when it does not answer, and a listing that
  comes back empty on a reused mount is read once more on a fresh one, since
  the top folder of a FAT16 card opens and answers from the block the SD
  library still holds. A card that is gone now says "No SD card". Every
  `File` the SD library returns is closed, also one that did not open: on a
  FAT32 card that no longer answered, each attempt to list the top folder
  lost about 30 bytes of heap for good. A path the browser could not copy
  fails with "Out of memory" instead of opening a folder or a file at the top
  of the card. Entering an empty folder costs one mount more. Bench check
  owed.
- **FileBrowser:** SELECT tries again after "Out of memory" and after
  "Invalid root folder" for a root that the card does not have. Both left the
  browser with no way on: a listing that ran out of memory could only be read
  again by `reloadDirectory()`, and a restricted root with a dot in its name,
  which the card has to tell apart as a folder or a file, stayed invalid when
  the card did not have it, where a root without a dot offered `[S] Retry`.
  Both now show `[S] Retry`. A root that cannot be used at all, empty, too long
  or with a `..` in it, still offers nothing.
- **FileBrowser:** the file a browser was given to select is selected when the
  card could only be read on a second attempt. A browser that opened without a
  card, and listed its folder when SELECT read the card again, selected the
  first row, also for a restricted root that names a file. The file is
  selected by the first listing that succeeds, and by that one only, so that
  a folder listed again later never selects a file of the same name.
- **FileBrowser:** a path that ends in `..` is a folder, and folders are
  taken in capitals. An unrestricted browser given `/GAMES/..` took the `..`
  for a file name and listed `/GAMES` with `..` selected; it lists the top of
  the card. A restricted browser compared its root byte for byte, while the
  card lists names in capitals and finds them whatever their case: given
  `/logs`, it refused `navigateToDirectory("/LOGS/2026")` as outside its
  root. The root and every folder a sketch names are now kept in capitals,
  so `getCurrentDirectory()` returns `/LOGS` for that browser. The rules are
  `pathNamesFile()` and `pathToUpperCase()` of `utils.h`.
- **FileBrowser:** `navigateToDirectory()` refuses a path that is too long to
  represent, more than 127 characters once `.` and `..` are resolved, with
  "Cannot open folder". It took such a path for `/`: an unrestricted browser
  went to the top of the card and returned `true`, and a restricted one said
  "Outside root folder". The constructor of an unrestricted browser still
  starts at the top of the card for such a path.
- **FileBrowser:** the browser that MENU leads back to from a file viewer
  keeps the button labels and the logger of the one the file was opened from.
  It came back with control hints in place of labels set with
  `setButtonItems()`, and with the logger of `M1Shield` or none in place of
  one set with `setLogger()`. A title that could not be copied for lack of
  memory no longer leaves it without a title: it keeps the one of its
  constructor.
- **Shield:** the chip select of the SD card, pin 49, floated from reset
  until the first mount, while `M1Shield.begin(provider)` created the panel
  and the screens drew on it through SCK and MOSI, which the card shares.
  After a warm reset or an upload a card that kept its power could take
  display bytes for commands or fail its first mount. `M1Shield.begin()`
  now makes pin 49 an output at HIGH, the card deselected, before any
  panel traffic; it sets the level before the direction, so the pin is
  never driven LOW. `docs/PinMapping.md` and `docs/M1Shield.md` no longer
  call pin 53 free: every mount makes it an output driven HIGH, as the SD
  library needs. Bench check owed.
- **Shield:** `setCR1Mode(true)` and `setCR2Mode(true)` made the pin an
  output whatever the other relay pin was. CR1 and CR2 are the contacts of
  the cassette relay of the Model I and are joined whenever it closes, which
  a program can make it do at any time: two outputs at different levels
  then short against each other and can damage the Mega. The call is now
  refused, with one error in the log, while the other pin is an output, as
  the data direction register of its port shows. Making a pin an input is
  never refused. A sketch that made both pins outputs keeps the first one
  and finds the second an input.
- **Shield:** `addDisplay()` let a second panel have pins 0 and 1, the
  Serial port to the computer, and 20 and 21, the I2C bus. Creating the
  panel made them outputs and drove them under the port. It now refuses
  pins 0 and 1 while the Serial port is switched on, from `Serial.begin()`
  on, and 20 and 21 while the I2C bus is, with one error such as `pin 0 is
  used by the Serial port`. A sketch that uses neither can still give them
  to a panel.
- **Displays:** a provider without a driver handed out a reference to
  nothing. `getGFX()` of every provider of the library dereferenced its
  driver without a check, and a render pass draws on every registered
  target, so a target whose `create()` had failed, as after a failed
  `createI2C()` or one registered with `addRenderTarget()`, made the sketch
  write through a null pointer. Without a driver, `getGFX()` now hands out
  the surface of 0 by 0 pixels that `M1Shield.getGFX()` hands out without a
  display, and such a target draws nothing. The color TFT providers free
  the driver of an earlier `create()` before they allocate the new one, as
  the monochrome ones did, so the heap no longer holds two for a moment;
  `Display_ILI9325` still allocates first. The destructor of `M1Shield`
  deletes a screen that was asked for and had not taken over, also one the
  current screen asks for as it closes, which it left on the heap.
- **Screens:** `refresh()` called inside a render pass, from the function
  given to `M1Shield.renderAll()`, pushed the display of that pass in the
  middle of it, so a buffered display showed the screen without what the
  pass drew over it, and the pass pushed it a second time. It now draws on
  the target of the pass alone and leaves the push to the pass, as the
  other drawing methods of the screens do. Outside a pass it draws and
  pushes every display as before.
- **Docs:** an OLED that was unplugged and plugged in again, or lost its
  power while the Arduino kept it, stays blank (issue #19), and no page said
  what to do. `docs/Troubleshooting.md` says it now: call
  `M1Shield.begin(displayProvider)` again once the panel has power, which
  starts it anew, and give an SSD1306 on I2C some time first, as
  `Display_SH1106` gives its panel. A power-up step that both monochrome
  providers run, which the plan has for this issue, needs a bench run with
  both panels to choose it; until then the code is unchanged and the check
  is on the bench list with what to try. Bench check owed.
- **Screens:** `drawText()` and `drawTextF()` drew text whose position lay
  above or left of the content area. The position was added to the corner of
  the area in 16 bits before it was compared with the area, so a row of 65531,
  which is what a sketch computes for 5 rows above the area, came to a row of
  the header, and a column of 65535 to the left border. The position is now
  compared with the size of the area first, as `drawSecondaryText()` does it,
  and text outside the area is not drawn, as `docs/ContentScreen.md` says.
  Drawing also no longer copies texts from flash to the heap, which the 2.1.0
  entry said of it: `drawTextF()`, an error message given with `F()` and the
  `F()` config values of `MenuScreen` and `ButtonScreen` are read where they
  lie, and a `FileBrowser` writes the size its rows show into a buffer of its
  own instead of `String` objects. Where no block of about 16 bytes was left,
  an error such as "Out of memory" was drawn as an empty area, and a config
  value or the text of `drawTextF()` was left out. `ContentScreen` has
  `_drawTruncatedTextF()`, which draws a text from flash as
  `_drawTruncatedText()` draws one from RAM, and `utils.h` has
  `formatFileSize()`.
- **Screens:** a `notify()` for whose text there was no memory took the
  notification that was showing away first. Its band stayed on the display,
  over the footer or over the bottom rows of the content on a small panel,
  until something else drew there, while `isNotificationActive()` said `false`
  and nothing ended it. The new text is now copied first, and without the
  memory for it the notification that is showing stays, with the time it has
  left. `setTitle()` keeps the title it had in the same case, where it left
  the screen without one. `notifyF()` and `setTitleF()` read their text from
  flash straight into the copy they keep. They made a second copy on the heap
  first, which took the memory twice for a moment and left a gap below the
  copy that was kept. `utils.h` has `copyText()`, which all four use.
- **Screens:** on a panel without a footer, such as the 128x64 OLED, a
  notification stands on the bottom rows of the content area, and drawing
  there covered it. `clearContentArea()` erased it, and a `ConsoleScreen` or
  `LoggerScreen` that printed onto its last lines wrote over it, so that the
  message could not be read; the rest of it stayed until it expired.
  `clearContentArea()` now draws the notification again after it has cleared
  the area, as `_refreshContent()` and `cls()` do, and a console draws it
  again over the text after each call that prints, until the notification
  ends.
- **Console:** a page that filled while a notification was showing drew its
  paging prompt over the notification. `print()` waits for a page in a loop of
  its own, where no notification ever ended, so the prompt then kept the count
  it had: a listing in `_executeOnce()` after a `notify()` showed a frozen
  "Next in 5s" on every page while the pages turned, and the notification came
  back after each turn. The prompt now waits while a notification shows, as
  `docs/ConsoleScreen.md` says, and a notification ends on time also while
  `print()` waits; the prompt takes its place then, with the seconds that are
  left. `ContentScreen` has `_expireNotification()`, the check `loop()` makes,
  for a screen that waits in a loop of its own.
- **Console:** when a dialog, a notification or the paging prompt went, a
  `ConsoleScreen` or `LoggerScreen` blanked the rows its band had covered and
  no more. A line of text that the band cut kept its top rows above the band:
  on 320x240 a message of two lines left the top half of the twentieth line,
  and on 128x64 the band of a notification cut the sixth line. The console now
  blanks a line that the band cut as a whole, from its top. `utils.h` has
  `consoleLineTop()` for the arithmetic.
- **Logger screen:** a log line that followed text printed on a `LoggerScreen`
  without a line feed at its end, with `print()` on the screen or through the
  `Print` side of its logger adapter, started behind that text, while it was
  laid out from the first column. The console then wrapped its first row by
  itself, without the indent, and the row behind it came out short. A log line
  now starts on the next row in that case. `ConsoleScreen` has the protected
  `_isAtLineStart()`.
- **Screens:** `alert()` and `confirm()` logged their answer while the dialog
  was still on the display. A screen whose logger is its own `LoggerScreen`,
  through its adapter, printed the line into the rows of the dialog, and the
  band then erased it as it was put back; in `PAGING_AUTO_CLEAR` the line
  could also clear the page under the dialog. The answer is now logged after
  what the dialog covered has come back.
- **Screens:** `confirmF()` with a label that is `nullptr`, such as
  `confirmF(F("Erase?"), nullptr, F("OK"))`, returned `CONFIRM_LEFT` at once,
  without a dialog and without a log line. `confirm()` takes a `nullptr` label
  as no label, which the 2.1.0 entry made it do. `confirmF()` now passes a
  `nullptr` label on and shows the dialog with nothing at that end, as
  `confirm()` does. A `nullptr` text, and a copy that finds no memory, still
  answer the left choice at once.
- **Screens:** three sums of 16 bits could wrap on the board. The filled part
  of the progress bar was the width of the panel times the value, which passes
  16 bits on a panel wider than 655 pixels: on a provider of 800 pixels a full
  bar was 144 pixels wide. It is worked out in 32 bits now, by
  `progressBarWidth()` in `utils.h`. `MenuScreen` on a content area lower than
  one row, which it shows all the same, took the room below the row as about
  65,000 pixels, drew its page dots below the area and filled the row over the
  progress bar; the row now ends with the area and no dots are drawn.
  `textFit()`, which every screen fits its texts with, took a text whose width
  passes 16 bits, 10,923 characters of 6 pixels, for one that fits, and drew
  it whole; it now compares in characters and cuts it.
- **Screens:** a message of `alert()` or `confirm()` with a line end of CR LF,
  as a text read from a file has it, counted the carriage return as a column,
  which the display does not draw. Its lines were centered half a character
  off, and where the text before it filled the row, the carriage return was a
  line of its own and the dialog one line higher. A CR LF now ends a line as a
  line feed alone does. A carriage return without a line feed is left as it
  was.
- **Model1, Video and ROM:** `Model1.dumpMemoryToSD()`, `captureToSD()` and
  the ROM dumps refused a null file name but took an empty one. The SD
  library takes "" for the root directory, so a dump failed later with an
  error that the file could not be replaced, and a capture logged that the
  card could not be mounted. An empty name is now refused up front, with
  one error that says it is empty and before the bus or the card is
  touched. The FlashString forms log that they cannot copy the file name
  when there is no heap for the copy, where they said the name was null.
- **Model1, Video and Cassette:** a length of 0 is checked before the bus by
  every block call. `Model1.printMemoryContents()`, `Video::read()` and
  `playSong()` and `playSongPGM()` asked for the bus first, so a length of 0,
  or a song of no notes, was refused with an error while the bus was not
  mutable, where the other block calls give a warning. They now warn and
  return `true`, or from `read()` an empty string to free, whatever the
  bus. `Model1.h`, `Video.h` and `Cassette.h` say what a length of 0
  returns. `dumpMemoryToSD()` still refuses it with an error, as a dump of
  nothing would replace the file with an empty one.
- **Model1:** `getVersion()` allocated 255 bytes for a string of at most 11
  characters, `255.255.255`; it allocates 12. The caller still frees the
  string, and `nullptr` still comes back when there is no memory for it.
- **Examples:** `ComprehensiveLoggerScreen` logged made-up events as if they
  had happened, "User action: Button press detected" whatever was pressed
  among them; the lines about a configuration, a network, a temperature and
  a sensor end in "(demo)", and the button line gives the measured free
  memory. It no longer switches timestamps on, so a small display keeps its
  default and the messages their room. `SimpleLoggerScreen` gives the right
  reason why screens are created with `new`: `M1Shield` owns the screen and
  deletes it when the next one takes over.
- **Examples:** `ComprehensiveRenderTargets` printed "Second panel failed to
  initialize" when `addDisplay()` refused a pin, whose reason went to a
  logger the sketch never set; it gives `M1Shield` a `SerialLogger` before
  `begin()`, so the refusal names the pin, and checks `addRenderTarget()`.
  Its rows ran past the edge of a 128-pixel panel and end in "..." now. It
  let the person switch off the only panel that was on, which then froze;
  that panel stays on, with the notification "Last panel stays on". Its
  pin comment called 5, 6 and 7 free while counting their ports as taken;
  it lists the pins, and it and the README say that pin 53 is driven by
  every mount of the SD card. The mirror target of both render target
  sketches lights a pixel by the library's 1-bit rule instead of for every
  color but black.
- **Examples:** The menu of `ComprehensiveFileBrowser` offered "Browse
  Documents Only", whose browser lists every file in `/docs`; the item is
  "Docs folder", with the value "Confined". Its other items lose the
  repeated "Browse" and the parentheses that repeated the value, so a row
  of text size 2 is no longer cut to "Browse ...": "Whole card", "Logs",
  "Data" and "Text types". `ComprehensiveMenu` shortens "Game Difficulty",
  "Screen Timeout" and "User Feedback Demo" to "Difficulty", "Timeout" and
  "Feedback demo", and `ComprehensiveBinaryFileViewer` marks the file that
  is not on the card "absent".
- **Examples:** `SimpleFileBrowser`, `SimpleTextFileViewer` and
  `SimpleBinaryFileViewer` started Serial but gave the library no logger,
  so its card and file warnings went nowhere; each gives `M1Shield` a
  `SerialLogger` before `begin()`, and the UI examples README says how. The
  tips of the two viewers showed a `FileBrowser` call that did not compile
  and used plain `new`; they show `#include <FileBrowser.h>` and
  `new (std::nothrow) FileBrowser(F("/readme.txt"))`, and the same for
  `/firmware.bin`.
- **Examples:** Demo screens cleared and redrew whole areas on timers and
  keys, which flashes on a color display: `SimpleScreen` cleared the panel
  at every press, also at the key repeat, `ComprehensiveContent` its
  content area at every refresh, `TargetsScreen` of
  `ComprehensiveRenderTargets` the screen at every move, and the input demo
  of `ComprehensiveScreen` the joystick band while the stick moved. They
  draw the values that change over the old ones, with a background color,
  and the charts and the joystick dot over their old lines; the button bar
  of `ComprehensiveButtonScreen` is drawn again only while its Debug value
  is animated. Bench check owed.
- **Examples:** Several sketches printed success after a failure: "M1Shield
  initialized" or "Initialization completed" right after "Display failed
  to initialize", and "loaded and ready!" after a `setScreen()` whose
  `false` for a screen that `new` could not create they ignored. Success is
  printed only after success, a screen that cannot be created is reported
  as "Not enough memory for the screen." in every sketch, and the two
  sketches that stopped in an endless loop then return from `setup()`.
  Every sketch that prints starts with one banner of the form
  "=== Simple Video Example ===".
- **Examples:** The display list at the top of 24 sketches called the
  ST7735 "128x160" without saying that the library turns it to 160x128,
  called the ILI9325 a parallel panel though its provider hands the driver
  the same three pins as the SPI panels, and gave no reason why the HX8357
  is the only TFT that stays upright. The three lines now say "landscape
  becomes 160x128", "pins as the SPI panels" and "portrait: the provider
  keeps rotation 0". Bench check owed.
- **Loggers:** a null format and a `String` that could not be allocated
  reached the formatter. `info(nullptr)` and the other format string forms
  of `SerialLogger`, `SDCardLogger`, `CompositeLogger`, `LoggerScreen` and
  its logger handed the null pointer to `vsnprintf()`, and the `String`
  forms of every logger passed the null `c_str()` of a `String` whose
  buffer the core had freed after a failed copy as the argument of `%s`.
  A null format now logs nothing, as it did in the `F()` forms, and such a
  `String` is logged as a line with an empty message. `write(nullptr, n)`
  on a `ConsoleScreen` or a `LoggerScreen` returns 0 and draws nothing, as
  it did on the loggers.
- **Model1:** `dumpMemoryToSD()` reads each chunk of 64 bytes into a buffer
  on the stack. It took a block from the heap for every chunk, 1024 times
  for 64 KB, and checked the bus again for each, so that a heap without 64
  bytes to spare stopped a dump halfway with an error. The ROM dumps go
  through it as well.
- **Model1 and M1Shield:** the messages say "Model I", as the documentation
  and the build error for another board do: the warnings of `begin()` about
  a line held low and of `activateTestSignal()` about DETECT_5V, and the
  four pin uses `addDisplay()` names when it refuses a pin. They said
  "Model 1".
- **Model1 and Video:** an SD dump logs its progress every 4096 bytes, and
  only a dump of more than 4096 bytes: 15 debug lines for 64 KB and none
  for a ROM. It logged every 256 bytes of a dump over 1024, 256 lines for
  64 KB at uneven counts, each a write, a file or a redraw for its logger
  while TEST* held the Model I. Work done only for a log line is skipped
  for a logger that would drop it: `dumpMemoryToSD()` and `captureToSD()`
  ask an empty slot why it failed, up to two seconds, only for a logger
  that is not muted, and `logState()` reads the state only for a logger
  that takes info lines.
- **Model1:** one debug line each when the interface ends, takes the bus
  and releases it, in the form `Model1: <function>(): <event>`. `end()`
  logged only warnings, and `activateTestSignal()` and
  `deactivateTestSignal()` only refusals and warnings, so a log did not
  show when the Model I was held. The lines are logged before TEST* goes
  low and after it is released, outside every timing window; `end()` logs
  only after a `begin()`, not for the one `begin()` starts with. `begin()`
  logs no such line: sketches call it before `setLogger()`.
- **Video, Cassette and Model1:** log lines name the function the sketch
  called. A positioned `print()`, `printF()` or `writeRaw()` that clamped
  the cursor logged it as `setX()` or `setY()`, and so did `setXY()`; each
  now names itself. A note of `playSong()` or `playSongPGM()` logged under
  `play()`, as `duration is 0 ms` for a note of 1 ms; it logs under the
  song function. `fillMemory()` with a pattern said `length is 0` where
  `lengthInBytes` was the zero one; it names it.
- **Docs:** `docs/Model1.md` did not say that the refresh interrupt takes
  most of the processor. It takes 71 of every 90 processor cycles, counted
  in the compiled code, so a sketch that holds the bus with `begin(1)` or
  `begin(2)` runs at about a fifth of its speed; the page says so, and the
  dump times of `docs/Model1.md` and `docs/ROM.md` say that they count the
  serial line alone. The page also said that `deactivateTestSignal()`
  reports a bus a cycle left undriven; through `Model1` that does not
  happen, and a direction changed with `Model1LowLevel` goes undetected.
  Bench check owed.
- **TextFileViewer:** auto-paging no longer freezes the viewer when the card
  is pulled, and no longer hides why it stopped. Each check opened the file
  through `SDCard.open()`, which mounts the card again when the file does not
  answer; with an empty slot that takes the SD library two seconds, the next
  check was due by then, and buttons were read about once every two seconds
  while the old page stayed. A missing or empty file remounted the card every
  second. Checks now open the file as it is while a mount is remembered, and
  are made only then; a file that does not open shows "No SD card" or "Cannot
  open file" once, and UP and DOWN read the card again. The next check is due
  a second after one has ended. A count of the grown file that fails, which
  was never made again because the new size was taken as counted, is made
  again at the next check without drawing its reason again. Bench check owed.
- **TextFileViewer:** UP and DOWN read a file again that could not be counted,
  and the footer names them. A viewer opened before the card was in the slot
  stayed on "No SD card" with no hint, and only leaving it helped, where
  `BinaryFileViewer` retried on UP, DOWN and LEFT; UP and DOWN read only a
  page, of which such a file has none. They now count the file again, as
  `refreshFile()` does, also a file that was empty. SELECT still switches
  auto-paging. Bench check owed.
- **TextFileViewer:** the last character of a line that ends in the column a
  display shows only in part can be scrolled into view. The viewer counted
  that column as shown: on 320 x 240, 320 x 170, 480 x 320 used upright and
  128 x 64 displays such a character was a sliver of one or two pixels, with
  no `>` mark and no step to the right left. The view now counts the columns
  that show whole, through the new `textWholeColumns()` of `utils.h`.
- **TextFileViewer:** a carriage return ends a line, a tab moves the text to
  the next tab stop, and other control bytes show as a dot. A file with CR
  line ends, the TRS-80's own text format, showed as one line cut at 512
  characters; a tab showed as a circle and aligned nothing; a lone CR was
  counted as a column but not drawn, so the rest of the row stood a column
  left of where scrolling took it. A line ends now at LF, CR or CR LF, also
  where CR and LF fall into two blocks of the count, and pages start behind
  the whole line end. Tab stops are every 4 columns, as on the console. A
  line of 512 characters that ends in CR LF is no longer marked as cut.
- **BinaryFileViewer:** rows are put together on the stack, hex digits are in
  upper case, and DEL shows as a dot. Each row was built in three `String`
  objects that grew a character at a time, about 90 heap operations for a
  row of 16 bytes: every page turn churned the heap, and a growth that failed
  left a part short and moved the columns behind it. The new `formatHexRow()`
  of `utils.h` writes the row into a buffer of 80 bytes. The rows and the
  status line now write hex in upper case, as the memory and ROM dumps of the
  library do, and the character column shows `0x20` to `0x7E`: DEL, which the
  font draws as a symbol, is a dot like every other byte outside that range.
  A row holds at most 16 bytes, and the layout asks for no more on a wider
  render target, where it gave 24 or 32 that the row did not show.
- **BinaryFileViewer:** DOWN on the last page of a file within a page of
  4 GiB stays there. The test for a next page added the page size to the
  offset in 32 bits; for such a file the sum wrapped to a small number, and
  `nextPage()` showed a page past the end of the file. The new `pageHasNext()`
  of `utils.h` compares the bytes left with the page instead, in `nextPage()`
  and in the test of DOWN for a page to load again.
- **BinaryFileViewer:** RIGHT reads the card again for a file that never
  opened, and does nothing on the last page. A viewer opened before the card
  was in had no last page, so RIGHT did nothing while UP, DOWN and LEFT read
  the card again and the footer offered `[<>] Ends`. On the last page RIGHT
  read and drew that page again, every 120 ms while held. RIGHT now does as
  LEFT does at the first page: with no page to go to it reads the page shown
  again while an error stands, and otherwise reads and draws nothing.
- **TextFileViewer, BinaryFileViewer, FileBrowser:** a failure is logged with
  the path, and SELECT in the browser logs what the card is. The only line was
  the warning of the error state, tagged with the title, which for a viewer
  is the last part of the path; "No SD card" stands for an empty slot, a
  failing card and a card without a FAT volume alike. The viewers now write a
  debug line with the path of the file each time a message takes the place
  of the page, and the browser's SELECT retry that fails again writes one
  with `SDCard.getStatusText()`. That asks the card, which costs the two
  seconds of an empty slot once more, so it happens only there and only for
  a logger that keeps debug lines. What the display shows is unchanged.
  Bench check owed.
- **Screens:** a back screen whose factory took its context and built nothing
  left the screen without a way back and the display without a word. In a
  viewer opened from a `FileBrowser`, a MENU press without the memory for the
  browser only dropped "[M] Back" from the footer and logged an error, while
  the other direction, a browser that cannot build a viewer, said "Out of
  memory". `ContentScreen` now shows that notification as well when such a
  factory returns `nullptr`.
- **Memory:** a line about a failed allocation could write the stack into the
  heap. A small block fails when the heap ends less than 130 bytes below the
  stack, and the line that says so needs about 330 bytes of stack on a
  `SerialLogger` and about 670 through a `LoggerScreen`: its frames overwrote
  the newest blocks and their headers, and a later `free()` could corrupt the
  heap. Such a line is now logged only while 800 bytes are free between the
  heap and the stack, `ALLOC_FAILURE_LOG_STACK` in `utils.h`; the library
  reads that itself, not through `freeMemory()`, which a sketch may replace.
  The lines it skips are counted, and the next one that has room is preceded
  by `Lines about a failed allocation skipped for want of memory: N`, so
  running out of memory still leaves a trace. This holds for every screen, for
  the dialogs and for `captureToSDF()`, `dumpROMToSDF()`, `dumpAllROMsToSDF()`
  and `dumpMemoryToSDF()`. `setMenuItems()` and `setButtonItems()` log the
  copies that fail in one line, `cannot allocate 5 items; their rows stay
  empty`, where they logged one line for each. `canLogAllocFailure()` in
  `utils.h` is the check. Bench check owed.
- **Console:** `setAutoForward(true)` called after an input had cancelled the
  auto-forward was accepted and reported by `isAutoForwardEnabled()`, and the
  console never went ahead; called long after `_executeOnce()` without an
  input, it counted from `_executeOnce()` and went ahead at once. Switched on
  once `_executeOnce()` has run, the auto-forward now counts its delay from
  that call. Switching it on again while the delay runs does not put it back.
- **Menus:** a `MenuScreen` whose list of items could not be allocated said
  "No items", as if the sketch had given it none. It now says "Out of memory"
  in place of its rows, as a `FileBrowser` does, until items are set again or
  `clearMenuItems()` is called. An empty list still says "No items".
- **Buttons:** `ButtonScreen::_setSelectedButtonItemIndex()` took a disabled
  button as it was, so that the selection stood on a button that SELECT then
  would not activate, ignored an index past the end and drew nothing, where
  `MenuScreen::_setSelectedMenuItemIndex()` settles on an item that can be
  selected and redraws. It now does the same: an index past the end stands for
  the last button, a disabled button for the next one that can be selected,
  and on an open screen the buttons are drawn once. A step with LEFT or RIGHT
  draws them once as before.
- **Menus:** on a panel without a footer, such as the 128x64 OLED, a
  notification stands on the bottom rows of a `MenuScreen` and was drawn again
  on top after every step, so that a selection moved onto the row under it
  stayed hidden for the rest of its time. A step onto a row the notification
  covers now dismisses the notification first. `utils.h` has `rowsOverlap()`
  for the test.
- **Screens:** the text of a notification and the message that takes the place
  of the content, an error or a note such as "Loading...", were placed with
  offsets tuned by eye, while the dialogs and the header center their text
  with `overlayTextY()`. A notification stood two rows lower than an alert in
  the same band, in the footer as in the bar of a `ButtonScreen`, and one row
  lower on a small display. Both are now centered as the dialogs are: a
  notification on the line of the text of a dialog of one line, and the
  message one or two rows higher in the content area than before.
- **Screens:** `alert()` framed its message with a `<` at the left and a `>`
  at the right edge, left from the time when Left and Right answered it. In
  the notation of the hints they name those two buttons, while any of the
  seven buttons acknowledges an alert. The alert now shows its message alone,
  centered as before.
- **FileBrowser:** `addTextExtension()` and `setTextExtensions()` take one
  leading dot off an extension: `.bas` was stored with its dot and never
  matched a file, since the extension of a name is what follows its last dot.
  An extension of more than 3 characters, which no 8.3 name ends in, is stored
  with a warning in the log. An extension the list has no room for, or whose
  copy failed, is left out with a warning; it was left out without a word.
- **Video:** a `println()` with nothing to print, or one after a call that
  went through, on a bus that is not mutable was refused without a line in
  the log: a line ending on its own was always taken for the end of a text
  that had been refused and reported. A `Video` now remembers whether its
  last call that needed the bus was refused, one byte more per object (17
  bytes of SRAM), and drops the error only then. `read()` at a position
  outside the viewport logs a warning, `Video: read(): x 70, y 2 is outside
  the viewport; nothing read`, and still returns an empty string.
- **Loggers:** the two lines an `SDCardLogger` writes on `Serial` when the
  card fails while it logs end in `; no more lines are written until
  begin() succeeds`: the logger drops every line from then on, and the line
  did not say so. `begin()` says that the file name is missing or longer
  than 31 characters, where it said "too long" without the limit.
- **BinaryFileViewer:** the first frame says "Loading..." while the first page
  is read, as `TextFileViewer` and `FileBrowser` do. It showed an empty
  content area, which on a slow card looked like a file without bytes.
  Bench check owed.
- **Examples:** the footer of `ComprehensiveBinaryFileViewer`'s viewer names
  only the buttons that do something. It always showed `[^v] Page`,
  `[<>] Ends` and `[S] Jump`: on a file of one page none of them did
  anything, and while an error showed SELECT read the file again. A file of
  one page or an empty one now shows `[M] Back` alone, and an error shows
  `[S] Retry` in place of `[S] Jump`.
- **TextFileViewer, BinaryFileViewer:** a diagonal of the joystick counts for
  the axis it is further out on, as in a menu. The viewers took every
  diagonal as up or down, so a stick pushed right that drifted past the
  threshold upward turned back a page instead of scrolling, and the hex
  viewer paged instead of jumping to the last page. A diagonal that is as far
  out on both axes does nothing. The new `actionAlongStrongerAxis()` of
  `utils.h` does the sorting.
- **TextFileViewer:** SELECT that switches auto-paging on goes to the last
  page at once, with what the file has gained. It only switched the mode,
  and the viewer went to the end at the first change of the file, so the end
  of a long log was reachable only by holding DOWN. `setAutoPagingEnabled()`
  keeps its documented behaviour and does not turn the page, and a file that
  never loaded is still left to UP and DOWN.
- **TextFileViewer:** `setTextSize(0)` sets size 1, as `ConsoleScreen` does.
  It left the size as it was, so the two screens took the same call in two
  ways. No line is logged for it.
- **utils:** `formatHexViewerStatus()` writes "File is empty", the words of
  the note `BinaryFileViewer` draws for a file without bytes, where it wrote
  "Empty file". The compact form stays "Empty". The viewer draws its note in
  place of the status line, so the two words were never seen in the library;
  a sketch that calls the helper itself now gets the same wording.
- **TextFileViewer:** the auto-paging notifications say "Auto-paging on" and
  "Auto-paging off", and come from `UITexts.h` (`UI_TEXT_AUTO_ON`,
  `UI_TEXT_AUTO_OFF`), whose length test covers them. "Auto-paging disabled"
  had 20 characters, one more than the notification band of a 240-pixel
  panel holds, and showed cut. `UITexts.h` now states the limit that binds:
  the band holds 19 characters at 240 pixels and 20 at 128 pixels, where it
  promised 21, and the count of a cut listing reaches 20 from 10000 entries.
- **Input:** the joystick sent a fresh direction whenever a reading crossed
  100 or 155, so a stick resting at the edge of the center stepped a menu
  again and again, and the spring that carries a stick past the center as it
  is let go sent the opposite direction: releasing LEFT in a menu could
  activate the selected item. A held direction now lasts until the reading is
  back between 110 and 145, and for 50 ms after the stick leaves a direction
  the other side of the center counts as the center; a direction still held
  after that is sent then. `InputState` has two fields for it, `centeredAt`
  and `reboundFrom`, and takes 32 bytes. Bench check owed.
- **Menus:** every step of the selection in a `MenuScreen` drew every row of
  the page again, which flickered on SPI panels and held a scrolling menu to
  the speed of a full redraw. A step with UP or DOWN that stays on the page a
  display shows now draws only the row it leaves and the row it selects there,
  with the position in the header. A step onto another page, `refreshMenu()`
  and the selection setter draw the whole page as before. Bench check owed.
- **Menus:** the config value of a `MenuScreen` row was drawn in the color of
  its label, so the two ran together, and drawn whole, so a long value cut the
  label away or ran past the edge of the row. The value of a row that is
  neither selected nor disabled is now light gray, as on a button, and where
  label and value do not fit side by side the label keeps its width up to half
  the row and the value is cut with `...`. The rows of a page after the last
  item are now the background of the content area instead of empty gray bars.
  `utils.h` has `rowValueWidth()` for the split.
- **Menus and buttons:** on a 1-bit panel a disabled menu row looked like an
  enabled one, so the selection jumped over it for no visible reason; such a
  row now carries `-` in its selector column, where an enabled row has a
  blank. Color panels, where a disabled row is grayed out, keep the blank. The
  config value of a disabled `ButtonScreen` button was drawn in a lighter gray
  than its label; it now has the gray of the label. `UITheme.h` has
  `uiMenuSelector()` and `uiButtonValueColor()` for the two rules.
- **Screens:** on a 1-bit panel the lit header ran straight into a lit
  selected first row, so the title and `> item` merged into one white block on
  every menu and file browser that opened. The header now leaves its last row
  dark there; the title does not move, and nothing changes on color panels.
- **Screens:** a panel without a footer, such as the 128x64 OLED or the
  160x128 ST7735, showed no hints, so an error state such as "No SD card"
  never said that SELECT reads the card again or that MENU goes back. On such
  a panel the hints the footer would show now stand one line under the message
  of an error state, in their compact form, and follow when they change.
- **Buttons:** a `ButtonScreen` whose last buttons were disabled never showed
  them: the window of the bar ends only at a button the selection can reach,
  while the mark at its right edge still promised buttons beyond, which RIGHT
  never reached. SimpleButtonScreen's disabled Reset was drawn on no panel.
  Where every button after the window is disabled, the window now slides
  towards the end as far as the selected button stays in it, so those buttons
  show, and a bar of one cell, which cannot slide, leaves out the mark.
  `utils.h` has `buttonWindowOf()` for the rule.
- **Logger screen:** a `LoggerScreen` opened with lines in its buffer replayed
  every one of them: a buffer of 50 lines flashed through several pages,
  slowly on an OLED, and ended on the few lines after the last page turn,
  though the buffer held a full page of recent history. It now replays only
  the newest lines that fit one page, counting the rows each one wraps onto,
  and the page shows them all. `ConsoleScreen` has the protected
  `_getPageLines()` and `utils.h` has `logLineRows()` for the count.
- **Shield:** the log lines of `M1Shield` use the wording of the rest of
  the library: `display '...' not added; cannot allocate the render target`
  where it said `out of memory`, `cannot create the panel`, `cannot update a
  render target` and `cannot mount a card` where it said "could not". A
  change of screens that `loop()` makes, for a screen that `actionTaken()`
  returned or that a screen asked for, is logged as `M1Shield: loop():
  opening screen '...'`; it was logged as `setScreen()`. A screen without a
  title is `'Unknown'` in these lines, as in its own.
- **Shield:** a render target whose push failed inside `renderAll()`, where
  the screens push on every pass, went unlogged: only a `display()` the
  sketch called itself, outside a pass, logged its error. The first failure
  in a pass now logs one error that names the target, `M1Shield:
  display(): cannot update render target '...' in a render pass; further
  failures in a render pass are not logged`, and later ones in a pass log
  nothing, so that a logger that draws cannot fill the log.
- **Screens:** the destructors of `ContentScreen` and `MenuScreen` freed the
  labels and the items through `clearButtonItems()` and `clearMenuItems()`,
  which draw: a screen deleted while it was open drew "No items" and an empty
  footer as it went, through methods of a class half torn down. They now free
  them without drawing.
- **Logging:** `notify()` logged its text before it copied it, so a
  notification that found no memory was logged as shown and then as not shown.
  It now logs the text once the copy is there. `_setErrorState()` with a text
  in RAM logged the text before its copy as well, and said nothing when the
  copy failed and "Out of memory" was shown instead; it now copies first, logs
  the message that is actually shown, and reports a failed copy as an error.
- **Logging:** the debug line of a `ButtonScreen` activation named the button
  by its index alone, where a `MenuScreen` names its item by index and label;
  it now has the label as well, empty for a button without one.
  docs/ButtonScreen.md no longer promises a line for every change of the
  selection: moves by LEFT and RIGHT or by `_setSelectedButtonItemIndex()` are
  logged, the selection that `open()` settles or that follows new buttons is
  not.
- **Logging:** an error state was logged as a warning when it was shown and
  not at all when it went, so a log could not tell a card that came back from
  one that stayed away. The viewers now write an info line with the path when
  a reload shows the file again, and `FileBrowser` one with the folder when a
  listing takes the place of a reason it showed.

### Added

- **Bench:** `extras/bench/README.md` lists what only a Model I on the bench
  can settle: one entry for each open hardware check, with its set-up and the
  expected reading.
- **Loggers:** `SDCardLogger::isFailed()` tells whether the logger has
  stopped: after a `begin()` that returned `false`, and from the first line
  whose file did not open or whose write came back short, until a `begin()`
  succeeds. It reads one flag and does not touch the card. A sketch could not
  ask before: it had to watch `Serial` for the one error line, which a sketch
  that never started `Serial` does not get.
- **Loggers:** `SerialLogger::flush()` waits until `Serial` has sent what was
  written to it, as `Serial.flush()` does. A `SerialLogger` had no `flush()`
  of its own, so `CompositeLogger::flush()` wrote out what an `SDCardLogger`
  held and left the port alone. It now reaches both, and a sketch that calls
  it waits for the port as well, up to about 6 ms at 115200 baud. While
  `Serial` does not transmit, before `Serial.begin()` and after
  `Serial.end()`, the call returns at once.
- **SD card:** `SDCard.open()` takes the path as an Arduino `String` as well,
  and `SDCard.openF()` takes it as a string in flash, `F("notes.txt")`. Only
  a C string was accepted, so a path built in a `String` needed `c_str()` and
  one held in flash had to be copied by the sketch. Both forms mount the card
  and open the file exactly as the C-string form does. A `String` that could
  not be allocated and a flash path that cannot be copied into RAM open
  nothing and leave the card alone, as a null path does.
- **Displays:** `Display_SH1106` takes the I2C address as a second
  constructor argument, `Display_SH1106 displayProvider(false, 0x3D);`, and
  has `createI2C()` as `Display_SSD1306` does. The address was fixed at 0x3C,
  so a panel strapped to 0x3D could not be used, nor a second SH1106 on the
  same bus. Without the argument the address is 0x3C as before, and a sketch
  that does not give one is unchanged; the provider object is one byte
  larger. Bench check owed.
- **ROM:** `romChecksumIsEmpty(checksum, length)` in `utils.h` says whether
  a checksum from `ROM.getChecksum()` is that of a slot without a ROM, which
  reads 0xFF or 0x00 at every address: 0xF000 or 0 for ROM A, B and C,
  0xFC00 or 0 for ROM D. SimpleROM and ComprehensiveROM carried the test as a
  function of their own and now call this one; what they print is
  unchanged.
- **Keyboard:** `KeyboardChangeIterator::specialKeyName(value)` returns the
  name of a key without a character, `ENTER`, `CLEAR`, `BREAK`, `UP`,
  `DOWN`, `LEFT`, `RIGHT`, `SPACE` or `SHIFT`, held in flash, and `nullptr`
  for any other value. It is static and names a value a sketch has stored,
  where `keyName()` names only the key an iterator stands on and makes a
  `String`. `keyName()` takes its names from it and returns what it
  returned. SimpleKeyboard and ComprehensiveKeyboard use it in place of
  their own copies of the nine names; what they print is unchanged.
- **Text:** `uint8ToHex(value, buffer)` and `uint16ToHex(value, buffer)` in
  `utils.h`, beside `uint8ToBinary()` and `uint16ToBinary()`, write a value
  as two or four hex digits, in upper case as `Serial.print(value, HEX)`
  writes them and with leading zeros, into a buffer of 3 or 5 bytes, and
  return it; without a buffer they return `nullptr`. `Model1.h` brings them
  along. SimpleROM, ComprehensiveROM, ComprehensiveRAM, SimpleKeyboard and
  ComprehensiveKeyboard print their padded hex through them in place of the
  `printHex2()` and `printHex4()` each carried; what they print is
  unchanged.
- **Cassette:** `readRaw(level)` and `is64CharacterMode(is64)` put what they
  read into their argument and return `false` when the bus is not mutable.
  `readRaw()` returns `false` for a clear input bit and for a refusal alike,
  and `is64CharacterMode()` answers a refusal with the mode it read last, so
  a sketch could not tell a refusal from a reading. The forms without an
  argument are unchanged.
- **Upgrading from 1.3.2:** `ConsoleScreen::isPagingWaiting()` and the
  two-argument `asmWait(outerLoopCount, innerLoopCount)` of `utils.h` are
  back, so a sketch written for 1.3.2, the last published release, compiles
  with them again. `isPagingWaiting()` is the same as `isWaitingForPaging()`.
  `asmWait(outer, inner)` calls `asmWait(inner)` once for each outer pass:
  about 4 cycles for each inner pass as before, with some cycles more for
  each outer pass, so the wait is approximate, and a count of 0 waits
  nothing where 1.3.2 counted it as 65536. Both are kept for such sketches;
  new code uses `isWaitingForPaging()` and the one-argument `asmWait()`.
- **Console:** `print(F("..."))` and `println(F("..."))` on a `ConsoleScreen`
  or a `LoggerScreen` copy the text in parts of up to 32 characters and draw
  and push each part at once. The Arduino core writes a text from flash one
  character at a time, and every write drew on every display and pushed it:
  a line of 30 characters from flash was 31 pushes of the whole framebuffer
  on an OLED, and every example console prints that way. It is now one.
  What the console shows is unchanged; a console handed on as a `Print &`
  still gets one character at a time. Bench check owed.
- **Console:** `ConsoleScreen::_isPagingBlocking()` returns what
  `_setPagingBlocking()` set, so a subclass can switch waiting off for a
  passage and set back what it found. `LoggerScreen` does that around the
  replay of its buffer: it switched waiting on again afterwards whatever
  was set before, so a subclass that had switched it off found it on after
  the screen opened.
- **Console:** `getTextBackgroundColor()` and `hasTextBackgroundColor()` on
  `ConsoleScreen` and `LoggerScreen` read back what
  `setTextColor(foreground, background)` sets: the color text is drawn on,
  and whether text has a background of its own. The other setters had
  getters; this one could be read only from a subclass.
- **Viewers:** `getCurrentPageIndex()` on `TextFileViewer` and
  `BinaryFileViewer` returns the page shown counted from 0, as `goToPage()`
  counts. `getCurrentPage()` counts from 1, for display, so code that went
  to a page relative to the one shown had to subtract 1. The examples that
  did now use the new getter; `getCurrentPage()` is unchanged.
- **Model1:** the state reports DETECT_5V. `getState()`, and with it
  `logState()`, ends in `PWR<1>` or `PWR<0>`, the level `isPowered()`
  reads, and `getStateData()` has it in bit 32, which was always 0;
  `getStateConfigData()` has the direction of its pin there. No state dump
  showed whether the Model I appeared to be on.
- **Menus:** `MenuScreen::_getMenuItem(index)`, protected, returns the text
  of a menu item from the copy the menu made, as `_getButtonItem()` does for
  the labels of a `ContentScreen`; `nullptr` past the last item and for an
  item without a text. The menu examples named the selected item from a
  PROGMEM table of their own, written next to a loop that copied it into the
  array for `setMenuItemsF()`; SimpleMenu, ComprehensiveMenu and its
  submenu now pass an array of `F()` strings and read the name back.
- **Loggers:** `ILogger::_format(level, fmt, args, inFlash)`, protected,
  formats a line from a format in RAM or, with `inFlash`, in flash into the
  one buffer of `LOG_MESSAGE_SIZE` bytes and hands it to `_logFormatted()`;
  it logs nothing for a null format and does not format a line the logger
  drops. `SerialLogger`, `SDCardLogger` and `CompositeLogger` each carried a
  private copy of it for their level methods, beside the one of the `F()`
  forms; all of them now use this one, and a logger a sketch writes can call
  it from its own level methods. Nine of the example sketches are 48 to 214
  bytes of flash smaller, the others unchanged.
- **Examples:** `SupportReport` (in `examples/M1Shield/`) prints on Serial
  what a bug report asks for: the library version, `ARDUINO`, the compiler
  version, the three signature bytes of the chip, free memory, the display
  provider and what `M1Shield.begin()` returned, the SD card status by name,
  `Model1.isPowered()` and `Model1.logState()`. It prints once at start and
  again on SELECT, and drives no line of the bus. Reporters collected these
  facts by hand from five pages; the bug form and Troubleshooting now point
  to the sketch. Bench check owed.
- **Examples:** `ROMDumper` (in `examples/Model1/ROM/`) writes the ROMs to
  the SD card of the shield: all four to `ROMS.BIN` with
  `dumpAllROMsToSDF()`, and each to `ROMA.BIN` to `ROMD.BIN` with
  `dumpROMToSD()`, and prints each outcome on Serial. It takes the bus only
  while `Model1.isPowered()` reads true; `CHECK_POWER` turns that off for a
  Model I without +5V on edge pin 39. The README named ROM dumpers as a use
  of the library, but no example called the dump functions. Bench check
  owed.
- **Pins and counts:** names for numbers that stood in several places.
  `SDCardClass::SELECT_PIN` is the select pin of the SD card slot, 49, which
  `SDCard` and the pin table of `M1Shield.addDisplay()` both use.
  `port_config.h` gives every bus signal its Arduino pin, `PIN_..._NUMBER`,
  beside its port and bit, and the buses `BUS_ADDR_FIRST_PIN`,
  `BUS_ADDR_LAST_PIN`, `BUS_DATA_FIRST_PIN` and `BUS_DATA_LAST_PIN`; the pin
  table of `addDisplay()` is built from them, so a pin changed there for
  another wiring moves in the table as well.
  `KeyboardChangeIterator::SHIFT_ROW` and `SHIFT_MASK` place the shift key.
  Every value is the one it was.
- **Docs:** `docs/Compatibility.md` says what differs between Model I
  machines, edge pin 39 by revision, the TEST modification and the clones
  known by their ROMs, and how a panel fits the shield: the header of each
  provider, the variant of its controller that `create()` sets up, and a
  column for the modules that ran on the shield, still empty.
  `docs/README.md` no longer says "any revision". Bench check owed.
- **Menus:** `MenuScreen::_getMenuItem(index)`, protected, returns the text
  of a menu item from the copy the menu made, as `_getButtonItem()` does for
  the labels of a `ContentScreen`; `nullptr` past the last item and for an
  item without a text. The menu examples named the selected item from a
  PROGMEM table of their own, written next to a loop that copied it into the
  array for `setMenuItemsF()`; SimpleMenu, ComprehensiveMenu and its
  submenu now pass an array of `F()` strings and read the name back.
- **BinaryFileViewer:** `refreshFile()` reads the file again, as
  `TextFileViewer::refreshFile()` does: its size and the layout, then the page
  at the current offset, or the last page when the file has become shorter.
  A viewer that never opened its file, or a file that grew or was replaced,
  can now be read again by a subclass that takes over a button. The size was
  read only with the first page, so `goToOffset()` refused every offset of a
  file that never opened. A screen that opens again also shows the last page
  of a file that has become shorter, where it showed "Cannot read file". The
  example `ComprehensiveBinaryFileViewer` retries with it on SELECT, which
  did nothing for its absent file.
- **Shield:** `dropHeldInput()` has a button or a direction of the stick that
  is held at that moment send nothing more to the screen until it has been let
  go, as a change of screens does. `FileBrowser` calls it when it changes
  folders: a button or the stick held on a folder entered it, and its repeat
  then activated the entry for the folder above, back and forth with a card
  read each time, so that letting go left the browser in either folder.
- **Shield:** the line `M1Shield.begin(provider)` logs for a panel that
  came up names the version of the library, as `M1Shield: begin(): display
  'ST7789 320x240' initialized (320x240), library 2.2.0`, so that a log
  that is passed on tells which copy of the library wrote it. The version
  is written into the text in flash by the compiler, from `M1Version.h`.
- **Menus:** the protected `_setMenuItems(items, count, selected)` sets the
  items with an item selected and draws the menu once. `FileBrowser` uses it:
  it set its rows with `setMenuItems()`, which selects the first entry and
  draws, and then selected the entry it wanted, which drew every row again: on
  opening with a file to select, on going up with `..`, on coming back from a
  viewer and on `reloadDirectory()`. `setMenuItems()` keeps its documented
  reset to the first item that can be selected.
- **ContentScreen, utils:** the two file viewers share the code they had
  twice. The protected `ContentScreen::_setTitleFromPath()` titles a screen
  with the name of the file a path names, or with a fallback title, as both
  viewers did with a copy of their own. `viewerStatusSize()` of `utils.h`
  gives the size of a viewer's status line for its width. Nothing a viewer
  shows changes.
- **Screens:** `ContentScreen` has the protected `_fillContentArea()`, which
  fills the primary content area of the display being drawn with a color given
  as raw RGB565. `clearContentArea()`, the message of an error state, the
  console and both viewers paint their background with it, and the layout
  getters read the chrome of the display once per call. What is drawn does not
  change.
- **Screens:** `ContentScreen` has the protected `_itemStepOf()` and its
  result `ItemStep`: what an input does to a list of items with a selection,
  an activation only for an item that can be selected and a move with the item
  it steps to. `actionTaken()` of `MenuScreen` and of `ButtonScreen` is a
  switch over it; both behave as before.

### Changed

- **Model1:** `Model1.deactivateTestSignal()` releases the bus pins whatever
  TEST* reads, and before it logs anything: it stops refresh, makes the bus
  immutable and makes the seven strobes and all pins of the address and the
  data bus inputs on every call. It used to return with a warning when TEST*
  already read high, which left a bus driven that the class still held as
  mutable, and it released the two buses by its own record of their direction,
  so that a data bus a sketch had made an output through `Model1LowLevel`
  stayed one. The warning `TEST* is already inactive` now follows the release.
  `activateTestSignal()` makes the data bus an input in the same way before
  the first bus cycle. Bench check owed.
- **Model1:** `Model1.triggerInterrupt()`, `activateInterruptRequestSignal()`
  and `activateWaitSignal()` are refused before `begin()` and after `end()`,
  as `activateTestSignal()` is: one error in the log, `Model1:
  activateWaitSignal(): not initialized; call begin() first` with the name of
  the method, and `triggerInterrupt()` returns `false` at once. The pins of
  INT* and WAIT* are inputs then, so the calls asserted nothing: the two
  activators did so without a word, and `triggerInterrupt()` polled for its
  whole timeout and then reported that the CPU had not acknowledged.
  `deactivateTestSignal()` is refused with the same error, after it has
  released the bus pins. The error of `activateTestSignal()` has this wording
  as well; it read `TEST* is not an output; call begin() first`.
- **Model1:** `Model1.activateTestSignal()` is refused while this board holds
  WAIT* active: one error in the log, `Model1: activateTestSignal(): WAIT* is
  active and the CPU cannot give up the bus; call deactivateWaitSignal()
  first`, TEST* stays high and no bus line is driven. A CPU that is held in a
  wait state does not grant the bus, and a Model I with the TEST modification
  keeps its buffers switched on until it does: the Arduino would have driven
  the address and control lines against the Model I. `docs/Model1.md` and
  `docs/TESTMod.md` give the order, which is `deactivateWaitSignal()` before
  `activateTestSignal()`. Bench check owed.
- **Model1:** `Model1.activateMemoryRefresh()` is refused while the bus is not
  mutable: one error in the log, `Model1: activateMemoryRefresh(): bus is not
  mutable; call Model1.activateTestSignal() first`, and
  `isMemoryRefreshActive()` stays `false`. Called before
  `activateTestSignal()`, it used to switch the refresh interrupt on: the
  interrupt then ran every 5.6 microseconds on pins that are inputs, refreshed
  nothing and took most of the processor time, while the state reported
  refresh as running. `activateTestSignal()` starts refresh as before. The
  constructor of `Model1Class` sets the refresh state itself, refresh off and
  the next row 0, which so far only held for the global `Model1`.
- **Model1:** `Model1.triggerInterrupt()` answers an acknowledge with
  interrupts off and lets go of the data bus when the acknowledge ends. It
  used to keep D0-D7 driven for a fixed 3.5 microseconds after it had seen
  INT_ACK* low, with interrupts on: long enough to reach the cycle in which
  the CPU writes its return address to the stack, so that two drivers met on
  the data bus at every acknowledged interrupt, and longer still when an
  interrupt of the Arduino fell into that time. Each poll of INT_ACK* now runs
  with interrupts off. The poll that sees the acknowledge keeps them off while
  it writes the byte to the port, makes the pins outputs, releases INT* and
  polls INT_ACK* once more: the pins are inputs again 1.19 microseconds after
  the start of that poll, or 1.44 microseconds when INT_ACK* still reads low,
  and only then do interrupts come back. A poll takes 11 processor cycles in
  the build of `ComprehensiveModel1`, about 0.69 microseconds where 2.1.0 gave
  about 0.75, so the default of 1000 polls waits for about 0.7 ms;
  `timeoutPolls` still counts polls. Level II BASIC runs the CPU in interrupt
  mode 1, which ignores the byte: there the change is about leaving the bus in
  time. Bench check owed.
- **Model1:** `Model1.readIO()` waits 1.25 microseconds between CAS* going low
  and the sample of the data bus, as long as `writeIO()` holds its strobes. It
  read the bus less than half a microsecond after IN* went low, sooner than
  any other bus cycle, so a slow device or the buffers of the Model I could
  hand back a value that had not settled, without an error. Each I/O read is
  20 processor cycles longer: IN* and CAS* stay low for 20 cycles more, with
  interrupts off as for the rest of the cycle. `Cassette::update()` reads the
  port once through it and takes 20 cycles more; `Cassette::readRaw()` reads
  it once, twice on a first call, and takes 20 or 40 more. Bench check owed.
- **Model1:** the two functions that put the address of a memory or I/O cycle
  on the address bus are always expanded into the cycle. The compiler called
  them in some sketches and expanded them in others, so the time from the
  start of a cycle to its first strobe depended on the sketch: the 2.1.0 entry
  notes it for the I/O cycles of `ComprehensiveModel1`, which called the
  function, as the cassette and video sketches did. No sketch calls them now.
  Where a call was, a cycle reaches its first strobe 8 or 9 processor cycles
  sooner, about half a microsecond, and runs that much shorter with interrupts
  off; in `ComprehensiveModel1` its memory and I/O reads now take 10 cycles
  from the start to the first strobe and its writes 27, within a cycle of the
  cassette and video sketches. The keyboard and ROM sketches, where the
  compiler had expanded them, are unchanged. How long a strobe is held and the
  time from one strobe to the next stay as they were, with one exception: in
  the memory read of `ComprehensiveVideo`, MUX now rises two processor cycles
  sooner after RD*, as it already did in every other sketch. Flash grows by up
  to 62 bytes.
- **Model1:** `Model1.begin()` warns of a TEST*, WAIT* or INT* line that
  another device holds low. It switches their pull-ups on, waits 50
  microseconds and reads them, and names each line that still reads low in one
  warning: `Model1: begin(): TEST* read low on the pull-up: another device
  holds it low, or the Model I is off`. Like the other warnings of `begin()`
  it is kept until a logger is set. A Model I that is still switched off reads
  low on all three. `begin()` takes 50 microseconds longer. `end()`, and with
  it the first `begin()`, took a TEST* line that read low for one this board
  asserts, also while its pin was still an input, and went to release the bus;
  it now does so only between `begin()` and `end()`. Bench check owed.
- **Model1:** `Model1.begin(1)` and `begin(2)` select no refresh timer when
  the sketch has no interrupt function for it. Such a sketch hung at its first
  `activateTestSignal()`: the first refresh interrupt jumped back to the start
  of the program with the interrupt still on, and TEST* stayed active until
  the board was reset. `begin()` now reads the entry of the timer's interrupt
  in the vector table, and where it leads to the default handler it logs one
  error, `Model1: begin(): timer 2 has no ISR(TIMER2_COMPA_vect); define one
  that calls Model1.nextUpdate(); memory refresh is disabled`, and goes on as
  `begin()` without a timer: `getRefreshTimer()` returns -1, and the RAM of
  the Model I is not refreshed while the bus is held. The warning of
  `begin(1)` and `begin(2)` says that the function has to call
  `Model1.nextUpdate()`; it said only that the sketch has to define it. Bench
  check owed.
- **Log lines:** the error a bus access logs while the bus is not mutable
  names the method: `Model1: readMemory(): bus is not mutable; call
  Model1.activateTestSignal() first`, where it was `Model1: bus is not
  mutable; call activateTestSignal() first`. `Video`, `ROM`, `Cassette` and
  `Keyboard` log the same line under their own name and with the method that
  made the check, which is the one a method reaches the bus through:
  `Cassette::update()` for the setters of `Cassette`, `Model1.writeMemory()`
  for `fillMemory()`. The error of `Model1.deactivateTestSignal()` about a bus
  that a bus cycle left undriven starts with `Model1: deactivateTestSignal():`
  and names both buses when both were. In `M1Shield`, the lines `display '...'
  not added; ...` and `no display; ...` carry `begin():`, `addDisplay():`,
  `getGFX():` or `getDisplayProvider():` behind the class name, and a screen
  without a title is `Unknown` in the lines of `setScreen()`, as it is in the
  lines of the screen itself. A sketch or a tool that matches these lines by
  their text has to follow.
- **Return values:** six methods that can refuse return `bool`, as their
  siblings do: `Model1.activateMemoryRefresh()` and `activateTestSignal()`,
  `Keyboard::update()`, `TextFileViewer::scrollLeft()` and `scrollRight()`,
  and `FileBrowser::reloadDirectory()` returned nothing. Each returns `true`
  when it did its work and `false` when it did not: a bus that is not mutable,
  no refresh timer, a call before `begin()`, a WAIT* this board holds, a TEST*
  that does not read low, the first or the last column, a page or a folder
  that cannot be read. An `activateTestSignal()` that finds TEST* already
  asserted returns whether the bus is taken. A sketch that ignores the result
  compiles and runs as before.
- **Video:** a readable capture shows graphics cells as placeholders.
  `convertModel1CharacterToLocal()` cleared bit 7 of a code, so
  `captureToSD()` with the local character set and a `read()` that is not raw
  turned a graphics cell into a letter, a digit or a sign: the empty cell
  0x80 into `@`, 0x81 into `A`, the full block 0xBF into `?` and 0xA0 into a
  space. A screen with a drawing came out as rows of text. A code from 0x80
  on now becomes a space when it is the empty cell, 0x80, and `#` otherwise,
  so a drawing keeps its outline. The codes below 0x80 are converted as
  before. A raw capture, a raw `read()` and what `print()` and `write()` put
  into video memory are unchanged: a sketch that needs the codes of graphics
  cells reads them raw. `utils.h` has `videoCharacterToLocal()` for the
  conversion.
- **Shield:** `M1Shield` no longer keeps its own copy of the provider and
  the panel size of `begin(provider)`; it asks the primary panel it
  created. `getDisplayProvider()`, `getGFX()`, `convertColor()`,
  `isMonochrome()`, the screen size and `isDisplayInitialized()` answer as
  before while that panel is out of the registry, and follow it when it is
  given another provider with `setDisplayProvider()`, as the destructor
  then destroys that one. The shield takes 6 bytes less SRAM.
- **Input:** the press of the joystick works beside SELECT where SELECT reads
  the card again in a `FileBrowser` and where it switches auto-paging in a
  `TextFileViewer`; it did nothing in both, though it stands for SELECT in
  every menu. On a `ConsoleScreen` page that waits, the stick pushed left or
  right now holds the timeout or turns the page as Left and Right do; 2.1.0
  documented that the directions of the stick never turn a page. That holds
  inside the `print()` that waits for a page as well, where only the buttons
  were read: a direction the stick newly enters counts there, and a stick held
  over from before the wait does nothing until it has been at the center.
  `M1Shield` has `wasJoystickMoved()` for it, which takes such a direction as
  `wasLeftPressed()` takes a press, and `InputKernel.h` has
  `inputStickStep()`.
- **FileBrowser:** MENU goes to the folder above in a browser without a back
  screen, as the `..` entry does, and selects the folder it left. It did
  nothing there, so the only way up was to move to `..` and press SELECT.
  It stops at the top of the card and at the root of a browser that is
  confined to it. The footer names it with the new hint `[M] Up`
  (`UI_HINT_UP`, from `fileBrowserHints()`, which takes whether a folder is
  above as a new last argument that defaults to `false`). With a back screen
  set, MENU leads back as before.
- **Console:** a page uses a last line that ends exactly at its bottom edge.
  `ConsoleScreen` and `LoggerScreen` took a line only when its bottom edge lay
  above that of the page, so a page of 32 pixels held 3 lines of 8 pixels
  where 4 fit; 2.1.0 kept that rule on purpose. A page whose height is an
  exact multiple of the line height now holds one line more and fills one line
  later. With the default layout none of the panels the library supports has
  such a page at text sizes 1 to 5; a secondary area or a display provider of
  your own can give one. Text printed after `setTextSize()` raised the size
  near the bottom of a page was counted as written and not drawn. A character
  that is higher than its line, and would reach below the page, now fills the
  page and is drawn at the top of the next one.
- **Console:** the paging modes that wait, `PAGING_WAIT_TIMEOUT`,
  `PAGING_WAIT_BUTTON` and the default `PAGING_WAIT_BOTH`, showed their prompt
  as soon as a page was full, whether or not more text followed, so output
  that ended on the last line of a page was cleared after the timeout and left
  an empty console behind a prompt that promised a next page. 2.1.0 kept that
  rule on purpose; it is reversed now. A full page stays in every mode until a
  character needs room on it, and only then does a waiting mode show its
  prompt and wait, in the `print()` that brings that character. A sketch that
  relied on the eager prompt or on the page being cleared after the timeout
  has to follow.
- **Loggers:** `CompositeLogger::write(ch)` hands a single character on as
  a buffer of one byte, to the `write(buffer, size)` of each logger; it
  called each logger's `write(ch)`. The loggers of the library write both
  forms alike, so their output is unchanged. A logger of a sketch whose two
  forms of `write()` differ now sees the buffer form for a character, and
  for everything printed one character at a time, as `print('x')` is. What
  the composite returns is unchanged.
- **Diagnostics:** `freeMemory()` of `utils.h` is a weak symbol. A sketch
  that defines an `int freeMemory()` of its own, as many sketches and the
  MemoryFree library do, links again, and its own definition is the one
  that runs. The link break that 2.1.0 announced under Breaking no longer
  applies to `freeMemory()`; it still applies to the other helpers of
  `utils.h`. Nothing in the library calls `freeMemory()`.
- **Not in the 2.1.0 entry:** two changes of 2.1.0 that its entry did not
  list. `isFileOpen()` of `BinaryFileViewer` says whether the file could be
  opened the last time a page was read; in 2.0.0 it said whether a file was
  open. `ILogger` has a virtual destructor, so deleting a logger through an
  `ILogger *` runs the destructor of its own class, which 2.0.0 skipped. Both
  are unchanged since.

## 2.1.0 - 22 November 2026 - Second Sweep: Correctness, Completion and Usability

A second whole-codebase review, following the one that produced 2.0.0. It
covers twelve areas: dead code, documentation, messages, duplication,
structure, bugs, logging, UI usability, inconsistencies, support, partly
implemented features and security.

2.0.0 was never tagged or published. A sketch that moves here from a published
version therefore meets the changes of both entries, and where a bullet below
names 2.0.0 it means the code as that entry describes it.

### Breaking

- `SDCardLogger.h` no longer includes `M1Shield.h`. A sketch that got
  `M1Shield.h` through it has to include it itself.
- Display providers cannot be copied. Write `Display_SH1106 p(true);`, not
  `Display_SH1106 p = Display_SH1106(true);`.
- The constructors of `SDCardLogger`, `Display_SH1106` and `Display_SSD1306`
  are `explicit`: a file name or a `bool` no longer turns into one of them by
  itself. `SDCardLogger log = "X.LOG";` does not compile; write
  `SDCardLogger log("X.LOG");`.
- So are the constructors of `LoggerScreen`, `FileBrowser`, `TextFileViewer`
  and `BinaryFileViewer`. A screen cannot be copied, so
  `TextFileViewer viewer = "/BOOT.LOG";` never compiled. What no longer does
  is the form in braces, `TextFileViewer viewer = {"/BOOT.LOG"};`, and a text
  given where a function takes one of these screens by reference. Write
  `TextFileViewer viewer("/BOOT.LOG");`.
- `actionTaken()` is never called with `NONE`. A screen that read the joystick
  offsets from such calls has to poll `M1Shield.getJoystickX()` and
  `getJoystickY()` in its `loop()`.
- A joystick direction or a button held while a screen takes over is silent on
  the new screen until the stick has been centred or the button let go.
- A button counts as pressed for 40 ms from its press, where it did for 250
  ms. Taps register as long as the button is up for 40 ms between two of
  them; they topped out at four a second.
- UP, DOWN, LEFT and RIGHT are sent again while they are held, after 400 ms
  and then every 120 ms, as a direction of the stick is. The repeats reach a
  screen through `actionTaken()` only: `wasLeftPressed()` and its siblings
  report a held button once, and MENU, SELECT and the button of the stick
  stay single. A `MenuScreen` item that stays on its screen is activated
  again in that rhythm while LEFT or RIGHT is held, a `ButtonScreen` button
  while UP or DOWN is, and a waiting `ConsoleScreen` page turns on each
  repeat.
- `M1Shield.setScreen()` from inside the current screen takes effect once
  M1Shield's call into that screen returns, and answers true whatever `open()`
  says. A screen whose `open()` fails stays current, not deleted.
- `LoggerScreen` starts in `PAGING_AUTO_CLEAR` and does not hold a log call on
  a full page; `setPagingMode(PAGING_WAIT_BOTH)` brings the wait back.
  `PAGING_AUTO_CLEAR` keeps a full page until the next character needs room.
- A waiting `ConsoleScreen` page consumes the press that turns it: where
  buttons turn the page, MENU does so and does not leave the screen. An
  overriding `actionTaken()` has to call `ConsoleScreen::actionTaken()`. In
  the waiting modes a panel without a footer shows one row less.
- `LoggerScreen` lines read `HH:MM:SS [INFO] message`: the time always has 8
  characters and no brackets (it was `[MM:SS]` in the first hour).
  `isTimestampEnabled()` answers false before a display is known.
- Logger levels are `LOGGER_LEVEL_DEBUG`, `LOGGER_LEVEL_INFO`,
  `LOGGER_LEVEL_WARN` and `LOGGER_LEVEL_ERROR` in `ILogger::Level`, in that
  order, from the least to the most severe; the 2.0.0 names `INFO`, `WARN`,
  `ERR` and `DEBUG` clashed with macros and had `DEBUG` last. A logger written
  against them has to rename, and to look again at any comparison of levels.
- `LoggerScreen::_levelLabel()`, a public method in 2.0.0, is gone: the screen
  takes its level labels from the table the loggers share.
  `LoggerScreen::LogLevel` is still declared, and the library no longer uses
  it.
- `setBackScreen(factory, context = nullptr, freeContext = nullptr)` replaces
  the 2.0.0 shape: the factory takes a `void *` context instead of a `String`,
  and `freeContext` releases a context no factory received.
- `Model1.dumpMemoryToSD()`, `ROM::dumpROMToSD()` and `dumpAllROMsToSD()`
  replace an existing file where they appended. Use a new name to keep a dump.
- `Model1.triggerInterrupt(interrupt, timeoutPolls)` counts polls of INT_ACK*
  (about 0.75 us each) and refuses while TEST* is active, where the CPU cannot
  acknowledge. Release TEST* first.
- `Model1.end()` leaves TEST*, WAIT* and INT* as inputs without pull-ups and
  puts the refresh timer back as the Arduino core sets it up; `begin()` runs
  `end()` first. `activateTestSignal()` refuses before `begin()`.
- `Video` scrolls after the last cell of its viewport only when the next
  character or newline comes (`setY()`, `setXY()`, `cls()` and a positioned
  `print()` drop that scroll, `setX()` keeps it). With auto-scroll off,
  running past the last row wraps to the top; call `cls()` for the old clear.
- `Display_ST7735` reports 160x128, as it is rotated, and the name
  `ST7735 160x128`. A layout written for 128x160 has to change.
- With a refresh timer selected, `setLEDColor()` switches the LED channels of
  that timer (on from an intensity of 128) instead of dimming them: green and
  red after `Model1.begin(1)`, blue after `begin(2)`.
- `SDCardLogger::begin()` fails when it cannot open the file for writing (not
  8.3, a directory) or the path exceeds 31 characters. After a failed write it
  reports once on Serial and drops every line until `begin()`.
- `mute()` on a `SerialLogger` or `SDCardLogger` also drops `print()`,
  `println()` and `write()`.
- `utils.h` declares `int freeMemory()`. A sketch that defines an
  `int freeMemory()` of its own no longer links ("multiple definition"):
  remove it and include `utils.h`, or rename it. The same holds for every
  helper `utils.h` has gained, all of them free functions with plain names: a
  sketch with a `percentOf(uint32_t, uint32_t)` of its own does not link
  either, whether or not it includes the header.
- A literal `nullptr` as the title of a `LoggerScreen` or as the file name of
  a `TextFileViewer` or `BinaryFileViewer` is ambiguous, now that these
  constructors also take a `String` and an `F()` string; so is one passed to
  the protected `_setErrorState()`. Cast it: `(const char *)nullptr`.
- A restricted `FileBrowser` given the path of a file that is not on the card
  shows "Invalid root folder" where it listed the folder of that path, and
  `getCurrentDirectory()` returns the path as given until the folder has been
  listed.
- `alert()` is dismissed by any button, MENU, SELECT and the button of the
  stick among them; it took LEFT or RIGHT. `confirm()` takes SELECT for the
  right-hand choice, as it takes RIGHT, so the answer SELECT is to give
  belongs on the right. A button that is held when a dialog opens answers it
  only after it was let go and pressed again.
- The footers the library fills in are hints in one vocabulary, "[key] Verb",
  each shown only where its control does something; the bindings are what
  they were. `MenuScreen` shows "[^v] Move" and "[S] Select" where it showed
  "[M] Exit" and "[<>] Select", `FileBrowser` "[^v] Move" and "[S] Open"
  where it showed "[M] Back" and "[<>] Open", and `LoggerScreen` "[M] Back"
  where it showed "[M] Close". "[M] Back" stands only where
  `setBackScreen()` gave MENU a screen to go back to: a menu or a console
  that handles MENU itself has no hint for it, the console an empty footer,
  until the sketch sets labels with `setButtonItems()`. Labels a sketch has
  set or cleared are shown as they are. A display narrower than 264 pixels
  has the hints without the space behind the key ("[M]Back").
- The paging prompt of a console reads "[Any] Next" where it read "Any button
  to continue", and names its keys "[<] Pause [>] Next" where it had
  "[<] hold [>] go".
- Below its root `FileBrowser` shows the path of the current folder in its
  header, where the title stood at every depth; `getTitle()` returns the
  title as before. The "Folder opened" notification is gone, and going up
  through ".." selects the folder that was left.
- `TextFileViewer` and `BinaryFileViewer` are titled with the name of their
  file, "BOOT.LOG" for "/LOGS/BOOT.LOG", from the constructor on; the second
  was titled "Binary File Viewer" whatever it showed. A `setTitle()` after
  the constructor stays: `TextFileViewer` no longer writes
  "File: <path> (page/pages)" over it with every page, and has the page in
  its status line.
- `BinaryFileViewer` gives the last row of a content area that holds 8 rows or
  more to a status line. A page has one row of bytes less there, so
  `getTotalPages()` and the offset a page starts at change with it; a 128x64
  panel keeps its 6 rows.
- The file screens have one text for one condition, whichever of them meets
  it: "No SD card" for a card that cannot be mounted, "Cannot open folder",
  "Cannot open file", "Cannot read file" for a read that failed, "Out of
  memory", "File is empty", and "Loading..." while the card is read.
  `FileBrowser` shows "Cannot open folder" where it showed "Cannot read
  folder", and `navigateToDirectory()` notifies with it, or with "No SD card"
  when the card is what is missing, where it said "Folder not found".
  `TextFileViewer` showed "Cannot read file" or "Cannot load file" whatever
  had failed, and "No file loaded" without a page: it names what failed, the
  card, the open, the read or the memory for a page, shows "Loading..." in
  its first frame and "File is empty" for a file without lines.
  `BinaryFileViewer` shows "Cannot read file" or "Out of memory" where it
  showed "Error loading file data". "No items" of an empty menu and "Page is
  empty" stand in the middle of the content area, as an error does, where
  they stood at its top.
- `ConsoleScreen::setTextColor(foreground)` draws text on the background of
  the console, whichever `setConsoleBackground()` has set when the text is
  written; it drew it on black. `setTextColor(foreground, background)` gives
  text a background of its own, as before.
- A display that is not small and less than 200 pixels high, which of the
  shipped providers is `Display_ST7789_320x170`, has a header of 20 pixels
  with its title in text size 2, where it had 34 pixels and size 3. That
  leaves 114 pixels of content where there were 100: four menu rows for
  three, 14 console lines for 12. A subclass that draws by
  `_getContentTop()` and `_getContentHeight()` follows by itself.
- On a colour panel the value under the label of a `ButtonScreen` button is
  light grey and the line between two buttons dark grey:
  `UI_COLOR_BUTTON_CONFIG_FG` is 0xC618 and `UI_COLOR_BUTTON_DIVIDER` 0x4208.
  They were 0xCCCC, a tan, and 0x4444, a green.
- The log lines of `Model1`, `Video`, `ROM`, `Cassette`, `Keyboard`, the two
  buses and `SDCardLogger` have one form,
  "<Class>: <function>(): <what is wrong>[; <what was done>]", without a full
  stop, and most of them another text than before. Code that compares log
  text has to follow.
- Log levels moved. The start and progress lines of `dumpMemoryToSD()` and
  `captureToSD()` are debug lines and only their outcome is an info line, so
  a logger whose minimum level is `LOGGER_LEVEL_INFO` shows less. A ROM dump
  logs one line, its outcome. `activateMemoryRefresh()` without a refresh
  timer logs an error where it warned, and a scroll by more rows than the
  viewport has warns where it informed.
- The log lines of the screens and of M1Shield follow that form, the screens
  with their title in brackets,
  "<Class>[<title>]: <function>(): <what is wrong>[; <what was done>]", and
  every one of them has another text than before.
- Their levels moved as well. What a press does is a debug line: the
  activation of a menu item or of a button, a move of the selection of a
  `ButtonScreen`, a confirmation being shown, an alert being acknowledged,
  and the outcome of `isSDCardInserted()`, which warned without a card. A
  logger whose minimum level is `LOGGER_LEVEL_INFO` still shows
  notifications, alerts and the answer to a confirmation. The lines for a
  disabled item, for the menu button and for the closing of a screen are
  gone: a change of screens logs "opening screen" once, and an error when
  `open()` returns false. `setScreen(nullptr)`, a `display()` that fails and
  a `display()` without a render target log an error where they warned.
- `identifyROM()` returns names of 21 characters at most:
  "System-80-ROM-5 Black" and "System-80-ROM-4 Blue" where "Label" followed,
  as for ROM-1 to ROM-3; "LNW-80 ROM 1" and "LNW-80 ROM 2" for "LNW-80 Rom 1"
  and "LNW-80 Rom 2"; "HT-1080z v2.2" for "HT-1080z v2.2 HT-1080Z";
  "LII v1.3 LC Patch" for "LII v1.3 Lower-Case Patch".
- `getName()` of the OLED providers names the size, as the other providers
  do, and the bus: "SH1106 128x64 SPI" and "SH1106 128x64 I2C" for
  "SH1106 (SPI)" and "SH1106 (I2C)", "SSD1306 128x64 SPI" and
  "SSD1306 128x64 I2C" for "SSD1306" and "SSD1306 (I2C)".
- The include guards of `SDCardLogger.h`, `SDCard.h` and `M1Shield.h` are
  `SD_CARD_LOGGER_H`, `SD_CARD_H` and `M1_SHIELD_H`; 2.0.0 had
  `SDCARD_LOGGER_H` and `M1SHIELD_H`. A sketch that tests one of the macros
  has to rename.

### Fixed

- **Version:** `Model1.getVersion()`, `getVersionMajor()`, `getVersionMinor()`
  and `getVersionRevision()` reported 1.4.0 in 2.0.0. They now report the
  library's version, and a test fails when the source and `library.properties`
  disagree.
- **Docs:** `docs/PinMapping.md` mapped the data bus and every control signal
  to pins the library does not use; wiring by it would have connected the
  wrong lines. The tables are regenerated from `port_config.h` and checked
  against the shield netlist.
- **Docs:** `docs/M1Shield.md` gave pins 2 and 3 for CR1 and CR2 (those are
  RAS* and CAS*; the cassette remote pins are 43 and 42) and stated the
  short-circuit warning the wrong way round.
- **Docs:** the samples in `docs/Model1LowLevel.md` drove the address bus, the
  data bus and RD*/WR* without taking the bus with TEST* first.
- **Docs:** `README.md` told the reader to install through the Arduino
  Library Manager, whose index does not have the library. It describes the
  install from a ZIP file or a clone, and names what has to be installed by
  hand: Adafruit GFX Library, Adafruit BusIO and SD for every sketch, and the
  driver of the display.
- **CI:** the example job failed on every run because three sketches selected
  a panel whose driver the job did not install, and Arduino Lint failed on a
  tracked `.development` file and on a Library Manager check that only applies
  to libraries already in the index.
- **IDE:** the Arduino IDE highlighted few names of the library. 374 of the
  418 entries of `keywords.txt` had spaces where the IDE reads a tab, and
  names such as `BUTTON_SELECT` and `activateJoystick()` had no entry. Every
  entry has its tab, and the file lists each name a sketch or a subclass can
  use, 1058 of them.
- **IDE:** Sketch > Include Library pasted 35 includes, every display provider
  among them, and the sketch then needed the driver of every panel, also the
  one of `Display_ILI9325.h`, which none of the libraries that
  `library.properties` names has. It pastes `Model1.h` and `M1Shield.h`; a
  sketch includes the provider of its display itself, as the examples do.
- **Files:** `TextFileViewer` stayed on page 1: page turns, scrolling and the
  setters did not redraw, and `setBackgroundColor()` did nothing.
- **Files:** `TextFileViewer` looped for ever on a pulled card, asked for
  billions of lines when its file was emptied and could need 10 KB a page;
  after a failed page turn both viewers skipped a page.
- **Files:** `BinaryFileViewer` loaded a row more than it drew, so 8 bytes of
  every page never showed on 320x240; its rows ran off narrower panels, and
  opened on its own it never mounted the card.
- **Files:** `FileBrowser` lost its root restriction, extensions, title and
  selection once a file had been viewed.
- **Files:** a restricted `FileBrowser` was let out of its folder by a root
  that was too long, climbed out through ".." or had a dot in its name. It
  shows "Invalid root folder" for a root it cannot use.
- **Files:** an unreadable folder left rows nothing could select, and a
  listing too long for the heap was cut silently. It says how much of the
  folder it holds, "Showing 254 of 300", or "Not all files shown" once a
  subclass has left a file out.
- **Files:** the progress bar stayed full after `FileBrowser` had listed a
  folder and after `TextFileViewer` had counted its lines, with nothing in
  progress any more. It returns to 0.
- **Files:** `normalizePath()` refused a path whose result fits the buffer
  when a segment that a later ".." takes away again did not: "/a/.." into 2
  bytes, where the result is "/".
- **Files:** `FileBrowser` drew "No items" while the card was read for its
  first listing, said nothing in an empty folder below the root, and left out
  a file whose name it had no memory to copy without calling the listing
  incomplete. It shows "Loading...", "Folder is empty" under the ".." row,
  and the notice of a listing that was cut.
- **Files:** `TextFileViewer` read its file from the first byte for every page
  it showed: 197 KB for the last page of a 200 KB log and as much for each
  page back, and with auto-paging the whole file twice whenever it had grown.
  It keeps the starts of up to 32 pages and reads on from the nearest, 5 KB
  for that jump, and of a file that has grown only what was added.
- **Files:** counting the lines of any file, however small, drew the progress
  bar on every display at least twice, and its percentage wrapped for a file
  above 42 MB. The bar shows a read of more than 16 KB.
- **Files:** a sideways scroll in `TextFileViewer` whose page could not be
  read left the view at the new column, and `BinaryFileViewer` showed nothing
  for an empty file. It says "File is empty".
- **Files:** a text size of 32 or more overflowed the 8 bits in which
  `TextFileViewer` kept the height of a line: at 32 that height was 0, and
  the layout divided by it.
- **Menus:** `setBackScreen()` was ignored on `MenuScreen`, `ButtonScreen` and
  `FileBrowser`, whose "[M] Back" did nothing.
- **Menus:** `setMenuItems()` dropped a null or uncopied entry and moved the
  later items down, so a menu ran another item's action than it showed.
- **Menus:** an empty menu gave its hooks index 255 and ran item 0 on SELECT.
- **Menus:** `ButtonScreen` showed no selection when its first button was
  disabled, and SELECT could run a button `setButtonItems()` had removed.
- **Menus:** `setTitle()` and `setButtonItems()` read freed memory when given
  their own storage back, as in `setTitle(getTitle() + 2)`.
- **Menus:** footer labels that did not fit overlapped or started left of the
  panel, and a second panel of another size could show a menu page or a footer
  without the selected item.
- **Menus:** on SSD1306 and SH1106 panels unselected menu rows, `FileBrowser`
  entries and disabled buttons were white text on a white bar.
- **Menus:** when memory was short, a menu row was drawn without its label,
  and a centred text that was too long, a title for one, was clipped instead
  of ending in "...". Drawing them takes nothing from the heap now.
- **Menus:** a title that did not fit the header at the text size of its
  display was cut: of the 29 titles the library and its examples set, 8 on
  320x240 and 19 on 240x240, "Binary File Viewer" and "Text File Viewer"
  among them. The header takes the largest size at which the whole text
  fits, down to 1, and none of the 29 is cut on either.
- **Menus:** the footers named the menu button in three ways ("[M] Exit",
  "[M] Back", "[M] Close"), showed it without a back screen, where it did
  nothing, and never showed the select button.
- **Dialogs:** `alert()` and `confirm()` showed no text on small panels.
- **Dialogs:** `alert()` and `confirm()` cut a message at the end of one line:
  "Reset all settings to defaults?" between "Cancel" and "Reset" read
  "Reset all..." at 320 pixels. Two labels that were together wider than the
  panel were drawn across each other.
- **Dialogs:** on a panel without a footer the band of a notification or
  dialog stayed after it was gone, and a redraw of the footer or the content
  painted over a live notification.
- **Dialogs:** notification text was always black, whatever the background.
- **Dialogs:** `clearContentArea()` and `setProgressValue()` called from a
  draw hook pushed a half-drawn frame, which a buffered OLED showed.
- **Dialogs:** `confirm()` with a null label, which leaves that side without
  one, handed the null to the `%s` of its log lines. They have an empty
  label.
- **Console:** a page break inside one `write()` lost the text after it.
- **Console:** a waiting page was served inside `write()` only,
  `setPagingMode(PAGING_AUTO_CLEAR)` on one blocked the next `print()` for
  ever, and panels without a footer showed no paging prompt.
- **Console:** the adapter from `LoggerScreen::asLogger()` was deleted with
  its screen and left freed memory in whatever held it.
- **Console:** a full `LoggerScreen` page held the log call, and whatever was
  logging, for five seconds or for good.
- **Console:** with colour coding, `LoggerScreen` lines sat on black whatever
  the console background, and later text kept the colour of the last level.
- **Console:** text in a colour set with `setTextColor(foreground)` sat on
  black cells on a console with another background.
- **Console:** the prompt of a page that waits for its timeout was drawn once
  and stood still, "Next in 6s" for a wait of 5 seconds, and was cut on every
  panel narrower than 480 pixels, the hint for the button that turns the page
  with it.
- **Console:** when a full `LoggerScreen` buffer had no memory for a new line,
  the oldest line was released all the same and `getLogBufferCount()` went on
  reporting a full buffer. It counts the lines the buffer holds.
- **Input:** contacts that bounced as a button came up after more than 250 ms
  counted as a second press. A release now takes 40 ms without contact.
- **Input:** a stick held on a menu item selected again on the screen it
  opened; one resting off-centre kept cancelling a console's auto-forward.
- **Input:** `setScreen()` from inside the current screen deleted the object
  whose method was running, and a screen whose `open()` returned false left
  M1Shield without a screen or a working button.
- **Displays:** `Display_ST7735` reported 128x160 while rotated to 160x128, so
  everything below row 128 was drawn off the panel.
- **Displays:** `Display_SSD1306` could not be used on I2C through M1Shield.
- **Displays:** `M1Shield.begin(provider)` returned true for a panel it could
  not register, and `getGFX()` dereferenced null without a display.
- **Displays:** `addDisplay()` drove pins of the Model 1 bus or of the shield
  when it was given them. It refuses and names them.
- **Displays:** `setLEDColor()` at an intermediate intensity overwrote the
  refresh timer's period, so refresh slowed down or the sketch stalled; the
  activity LED followed a floating pin in sketches without `Model1.begin()`.
- **Model1:** block operations on a bus that had not been taken read zeros and
  reported success (`dumpMemoryToSD()` wrote a file of zeros). `Model1`,
  `Video`, `ROM`, `Cassette` and `Keyboard` check once and tell the caller.
- **Model1:** `end()` left WAIT* and INT* asserted and `analogWrite()` broken
  on the refresh timer's pins; `activateTestSignal()` before `begin()` drove
  the bus against the Model 1.
- **Model1:** `copyMemory()` to a destination inside its source smeared the
  first byte across it, `logState()` lost the signals from RAS to WAIT, and
  the buses' `begin()` and `end()` never wrote the direction registers.
- **Model1:** a bus cycle that found its bus not writable called the logger
  with interrupts off. A cycle logs nothing now: it leaves the bus undriven
  and notes it, and `deactivateTestSignal()` reports it.
- **Model1:** what `begin()` had to warn of, a refresh timer it does not know
  or the interrupt function the sketch has to define, was lost when
  `setLogger()` came after it. `setLogger()` says it.
- **Video:** `setViewPort()` left the cursor outside the new viewport, where
  the next character could land in the Model 1's system RAM, and a viewport
  could not be filled: writing its last cell scrolled it.
- **Video:** `print(character, true)` interpreted tab, newline and carriage
  return; `captureToSD(filename, false)` turned codes below 0x20 into spaces.
- **ROM:** `identifyROM()` reported a System-80 ROM-4 machine as ROM-5.
- **Keyboard:** `KeyboardChangeIterator` read past its tables after the last
  change; on a bus that had not been taken every key was reported released.
- **Cassette:** the first `writeRaw()` or `readRaw()` switched a machine in
  32-character mode to 64 characters, and `play()` below 31 Hz was off pitch.
- **Cassette:** the duration of `play()` wrapped around above 4,294,967 ms (71
  minutes): 4,294,968 ms of 1 kHz was a single period. A longer duration
  counts as 4,294,967 ms.
- **Loggers:** `SerialLogger` and `SDCardLogger` wrote `println()` as CR CR
  LF, `SDCardLogger` opened the file for every character of `print(F())`, and
  a `CompositeLogger` added to itself recursed until the stack was gone.
- **Loggers:** `SerialLogger::write(buffer, size)` read from a null buffer. It
  writes nothing and returns 0, as `SDCardLogger` and `CompositeLogger` do.
- **Examples:** the Keyboard sketches tested for codes `keyValue()` never
  returns, so ENTER, BREAK, CLEAR and the arrows were never named; the ROM
  sketches printed slot ranges that did not match their checksums.
- **Examples:** the RAM and Model1 sketches overwrote up to 1 KB from 0x4000
  and let the CPU run on it; they put it back. Sketches that hold TEST*
  throughout select the Timer 2 refresh.
- **Examples:** on an OLED six UI sketches were black on black (colours
  converted twice) and the M1Shield sketches stayed blank (no
  `M1Shield.display()`); screens opened from the example menus had no way out.
- **Examples:** `ComprehensiveModel1` offered the restart addresses 0x10 to
  0x38 as the bytes for RST 10H to RST 38H, whose opcodes are 0xD7 to 0xFF;
  `CompositeLogger` logged a random number as free memory; four UI sketches
  promised joystick control and never switched the joystick on.
- **Examples:** the UI sketches created their screens with plain `new`, which
  on the Mega runs the constructor at address zero when memory is out. They
  use `new (std::nothrow)`; `SimpleLoggerScreen`, `SimpleTextFileViewer` and
  `SimpleBinaryFileViewer`, which go on to configure the screen, say so on
  Serial and leave `setup()`. `ComprehensiveScreen` cleared its input state
  with `memset()` and lost the buffer of the `String` in it, once per screen.
- **Examples:** sketches reported what nothing measures.
  `ComprehensiveM1Shield` printed "Memory: OK" and PASS or HEALTHY for an LED
  and inputs it does not test, `SimpleConsole` and
  `ComprehensiveLoggerScreen` a constant as free memory, and
  `ComprehensiveConsole`, `ComprehensiveContent` and `CompositeLogger` the
  values of sensors and devices that do not exist as if they were read. They
  print `freeMemory()`, leave the LED colours to the eye and say that a value
  is simulated.
- **Examples:** the control help of several sketches was wrong: `SimpleMenu`
  and `SimpleFileBrowser` had MENU select and LEFT go back,
  `ComprehensiveConsole` MENU select and a joystick it never reads, and
  `ComprehensiveScreen` listed a demo that does not exist. The help on
  Serial, on the panel and in the READMEs says what the buttons do in that
  sketch, in the notation of `UIHints.h`, and `SimpleContent` asks its
  question with "Yes" on the right, where SELECT answers.
- **Examples:** text of the sketches ran off small panels. A notification is
  within the 19 characters a 240-pixel display has for it, and the sketches
  that draw for themselves, the M1Shield sketches, `SimpleScreen`,
  `SimpleContent` and the button screens, lay their lines out for the rows a
  128x64 or a 240-pixel panel has.
- **Examples:** the sparkline of `ComprehensiveContent` divided by the range
  of its data, which is zero for flat data, and the input demo of
  `ComprehensiveScreen` printed the raw joystick value as "Converted".
- **Examples:** the last item of the menu of `ComprehensiveFileBrowser` could
  not open its folder, `/documents`, whose name has nine characters where the
  SD library knows names of eight and an extension of three, and no file had
  the text extension `conf` of the item before it. They are `/docs` and
  `cnf`.

### Added

- **Hardware layer:** `Model1`: `isMutable()`, `getRefreshTimer()`,
  `isMemoryRefreshActive()`, `hasActiveInterruptRequestSignal()`,
  `hasActiveWaitSignal()`, `getLogger()`, and a `dumpMemoryToSD()` length of
  up to 65536, the whole address space.
- **Hardware layer:** `Video`: `set32CharacterLayout()` and
  `is32CharacterLayout()` lay text out in 32 columns on every other cell, to
  go with `Cassette::set32CharacterMode()`; a change of layout puts the
  viewport back to the whole screen. `writeRaw(x, y, data, length)`,
  `clsRaw(code)`, `isAutoScroll()`, `hasLowerCaseMod()`.
- **Hardware layer:** `Keyboard`: `isKeyPressed(row, column)`, `readRow(row)`
  and `isShiftPressed()` read the matrix as it is now and leave `changes()`
  alone. `KeyboardChangeIterator::KEY_ENTER`, `KEY_BREAK`, `KEY_CLEAR` and six
  more name the values of `keyValue()`.
- **Hardware layer:** `ROM::printROMContents(Print &, rom, ...)`,
  `Cassette::isRemoteActive()` and `isCharGenB()`, and `getLogger()` on
  `Video`, `ROM`, `Keyboard` and `Cassette`. `ROMSignatures.h`: the table
  `ROM_SIGNATURES` and `findROMName()`.
- **Hardware layer:** the `String` and `F()` forms that were missing. `Video`:
  `cls(String)`, `clsF()`, the positioned `print(x, y, String)` and
  `printF()`, `captureToSD(String)` and `captureToSDF()`; `printF()` and
  `clsF()` read the text from flash as they write it.
  `Model1.dumpMemoryToSD()`, `ROM::dumpROMToSD()` and `dumpAllROMsToSD()` take
  a `String` and have `dumpMemoryToSDF()`, `dumpROMToSDF()` and
  `dumpAllROMsToSDF()`.
- **Hardware layer:** `SDCard` (`SDCard.h`, a global like `Model1`):
  `mount()`, `remount()`, `isMounted()`, `getSelectPin()` and `open()`, which
  mounts as needed and recovers when a card was pulled and put back. See
  `docs/SDCard.md`.
- **Hardware layer:** the bus of an SSD1306 panel is chosen in the
  constructor, as on `Display_SH1106`:
  `Display_SSD1306(bool useSPI = true, uint8_t i2cAddress = 0x3C)`.
- **Hardware layer:** for a display provider of a sketch, two bases beside
  `DisplayProviderTFT`, which now stands on the first: `DisplayProviderBase`
  owns the driver object (`_display`, `_reset()`, `getGFX()`, `destroy()`),
  and `DisplayProviderMono` adds `display()`, `convertColor()` and
  `isMonochrome()` for a 1-bit panel, with `_started()` to end `create()`
  with. See "Adding a Display" in `docs/DisplayProvider.md`.
- **Hardware layer:** `KeyboardChangeIterator::ROWS`, the rows of the keyboard
  matrix and the bytes of a keyboard state, and `getLogger()` on `AddressBus`
  and `DataBus`.
- **Hardware layer:** `tryWrite(value)` on `AddressBus` and `DataBus` puts a
  value on a writable bus, logs nothing and answers whether it did; the bus
  cycles of `Model1` go through it. The write functions of the buses still
  log, now with the value they did not drive.
- **Diagnostics:** `M1Version.h`: `M1_VERSION_MAJOR`, `M1_VERSION_MINOR`,
  `M1_VERSION_REVISION` and `M1_VERSION` (one comparable number), available at
  compile time. `Model1.h` and `M1Shield.h` include it.
- **Diagnostics:** `M1MemoryMap.h`, which `Model1.h` includes, names the
  ranges of the Model 1 address space: `M1_ROM_START`, `M1_ROM_END`,
  `M1_KEYBOARD_START`, `M1_VIDEO_START`, `M1_VIDEO_COLS`, `M1_VIDEO_ROWS`,
  `M1_RAM_START`, `M1_HIGHER_RAM_END` and the rest of the map.
- **Diagnostics:** `freeMemory()` in `utils.h` returns the bytes of SRAM free
  between the heap and the stack.
- **Diagnostics:** `FlashBuffer`, the copy of an `F()` string in RAM for the
  length of a scope, has a header of its own, `FlashBuffer.h`. `utils.h`
  includes it, so a sketch that got the class from there still does.
- **Diagnostics:** `SDCard.getStatus()` and `M1Shield.getSDCardStatus()` tell
  an empty slot (`SD_CARD_STATUS_NO_CARD`) from a card that does not answer as
  one (`SD_CARD_STATUS_CARD_ERROR`) and from one without a FAT volume
  (`SD_CARD_STATUS_NO_FAT_VOLUME`); a mounted card is `SD_CARD_STATUS_OK`.
  Include `SDCard.h` to name the values. With nothing mounted the call asks
  the card, which on an empty slot costs the SD library's two-second timeout.
- **Diagnostics:** `SDCard.getStatusText(status)` returns a status as text
  from flash: "card mounted", "no card", "card error" or "no FAT volume".
  `Model1`, `Video` and `SDCardLogger` say it when a mount fails, as in
  "cannot mount the SD card (no card)". `identifyROM()` warns with the four
  checksums when no ROM set matches.
- **Diagnostics:** `Model1.isPowered()` reads the DETECT_5V line (pin 17, edge
  pin 39 on the shield). When it reads low, `activateTestSignal()` logs one
  warning per `begin()` and takes the bus all the same, since not every Model
  1 has +5V on that pin.
- **Loggers:** every logger, through `ILogger`: `mute()`, `unmute()`,
  `isMuted()`, `setMinimumLevel()`, `getMinimumLevel()`. Only `mute()` drops
  printed text.
- **Loggers:** `SerialLogger` and `SDCardLogger`: `setTimestampEnabled()` and
  `isTimestampEnabled()`, off by default, for lines that start with
  `HH:MM:SS`; with them on, `SDCardLogger` marks each run with one
  `HH:MM:SS [----] Logging started` line. `SDCardLogger::flush()`, a
  forwarding `CompositeLogger::flush()`, and an `SDCardLogger` constructor
  that takes a `String`.
- **Loggers:** `CompositeLogger::addLogger()`, `removeLogger()` and
  `hasLogger()` take a reference too. For a logger of a sketch:
  `ILogger::LOG_MESSAGE_SIZE` and the protected `_logFormatted()`,
  `_accepts()` and `_levelPrefix()`, which hands out the "[INFO] " of a level
  from flash, `ILogger::LEVEL_PREFIX_SIZE` bytes with its terminator.
- **Loggers:** `ILogger::logInfoF()`, `logWarnF()`, `logErrF()` and
  `logDebugF()` are static and take the logger first, as a pointer that may
  be `nullptr`, for which they log nothing: one line where code wrote a test
  and a call, at the cost of that test. `SDCardLogger::begin()` says on
  Serial why it failed, and what the logger writes there starts with
  "[ERR ] ".
- **UI:** `UITheme.h`: the character cell (`UI_CHAR_WIDTH`, `UI_CHAR_HEIGHT`),
  every colour of the screens as `UI_COLOR_*`, and a 1-bit palette
  (`uiMenuRowColors()`, `uiButtonColors()`) chosen by the new `isMonochrome()`
  of `RenderTarget`, `DisplayProvider` and `M1Shield`.
- **UI:** `InputKernel.h`: the debouncing of M1Shield and its repeat of the
  direction buttons and of the joystick, as pure functions around
  `inputPoll()`. `M1Shield.getScreen()` and `isJoystickActive()`.
- **UI:** on a `LoggerScreen` a long message continues under the message, at
  the text size that `setTextSize()` of the console has set, and the time is
  drawn in its own colour. Lines kept in the buffer are replayed with the
  settings of `setTimestampEnabled()` and `setColorCodingEnabled()` at that
  moment, not as they were first drawn.
- **UI:** `ContentScreen::drawSecondaryText()`, for a C-string or a `String`,
  and `drawSecondaryTextF()` write into the secondary content area, at a
  position relative to it. `drawText()` cannot: it stops at the bottom of the
  primary area, so the snippets `docs/ContentScreen.md` showed for the
  secondary area drew nothing.
- **UI:** `ContentScreen::confirm()` with `String`s has the default labels of
  the C-string form, and `confirmF(text)` takes them from flash.
  `LoggerScreen`, `TextFileViewer` and `BinaryFileViewer` can be constructed
  from a `String` or an `F()` string. For derived screens, `_setErrorState()`
  takes a C-string or a `String` and keeps a copy, so the message can be built
  at runtime.
- **UI:** `FileBrowser`: a subclass decides which files are listed by
  overriding the protected `_isValidFile()`, which is asked once for each file
  of a folder; folders are always listed. A file viewer leads back to a
  browser that is created anew, so such a subclass says how an object of its
  class is created: in its constructor it calls the protected
  `_setBrowserFactory()` with a function of the type `BrowserFactory`, which
  takes no arguments and returns a new one. Without it a plain `FileBrowser`
  comes back, with none of the overrides. `resetTextExtensions()` puts the
  built-in `log` and `txt` back, and `clearTextExtensions()` is documented as
  what it does: it empties the list.
- **UI:** for derived screens: `ContentScreen::_refreshContent()`,
  `_drawOverlayBand()`, `_restoreOverlayBand()`,
  `_restoreOverlayContent(top, height)`, which is told the rows that a band
  covered and that were cleared, `_findEnabledItem()` and
  `_stepEnabledItem()`; `ConsoleScreen::_setPagingBlocking()`.
- **UI:** for derived screens that step through a list:
  `ContentScreen::_itemActionOf()` says what an input asks of one
  (`ITEM_ACTION_ACTIVATE`, `ITEM_ACTION_BACK`, `ITEM_ACTION_PREVIOUS` or
  `ITEM_ACTION_NEXT`), along the axis the screen names, as `MenuScreen` and
  `ButtonScreen` now ask it. `_beginAction()` begins an `actionTaken()` whose
  menu button only leads back, and `_flashTextOrLog()` logs a flash text there
  was no memory to copy, once for a screen.
- **UI:** `ContentScreen::_drawTruncatedText()` draws a text cut to a width,
  from the left edge of a region or centred in it, without a copy on the
  heap; `textFit()` in `utils.h` is the rule it cuts by.
  `RenderTarget::isSmallSize(width, height)` is the small-display rule for
  code that has a size and no target.
- **UI:** `UIHints.h`: the control hints as `UIHint`, twelve from
  `UI_HINT_BACK`, `UI_HINT_MOVE` and `UI_HINT_SELECT` to `UI_HINT_ANY`, their
  texts in flash, and `UIHintSet` for a set of them. For derived screens,
  `ContentScreen::_drawFooterHints()` and `_syncFooterHints()` draw a footer
  from a set, `MenuScreen::_getMenuHints()` is the set of a menu as it
  stands, and `_setActivateHint()` changes what a menu says for SELECT, to
  `UI_HINT_OPEN` for one.
- **UI:** a menu that is longer than its page shows the selected item and the
  number of items at the right end of its header, as "n/N", on every display
  whose page does not hold the whole menu, 128x64 included; the title keeps
  clear of it. `ButtonScreen` draws a small triangle at an end of its bar
  while buttons lie beyond it, and a bar with room for one button says which
  of them it shows. A screen with a list of its own overrides
  `ContentScreen::_getListPosition()` and answers with a `ListPosition`.
- **UI:** `ContentScreen::_getHeaderText(buffer, size)` lets a subclass build
  the text its header shows in place of the title, as `FileBrowser` does with
  its path: whole up to 52 characters on 320 pixels, and its end behind "..."
  beyond that. A screen whose text has changed calls `_invalidateHeader()`,
  and the next `_refreshContent()` draws the header whole, the text and the
  list position laid out together.
- **UI:** `FileBrowser` tells its states apart. While "No SD card" or
  "Cannot open folder" is shown, SELECT reads the card again and the footer
  says "[S] Retry"; `reloadDirectory()` keeps the selected entry selected.
- **UI:** `alert()` and `confirm()` show their message whole. It breaks at
  spaces and at line feeds, and the band grows upwards by a line of text for
  each further line, on each display by as much as the message needs there
  and at most to the top of the content area; a message that needs more is
  drawn in text size 1, and only then does its last line end in "...". A
  confirmation keeps a message of one line between its labels and gives the
  labels the last row otherwise. A console cannot draw its text again and
  loses the rows a dialog rose over. `_pollButtons(buttons)` is the poll the
  dialogs wait on, for a dialog that a subclass draws.
- **UI:** the status line of `TextFileViewer` reads "Page 3/12  Col 11  Auto",
  or "3/12 C11 A" on a small display. A row whose line has text to the left
  of the view is marked "<" in the margin, and one whose line goes on to the
  right ">" over its last column; a small display has that ">" in its status
  line. `BinaryFileViewer` has a status line with the page, the offsets of
  the first and the last byte shown and the size of the file.
- **UI:** the paging prompt of a console counts down live, rounded up, so that
  5 seconds show 5, 4, 3, 2, 1, and says "Paused" while LEFT holds the
  timeout. A panel shows the longest of three forms it has room for:
  "Next in 5s - [<] Pause [>] Next" at 480 pixels, "5s [<] Pause [>] Next" at
  320, "5s [<]Pause [>]Next" at 240 and on small displays. A pending
  `setAutoForward()` fills the progress bar in twenty steps, unless the
  sketch has set the bar itself.
- **UI:** `uiChrome()` in `UITheme.h` returns the heights of the header, the
  footer and the progress bar, the text size of the title and the padding of
  a display, as a `UIChrome`; a display that is not small is short below
  `UI_SHORT_DISPLAY_HEIGHT`. `ConsoleScreen::_hasTextBackground()` tells a
  subclass whether text has a background of its own.
- **UI:** the console and the text viewer name the same things alike.
  `ConsoleScreen::setBackgroundColor()` sets the background under the name
  `TextFileViewer` has for it, and `TextFileViewer::setAutoPagingEnabled()`
  goes with `isAutoPagingEnabled()`; `setConsoleBackground()` and
  `setAutoPaging()` stay and do the same. The setters have getters:
  `getTextColor()`, `getBackgroundColor()` and `getTextSize()` on both,
  `getTabSize()` on the console. `ITEM_INDEX_BACK` names the -1 with which
  `MenuScreen` and `ButtonScreen` ask `_getSelectedMenuItemScreen()` and
  `_getSelectedButtonItemScreen()` where the menu button leads.
- **UI:** `UITexts.h`: what the file screens say of a card, a folder or a
  file, as `UIText`, thirteen texts from `UI_TEXT_LOADING` to
  `UI_TEXT_SHOWN_OF`, in flash. `uiText()` in `utils.h` hands one out as the
  `F()` forms of the screens take it, and `fileOpenText()` says which of them
  a file that did not open gets. None is longer than the 19 characters a
  240-pixel display has at text size 2. For derived screens,
  `ContentScreen::_drawContentMessage()` clears the content area and draws a
  text in its middle, as an error is drawn, for a screen that has no content
  to show.
- **UI:** the screens log the failures that left no trace. An error state
  logs one warning with the text it shows, and `FileBrowser` the folder it
  could not list, as a debug line. A back screen that its factory did not
  create is an error, and so are `alert()` and `confirm()` on a screen that
  is not open, where nothing is shown and `confirm()` answers
  `CONFIRM_LEFT`. `notifyF()` and `drawTextF()` log the copy they have no
  memory for, `setButtonItems()` with `String`s its list, and a
  `LoggerScreen` its buffer and the adapter of `asLogger()`. A text size or
  a tab size of 0 on a console warns and counts as 1. For derived screens,
  `Screen::_logName()` is the title for a log line, "Unknown" without one,
  and `_logAllocFailure()` logs an allocation that failed as an error.
- **Tests:** native tests for the version, `SDCard`, `UITheme.h`, the input
  kernel, the loggers and the hardware arithmetic (`make -C extras/test`),
  with pure helpers in `utils.h` such as `formatElapsedTime()`,
  `busStatus16()`, `videoColumns()`, `areaTextPosition()` and
  `isListedEntryName()`.
- **Tests:** `make -C extras/test SANITIZE=1` builds and runs the native tests
  with AddressSanitizer and UndefinedBehaviorSanitizer; CI runs them both
  ways. A ninth binary, `test_text`, covers the text helpers of `utils.h` and
  `FlashBuffer`, the others gained cases at the ends of their ranges, and a
  test is built again when a header of any of its sources changes.
- **Tests:** the rules behind the UI changes are pure helpers in `utils.h`,
  each written against its test first: `fitPathTail()`, `pathBaseName()`,
  `wrappedLine()`, `labelPairFit()`, `formatListPosition()`,
  `headerTextSize()`, `hexViewLayout()`, `percentOf()`, `pagePromptText()`
  and the hint sets, `menuHints()` among them; and `ringMakeRoom()`,
  `ringStored()` and `ringSlot()`, which keep the buffer of `LoggerScreen`.
- **Docs:** the Mega peripherals that share pins with the bus (Serial1,
  Serial2, Serial3 and several PWM pins) and cannot be used alongside the
  library, and the DRAM-refresh consequence of holding TEST* with the default
  `begin()`.
- **Docs:** "Back Navigation" in `docs/ContentScreen.md`; refresh timers, the
  LED and `tone()` in `docs/Model1.md`, which also says that
  `triggerInterrupt()` has not been seen to work on hardware.
- **Docs:** `docs/Troubleshooting.md` goes from what is seen to the check and
  the fix: a blank display, a silent serial monitor, missing log lines, the
  SD card, a Model 1 that does not answer, a sketch that builds another copy
  of the library, low memory and a missing display driver.
  `docs/Compatibility.md` states the board, the core and the versions of the
  dependencies the library is built with, each display provider with the
  Library Manager package of its driver, and what the repository says about
  the revisions of the shield.
- **Examples:** `examples/Logger/SDCardLogger`: an `SDCardLogger` with a
  checked `begin()` beside a `SerialLogger` in a `CompositeLogger`, with
  muting, a minimum level, timestamps and a retry on MENU after the card was
  taken out.
- **Examples:** `examples/UI/BinaryFileViewer/ComprehensiveBinaryFileViewer`:
  a menu of files that opens each in a subclass of `BinaryFileViewer`, with a
  way back, `goToPage()` on SELECT and the place in the file on the progress
  bar.
- **Examples:** the sketches use more of the library. `SettingsScreen` and
  `EnhancedTextFileViewer`, written and never opened, are reachable; SELECT is
  handled where the hardware tests walk the buttons; `SimpleRenderTargets`
  registers the serial mirror it describes; `ComprehensiveVideo` prints its
  32-character text through `set32CharacterLayout()`; `ComprehensiveModel1`
  reports every interrupt request as acknowledged, refused or timed out.
- **Project:** `CONTRIBUTING.md` (how to build and test, and why a compile
  needs `--library .` when a copy of the library is installed), `SECURITY.md`,
  issue forms for bug reports and feature requests, and a pull request
  template. `RELEASING.md` is the checklist of a release, with the steps to
  register the library with the Arduino Library Manager.
- **Project:** the build workflow names what it resolves (arduino-cli 1.4.1,
  `arduino:avr` 1.8.7, Arduino Lint 1.3.0, the ubuntu-24.04 image), is set to
  fail on a compiler warning in a file of this repository, and to report per
  example what a change does to flash and SRAM. `platformio.ini` pins its
  platform, Adafruit BusIO and SD as well.
- **Project:** `Shield/README.md` and `Case/README.md` say what the files of
  the shield and of the case are, which of them are sources and which are
  fabrication outputs, and that a sketch compiles none of them. A change to
  one of the three KiCad files shows as text in a diff.

### Changed

- Calls that reach the bus return `bool` where they returned `void`, false
  when the bus cannot be driven: `Video::cls()`, `scroll()` and its `print()`
  forms, `ROM::printROMContents()`, `Model1.printMemoryContents()`, the
  `Cassette` players and setters. Existing calls compile unchanged.
- The `String` forms of `info()`, `warn()`, `err()` and `debug()` on `ILogger`
  and `LoggerScreen`, and the `FileBrowser` constructor, `addTextExtension()`
  and `navigateToDirectory()`, take the `String` by value where they took a
  reference, as the project standard asks. Existing calls compile unchanged;
  the `String` is copied once more on its way in. The `Video::cls()` forms for
  a character array take `const char *`.
- Pointers the library only reads are pointers to `const`: the data of the
  block forms of `Model1.writeMemory()`, the pattern of `fillMemory()`, the
  melody and the durations of `Cassette::playSong()`, and the arrays of
  `setMenuItems()`, `setButtonItems()`, `setMenuItemsF()` and
  `setButtonItemsF()`. A `const` table can be passed to them. Queries that
  change nothing are `const`: in `Model1` the address predicates such as
  `isROMAddress()`, `getState()` and `getVersion()`; the conversions of
  `Video`; `ROM::getROMStartAddress()` and `getROMLength()`. Existing calls
  compile unchanged.
- `open()` of `FileBrowser`, `open()` and `actionTaken()` of
  `BinaryFileViewer` and `open()`, `close()`, `loop()` and `actionTaken()` of
  `TextFileViewer` are public, as `Screen` declares them. They were
  protected: a call through a pointer to one of the three did not compile,
  and the same call through a `Screen` pointer did.
- `Video`, `ROM`, `Keyboard` and `Cassette` log to the logger of `Model1` when
  they have none; a screen takes M1Shield's logger when it is constructed, and
  the active screen takes it from `M1Shield.setLogger()` when it has none.
- `Model1.begin(1)` and `begin(2)` log the interrupt function the sketch has
  to define, and `activateTestSignal()` without a refresh timer warns once.
- Notification text is black or white by the luminance of its background: on a
  colour panel a notification on red, blue or magenta has white text.
- A screen with a secondary content area draws it two pixels lower on a panel
  with borders, so that the two areas no longer share the rows of a border.
- `TextFileViewer` holds a page as one block (1100 bytes on 320x240 at text
  size 1, at most 4096) and ends a line cut at 512 characters in "...".
  `BinaryFileViewer` shows 8 bytes a row on 240 pixels and 4 on 128.
- The adapter of `LoggerScreen::asLogger()` is created by the first call,
  outlives its screen and is never freed; `asLogger()` returns `nullptr` when
  there is no memory for it.
- A log message is formatted once (`ILogger::LOG_MESSAGE_SIZE`, 255 bytes);
  `F()` lines keep 254 characters, not 127. Worst-case stack of
  `CompositeLogger.infoF()` into a `LoggerScreen` adapter and a
  `SerialLogger`: 671 bytes, down from 1211. The adapter takes a line that
  is formatted already without a second buffer.
- The level labels of the loggers and of `LoggerScreen` are one table in
  flash: static SRAM falls by 32 bytes in a sketch with a `SerialLogger` or an
  `SDCardLogger` and by 26 in one with a `LoggerScreen`.
- The formats of `getState()`, `printMemoryContents()` and `getVersion()`, the
  labels of the buses and the key names are in flash as well: a sketch that
  logs the state has 230 bytes more SRAM free.
- No bus cycle calls a logger, and the cycles keep their length, with one
  exception: in `ComprehensiveModel1` the two I/O cycles call the function
  that puts the address on the bus where the compiler had it inline, ten
  processor cycles more, as the cassette and video sketches always had it.
- `setMenuItemsF()` and `setButtonItemsF()` copy each label once, from flash
  into the block that keeps it: ten `F()` items take 11 allocations where
  they took 22, and 148 bytes of heap at their peak where they took 282.
- A redraw of a menu, a button screen, a footer, a notification, a dialog or
  the paging prompt takes nothing from the heap, where it made 1 to 21
  allocations. Text that has to fit a width is cut by one rule everywhere:
  whole when it fits, ending in "..." when it does not, the dots alone where
  only three characters fit, nothing where fewer do. `_truncateText()` stays
  for subclasses and follows that rule.
- Inside the library, with nothing for a sketch to change: code that could
  not run is gone from `src/`; `Display_SSD1306` and `Display_SH1106` share
  their base; the accessors and state packers of `Model1LowLevel` come from
  one list of the twelve signals; the buses, `Cassette`, `Keyboard` and `ROM`
  say once what they said several times; M1Shield releases a screen and its
  display target in one place each; `MenuScreen` and `ButtonScreen` read
  their input through one function, and `FileBrowser` walks a folder with
  one routine; the screens declare what they share in one way, and they and
  M1Shield log through one call that takes a null logger. The text helper
  alone takes 506 to 2154 bytes of flash out of each of the twelve UI
  sketches it was measured in.
- The example sketches are built alike: one preamble, the library included
  before the display provider, a source file beside the header for the
  classes that were written out inside one, private members with an
  underscore, and the addresses of the Model 1 from `M1MemoryMap.h`. In
  `examples/UI/ButtonScreen` the classes carry the names of their sketches,
  `SimpleButtonScreen` and `ComprehensiveButtonScreen`, and the screen that
  edits the settings is `SettingsButtonScreen`.
- The example sketches keep their text in flash: Serial and display output
  through `F()`, titles, menus, footers and dialogs through their `F()`
  forms, log lines through `infoF()` and its siblings. Static SRAM falls by
  2.8 to 3.0 KB in `ComprehensiveScreen` and `ComprehensiveMenu` and by about
  1 KB in `SimpleMenu`, `ComprehensiveM1Shield` and `CompositeLogger`. The
  step-by-step traces on Serial are gone; a user action still prints one
  line.
- The 61 READMEs of the examples are written again from their sketches, in
  one shape: what the sketch teaches and what it does, its controls, the
  hardware it needs, its output or its code, and where to read on.
- The reference pages of `Model1`, `Model1LowLevel`, `Video`, `Keyboard`,
  `ROM`, `Cassette`, `SDCard`, the four loggers, `M1Shield`, the display
  providers and the render classes are written again from the headers, on
  one page template, and their samples compile; so are those of the nine
  screens, from `Screen` to `BinaryFileViewer`, and the samples of
  `README.md` and of the project standard compile as well. The comments of
  the hardware layer and of the loggers say what the code does: the waits
  inside a bus cycle are 1.25, 1.75 and 5 us, counted from the compiled code,
  where 252 ns, 772 ns and 4 us stood. Those of the screens, of M1Shield and
  of the render classes do too, and the sketches build to the same code as
  before them: a console starts in `PAGING_WAIT_BOTH` and runs
  `_executeOnce()` 100 ms after it opened, where `PAGING_WAIT_TIMEOUT` and a
  second stood.
- `Code-Structure.md` lists every public and protected declaration of the
  headers with the signature it has there. This file runs from the newest
  entry to the oldest, under headings of one form, and its 2.0.0 entry says
  that 2.0.0 was never published and what it removed without a line.
- Every source file is indented with four spaces. Nine files of `src/` used
  two; the change is whitespace alone, and every sketch builds to the same
  code as before it. A new `.editorconfig` states this and the other
  conventions of the files: UTF-8, LF, a final newline, and the one tab that
  `keywords.txt` needs between a name and its class.
- An `SDCardLogger` takes 106 bytes of SRAM where it took 8. Without a
  display, `getGFX()` and `getDisplayProvider()` hand out objects that draw
  nothing: 80 bytes of SRAM when a sketch reaches one, 120 with both. A
  `Display_SSD1306` sketch on SPI links `Wire` as well, which costs 45 bytes
  of SRAM.
- What the additions cost a sketch that does not call them: 44 to 142 bytes of
  flash in the UI examples for the error text a screen can now own, about 280
  bytes of flash in a sketch with a `SerialLogger` for the timestamp code, 2
  bytes of SRAM in a sketch with a `FileBrowser` and one byte for each `Video`
  object.
- What the UI changes cost in flash: 1.0 to 1.3 KB in a sketch with a menu, a
  button bar or a file browser and 0.6 to 0.9 KB in any other with a
  `ContentScreen` for the list position, 0.2 to 0.3 KB for the title sizes,
  1.9 KB in `SimpleFileBrowser` for its path and its states, 1.4 KB in
  `SimpleBinaryFileViewer` for its status line. In SRAM: the list position
  takes 2 bytes in each object of a class derived from `ContentScreen`, it
  and the header text 4 for each such class, the countdown 2 in each
  `ConsoleScreen`, the repeat 10 in M1Shield, and the index of its pages 144
  in each `TextFileViewer`.
- What an object of a screen takes, in bytes as the compiler counts them, and
  what it took in 2.0.0: `ContentScreen` 45 (34), `MenuScreen` 50 (39),
  `ButtonScreen` 47 (36), `ConsoleScreen` 100 (89), `LoggerScreen` 117 (106),
  `FileBrowser` 91 (66), `TextFileViewer` 244 (78) and `BinaryFileViewer` 72
  (86); `Screen` stays at 7. The reference page of each class states its
  number.
- The texts of the file screens and of the menus that moved into flash, and
  the state that moved out of static variables into the objects, lower static
  SRAM by 4 to 30 bytes in 17 of the examples, by 80 in `SimpleFileBrowser`
  and by 124 in `ComprehensiveFileBrowser`; no example gained any.
- The 37 example sketches that were there before, compiled with everything
  above: 1,219,876 bytes of flash in total (was 1,081,364, +12.8%) and 49,788
  of static SRAM (was 64,943, -23.3%). Most of the SRAM that came back is the
  text the sketches moved into flash.

## 2.0.0 - 30 August 2026 - Correctness Sweep and Multi-Target Rendering

2.0.0 was never tagged or published. It is a whole-codebase review, together
with the render-target work, which was first filed in the 1.4.0 entry below.

### Breaking

- `DisplayProvider::name()`, `width()` and `height()` are now `getName()`,
  `getScreenWidth()` and `getScreenHeight()`, matching `RenderTarget` and
  `M1Shield`. A `DisplayProvider` implemented outside this library needs the
  same rename.
- `ILogger`'s `String` overloads take the message, not a format string, and no
  longer accept variadic arguments. `logger->info(String("x %d"), n)` becomes
  `logger->info("x %d", n)` or `logger->infoF(F("x %d"), n)`.
- `ConsoleScreen::refresh()` is now `clearScreen()` and
  `FileBrowser::refresh()` is now `reloadDirectory()`. Both shadowed the
  non-virtual `Screen::refresh()` with different meanings.
- `Model1`'s memory and I/O mutators return `bool` instead of `void`. Existing
  calls still compile; the return value is now available.
- `FileEntry` is no longer a namespace-scope type; it is private to
  `FileBrowser`.
- `ConsoleScreen::isPagingWaiting()` is gone. `isWaitingForPaging()` replaces
  it; the two returned the same value.
- The two-argument `asmWait(outerLoopCount, innerLoopCount)` of `utils.h` is
  gone, without a replacement. The one-argument `asmWait(wait)` remains.
- `Model1.h` and `FileBrowser.h` no longer include `M1Shield.h`, as both did
  in 1.4.0. `Video.h`, `ROM.h`, `Keyboard.h` and `Cassette.h` include
  `Model1.h`, so a sketch that got `M1Shield.h` through any of the six has to
  include it itself.
- The include guards of `FileBrowser.h`, `TextFileViewer.h`,
  `BinaryFileViewer.h` and `Model1LowLevel.h` are `FILE_BROWSER_H`,
  `TEXT_FILE_VIEWER_H`, `BINARY_FILE_VIEWER_H` and `MODEL1_LOW_LEVEL_H`; they
  were `FILEBROWSER_H`, `TEXTFILEVIEWER_H`, `BINARYFILEVIEWER_H` and
  `MODEL1_LOWLEVEL_H`. A sketch that tests one of these macros has to rename.

### Fixed

- Arduino `String`s are no longer used as printf format strings, so an SD
  filename containing `%` cannot make the logger read the stack.
- The chunked memory walks terminate instead of wrapping at 65536:
  `printMemoryContents()` no longer hangs, and `dumpMemoryToSD()` no longer
  runs until the card fills.
- `ConsoleScreen`'s auto-forward no longer uses the screen after `setScreen()`
  has deleted it.
- `FileBrowser::setTextExtensions()` and `addTextExtension()` no longer write
  past their array when a capacity grow fails.
- `Video::read()` no longer allocates zero bytes and writes a kilobyte into it.
- `MenuScreen::setMenuItems()` keeps its slots consecutive, so trailing items
  are neither lost nor leaked.
- `restrictToRoot` compares whole path components and collapses `..`, so
  `/logs` no longer contains `/logsecret`.
- A missing SD card leaves a screen with an error on it rather than a frozen
  panel no button reaches.
- Button debounce actually debounces, and the joystick fires once per direction
  with auto-repeat instead of once per `loop()`.
- Notifications, alerts and confirmations appear on the monochrome OLEDs
  instead of being suppressed -- `confirm()` no longer answers itself.
- The hex viewer's colours are converted once, not twice, so it is no longer
  black on black on a monochrome panel.
- Both file viewers draw at the right offset, and `setTextSize()` recomputes
  the page count.
- Per-target render state no longer leaks between panels.
- `Model1::end()` stops the refresh ISR and locks the bus before releasing it,
  and releases TEST*.
- `ConsoleScreen` stored colours already converted for one display and then
  used them raw, so console and logger text was invisible on monochrome
  panels; `_consoleBgColor` was converted twice, rendering a white background
  black. Colours are now stored raw and converted at draw time.
- `MenuScreen::refreshMenu()` bracketed `_drawContent()` in an SPI transaction
  that `_drawContent()` already opened, closing it early and then ending it
  twice.
- `ContentScreen::notify()` drew the notification without pushing it, so
  notifications never appeared on buffered (OLED) panels.
- `ConsoleScreen` could push the display from inside an open bulk-write
  transaction when paging triggered mid-write.
- `LoggerScreen` defaulted its timestamp setting from the display size in its
  constructor, before any display was known - a globally declared logger
  always disabled timestamps. The default now runs in `open()` and never
  overrides an explicit `setTimestampEnabled()`.
- `TextFileViewer::open()` drew the screen before loading the file, so the
  first frame showed an empty page.
- `TextFileViewer` drew its footer background without converting the colour.

### Added

- Completed the render target abstraction introduced alongside
  `RenderManager`. `RenderTarget` now declares the drawing surface itself -
  `getGFX()`, `getScreenWidth()`, `getScreenHeight()`, `convertColor()` and
  `display()` - so targets are genuinely interchangeable rather than only
  nameable.
- `RenderManager::displayAll()` pushes every enabled target, and
  `M1Shield.display()` now goes through it; `getPrimaryRenderTarget()` names
  target 0.
- `M1Shield`'s display accessors read through the primary render target
  instead of the display provider, so the seam is load-bearing rather than
  decorative.
- `DisplayRenderTarget` takes its `DisplayProvider` by reference, removing a
  `getGFX()` path that deliberately returned a dereferenced null pointer.
- `isSmallDisplay()` lives once, on `RenderTarget`.
- Screens keep calling `M1Shield.getGFX()` and `M1Shield.display()`; no screen
  code changes.
- The UI framework now draws to every registered render target, not just the
  primary. `RenderManager` tracks which target is being drawn; `M1Shield`'s
  `getGFX()`, `getScreenWidth()`, `getScreenHeight()` and `convertColor()`
  resolve to it. Because every draw call already went through those
  accessors, the whole framework and every existing sketch became
  multi-target aware with no call-site changes.
- `M1Shield::renderAll()` runs a drawing operation once per enabled target.
  Public, so sketches can mirror their own partial redraws. Nested calls draw
  once against the target already nominated.
- `M1Shield::addDisplay()` initializes an additional panel on its own pins and
  registers it, refusing a panel that fails to initialize or that shares the
  primary's reset pin.
- `isSmallDisplay()` reads the active target, so a UI mirrored onto a smaller
  panel picks up the small header, footer and progress bar automatically.
- `RenderTarget::setEnabled()` now does something - a disabled target is
  neither drawn nor pushed. Target 0 remains the layout authority whether or
  not it is enabled.
- `examples/UI/RenderTargets` demonstrates a second panel and a custom
  serial-mirror target.
- Drawing to every registered render target costs 2 bytes of SRAM and roughly
  1.5 KB of flash. Draw time scales with the number of enabled targets.

### Changed

- The eight SPI TFT providers share a template base; `AddressBus` and `DataBus`
  share a CRTP base; the flash-string copy idiom, the item scan and the text
  truncation each live in one place.
- CI pins every action to a commit SHA and every library to a version, and runs
  with a read-only token.
- Native tests cover the chunk and path arithmetic as well as `RenderManager`.

## 1.4.0 - 19 September 2025 - FileBrowser and File Viewer Updates

- **NEW FEATURE**: Added FileBrowser class for comprehensive SD card file and directory browsing
  - **MenuScreen-based**: Built on MenuScreen framework for consistent navigation and pagination
  - **Dynamic Memory Management**: Uses dynamic arrays that grow as needed, no fixed limits
  - **Unified Constructor**: Single constructor with intelligent parameter handling supports all usage patterns
  - **Directory Navigation**: Full directory traversal with ".." entries and optional root restrictions
  - **File Type Detection**: Automatic file type recognition and appropriate viewer selection
  - **Smart Path Parsing**: Automatically parses full file paths into directory and filename components
  - **Pre-selection Support**: Can pre-select and scroll to specific files upon opening
  - **Configurable Extensions**: Customizable text file extensions for TextFileViewer integration
  - **Arduino Compatible**: No std::vector dependencies, optimized for embedded systems
- **NEW FEATURE**: Added TextFileViewer and BinaryFileViewer integration with FileBrowser
  - **Automatic Selection**: FileBrowser automatically opens appropriate viewer based on file extension
  - **Cross-References**: File viewer examples include helpful comments suggesting FileBrowser for browsing
  - **Seamless Integration**: Viewers work together to provide complete file management solution
- **NEW FEATURE**: Added dedicated SELECT button support throughout the UI framework
  - **Hardware Support**: New BUTTON_SELECT action type with full M1Shield hardware integration and debouncing
  - **Improved Navigation**: SELECT button now handles item selection in MenuScreen and ButtonScreen
  - **Consistent UX**: Unified selection behavior across all UI components using dedicated select action
  - **Input Refinement**: Menu navigation now uses SELECT for item activation, improving user experience
- **HARDWARE UPDATE**: Updated M1Shield pin assignments for new hardware revision
  - **Pin Remapping**: Updated button pins (MENU: 41, SELECT: 40, directional: A8-A11), LED pins (10-13), display pins
  - **Enhanced Features**: Added buzzer support (pin 4) and SD card support (pin 49) with dedicated methods
  - **SD Card Detection**: Added `isSDCardInserted()` method for automatic SD card detection and initialization
  - **Cassette Interface**: Updated cassette remote pins (CR1: 43, CR2: 42) with improved safety warnings
  - **Display Support**: Updated TFT reset pin (38) and chip select configuration for better display compatibility
- **BEHAVIOR IMPROVEMENT**: Refined UI input handling for better user experience
  - **MenuScreen**: Changed from directional button selection to dedicated SELECT button for item activation
  - **ButtonScreen**: Updated to use SELECT button for horizontal button activation instead of vertical navigation
  - **ConsoleScreen**: Simplified exit behavior to only use MENU button (removed LEFT button exit)
- **HARDWARE IMPROVEMENT**: Updated low-level pin configuration for new hardware revision
  - **Signal Mapping**: Updated MUX (Port H/Pin 16), WR (Port J/Pin 15), OUT (Port J/Pin 14) pin assignments
  - **Configuration Cleanup**: Removed deprecated CR1/CR2 port configuration entries
  - **Compatibility**: Maintains backward compatibility through software abstraction layer
- **HARDWARE FIX**: Corrected `PIN_WR_ON` / `PIN_WR_OFF` definitions in `port_config.h`
  - **Signal Deassertion**: `PIN_WR_OFF` was defined identically to `PIN_WR_ON`, so the WR strobe could not be deasserted through the mask; it is now the complement
- **HARDWARE**: Added shield PCB (KiCad) and enclosure (STL) design files under `Shield/` and `Case/`
- **STABILITY**: Fixed two crashes reachable through ordinary use
  - **Screen Dispatch**: `M1Shield::loop()` dispatched to `_screen` after `setScreen()` may have cleared it, so opening a file the viewer could not read jumped through a null vtable pointer
  - **Binary Viewer**: `BinaryFileViewer` kept a non-zero buffer size after a failed allocation, so the next page turn passed a null destination to `File::read()`
  - **Allocation Checks**: `FileBrowser` and `TextFileViewer` now check `new[]` results before writing through them, and `FileBrowser` no longer overruns its array on directories with more than 255 visible entries
- **FIX**: Corrected several functions that produced wrong results
  - **`Model1::fillMemory()`**: No longer writes one byte past the region; its fourth parameter is now named `length_in_bytes` in the header to match the implementation, which has always treated it as a byte count rather than an end address
  - **`Video::setX()` / `setY()`**: A cursor at exactly the viewport width or height was accepted, placing subsequent output outside video RAM
  - **`Video` tab expansion**: Tabs advanced by the distance past the previous tab stop instead of the distance to the next one
  - **Diagonal Joystick Input**: `MenuScreen` and `ButtonScreen` compared signed joystick offsets rather than magnitudes, so three of the four diagonal directions resolved to the wrong axis
  - **`TextFileViewer::nextPage()`**: Underflowed on a file with no pages
  - **Layout Math**: Clamped unsigned subtractions in `MenuScreen` rows and the `ContentScreen` confirm dialog that underflowed on narrow displays and defeated text truncation
  - **`ButtonScreen::refreshButtons()`**: Now pushes the framebuffer, so navigation is visible on SSD1306 and SH1106 panels
- **FIX**: `M1ShieldClass::begin()` was declared but never defined, so sketches calling the no-argument overload failed to link
  - **Standard Entry Point**: `begin()` is the library's no-argument initialization entry point and performs the display-independent setup; `begin(DisplayProvider&)` now calls it first
  - **Failure Handling**: `begin(DisplayProvider&)` no longer adopts a display provider whose `create()` failed
- **PACKAGING**: `library.properties` now declares its dependencies via `depends=`; previously an Arduino IDE install pulled in nothing, not even Adafruit GFX
- **PACKAGING**: `architectures` narrowed from `*` to `avr`, with an `#error` in `port_config.h` naming the ATmega2560 requirement instead of failing deep inside the port macros
- **DOCUMENTATION**: Corrected API names that never existed, including `Model1.readByte()`/`writeByte()` in the README quickstart, `M1Shield.processInput()`/`updateScreen()`/`renderScreen()`, and `beginWithDisplay()`/`updateDisplay()`
- **DOCUMENTATION**: `docs/MenuScreen.md` examples no longer cache child screens as members and delete them in the menu destructor; `setScreen()` takes ownership and deletes the outgoing menu, so that pattern freed the screen being activated

## 1.3.2 - 21 August 2025 - LoggerScreen Buffer Feature

- **NEW FEATURE**: Added rotational logging buffer to LoggerScreen
- **NEW METHODS**:
  - `setLogBufferSize(uint16_t size)` - Configure buffer size (0 = disabled)
  - `getLogBufferSize()`, `clearLogBuffer()`, `getLogBufferCount()` - Buffer management
- **BEHAVIOR**: Buffered entries automatically replay when screen opens
- **MEMORY**: Dynamic allocation, zero overhead when disabled

## 1.3.1 - 21 August 2025 - Updated Release

- **NEW FEATURE**: Added ButtonScreen class for horizontal button navigation
- **NEW FEATURE**: Added secondary content area support to ContentScreen
- **METHOD NAMING**: Updated layout getters for consistency: `_getHeaderY()` -> `_getHeaderTop()`, `_getFooterY()` -> `_getFooterTop()`, `_getProgressBarY()` -> `_getProgressBarTop()`

## 1.3.0 - 20 August 2025 - Updated Release

- **NEW FEATURE**: Added `getStateData()` method to Model1 class for efficient packed state access
  - Returns complete TRS-80 system state in a single 64-bit value
  - Byte-aligned bit layout for optimal performance and accessibility
  - Includes address bus (16 bits), data bus (8 bits), memory control signals (8 bits), and system signals (8 bits)
  - Provides efficient alternative to string-based state reporting
- **NEW FEATURE**: Added `getStateConfigData()` method for pin configuration state access
  - Returns complete pin direction configuration in a single 64-bit value
  - Same bit layout as getStateData() but reports INPUT/OUTPUT pin configurations
  - Available in both Model1 and Model1LowLevel classes
  - Enables efficient monitoring of pin direction changes
- **ARCHITECTURE IMPROVEMENT**: Model1LowLevel is now the authoritative source for state data
  - Implementation moved from Model1 to Model1LowLevel for consistency
  - Model1.getStateData() and Model1.getStateConfigData() delegate to Model1LowLevel
  - Ensures single source of truth for low-level state access
- **NEW FEATURE**: Added auto-forward functionality to ConsoleScreen for automated navigation
  - Auto-forward automatically triggers actionTaken(BUTTON_MENU) after \_executeOnce() completes
  - Configurable delay (default 5 seconds) before auto-forward activates
  - User interaction cancels pending auto-forward to maintain user control
  - Disabled by default - must be explicitly enabled with setAutoForward()
- **UI IMPROVEMENT**: Updated MenuScreen button behavior for better navigation
  - LEFT button now performs selection action (same as joystick press and RIGHT)
  - MENU button is now the only way to exit menus (no more RIGHT accepted for it)
- **NEW FEATURE**: Added TRS-80 Model I cassette interface support to M1Shield
  - **WARNING: ADVANCED FEATURE**: Direct access to cassette remote control (CR1/CR2) and audio interface
  - Cassette remote methods: `setCR1Mode()`, `setCR2Mode()`, `writeCR1()`, `writeCR2()`, `readCR1()`, `readCR2()`
  - Audio interface methods: `writeCassetteIn()` (Arduino>Model I), `readCassetteOut()` (Model I>Arduino)
  - **SAFETY WARNING**: Incorrect usage can damage Arduino - CR1/CR2 may be connected. Setting them both to write in different values (HIGH/LOW) may result in a short.
  - Pin assignments: CR1 (pin 2), CR2 (pin 3), Cassette Input (A14), Cassette Output (A15)
- **UI ENHANCEMENT**: Added paging pause/resume functionality to ConsoleScreen
  - **LEFT button**: Pauses automatic timeout countdown indefinitely for extended reading time
  - **RIGHT button**: Immediately skips to next page, or continues from pause state
  - **Smart messages**: Context-aware prompts show available actions based on current state
  - **Pause persistence**: Timeout can be paused indefinitely until user resumes
  - Works in both `PAGING_WAIT_TIMEOUT` and `PAGING_WAIT_BOTH` modes
- **NEW FEATURE**: Added notification system to ContentScreen for user feedback
  - **Temporary messages**: Notifications replace footer area with yellow background and black text
  - **Auto-expiration**: Configurable duration (default 3 seconds) with automatic footer restoration
  - **Memory efficient**: `notify()` for dynamic text, `notifyF()` for FlashString static text
  - **Manual control**: `isNotificationActive()` to check state, `dismissNotification()` for early dismissal
  - Complete API: `notify()`, `notifyF()`, `isNotificationActive()`, `dismissNotification()`
- **NEW FEATURE**: Added blocking alert and confirmation dialog system to ContentScreen
  - **Alert dialogs**: `alert()` and `alertF()` for critical messages requiring acknowledgment (cyan background)
  - **Confirmation dialogs**: `confirm()` and `confirmF()` for user decision prompts (magenta background)
  - **Blocking execution**: Functions halt program flow until user responds with LEFT/RIGHT buttons
  - **Visual design**: Magenta background with black text for high attention and urgency
  - **Custom button labels**: Configurable left/right button text (default: "Cancel"/"OK")
  - **Return values**: `CONFIRM_LEFT`/`CONFIRM_RIGHT` enum for decision handling
  - **Memory efficient**: FlashString variants available for static text
  - **Multi-step workflows**: Chainable dialogs for complex confirmation sequences
  - **Safe defaults**: Graceful handling on small displays and allocation failures
  - **Performance optimized**: Only redraws footer area when dialogs close (not entire screen)
- Added `refreshMenu()` method to MenuScreen class for efficient menu content updates

## 1.2.3 - 16 August 2025 - Updated Release

- **MAJOR**: Added comprehensive FlashString (F() macro) support across UI classes for memory efficiency
  - Added FlashString variants for ContentScreen: `setTitleF()`, `setButtonItemsF()`, `drawTextF()`
  - Added FlashString variants for MenuScreen: `setMenuItemsF()`, `_getMenuItemConfigValueF()`
  - Enhanced ILogger with FlashString methods: `infoF()`, `warnF()`, `errF()` with variadic format support
  - Added variadic format support to existing String methods: `info()`, `warn()`, `err()`
- **MAJOR**: Added comprehensive console paging functionality to ConsoleScreen
  - New paging modes: Timeout, Button, Both, Off
  - Page status display and user prompts
- **BEHAVIOR CHANGE**: ConsoleScreen paging is now **blocking** for print operations
  - `print()`, `println()`, and `write()` methods block execution during paging waits
  - User input continues to be processed during blocked operations
  - Ensures sequential output order and prevents message loss
  - **Any button press** can continue paging (all buttons + joystick)
- **BREAKING CHANGE**: Removed M1TerminalScreen class and comprehensive demo examples
- **BREAKING CHANGE**: Moved low-level hardware access to dedicated Model1LowLevel class
- **API IMPROVEMENT**: Made various methods public for better accessibility across Screen classes
- Added `keyName()` method to KeyboardChangeIterator for human-readable key names
- General code cleanup, warning fixes, and improved method accessibility

## 1.2.2 - 28 July 2025 - Updated Release

- Added Display_SSD1306 provider for monochrome OLED displays (128x64)
- Added Display_ST7789_320x170 provider for wide landscape format displays
- Added Display_SH1106 provider for monochrome SH1106 OLED displays (128x64)
- Added Display_ST7789_320x240 (renamed from Display_ST7789) provider for alternative landscape format displays

## 1.2.1 - 28 July 2025 - Updated Release

- Added LoggerScreen with ILogger compatibility through adapter pattern
- Added CompositeLogger for multi-destination logging
- Added SerialLogger for Serial Monitor integration
- **BREAKING CHANGE**: LoggerScreen now requires `screen->asLogger()` when used with CompositeLogger instead of passing the screen directly

## 1.2.0 - 26 July 2025 - Updated Release

- Adding M1Sheild and Screen implementations
  - Screen
  - ContentScreen
  - ConsoleScreen
  - MenuScreen
  - M1TerminalScreen
- Adding the ability to request TEST signal state

## 1.1.0 - 22 July 2025 - Updated Release

- Adding Print features to Video class

## 1.0.0 - 22 July 2025 - Initial Release

- General cleanup of the codebase

## 0.9.2 - 27 September 2024 - Initial Version

- General cleanup of the codebase

## 0.9.1 - 16 September 2024 - Initial Version

- General cleanup of the codebase
- Adding Arduino library pattern
- Adding cassette interface

## 0.9.0 - 23 June 2024 - Initial Version

This is the initial version written by Ven Reddy
