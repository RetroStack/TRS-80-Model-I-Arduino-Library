# TRS-80 Model 1 - Arduino Library - Changelog

## 2.1.0 - 21 November 2026 - Second Sweep: Correctness, Completion and Usability

A second whole-codebase review, following the one that produced 2.0.0. It
covers twelve areas: dead code, documentation, messages, duplication,
structure, bugs, logging, UI usability, inconsistencies, support, partly
implemented features and security.

### Fixed

- `Model1.getVersion()`, `getVersionMajor()`, `getVersionMinor()` and
  `getVersionRevision()` reported 1.4.0 in the 2.0.0 release. They now report
  the library's version, and a test fails when the source and
  `library.properties` disagree.
- `docs/PinMapping.md` mapped the data bus and every control signal to pins
  the library does not use; wiring by it would have connected the wrong lines.
  The tables are regenerated from `port_config.h` and checked against the
  shield netlist.
- `docs/M1Shield.md` gave pins 2 and 3 for CR1 and CR2 (those are RAS* and
  CAS*; the cassette remote pins are 43 and 42) and stated the short-circuit
  warning the wrong way round.
- The samples in `docs/Model1LowLevel.md` drove the address bus, the data bus
  and RD*/WR* without taking the bus with TEST* first.
- CI: the example job failed on every run because three sketches selected a
  panel whose driver the job did not install, and Arduino Lint failed on a
  tracked `.development` file and on a Library Manager check that only applies
  to libraries already in the index.

### Added

- `M1Version.h`: `M1_VERSION_MAJOR`, `M1_VERSION_MINOR`, `M1_VERSION_REVISION`
  and `M1_VERSION` (one comparable number), available at compile time.
  `Model1.h` and `M1Shield.h` include it.
- Documentation of the Mega peripherals that share pins with the bus
  (Serial1, Serial2, Serial3 and several PWM pins) and cannot be used alongside
  the library, and of the DRAM-refresh consequence of holding TEST* with the
  default `begin()`.

## 23rd June 2024 - Initial Version (0.9)

This is the initial version written by Ven Reddy

## 16th September 2024 - Initial Version (0.9.1)

- General cleanup of the codebase
- Adding Arduino library pattern
- Adding cassette interface

## 27th September 2024 - Initial Version (0.9.2)

- General cleanup of the codebase

## 22th July 2025 - Initial Release (1.0.0)

- General cleanup of the codebase

## 22th July 2025 - Updated Release (1.1.0)

- Adding Print features to Video class

## 26th July 2025 - Updated Release (1.2.0)

- Adding M1Sheild and Screen implementations
  - Screen
  - ContentScreen
  - ConsoleScreen
  - MenuScreen
  - M1TerminalScreen
- Adding the ability to request TEST signal state

## 28th July 2025 - Updated Release (1.2.1)

- Added LoggerScreen with ILogger compatibility through adapter pattern
- Added CompositeLogger for multi-destination logging
- Added SerialLogger for Serial Monitor integration
- **BREAKING CHANGE**: LoggerScreen now requires `screen->asLogger()` when used with CompositeLogger instead of passing the screen directly

## 28th July 2025 - Updated Release (1.2.2)

- Added Display_SSD1306 provider for monochrome OLED displays (128x64)
- Added Display_ST7789_320x170 provider for wide landscape format displays
- Added Display_SH1106 provider for monochrome SH1106 OLED displays (128x64)
- Added Display_ST7789_320x240 (renamed from Display_ST7789) provider for alternative landscape format displays

## 16th August 2025 - Updated Release (1.2.3)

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

## 20th August 2025 - Updated Release (1.3.0)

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

## 21st August 2025 - Updated Release (1.3.1)

- **NEW FEATURE**: Added ButtonScreen class for horizontal button navigation
- **NEW FEATURE**: Added secondary content area support to ContentScreen
- **METHOD NAMING**: Updated layout getters for consistency: `_getHeaderY()` → `_getHeaderTop()`, `_getFooterY()` → `_getFooterTop()`, `_getProgressBarY()` → `_getProgressBarTop()`

## 21st August 2025 - LoggerScreen Buffer Feature (1.3.2)

- **NEW FEATURE**: Added rotational logging buffer to LoggerScreen
- **NEW METHODS**:
  - `setLogBufferSize(uint16_t size)` - Configure buffer size (0 = disabled)
  - `getLogBufferSize()`, `clearLogBuffer()`, `getLogBufferCount()` - Buffer management
- **BEHAVIOR**: Buffered entries automatically replay when screen opens
- **MEMORY**: Dynamic allocation, zero overhead when disabled

## 30th August 2026 - Correctness Sweep and Multi-Target Rendering (2.0.0)

A whole-codebase review, and the first release to carry the render-target work
-- which had been sitting unreleased inside the 1.4.0 entry below since
September 2025.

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

### Changed

- The eight SPI TFT providers share a template base; `AddressBus` and `DataBus`
  share a CRTP base; the flash-string copy idiom, the item scan and the text
  truncation each live in one place.
- CI pins every action to a commit SHA and every library to a version, and runs
  with a read-only token.
- Native tests cover the chunk and path arithmetic as well as `RenderManager`.

- **NEW FEATURE**: Completed the render target abstraction introduced alongside `RenderManager`
  - **Real Interface**: `RenderTarget` now declares the drawing surface itself - `getGFX()`, `getScreenWidth()`, `getScreenHeight()`, `convertColor()` and `display()` - so targets are genuinely interchangeable rather than only nameable
  - **Fan-out**: `RenderManager::displayAll()` pushes every enabled target, and `M1Shield.display()` now goes through it; `getPrimaryRenderTarget()` names target 0
  - **Delegation**: `M1Shield`'s display accessors read through the primary render target instead of the display provider, so the seam is load-bearing rather than decorative
  - **Non-nullable Provider**: `DisplayRenderTarget` takes its `DisplayProvider` by reference, removing a `getGFX()` path that deliberately returned a dereferenced null pointer
  - **Single Rule**: `isSmallDisplay()` lives once, on `RenderTarget`
  - **Unchanged for Screens**: screens keep calling `M1Shield.getGFX()` and `M1Shield.display()`; no screen code changes
- **NEW FEATURE**: The UI framework now draws to every registered render target, not just the primary
  - **Active Target**: `RenderManager` tracks which target is being drawn; `M1Shield`'s `getGFX()`, `getScreenWidth()`, `getScreenHeight()` and `convertColor()` resolve to it. Because every draw call already went through those accessors, the whole framework and every existing sketch became multi-target aware with no call-site changes
  - **`M1Shield::renderAll()`**: runs a drawing operation once per enabled target. Public, so sketches can mirror their own partial redraws. Nested calls draw once against the target already nominated
  - **`M1Shield::addDisplay()`**: initializes an additional panel on its own pins and registers it, refusing a panel that fails to initialize or that shares the primary's reset pin
  - **Per-target Layout**: `isSmallDisplay()` reads the active target, so a UI mirrored onto a smaller panel picks up the small header, footer and progress bar automatically
  - **Runtime Switching**: `RenderTarget::setEnabled()` now does something - a disabled target is neither drawn nor pushed. Target 0 remains the layout authority whether or not it is enabled
  - **Example**: `examples/UI/RenderTargets` demonstrates a second panel and a custom serial-mirror target
  - **Cost**: 2 bytes of SRAM and roughly 1.5 KB of flash. Draw time scales with the number of enabled targets
- **FIX**: `ConsoleScreen` stored colours already converted for one display and then used them raw, so console and logger text was invisible on monochrome panels; `_consoleBgColor` was converted twice, rendering a white background black. Colours are now stored raw and converted at draw time
- **FIX**: `MenuScreen::refreshMenu()` bracketed `_drawContent()` in an SPI transaction that `_drawContent()` already opened, closing it early and then ending it twice
- **FIX**: `ContentScreen::notify()` drew the notification without pushing it, so notifications never appeared on buffered (OLED) panels
- **FIX**: `ConsoleScreen` could push the display from inside an open bulk-write transaction when paging triggered mid-write
- **FIX**: `LoggerScreen` defaulted its timestamp setting from the display size in its constructor, before any display was known - a globally declared logger always disabled timestamps. The default now runs in `open()` and never overrides an explicit `setTimestampEnabled()`
- **FIX**: `TextFileViewer::open()` drew the screen before loading the file, so the first frame showed an empty page
- **FIX**: `TextFileViewer` drew its footer background without converting the colour


## 19th September 2025 - FileBrowser and File Viewer Updates (1.4.0)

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