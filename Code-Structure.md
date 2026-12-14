# Code Structure Reference

This document provides a comprehensive reference of all classes and functions available in the TRS-80 Model1 library.

## Table of Contents

The list groups the sections by layer, which is not the order they stand in.

- [Repository Layout](#repository-layout)
- The shield, its displays and its input
  - [M1ShieldClass (M1Shield.h)](#m1shieldclass-m1shieldh)
  - [RenderTarget (RenderTarget.h)](#rendertarget-rendertargeth)
  - [RenderManager (RenderManager.h)](#rendermanager-rendermanagerh)
  - [DisplayRenderTarget (DisplayRenderTarget.h)](#displayrendertarget-displayrendertargeth)
  - [DisplayProviderBase (DisplayProviderBase.h)](#displayproviderbase-displayproviderbaseh)
  - [DisplayProviderTFT (DisplayProviderTFT.h)](#displayprovidertft-displayprovidertfth)
  - [DisplayProviderMono (DisplayProviderMono.h)](#displayprovidermono-displayprovidermonoh)
  - [DisplayProvider (DisplayProvider.h)](#displayprovider-displayproviderh)
  - [Input Kernel (InputKernel.h)](#input-kernel-inputkernelh)
- The screens
  - [Screen (Screen.h)](#screen-screenh)
  - [ContentScreen (ContentScreen.h)](#contentscreen-contentscreenh)
  - [MenuScreen (MenuScreen.h)](#menuscreen-menuscreenh)
  - [ButtonScreen (ButtonScreen.h)](#buttonscreen-buttonscreenh)
  - [ConsoleScreen (ConsoleScreen.h)](#consolescreen-consolescreenh)
  - [TextFileViewer (TextFileViewer.h)](#textfileviewer-textfileviewerh)
  - [BinaryFileViewer (BinaryFileViewer.h)](#binaryfileviewer-binaryfileviewerh)
  - [FileBrowser (FileBrowser.h)](#filebrowser-filebrowserh)
  - [LoggerScreen (LoggerScreen.h)](#loggerscreen-loggerscreenh)
  - [UI Hints (UIHints.h)](#ui-hints-uihintsh)
  - [UI Texts (UITexts.h)](#ui-texts-uitextsh)
  - [UI Theme (UITheme.h)](#ui-theme-uithemeh)
- The Model I
  - [Model1Class (Model1.h)](#model1class-model1h)
  - [Keyboard (Keyboard.h)](#keyboard-keyboardh)
  - [KeyboardChangeIterator (KeyboardChangeIterator.h)](#keyboardchangeiterator-keyboardchangeiteratorh)
  - [Video (Video.h)](#video-videoh)
  - [Cassette (Cassette.h)](#cassette-cassetteh)
  - [ROM (ROM.h)](#rom-romh)
  - [ROM Signatures (ROMSignatures.h)](#rom-signatures-romsignaturesh)
- The bus below the Model I classes
  - [AddressBus (AddressBus.h)](#addressbus-addressbush)
  - [BusBase (BusBase.h)](#busbase-busbaseh)
  - [DataBus (DataBus.h)](#databus-databush)
  - [Model1LowLevel (Model1LowLevel.h)](#model1lowlevel-model1lowlevelh)
  - [Port Configuration (port_config.h)](#port-configuration-port_configh)
  - [Port Macros (port_macros.h)](#port-macros-port_macrosh)
  - [BusText (BusText.h)](#bustext-bustexth)
- The SD card and logging
  - [SDCardClass (SDCard.h)](#sdcardclass-sdcardh)
  - [ILogger (ILogger.h)](#ilogger-iloggerh)
  - [FormatLogger (ILogger.h)](#formatlogger-iloggerh)
  - [SerialLogger (SerialLogger.h)](#seriallogger-serialloggerh)
  - [SDCardLogger (SDCardLogger.h)](#sdcardlogger-sdcardloggerh)
  - [CompositeLogger (CompositeLogger.h)](#compositelogger-compositeloggerh)
- Helpers
  - [FlashBuffer (FlashBuffer.h)](#flashbuffer-flashbufferh)
  - [Utils (utils.h)](#utils-utilsh)
- Tests
  - [Native Tests (extras/test/)](#native-tests-extrastest)

## Repository Layout

| Folder              | What it holds                                                                                                                                                                                                   |
| ------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `src/`              | The library: a header for each class or group of names below, and a source beside it where it has code; `NullGFX.cpp` has no header                                                                             |
| `docs/`             | A page for each class, and the pages across classes: pin mapping, compatibility, troubleshooting, migration, the TEST modification                                                                              |
| `examples/`         | The example sketches in four groups, `M1Shield`, `Model1`, `UI` and `Logger`, each sketch with a README and a Patchbay bench                                                                                    |
| `extras/test/`      | The native tests, see [Native Tests](#native-tests-extrastest)                                                                                                                                                  |
| `extras/tools/`     | The checkers of the indexes, the docs, the example READMEs, the dependency versions and the panel blocks, and `index-add.py`                                                                                    |
| `extras/bench/`     | What only a Model I on the bench can settle, one entry for each statement nobody has measured yet                                                                                                               |
| `extras/ci/`        | `own-warnings.sh`, the warning gate of the build, `must-fail.sh`, which checks the two build errors that name their fix, and `no-logger-cost.sh`, which checks that a sketch without a logger holds no log code |
| `extras/sizes/`     | The flash and SRAM each example takes, as a baseline, and the probe that has the compiler print the size of the larger objects                                                                                  |
| `extras/workbench/` | The SD cards of the Patchbay benches beside the examples, and how to open a bench                                                                                                                               |
| `Shield/`           | The KiCad project and the Gerber files of the shield, revision 1.5                                                                                                                                              |
| `Case/`             | The case for the shield, as models for a 3D printer                                                                                                                                                             |
| `Images/`           | The pictures the READMEs show                                                                                                                                                                                   |
| `.github/`          | The workflows, the issue forms, the pull request template and the instructions for Copilot                                                                                                                      |

## M1ShieldClass (M1Shield.h)

- `M1ShieldClass()` // Default constructor
- `~M1ShieldClass()` // Destructor with cleanup; host builds only: on the board the global is never destroyed, and the class has none
- `bool begin()` // Initialize hardware without a display (standard no-argument entry point)
- `bool begin(DisplayProvider &provider)` // Initialize shield with custom display provider; false when the panel could not be created or registered
- `void setLogger(ILogger &logger)` // Set logger for debugging output; the active screen takes it as well if it has none
- `ILogger* getLogger() const` // Get logger instance
- `void activateJoystick()` // Enable joystick input
- `void deactivateJoystick()` // Disable joystick input
- `bool isJoystickActive() const` // Check if joystick input is activated
- `void dropHeldInput()` // A button or a direction of the stick that is held now, as the inputs were last read, sends nothing more to the screen until it has been let go
- `bool isDisplayInitialized() const` // Check display initialization status
- `Adafruit_GFX& getGFX()` // Get reference to underlying graphics context; without a display, one of 0 by 0 pixels that draws nothing
- `uint16_t getScreenWidth() const` // Get display width in pixels
- `uint16_t getScreenHeight() const` // Get display height in pixels
- `DisplayProvider& getDisplayProvider() const` // Get reference to the display provider; without one, a provider of 0 by 0 pixels that does nothing
- `bool display()` // Update/refresh display
- `uint16_t convertColor(uint16_t color) const` // Convert color for current display
- `bool isMonochrome() const` // Whether the current display only has lit and unlit pixels
- `bool setScreen(Screen *screen)` // Set active screen with lifecycle management
- `Screen* getScreen() const` // Get the active screen, nullptr when there is none; M1Shield keeps owning it
- `RenderManager& getRenderManager()` // Get the render target manager
- `bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1)` // Initialize and register an additional panel
- `template <typename DrawFn> void renderAll(DrawFn draw)` // Run a drawing operation once per enabled render target
- `void setLEDColor(uint8_t r, uint8_t g, uint8_t b) const` // Set RGB LED with individual channels
- `void setLEDColor(LEDColor color, uint8_t intensity = 255) const` // Set LED with predefined color
- `bool isMenuPressed() const` // Check menu button current state
- `bool wasMenuPressed()` // Check and consume menu button press event
- `bool isSelectPressed() const` // Check select button current state
- `bool wasSelectPressed()` // Check and consume select button press event
- `bool isLeftPressed() const` // Check left button current state
- `bool wasLeftPressed()` // Check and consume left button press event
- `bool isRightPressed() const` // Check right button current state
- `bool wasRightPressed()` // Check and consume right button press event
- `bool isUpPressed() const` // Check up button current state
- `bool wasUpPressed()` // Check and consume up button press event
- `bool isDownPressed() const` // Check down button current state
- `bool wasDownPressed()` // Check and consume down button press event
- `bool isJoystickPressed() const` // Check joystick button current state
- `bool wasJoystickPressed()` // Check and consume joystick button press event
- `JoystickDirection getJoystickDirection() const` // Get 8-directional joystick state
- `JoystickDirection wasJoystickMoved()` // Check and consume a direction the stick has newly entered, with the hysteresis of loop(); CENTER when none, or while the joystick is not active
- `bool isJoystickCentered() const` // Check if joystick is in center position
- `uint8_t getJoystickX() const` // Get joystick X-axis position: the analog reading (0-1023) scaled to 0-255
- `uint8_t getJoystickY() const` // Get joystick Y-axis position: the analog reading (0-1023) scaled to 0-255
- `void setCR1Mode(bool isOutput) const` // Configure CR1 pin as input/output; an output only while CR2 is an input, else refused with an error
- `void setCR2Mode(bool isOutput) const` // Configure CR2 pin as input/output; an output only while CR1 is an input, else refused with an error
- `void writeCR1(bool value) const` // Write digital value to CR1 pin
- `void writeCR2(bool value) const` // Write digital value to CR2 pin
- `bool readCR1() const` // Read digital value from CR1 pin
- `bool readCR2() const` // Read digital value from CR2 pin
- `void writeCassetteIn(uint8_t value) const` // Write a digital level to Model 1 cassette input (A14, a pin without PWM): LOW below 128, HIGH from 128 on
- `uint16_t readCassetteOut() const` // Read analog from Model 1 cassette output
- `uint8_t getSDCardSelectPin() const` // Get SD card chip select pin number, 49; works without the SD library in the build
- `bool isSDCardInserted() const` // Check if SD card is inserted and can be initialized; needs #include <SDCard.h> in the sketch
- `SDCardStatus getSDCardStatus() const` // Get what the SD card amounts to: ok, no card, a card that does not answer correctly or no FAT volume; the value of SDCard.getStatus(), whose names are in SDCard.h; needs #include <SDCard.h> in the sketch
- `void buzzerOn() const` // Activate buzzer sound
- `void buzzerOff() const` // Deactivate buzzer sound
- `void buzz(unsigned int durationMs) const` // Buzz for specified duration
- `void loop()` // Main update loop for all shield operations
- `extern M1ShieldClass M1Shield` // Global M1Shield instance for hardware access

**Enums:**

- `enum LEDColor` // RGB LED color definitions: COLOR_OFF, COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE

`JoystickDirection`, which `getJoystickDirection()` returns, is declared in InputKernel.h, which M1Shield.h includes.

## RenderTarget (RenderTarget.h)

Abstract destination that screens are drawn to.

- `virtual ~RenderTarget() = default` // Virtual destructor
- `const char* getName() const` // Human-readable target name
- `bool isEnabled() const` // Whether the target is drawn to and presented
- `void setEnabled(bool enabled)` // Enable or disable the target
- `Adafruit_GFX& getGFX()` // Graphics context to draw into
- `uint16_t getScreenWidth() const` // Target width in pixels
- `uint16_t getScreenHeight() const` // Target height in pixels
- `uint16_t convertColor(uint16_t color)` // Convert a color to the target's format
- `bool isMonochrome() const` // Virtual, default false; whether the target only has lit and unlit pixels
- `bool display()` // Push what was drawn to the physical device
- `static bool isSmallSize(uint16_t width, uint16_t height)` // The small-display rule: whether either dimension is 128 pixels or less
- `bool isSmallDisplay() const` // Non-virtual; whether isSmallSize() holds for the width and height of the target
- `virtual DisplayProvider *getProvider() const` // The provider behind this target, or nullptr for a target that is not a display panel

## RenderManager (RenderManager.h)

Holds registered render targets and drives them as a group. Target 0 is the primary.

- `RenderManager()` // Constructor: no target registered
- `bool addRenderTarget(RenderTarget *target)` // Register a target
- `bool insertRenderTarget(RenderTarget *target, uint8_t index)` // Insert a target at an index, shifting the rest along; M1Shield uses it to keep the display panel at index 0
- `bool removeRenderTarget(RenderTarget *target)` // Unregister a target
- `void clearRenderTargets()` // Unregister all targets
- `uint8_t getRenderTargetCount() const` // Number of registered targets
- `RenderTarget* getRenderTarget(uint8_t index) const` // Target by index, or nullptr
- `RenderTarget* getPrimaryRenderTarget() const` // Target 0, or nullptr
- `bool displayAll()` // Push every enabled target
- `RenderTarget* getActiveTarget() const` // Target being drawn, or the primary outside a pass
- `RenderTarget* getPassTarget() const` // Target being drawn, or nullptr outside a pass
- `bool inRenderPass() const` // True while a render pass is running
- `void beginRenderPass(RenderTarget *target)` // Nominate the target drawing resolves to
- `void endRenderPass()` // Return drawing resolution to the primary

**Constants:**

- `static const uint8_t MAX_RENDER_TARGETS = 8` // Registration capacity

## DisplayRenderTarget (DisplayRenderTarget.h)

RenderTarget backed by a DisplayProvider. Created and registered by `M1Shield.begin(provider)`.

- `explicit DisplayRenderTarget(DisplayProvider &provider)` // Provider is required, not owned
- `bool begin(int8_t cs, int8_t dc, int8_t rst = -1)` // Reset and create the panel, and start it blank
- `void setDisplayProvider(DisplayProvider &provider)` // Swap the backing provider
- `DisplayProvider& getDisplayProvider() const` // Get the backing provider
- `DisplayProvider *getProvider() const override` // The backing provider, as a pointer: what RenderTarget::getProvider() answers for a display panel
- `const char *getName() const override` // Name of the provider
- `bool isEnabled() const override` // Whether the target is drawn to and presented
- `void setEnabled(bool enabled) override` // Enable or disable the target
- `Adafruit_GFX &getGFX() override` // Forwards to the provider
- `uint16_t getScreenWidth() const override` // Forwards to the provider
- `uint16_t getScreenHeight() const override` // Forwards to the provider
- `uint16_t convertColor(uint16_t color) override` // Forwards to the provider
- `bool isMonochrome() const` // Forwards to the provider
- `bool display() override` // Forwards to the provider

## Model1Class (Model1.h)

- `Model1Class()` // Constructor
- `void begin(int refreshTimer = -1)` // Initialize Model 1 interface; refreshTimer selects timer 1 or 2 for memory refresh, -1 none
- `void end()` // Shutdown Model 1 interface: release TEST*, the buses, the control signals and the refresh timer
- `void setLogger(ILogger &logger)` // Set logger for debugging; it is told what begin() had to warn of before there was one
- `ILogger* getLogger() const` // Get logger instance; nullptr when none is set
- `bool activateMemoryRefresh()` // Enable memory refresh cycles; false if refused: the bus has to be taken and a refresh timer selected
- `void deactivateMemoryRefresh()` // Disable memory refresh cycles
- `int getRefreshTimer() const` // Get the refresh timer selected in begin(): 1 or 2, -1 for none
- `bool isMemoryRefreshActive() const` // Check if memory refresh cycles are running
- `bool isROMAddress(uint16_t address) const` // Check if address is in ROM space
- `bool isUnusedAddress(uint16_t address) const` // Check if address is unused
- `bool isMemoryMappedIOAddress(uint16_t address) const` // Check if address is memory-mapped I/O
- `bool isKeyboardAddress(uint16_t address) const` // Check if address is keyboard interface
- `bool isVideoAddress(uint16_t address) const` // Check if address is video memory
- `bool isSystemAddress(uint16_t address) const` // Check if address is system space
- `bool isLowerMemoryAddress(uint16_t address) const` // Check if address is lower memory
- `bool isHigherMemoryAddress(uint16_t address) const` // Check if address is higher memory
- `void nextUpdate()` // Refresh the next memory row; the sketch calls this from the interrupt of the refresh timer
- `uint8_t readMemory(uint16_t address)` // Read byte from memory; 0 if the bus is not mutable
- `bool writeMemory(uint16_t address, uint8_t data)` // Write byte to memory; false if the bus is not mutable
- `uint8_t *readMemory(uint16_t address, uint16_t length)` // Read memory block into a new buffer that the caller must free(); nullptr if refused
- `bool readMemory(uint16_t address, uint8_t *buffer, uint16_t length)` // Read memory block into a buffer of the caller that holds length bytes; false if refused or buffer is null
- `bool writeMemory(uint16_t address, const uint8_t *data, uint16_t length)` // Write memory block; false if refused
- `bool writeMemory(uint16_t address, const uint8_t *data, uint16_t length, uint16_t offset)` // Write memory block with offset; false if refused
- `bool copyMemory(uint16_t sourceAddress, uint16_t destinationAddress, uint16_t length)` // Copy memory between addresses; false if refused
- `bool fillMemory(uint8_t fillData, uint16_t address, uint16_t length)` // Fill length bytes from address with a byte value; the value comes first, before the address, unlike writeMemory(); false if refused
- `bool fillMemory(const uint8_t *fillData, uint16_t length, uint16_t address, uint16_t lengthInBytes)` // Fill lengthInBytes bytes from address with a pattern of length bytes, repeated; the pattern and its length come first, before the address, unlike writeMemory(); false if refused
- `uint8_t readIO(uint8_t address)` // Read from I/O port; 0 if the bus is not mutable
- `bool writeIO(uint8_t address, uint8_t data)` // Write to I/O port; false if the bus is not mutable
- `bool readSystemResetSignal() const` // Check if the system reset signal is active (low)
- `bool readInterruptAcknowledgeSignal() const` // Check if the interrupt acknowledge signal is active (low)
- `bool isPowered() const` // Check if the DETECT_5V line (pin 17, edge pin 39 on the shield) reads high: a Model 1 that supplies +5V there is switched on
- `bool triggerInterrupt(uint8_t interrupt, uint16_t timeoutPolls = 1000)` // Trigger interrupt; the timeout counts polls of INT_ACK*; false if not acknowledged, TEST* is active or begin() has not run
- `bool activateInterruptRequestSignal()` // Activate interrupt request signal; true if this board asserts it, also when it already did; false if refused: begin() has to have run
- `void deactivateInterruptRequestSignal()` // Deactivate interrupt request signal
- `bool hasActiveInterruptRequestSignal() const` // Check if the INT* line reads low: asserted by this board, or pulled low by another device or a Model 1 that is off
- `bool activateTestSignal()` // Activate test signal and take the bus; begin() has to have run, this board must not hold WAIT*, and a Model 1 that reads powered on pin 17 must not hold SYS_RES* (CPU in reset); true if the bus is taken, also when it already was
- `void deactivateTestSignal()` // Release the bus pins, whatever TEST* reads, then deactivate test signal; refused after the release if begin() has not run
- `bool hasActiveTestSignal() const` // Check if the TEST* line reads low: asserted by this board, or pulled low by another device or a Model 1 that is off
- `bool isMutable() const` // Check if the bus was taken with activateTestSignal() and can be driven
- `bool activateWaitSignal()` // Activate wait signal; true if this board asserts it, also when it already did; false if refused: begin() has to have run
- `void deactivateWaitSignal()` // Deactivate wait signal
- `bool hasActiveWaitSignal() const` // Check if the WAIT* line reads low: asserted by this board, or pulled low by another device or a Model 1 that is off
- `char* getState() const` // Get current state as a new string that the caller must free(); nullptr when memory is out
- `uint64_t getStateData() const` // Get the levels of all lines as packed data, laid out as in Model1LowLevel::getStateData()
- `uint64_t getStateConfigData() const` // Get the direction of all lines as packed data, laid out as in Model1LowLevel::getStateConfigData()
- `void logState() const` // Log current state to logger
- `uint8_t getVersionMajor() const` // Get major version number
- `uint8_t getVersionMinor() const` // Get minor version number
- `uint8_t getVersionRevision() const` // Get revision number
- `char* getVersion() const` // Get full version as a new string that the caller must free(); nullptr when memory is out
- `bool printMemoryContents(uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)` // Print memory contents to the logger; false without a logger or if refused
- `bool printMemoryContents(Print &output, uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)` // Print memory contents to custom output; false if refused
- `bool dumpMemoryToSD(uint16_t address, uint32_t length, const char *filename)` // Dump up to 65536 bytes of memory to an SD card file as binary, replacing the file; needs #include <SDCard.h> in the sketch
- `bool dumpMemoryToSD(uint16_t address, uint32_t length, String filename)` // Dump memory to an SD card file named by a String object; needs #include <SDCard.h> in the sketch
- `bool dumpMemoryToSDF(uint16_t address, uint32_t length, const __FlashStringHelper *filename)` // Dump memory to an SD card file named by a FlashString; needs #include <SDCard.h> in the sketch
- `extern Model1Class Model1` // Global instance

**Version macros (M1Version.h):**

- `M1_VERSION_MAJOR`, `M1_VERSION_MINOR`, `M1_VERSION_REVISION` // Library version parts, available at compile time
- `M1_VERSION` // major * 10000 + minor * 100 + revision, for #if comparisons
- `M1_VERSION_STRING` // The version as a string literal such as "2.1.0", made from the three parts at compile time
- `M1_VERSION_STR_(number)`, `M1_VERSION_XSTR_(number)` // Helpers of M1_VERSION_STRING: the text of a token as it is written, and of a macro after its expansion

**Enums:**

- `enum PRINT_STYLE` // Memory display formatting: HEXADECIMAL, ASCII, BOTH

**Memory map constants (M1MemoryMap.h):**

The Model I address space range by range, as `constexpr` values. `Model1.h` includes the file; `Model1`, `Video`, `Keyboard` and `ROM` take their addresses from it. It has no other dependency, so it also compiles on the host.

- `M1_ROM_START`, `M1_ROM_END` // ROM A to C, 0x0000-0x2FFF; what isROMAddress() tests
- `M1_ROM_LENGTH` // Length of each of ROM A, B and C (0x1000), and the distance from the start of one ROM to the next
- `M1_UNUSED_START`, `M1_UNUSED_END` // Unused range, 0x3000-0x37DF; what isUnusedAddress() tests
- `M1_ROM_D_START`, `M1_ROM_D_LENGTH` // The optional ROM D, 0x3000 and 0x0400 (1 KB); it lies in the unused range
- `M1_MEMORY_MAPPED_IO_START`, `M1_MEMORY_MAPPED_IO_END` // Memory-mapped I/O, 0x37E0-0x37FF
- `M1_KEYBOARD_START`, `M1_KEYBOARD_END` // Keyboard matrix, 0x3800-0x3BFF; row n is read at M1_KEYBOARD_START + (1 << n)
- `M1_KEYBOARD_ALL_ROWS` // Address that reads all eight keyboard rows at once, 0x38FF
- `M1_VIDEO_START`, `M1_VIDEO_END` // Video memory, 0x3C00-0x3FFF
- `M1_VIDEO_COLS`, `M1_VIDEO_ROWS` // Character cells in a row (64) and rows on the screen (16)
- `M1_RAM_START` // First address of RAM, 0x4000
- `M1_SYSTEM_START`, `M1_SYSTEM_END` // System part of RAM, 0x4000-0x41FF; what isSystemAddress() tests
- `M1_LOWER_RAM_START`, `M1_LOWER_RAM_END` // Lower memory, 0x4200-0x7FFF; what isLowerMemoryAddress() tests
- `M1_HIGHER_RAM_START`, `M1_HIGHER_RAM_END` // Higher memory, 0x8000-0xFFFF; what isHigherMemoryAddress() tests

## Screen (Screen.h)

- `virtual void _drawScreen() = 0` // Protected: pure virtual: draw the whole screen on the display being drawn; open() and refresh() call it once per enabled render target
- `Screen()` // Default constructor (inactive state)
- `virtual ~Screen()` // Virtual destructor for proper cleanup
- `bool isSmallDisplay() const` // Check if display is small (either dimension <= 128px)
- `void setLogger(ILogger &logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get logger instance
- `void setTitle(const char *title)` // Set screen title/name
- `void setTitle(String title)` // Set screen title from Arduino String
- `void setTitleF(const __FlashStringHelper *title)` // Set screen title from FlashString
- `void clearTitle()` // Clear current title
- `const char* getTitle() const` // Get current screen title
- `const char *_logName() const` // Protected: name of this screen in a log line: its title, or "Unknown" without one
- `void _logAllocFailure(const __FlashStringHelper *format) const` // Protected: log an error for an allocation that failed, unless there is no logger: a format with a place for the name of the screen, %s
- `void _logAllocFailure(const __FlashStringHelper *format, int index) const` // Protected: the same for a format that has a place for an index behind the name, %d
- `bool isActive() const` // Check if screen is currently active
- `void refresh()` // Force complete screen redraw
- `virtual bool open()` // Activate screen and perform initial setup
- `virtual void close()` // Deactivate screen and cleanup
- `virtual void loop() = 0` // Pure virtual: main update loop
- `virtual Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0` // Pure virtual: input handling

**Enums:**

- `enum ActionTaken : uint16_t` // Input action bit flags: NONE, JOYSTICK_LEFT, JOYSTICK_RIGHT, JOYSTICK_UP, JOYSTICK_DOWN, JOYSTICK_UP_LEFT, JOYSTICK_UP_RIGHT, JOYSTICK_DOWN_LEFT, JOYSTICK_DOWN_RIGHT, BUTTON_MENU, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_UP, BUTTON_DOWN, BUTTON_JOYSTICK, BUTTON_SELECT; and the masks JOYSTICK_ANY, BUTTON_ANY, BUTTON_DIRECTIONAL, LEFT_ANY, RIGHT_ANY, UP_ANY, DOWN_ANY

## ContentScreen (ContentScreen.h)

- `typedef Screen* (*BackScreenFactory)(void* context)` // Builds the screen the menu button goes back to; owns the context it is handed
- `typedef void (*BackScreenContextFree)(void* context)` // Releases a back context that no factory received
- `ContentScreen()` // Constructor with structured layout initialization
- `~ContentScreen() override` // Destructor with memory cleanup
- `void loop() override` // Main update loop: the base implementation handles notification timeouts, derived classes can override
- `Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override = 0` // Pure virtual: input handler within structured layout
- `void setBackScreen(BackScreenFactory factory, void* context = nullptr, BackScreenContextFree freeContext = nullptr)` // Set where the menu button leads; the screen owns the context until back is taken
- `bool hasBackScreen() const` // Check if a back destination is set
- `void setProgressValue(int value)` // Set progress bar value (0-100)
- `uint8_t getProgressValue() const` // Get current progress bar value
- `void setButtonItems(const char* const* buttonItems, uint8_t buttonItemCount)` // Set button labels for footer with dynamic allocation
- `void setButtonItems(const String* buttonItems, uint8_t buttonItemCount)` // Set button labels from an Arduino String array
- `void setButtonItemsF(const __FlashStringHelper* const* buttonItems, uint8_t buttonItemCount)` // Set button labels from FlashString array
- `void setButtonItems(decltype(nullptr), uint8_t buttonItemCount)` // The same for nullptr, which a call would leave ambiguous: no labels, as a null array leaves
- `void clearButtonItems()` // Clear all button labels and free memory
- `void restoreFooterHints()` // Free the button labels and hand the footer back to the hints of the screen; a ButtonScreen's bar is emptied, as clearButtonItems() does
- `void clearContentArea()` // Clear content area to background color
- `void clearSecondaryContentArea()` // Clear secondary content area to background color
- `void drawText(uint16_t x, uint16_t y, const char* text, uint16_t color, uint8_t size = 1)` // Draw text at a position in the content area; nothing when the position lies outside it, and the text is not cut off at its edge
- `void drawText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1)` // Draw text in content area from String object
- `void drawTextF(uint16_t x, uint16_t y, const __FlashStringHelper* text, uint16_t color, uint8_t size = 1)` // Draw text from FlashString
- `void drawSecondaryText(uint16_t x, uint16_t y, const char* text, uint16_t color, uint8_t size = 1)` // Draw text at a position in the secondary content area; nothing when the position lies outside it or the area has no size
- `void drawSecondaryText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1)` // Draw text in secondary content area from String object
- `void drawSecondaryTextF(uint16_t x, uint16_t y, const __FlashStringHelper* text, uint16_t color, uint8_t size = 1)` // Draw text in secondary content area from FlashString, read from flash as it is drawn
- `void notify(const char *text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG)` // Show notification with customizable background color (default: yellow)
- `void notify(String text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG)` // Show notification from String object with custom background
- `void notifyF(const __FlashStringHelper *text, unsigned long durationMs = 3000, uint16_t backgroundColor = UI_COLOR_NOTIFICATION_BG)` // Show notification from FlashString with custom background
- `bool isNotificationActive() const` // Check if notification is currently active
- `void dismissNotification()` // Manually dismiss current notification
- `void alert(const char* text)` // Show blocking alert dialog with cyan background, the message wrapped to as many lines as it needs; any button dismisses it
- `void alert(String text)` // Show blocking alert from String object
- `void alertF(const __FlashStringHelper* text)` // Show blocking alert from FlashString
- `ConfirmResult confirm(const char* text, const char* leftText = "Cancel", const char* rightText = "OK")` // Show blocking confirmation dialog with magenta background, the message wrapped to as many lines as it needs; LEFT, MENU and the stick to the left answer the left choice, RIGHT, SELECT, the push and the stick to the right the right one
- `ConfirmResult confirm(String text, String leftText = "Cancel", String rightText = "OK")` // Show confirmation with String objects
- `ConfirmResult confirmF(const __FlashStringHelper* text)` // Show confirmation with a FlashString and the buttons "Cancel" and "OK"
- `ConfirmResult confirmF(const __FlashStringHelper* text, const __FlashStringHelper* leftText, const __FlashStringHelper* rightText)` // Show confirmation with FlashStrings

**Protected Layout Methods for Content Positioning:**

- `uint16_t _getContentTop() const` // Get Y coordinate of content area top edge
- `uint16_t _getContentLeft() const` // Get X coordinate of content area left edge
- `uint16_t _getContentHeight() const` // Get available height of content area (auto-adjusts for secondary content)
- `uint16_t _getContentWidth() const` // Get available width of content area
- `virtual uint16_t _getSecondaryContentTop() const` // Get Y coordinate of secondary content area (positioned below primary content)
- `virtual uint16_t _getSecondaryContentLeft() const` // Get X coordinate of secondary content area (default: same as primary)
- `virtual uint16_t _getSecondaryContentHeight() const` // Get available height of secondary content area (default: 0 - override to enable)
- `virtual uint16_t _getSecondaryContentWidth() const` // Get available width of secondary content area (default: full width)
- `uint16_t _getHeaderTop() const` // Get Y coordinate of header region
- `uint16_t _getHeaderHeight() const` // Get height of header region
- `virtual uint16_t _getFooterTop() const` // Get Y coordinate of footer region, which lies its height above the progress bar (virtual for subclasses)
- `virtual uint16_t _getFooterHeight() const` // Get height of footer region (virtual for ButtonScreen override)
- `uint16_t _getProgressBarTop() const` // Get Y coordinate of progress bar region
- `uint16_t _getProgressBarHeight() const` // Get height of progress bar region
- `uint16_t _getOverlayTop() const` // Get Y coordinate of the band notifications and dialogs draw into (the footer; the bottom of the content area where the footer has no height, on every small display unless a subclass gives it one as ButtonScreen does)
- `uint16_t _getOverlayHeight() const` // Get height of the overlay band
- `uint8_t _getOverlayTextSize() const` // Get the text size the overlay band can carry

**Protected Methods for Derived Classes:**

- `char *_truncateText(const char *text, uint16_t availableWidth, uint8_t charWidth)` // Truncated copy with "..." if needed
- `void _drawCenteredText(const char *text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth)` // Centered, truncated and clipped to the region
- `void _drawTruncatedText(const char* text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth, bool centered)` // Draw text truncated with "..." to a region, from its left edge or centered in it, without allocating a copy
- `void _drawTruncatedTextF(const __FlashStringHelper* text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth, bool centered)` // The same for a text in flash (F() macro), read where it lies
- `Screen *_handleBackAction(ActionTaken action)` // Back screen when the menu button was pressed, else nullptr
- `void _releaseBackScreen(BackScreenFactory& factory, void*& context, BackScreenContextFree& freeContext)` // Hand the back destination to the caller, who owns its context from then on
- `virtual bool _isItemEnabled(uint8_t index) const` // Virtual: whether an item can be selected (default: every item); MenuScreen and ButtonScreen answer with their own hooks
- `uint8_t _findNextEnabledItem(uint8_t startIndex, bool forward, uint8_t itemCount) const` // Next selectable item, wrapping at either end; the start index when there is none
- `bool _findEnabledItem(uint8_t& index, bool forward, uint8_t itemCount) const` // Settle on the item at index or, if it cannot be selected, the next one that can; false, index untouched, when there is none
- `bool _stepEnabledItem(uint8_t& index, bool forward, uint8_t itemCount) const` // Move to the next item that can be selected, wrapping at either end; false, index untouched, when there is none
- `static ItemAction _itemActionOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical)` // What an input asks of a list whose items follow each other from top to bottom (vertical) or from left to right
- `ItemStep _itemStepOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical, uint8_t selected, uint8_t itemCount) const` // _itemActionOf() for a list with that selection: ACTIVATE only for an item that can be selected, a move with the item it steps to, NONE where there is none
- `static bool _confirmAnswerOf(uint16_t pressed, ConfirmResult &result)` // What the buttons pressed in a poll, by their bits of ActionTaken, answer a confirmation: LEFT or MENU the left choice, else RIGHT, SELECT or the push of the stick the right one; false when none of them answers
- `const char* _flashTextOrLog(const char* copy, const __FlashStringHelper* failureFormat) const` // The copy made of a flash string as it is given; when it is nullptr, for want of memory, the line given is logged, which takes the title of the screen: once for a screen, as a draw path comes back with every frame
- `bool _beginAction(ActionTaken action, Screen*& result)` // Begin to handle an input on a screen whose menu button only leads back; false, with what actionTaken() has to return in result, when the screen is not active or the back screen was built
- `void _setErrorState(const __FlashStringHelper *message)` // Show a message held in flash in place of the content
- `void _setErrorState(const char* message)` // Show a copy of a message in place of the content, as the FlashString form shows a message held in flash
- `void _setErrorState(String message)` // Show a copy of a String object in place of the content
- `void _setErrorState(decltype(nullptr))` // The same without a message, which a call with nullptr would leave ambiguous: the error state is cleared, as a null C string clears it
- `void _clearErrorState()` // Resume drawing content
- `bool _hasErrorState() const` // Whether an error is being shown
- `void _drawContentMessage(const char* message)` // Clear the primary content area and draw a text in its middle, as an error is shown: for _drawContent() of a screen that has no content to show
- `void _drawContentMessage(const __FlashStringHelper* message)` // The same for a text in flash (F() macro), read where it lies
- `void _drawContentMessage(decltype(nullptr))` // The same without a text, which a call with nullptr would leave ambiguous: the area is cleared and stays empty
- `void _setTitleFromPath(const char* path, const __FlashStringHelper* fallback)` // Protected: title the screen with the name of the file a path names, without the folders that lead to it, or with the fallback for a path that names none
- `void _fillContentArea(uint16_t rawColor)` // Fill the primary content area of the display being drawn with a raw RGB565 color, converted for it; draws nothing else and pushes nothing
- `static uint16_t _visibleTextColor(uint16_t color, uint16_t background)` // The raw RGB565 color to draw text of a color in on a background, on the display being drawn: on a 1-bit panel, where the two come out alike, black or white, whichever reads; else the color itself
- `void _drawHeader()` // Draw the header region with the title, at the largest text size at which it fits, and, for a list that does not fit one page, the position in it
- `virtual const char* _getHeaderText(char* buffer, uint8_t size) const` // Text the header shows: the title, unless a subclass builds another in the buffer, which has room for the characters the header holds at text size 1 beside the list position, where it shows one, and a terminator, 80 bytes at most
- `virtual void _drawFooter()` // Draw the footer region with button labels (virtual for customization)
- `void _drawFooterHints(UIHintSet hints)` // Draw the footer region: the button labels where the sketch set or cleared them, else these control hints, compact on a display narrower than UI_HINT_FULL_WIDTH
- `void _syncFooterHints(UIHintSet hints)` // Draw the footer again unless these are the hints it was last drawn for
- `void _refreshFooter()` // Redraw the footer, or the notification shown in its place, on every enabled render target
- `void _invalidateHeader()` // Protected: have the next _refreshContent() draw the whole header again: for a screen whose _getHeaderText() gives another text than the header shows
- `void _refreshContent()` // Redraw just the content areas on every enabled render target, and the list position of a header that shows another one, or the whole header after _invalidateHeader()
- `void _drawProgressBar()` // Draw the progress bar region
- `void _drawScreen() override` // Implement Screen's _drawScreen() to manage layout regions
- `virtual void _drawContent() = 0` // Pure virtual: render primary content area
- `virtual void _drawSecondaryContent()` // Virtual: render secondary content area below primary (default: empty)
- `virtual ListPosition _getListPosition() const` // Virtual: where the selection stands in a list the screen shows a page at a time, with the items a page holds on the display being drawn; the header shows it as "n/N" when the list does not fit one page (default: no list)
- `void _drawMainContent()` // Combines primary and secondary content areas with automatic borders and layout
- `void _drawOverlayBand(uint16_t top, uint16_t height, uint16_t backgroundColor, uint16_t textColor, uint8_t textSize)` // Fill a full-width band and select the color and size of the text drawn into it
- `void _restoreOverlayBand()` // Put back what an overlay band covered on every enabled render target and push them: the footer, or the content on a display without one
- `void _expireNotification()` // End a notification whose time is up, looking at most every 200 ms, and put back what it covered: loop() calls it, and a screen that waits in a loop of its own
- `virtual void _restoreOverlayContent(uint16_t top, uint16_t height)` // Draw again what an overlay band covered of the primary content area, after the rows it took above the footer were cleared (default: the primary content; ConsoleScreen blanks its rows among them)
- `uint16_t _pollButtons(uint16_t buttons)` // Poll the buttons named by their ActionTaken bits, once each, and return the bits of those that were pressed; alert(), confirm() and the console paging prompt wait through it
- `uint16_t _pollStickSide()` // Poll the stick once, as M1Shield.wasJoystickMoved() does, and return the side a direction it newly entered lies on: JOYSTICK_LEFT, JOYSTICK_RIGHT, or 0 for up, down, none or an inactive joystick; straight up or down is not taken, so that a lean from it into a diagonal gives that side; confirm() and the console paging prompt read the stick through it
- `uint8_t _getButtonItemCount() const` // Get number of button items (for derived classes like ButtonScreen)
- `const char* _getButtonItem(uint8_t index) const` // Get button item text by index (for derived classes like ButtonScreen)

**Enums:**

- `enum ConfirmResult` // Confirmation dialog result: CONFIRM_LEFT, the safe answer and the one of a dialog that cannot be shown, CONFIRM_RIGHT
- `enum ItemAction : uint8_t` // Protected: what an input asks of a list of items: ITEM_ACTION_NONE, ITEM_ACTION_ACTIVATE, ITEM_ACTION_BACK, ITEM_ACTION_PREVIOUS, ITEM_ACTION_NEXT

**Constants:**

- `constexpr int ITEM_INDEX_BACK = -1` // Index that MenuScreen and ButtonScreen ask their subclass for a screen with when the menu button is pressed and no back screen is set

**Structs:**

- `struct ListPosition` // Where the selection stands in a list a screen shows a page at a time, as `_getListPosition()` answers: `index`, `count`, `perPage`
- `struct ItemStep` // Protected: what an input does to a list of items and the item it does it to: `action`, `index`

## MenuScreen (MenuScreen.h)

- `static const uint16_t ROW_SMALL_HEIGHT = 10` // Protected: height of a menu row on a small display, in pixels
- `void _drawContent() override` // Protected: draw the menu content area with paginated item list, or a note in its place for a menu without items
- `void _drawFooter() override` // Protected: draw the footer with the hints for the items as they are now
- `UIHintSet _getMenuHints() const` // Protected: hints for the items as they are now: back where the menu button leads back, else the hint set for it, move where another item can be selected, and the activate hint where the selected one is enabled
- `void _setActivateHint(UIHint hint)` // Protected: set the hint the footer shows for activating the selected item (UI_HINT_SELECT unless set)
- `void _setMenuButtonHint(UIHint hint)` // Protected: set the hint the footer shows for the menu button where no back screen is set (none unless set: UI_HINT_COUNT)
- `ListPosition _getListPosition() const override` // Protected: where the selection stands in the menu, for the header: shown as "n/N" on a display whose page does not hold every item
- `void _freeMenuItems()` // Protected: free the menu items and reset the selection without redrawing
- `void _setSelectedMenuItemIndex(uint8_t index)` // Protected: set the currently selected menu item by index
- `void _setMenuItems(const char* const* menuItems, uint8_t menuItemCount, uint8_t selected)` // Protected: set the menu items as setMenuItems() does, with an item selected in place of the first enabled one, or the next enabled one after it, and draw the menu once
- `void _setMenuItems(const __FlashStringHelper* const* menuItems, uint8_t menuItemCount, uint8_t selected)` // Protected: the same for an array of FlashString (F() macro) items, as setMenuItemsF() takes them
- `void _setMenuItems(decltype(nullptr), uint8_t menuItemCount, uint8_t selected)` // Protected: the same for nullptr, which a call would leave ambiguous: the menu is emptied, as a null array does
- `uint8_t _getSelectedMenuItemIndex() const` // Protected: get the index of the currently selected menu item
- `uint8_t _getStoredMenuItemCount() const` // Protected: get the number of menu items that hold text: fewer than were set with text when memory ran out while they were copied
- `const char* _getMenuItem(uint8_t index) const` // Protected: get the text of a menu item by index, the copy the menu made, which may be passed back to setMenuItems(); nullptr past the count and for an item without text
- `virtual Screen* _getSelectedMenuItemScreen(int index) = 0` // Protected: pure virtual: get screen for selected menu item
- `virtual const char* _getMenuItemConfigValue(uint8_t index)` // Protected: optional: get configuration value string for menu item
- `virtual const __FlashStringHelper* _getMenuItemConfigValueF(uint8_t index)` // Protected: optional: get configuration FlashString for menu item
- `virtual bool _isMenuItemEnabled(uint8_t index) const` // Protected: optional: check if menu item is enabled/selectable
- `MenuScreen()` // Constructor with default menu state; the footer shows control hints unless button labels are set
- `~MenuScreen() override` // Destructor with dynamic memory cleanup
- `void loop() override` // Main loop processing for menu screen updates
- `Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override` // Handle user input for menu navigation (up/down/select/back)
- `void setMenuItems(const char* const* menuItems, uint8_t menuItemCount)` // Set menu items from C-string array with deep copy
- `void setMenuItems(const String* menuItems, uint8_t menuItemCount)` // Set menu items from String array with deep copy
- `void setMenuItemsF(const __FlashStringHelper* const* menuItems, uint8_t menuItemCount)` // Set menu items from FlashString array with deep copy
- `void setMenuItems(decltype(nullptr), uint8_t menuItemCount)` // The same for nullptr, which a call would leave ambiguous: the menu is emptied, as a null array does
- `void clearMenuItems()` // Clear and free all dynamically allocated menu items
- `void refreshMenu()` // Refresh just the menu content area (for when menu item values change)

## ButtonScreen (ButtonScreen.h)

- `void _drawContent() override = 0` // Protected: pure virtual method for content area rendering
- `void _drawFooter() override` // Protected: draw horizontal button display in expanded footer area
- `uint16_t _getFooterHeight() const override` // Protected: override to provide expanded footer height for horizontal buttons
- `void _setSelectedButtonItemIndex(uint8_t index)` // Protected: set the currently selected button item by index: past the end the last one, a disabled one the next that can be selected; drawn once on an open screen
- `uint8_t _getSelectedButtonItemIndex() const` // Protected: get the index of the currently selected button item
- `virtual Screen* _getSelectedButtonItemScreen(int index) = 0` // Protected: pure virtual: get screen for selected button item
- `virtual const char* _getButtonItemConfigValue(uint8_t index)` // Protected: optional: get configuration value string for button item
- `virtual const __FlashStringHelper* _getButtonItemConfigValueF(uint8_t index)` // Protected: optional: get configuration FlashString for button item
- `virtual bool _isButtonItemEnabled(uint8_t index) const` // Protected: optional: check if button item is enabled/selectable
- `ButtonScreen()` // Constructor with horizontal button defaults
- `~ButtonScreen() override` // Destructor - ContentScreen handles button items cleanup
- `bool open()` // Open with a button selected: one selected beforehand if it is enabled, otherwise the next enabled one
- `void loop() override` // Main loop processing for horizontal button screen updates
- `Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override` // Handle user input for horizontal navigation (left/right/select/back)
- `void refreshButtons()` // Refresh the horizontal button display

**Note**: The buttons are the button items of ContentScreen, set with `setButtonItems()`, `setButtonItemsF()` and `clearButtonItems()` and read back with `_getButtonItemCount()` and `_getButtonItem()`; `restoreFooterHints()` empties the bar, as a ButtonScreen has no hints.

## ConsoleScreen (ConsoleScreen.h)

- `virtual void _executeOnce()` // Protected: optional one-time execution method called 100 ms after console opens
- `uint16_t _getTextColor() const` // Protected: get the text foreground color set for output
- `uint16_t _getTextBackground() const` // Protected: get the text background color output is drawn on: the one set for text, else that of the console
- `bool _hasTextBackground() const` // Protected: check if text has a background color of its own, set with setTextColor(foreground, background)
- `uint16_t _getConsoleBackground() const` // Protected: get the background color of the console area
- `void _setPagingBlocking(bool blocking)` // Protected: set whether write() holds its caller while a page waits to be turned (default) or turns that page and writes on
- `bool _isPagingBlocking() const` // Protected: check whether write() holds its caller while a page waits to be turned, as _setPagingBlocking() last set it
- `bool _isAtLineStart() const` // Protected: whether the cursor stands at the start of a line, so that text written next starts in its first column
- `uint16_t _getPageLines()` // Protected: lines of text a page holds, laid out as text written now would be; one at least
- `ConsoleScreen()` // Constructor with default console settings
- `~ConsoleScreen() override` // Destructor
- `bool open()` // Override to initialize timing for one-time execution
- `size_t write(uint8_t c)` // Write single character to console (Print interface requirement)
- `size_t write(const uint8_t* buffer, size_t size)` // Write buffer of characters for bulk operations
- `using Print::write` // Keep write(const char*) and write(const char*, size_t) of Print beside the two above, which hide them
- `size_t write(unsigned long n)`, `size_t write(long n)`, `size_t write(unsigned int n)`, `size_t write(int n)` // Write the low byte of a number, or a character, as one character, as Serial does; with them write(0) is a byte
- `using Print::print`, `using Print::println` // Keep print() and println() of Print beside the two forms for a text held in flash, which hide them
- `size_t print(const __FlashStringHelper* text)` // Print a text held in flash (F() macro) in parts of up to 32 characters, each one write(), where Print writes one character at a time
- `size_t println(const __FlashStringHelper* text)` // Print a text held in flash (F() macro) and a line end the same way, the line end in the last part where it fits
- `void loop()` // Main loop processing for console screen updates
- `Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override` // Handle user input actions with standard navigation
- `void cls()` // Clear screen and reset cursor to top-left
- `void clearScreen()` // Clear the console and reset the cursor to top-left
- `void setTextColor(uint16_t foreground)` // Set text color for subsequent output, drawn on the console background
- `void setTextColor(uint16_t foreground, uint16_t background)` // Set text color and a background color of its own for subsequent output
- `void setBackgroundColor(uint16_t color)` // Set console background color (raw RGB565, converted at draw time)
- `void setConsoleBackground(uint16_t color)` // Same as setBackgroundColor()
- `void setTextSize(uint8_t size)` // Set text size multiplier for subsequent output
- `void setTabSize(uint8_t size)` // Set tab size in characters
- `uint16_t getTextColor() const` // Get the text color set for output (raw RGB565)
- `uint16_t getTextBackgroundColor() const` // Get the color text is drawn on: the background given to setTextColor(foreground, background), else the console background (raw RGB565)
- `bool hasTextBackgroundColor() const` // Check if text has a background color of its own, set with setTextColor(foreground, background)
- `uint16_t getBackgroundColor() const` // Get the console background color (raw RGB565)
- `uint8_t getTextSize() const` // Get the text size asked for (size 1 is drawn where the primary display is small)
- `uint8_t getTabSize() const` // Get the tab size in characters
- `void setPagingMode(ConsolePagingMode mode)` // Set console paging behavior mode
- `void setPagingTimeout(uint16_t timeoutMs)` // Set paging timeout duration
- `ConsolePagingMode getPagingMode() const` // Get current paging mode
- `uint16_t getPagingTimeout() const` // Get current paging timeout
- `bool isWaitingForPaging() const` // Check if console is waiting for paging action
- `bool isPagingWaiting() const` // Same as isWaitingForPaging(); kept for sketches written for 1.3.2
- `void setAutoForward(bool enabled, unsigned long delayMs = 5000)` // Enable/disable auto-forward functionality
- `bool isAutoForwardEnabled() const` // Check if auto-forward is enabled
- `unsigned long getAutoForwardDelay() const` // Get current auto-forward delay
- `void continuePaging()` // Manually trigger page continuation
- `void _drawContent() override` // Protected: draw the console content area
- `void _drawFooter() override` // Protected: draw the footer, or the paging prompt in its place while a page waits to be turned
- `void _restoreOverlayContent(uint16_t top, uint16_t height) override` // Protected: blank the rows of the console an overlay band covered and keep the text around them; a waiting page gets its prompt back

**Enums:**

- `enum ConsolePagingMode` // Auto-paging behavior: PAGING_AUTO_CLEAR, PAGING_WAIT_TIMEOUT, PAGING_WAIT_BUTTON, PAGING_WAIT_BOTH

## TextFileViewer (TextFileViewer.h)

- `explicit TextFileViewer(const char* filename)` // Constructor with filename, titled with the name of the file
- `explicit TextFileViewer(String filename)` // Constructor with filename from Arduino String object
- `explicit TextFileViewer(const __FlashStringHelper* filename)` // Constructor with filename from FlashString (F() macro)
- `explicit TextFileViewer(decltype(nullptr))` // Constructor for nullptr, which the C-string and the flash forms would both take: no file, as a null filename
- `~TextFileViewer() override` // Destructor
- `void setAutoPagingEnabled(bool enabled)` // Enable/disable auto-paging for log files
- `void setAutoPaging(bool enabled)` // Same as setAutoPagingEnabled()
- `void setTextColor(uint16_t color)` // Set text color
- `void setBackgroundColor(uint16_t color)` // Set background color of the content area (raw RGB565)
- `void setTextSize(uint8_t size)` // Set text size (affects line height and character width); 0 is taken as 1
- `uint16_t getTextColor() const` // Get the text color (raw RGB565)
- `uint16_t getBackgroundColor() const` // Get the background color of the content area (raw RGB565)
- `uint8_t getTextSize() const` // Get the text size
- `bool nextPage()` // Go to next page; false when there is none or it cannot be loaded
- `bool previousPage()` // Go to previous page; false on the first page or when it cannot be loaded
- `bool goToPage(uint32_t page)` // Go to specific page (0-based); false when the file has no such page or it cannot be loaded
- `bool goToLastPage()` // Go to last page; false when the file has no page or it cannot be loaded
- `bool scrollLeft()` // Scroll left horizontally; false at the first column or if the page cannot be loaded
- `bool scrollRight()` // Scroll right horizontally; false when no line of the page reaches beyond the view or if the page cannot be loaded
- `bool resetHorizontalScroll()` // Reset horizontal scroll to beginning; false if the page cannot be loaded, which leaves the view at the column it was at
- `uint32_t getCurrentPage() const` // Get current page number (1-based for display)
- `uint32_t getCurrentPageIndex() const` // Get current page index (0-based), the number goToPage() takes
- `uint32_t getTotalPages() const` // Get total number of pages
- `uint32_t getTotalLines() const` // Get the lines of the file at the last count that reached its end; 0 before open() and after close()
- `uint32_t getFileSize() const` // Get the size of the file in bytes at the last count that reached its end; 0 before the first
- `const char* getFilename() const` // Get the path of the file, as it was given; "" where its copy found no memory
- `bool isAutoPagingEnabled() const` // Check if auto-paging is enabled
- `bool isFileLoaded() const` // Check if the file was counted and has a line
- `bool refreshFile()` // Count the file again from its start and show the page it was on, or the last page of a file that has become shorter; false when the file or the page cannot be read
- `bool open() override` // Initialize and load file
- `void close() override` // Cleanup resources
- `void loop() override` // Handle auto-paging and updates
- `void _drawContent() override` // Protected: draw file content, or a note in its place while there is no page: the card is being read, or the file no longer has the page
- `void _drawFooter() override` // Protected: draw the footer with the hints for the file and the page as they are now
- `Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override` // Handle navigation input

## BinaryFileViewer (BinaryFileViewer.h)

- `explicit BinaryFileViewer(const char* filename)` // Constructor with filename, titled with the name of the file
- `explicit BinaryFileViewer(String filename)` // Constructor with filename from Arduino String object
- `explicit BinaryFileViewer(const __FlashStringHelper* filename)` // Constructor with filename from FlashString (F() macro)
- `explicit BinaryFileViewer(decltype(nullptr))` // Constructor for nullptr, which the C-string and the flash forms would both take: no file, as a null filename
- `~BinaryFileViewer() override` // Destructor
- `void setTextSize(uint8_t size)` // Set the text size of the dump, 0 taken as 1 and at most 31, and lay the page out again for it; the status line stays at size 1
- `uint8_t getTextSize() const` // Get the text size of the dump
- `uint32_t getCurrentOffset() const` // Get current file offset
- `uint32_t getFileSize() const` // Get total file size
- `const char* getFilename() const` // Get the path of the file, as it was given; "" where its copy found no memory
- `bool isFileOpen() const` // Check if the file could be opened the last time a page was read
- `uint32_t getCurrentPage() const` // Get current page number (1-based)
- `uint32_t getCurrentPageIndex() const` // Get current page index (0-based), the number goToPage() takes
- `uint32_t getTotalPages() const` // Get total number of pages
- `bool nextPage()` // Go to next page; false when there is none or it cannot be loaded
- `bool previousPage()` // Go to previous page; false at the start of the file or when it cannot be loaded
- `bool goToPage(uint32_t page)` // Go to specific page (0-based); false when the file has no such page or it cannot be loaded
- `bool goToOffset(uint32_t offset)` // Go to specific file offset, which becomes the first byte of the page; false past the end of the file or when the page cannot be loaded
- `bool goToLastPage()` // Go to last page; false when the file has no page or it cannot be loaded
- `bool refreshFile()` // Read the file again, its size and the layout with it, and show the page at the current offset, or the last page of a file that has become shorter; false when it cannot be read
- `bool open() override` // Initialize file and screen
- `void _drawContent() override` // Protected: draw the hex dump content, or a note in its place while the file is read or for a file without bytes
- `void _drawFooter() override` // Protected: draw the footer with the hints for the file and the offset as they are now
- `Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override` // Handle navigation input

## FileBrowser (FileBrowser.h)

- `explicit FileBrowser(String directoryOrPath = "/", String targetFile = "", bool restrictToRoot = false)` // Start in directoryOrPath with the entry targetFile selected. Without a targetFile, a path whose last part has a dot is taken for a file, by a restricted browser only once the card says so: the browser starts in its folder and selects it. restrictToRoot confines the browser to that folder; a root path it refuses, or one with a dot that the card has nothing for, shows "Invalid root folder"
- `explicit FileBrowser(const char* directoryOrPath, const char* targetFile = nullptr, bool restrictToRoot = false)` // The same from C strings; a null targetFile selects none
- `explicit FileBrowser(const __FlashStringHelper* directoryOrPath, const __FlashStringHelper* targetFile = nullptr, bool restrictToRoot = false)` // The same from FlashStrings (F() macro); a null targetFile selects none
- `explicit FileBrowser(decltype(nullptr), const char* targetFile = nullptr, bool restrictToRoot = false)` // The same for a directoryOrPath of nullptr, which the two forms above would both take: the top of the card, or no root it can use
- `~FileBrowser() override` // Destructor
- `bool addTextExtension(String extension)` // Add file extension to open with TextFileViewer, in lower case and without one leading dot, with a warning for more than 3 characters; one in the list already is not added again; false when it is not in the list afterwards: no room or memory for it
- `bool addTextExtension(const char* extension)` // Add file extension to open with TextFileViewer, from a C string; false as above
- `bool addTextExtensionF(const __FlashStringHelper* extension)` // Add file extension to open with TextFileViewer, from FlashString (F() macro); false as above
- `void clearTextExtensions()` // Empty the list of text extensions: every file then opens with BinaryFileViewer
- `bool resetTextExtensions()` // Put the built-in list of text extensions back: log and txt; false, the list as it was, without the memory for it
- `bool setTextExtensions(const String* extensions, uint8_t count)` // Replace the list of text extensions, each in lower case and without one leading dot; a count of 0 empties it; false for a null array, which changes nothing, and when fewer than count could be stored
- `bool navigateToDirectory(String directory)` // Go to a folder and list it; false, with the browser left in the folder it was in, when it cannot be entered or listed
- `bool navigateToDirectory(const char* directory)` // Navigate to directory, from a C string
- `bool navigateToDirectoryF(const __FlashStringHelper* directory)` // Navigate to directory, from FlashString (F() macro)
- `String getCurrentDirectory() const` // Get current directory path
- `bool reloadDirectory()` // Mount the card again and reload the current directory; the selected entry stays selected if it is still there, and with none the file the browser was given is selected once; false if the folder cannot be listed
- `Screen *actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) override` // Handle input as a menu does; SELECT reads the card again while the browser shows a reason that reading again can change, and on an empty top folder
- `bool open() override` // Initialize and load directory
- `void _drawContent() override` // Protected: draw the rows, or "Loading..." while the card is read with none to show
- `void _drawFooter() override` // Protected: draw the footer with the hints for the state the browser is in: none while the card is read, back and retry while SELECT reads the card again, else those of the listing
- `const char *_getHeaderText(char *buffer, uint8_t size) const override` // Protected: title at the root; below it the path of the current directory, its end kept when it does not fit
- `bool _isMenuItemEnabled(uint8_t index) const override` // Protected: the empty-folder placeholder is not selectable
- `Screen *_getSelectedMenuItemScreen(int index) override` // Protected: handle file/directory selection
- `const char *_getMenuItemConfigValue(uint8_t index) override` // Protected: show file sizes
- `virtual bool _isValidFile(const String& filename)` // Protected: whether a file is listed, asked once for each file of a folder that is being listed; every file by default. Folders are not asked about and are always listed
- `typedef FileBrowser *(*BrowserFactory)()` // Protected: creates a browser of the class of a subclass, as its constructor leaves it; nullptr without the memory for one
- `void _setBrowserFactory(BrowserFactory factory)` // Protected: set what creates the browser a file viewer leads back to. A subclass gives a function that creates an object of its own class, in its constructor: without one the browser that comes back is a plain FileBrowser, which has none of its overrides

## LoggerScreen (LoggerScreen.h)

- `enum LogLevel` // Kept for compatibility and unused: no method takes one, and its numbers differ from those of ILogger::Level. LEVEL_INFO, LEVEL_WARN, LEVEL_ERROR, LEVEL_DEBUG
- `LoggerScreen()` // Constructor with the title "Logger"
- `explicit LoggerScreen(const char* title)` // Constructor with title
- `explicit LoggerScreen(String title)` // Constructor with title from String object
- `explicit LoggerScreen(const __FlashStringHelper* title)` // Constructor with title from FlashString
- `explicit LoggerScreen(decltype(nullptr))` // Constructor for nullptr, which the C-string and the flash forms would both take: no title, as a null title
- `~LoggerScreen() override` // Destructor
- `bool open() override` // Override to replay buffered entries when opening
- `void setTimestampEnabled(bool enabled)` // Enable/disable timestamp display in log messages
- `bool isTimestampEnabled() const` // Check if timestamps are enabled: the choice made, or without one whether the display is larger than a small one
- `void setColorCodingEnabled(bool enabled)` // Enable/disable color coding for different log levels
- `bool isColorCodingEnabled() const` // Check if color coding is enabled
- `void resetTimestamp()` // Reset timestamp reference point to current time

### Rotational Buffer Management

- `void setLogBufferSize(uint16_t size)` // Set size of rotational log buffer (0 = disabled); it stays off where the heap has no room for it and 512 bytes more
- `uint16_t getLogBufferSize() const` // Get current buffer size
- `void clearLogBuffer()` // Clear all entries from log buffer
- `uint16_t getLogBufferCount() const` // Get number of entries currently in buffer
- `void replayLogBuffer()` // Clear the page of an open screen and draw the newest buffered entries that fit it again, with the settings as they are now; nothing without entries or while closed

### Logging Interface

- `void info(const char* fmt, ...)` // Log info message with printf-style formatting
- `void warn(const char* fmt, ...)` // Log warning message with printf-style formatting
- `void err(const char* fmt, ...)` // Log error message with printf-style formatting
- `void debug(const char* fmt, ...)` // Log debug message with printf-style formatting
- `void info(String message)` // Log info message from String object
- `void warn(String message)` // Log warning message from String object
- `void err(String message)` // Log error message from String object
- `void debug(String message)` // Log debug message from String object
- `void infoF(const __FlashStringHelper *fmt, ...)` // Log info message from FlashString (F() macro) with printf-style formatting
- `void warnF(const __FlashStringHelper *fmt, ...)` // Log warning message from FlashString (F() macro) with printf-style formatting
- `void errF(const __FlashStringHelper *fmt, ...)` // Log error message from FlashString (F() macro) with printf-style formatting
- `void debugF(const __FlashStringHelper *fmt, ...)` // Log debug message from FlashString (F() macro) with printf-style formatting
- `ILogger* asLogger()` // Get ILogger adapter for CompositeLogger compatibility; created by the first call, outlives the screen and then does nothing; nullptr when out of memory
- `bool attachLogger(ILogger* adapter)` // Take over the adapter of a LoggerScreen that is gone, which then logs here with its mute and minimum level; one detached adapter waits at a time; false for any other logger or when this screen has another adapter

## Keyboard (Keyboard.h)

- `Keyboard()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither
- `bool update()` // Update keyboard state by reading current values, reporting no change; false if refused, and the state stays as it is
- `bool isKeyPressed() const` // Check if any key is currently pressed; false if refused
- `bool isKeyPressed(uint8_t row, uint8_t column) const` // Check if the key at a row and column (0-7 each) is pressed now, leaving changes() as it is; false if refused or out of range
- `uint8_t readRow(uint8_t row) const` // Read the keys of a row (0-7) as they are now, bit 0 for column 0, leaving changes() as it is; 0 if refused or out of range
- `bool readState(uint8_t (&state)[KeyboardChangeIterator::ROWS]) const` // Read all eight rows as they are now, one byte each as readRow() gives it, leaving changes() as it is; false if refused, with state left as it was
- `bool isShiftPressed() const` // Check if the shift key is pressed now, leaving changes() as it is; false if refused
- `KeyboardChangeIterator changes()` // Get iterator for keyboard state changes since last update; no changes if refused
- `uint8_t getFirstJustPressedKey()` // Get first key that was just pressed; 0 if none or refused

## KeyboardChangeIterator (KeyboardChangeIterator.h)

- `KEY_SPACE`, `KEY_SHIFT`, `KEY_ENTER`, `KEY_BREAK`, `KEY_CLEAR`, `KEY_RIGHT`, `KEY_LEFT`, `KEY_DOWN`, `KEY_UP` // Values of keyValue() for the keys without a character; enumerators of the class, used as `KeyboardChangeIterator::KEY_ENTER`
- `static const uint8_t ROWS = 8` // Rows of the keyboard matrix; a keyboard state is one byte for each of them
- `static const uint8_t SHIFT_ROW = 7`, `static const uint8_t SHIFT_MASK = 0x01` // Row of the shift key in the matrix and its bit in that row
- `KeyboardChangeIterator(const uint8_t* previous, const uint8_t* current)` // Constructor with previous and current keyboard states
- `bool hasNext() const` // Check if the iterator is on a change; the accessors answer 0, false and an empty name once it is not
- `void next()` // Advance to next keyboard change
- `uint8_t keyIndex() const` // Get linear key index (0-63)
- `uint8_t row() const` // Get keyboard row (0-7)
- `uint8_t column() const` // Get keyboard column (0-7)
- `bool wasPressed() const` // Check if key was pressed in previous state
- `bool isPressed() const` // Check if key is pressed in current state
- `bool wasJustPressed() const` // Check if key was just pressed (transition from released to pressed)
- `bool wasReleased() const` // Check if key was just released (transition from pressed to released)
- `uint8_t keyValue() const` // Get the character of the current key or its KEY_* value; a released key with the shift state it was held in
- `String keyName() const` // Get human-readable name for current key
- `static const __FlashStringHelper* specialKeyName(uint8_t keyValue)` // Get the name of a key without a character of its own, held in flash: ENTER, CLEAR, BREAK, UP, DOWN, LEFT, RIGHT, SPACE or SHIFT; nullptr for any other value
- `bool isShiftPressed() const` // Check if the shift key is down in the current snapshot, at any position

## Video (Video.h)

- `Video()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither
- `void setViewPort(ViewPort viewPort)` // Set display viewport area
- `uint16_t getRowAddress(uint8_t y) const` // Get video memory address of row y of the viewport: its first cell on the screen, column 0 of the screen, not of the viewport
- `uint16_t getColumnAddress(uint16_t rowAddress, uint8_t x) const` // Get column address within row
- `uint16_t getAddress(uint8_t x, uint8_t y) const` // Get video memory address for coordinates
- `uint8_t getX() const` // Get current cursor X position
- `void setX(uint8_t x)` // Set cursor X position
- `uint8_t getY() const` // Get current cursor Y position
- `void setY(uint8_t y)` // Set cursor Y position
- `void setXY(uint8_t x, uint8_t y)` // Set cursor X and Y position
- `uint8_t getStartX() const` // Get viewport start X coordinate
- `uint8_t getEndX() const` // Get the column right of the viewport: x + width, one past its last column
- `uint8_t getStartY() const` // Get viewport start Y coordinate
- `uint8_t getEndY() const` // Get the row below the viewport: y + height, one past its last row
- `uint8_t getWidth() const` // Get viewport width
- `uint8_t getHeight() const` // Get viewport height
- `uint16_t getSize() const` // Get total viewport size
- `uint8_t getAbsoluteX(uint8_t x) const` // Convert relative X to absolute screen coordinate; a position past the edge of the screen gives its last column
- `uint8_t getAbsoluteY(uint8_t y) const` // Convert relative Y to absolute screen coordinate; a position past the edge of the screen gives its last row
- `bool cls()` // Clear screen with spaces; false if refused
- `bool cls(char character)` // Clear screen with specific character; false if refused
- `bool cls(const char* characters)` // Clear screen with character array; false if refused
- `bool cls(String characters)` // Clear screen with the characters of a String object; false if refused
- `bool clsF(const __FlashStringHelper* characters)` // Clear screen with the characters of a FlashString, read from flash as they are written; false if refused
- `bool cls(const char* characters, uint16_t length)` // Clear screen with character array of specific length; false if refused
- `bool clsRaw(uint8_t code)` // Clear screen with a character code written as it is, graphics codes included; false if refused
- `bool scroll()` // Scroll screen up by one row; false if refused
- `bool scroll(uint8_t rows)` // Scroll screen up by specified rows; false if refused
- `char* read(uint8_t x, uint8_t y, uint16_t length, bool raw)` // Read characters from screen at specified position and length into a new string that the caller must free(): raw=true gives the codes as they are in video memory, false converts them to the local character set; nullptr when refused or out of memory
- `uint16_t read(uint8_t x, uint8_t y, uint8_t *buffer, uint16_t length, bool raw)` // Read characters from video memory into a buffer of the caller, with no terminator; the number of cells read, 0 when refused
- `size_t write(uint8_t ch)` // Write single character (Print interface); 0 if refused
- `size_t write(const uint8_t* buffer, size_t size)` // Write buffer of characters (Print interface); 0 if refused
- `using Print::write` // Keep write(const char*) and write(const char*, size_t) of Print beside the two above, which hide them
- `size_t write(unsigned long n)`, `size_t write(long n)`, `size_t write(unsigned int n)`, `size_t write(int n)` // Write the low byte of a number, or a character, as one character, as Serial does; with them write(0) is a byte; 0 if refused
- `bool print(const char character, bool raw)` // Print character: raw=true writes it as a code as it is, false converts it from the local character set and lets control characters move the cursor; false if refused
- `bool print(uint8_t code, bool raw)` // Print a code held in a uint8_t as print(char, bool) does: print(code, true) writes the code, not its number
- `bool print(int code, bool raw)` // Print the low byte of an int as print(char, bool) does: print(0x80, true) writes the code, not its number
- `size_t print(char character, int base)` // Print the number of a character in a base, as Print does: print('A', HEX) writes 41
- `bool print(uint8_t x, uint8_t y, const char* str)` // Print string at specific coordinates; false if refused
- `bool print(uint8_t x, uint8_t y, String str)` // Print String object at specific coordinates; false if refused
- `bool printF(uint8_t x, uint8_t y, const __FlashStringHelper* str)` // Print FlashString at specific coordinates, read from flash as it is written; false if refused
- `bool print(uint8_t x, uint8_t y, const char* str, uint16_t length)` // Print the first length characters of an array at a position; it needs no terminating zero and does not stop at one; false if refused
- `bool writeRaw(uint8_t x, uint8_t y, const uint8_t* data, uint16_t length)` // Write character codes at specific coordinates as they are, graphics and control codes included; false if refused
- `void setAutoScroll(bool autoScroll)` // Enable/disable automatic scrolling
- `void setLowerCaseMod(bool hasLowerCaseMod)` // Configure lowercase character support
- `bool isAutoScroll() const` // Check if automatic scrolling is enabled
- `bool hasLowerCaseMod() const` // Check if lowercase character support is set as available
- `void set32CharacterLayout(bool enabled)` // Lay text out for the 32-character mode, in 32 columns on every other cell, or for 64 columns; a change puts the viewport back to the whole screen. The mode itself is switched with Cassette::set32CharacterMode()
- `bool is32CharacterLayout() const` // Check if text is laid out for the 32-character mode
- `bool captureToSD(const char* filename, bool useLocalCharacterSet = true)` // Capture current viewport to SD card file, appended after an empty line to a file that exists; useLocalCharacterSet=false writes the codes as read(..., true) returns them; needs #include <SDCard.h> in the sketch
- `bool captureToSD(String filename, bool useLocalCharacterSet = true)` // Capture current viewport to SD card file named by a String object; needs #include <SDCard.h> in the sketch
- `bool captureToSDF(const __FlashStringHelper* filename, bool useLocalCharacterSet = true)` // Capture current viewport to SD card file named by a FlashString; needs #include <SDCard.h> in the sketch
- `char convertModel1CharacterToLocal(char character) const` // Convert Model 1 character to local encoding: codes below 0x20 become '@' to '_', the empty graphics cells 0x80 and 0xC0 a space and every other code from 0x80 on '#'
- `char convertLocalCharacterToModel1(char character) const` // Convert local character to Model 1 encoding
- `using Print::print`, `using Print::println` // Keep the print() and println() overloads of Print beside the ones declared here

**Structs:**

- `struct ViewPort` // Viewport area definition with x, y, width, height

## Cassette (Cassette.h)

- `REST`, `NOTE_B0` // Notes of a melody for playSong() and playSongPGM(), as the frequencies in Hz that play() takes; REST is a silent note
- `NOTE_C1`, `NOTE_CS1`, `NOTE_D1`, `NOTE_DS1`, `NOTE_E1`, `NOTE_F1`, `NOTE_FS1`, `NOTE_G1`, `NOTE_GS1`, `NOTE_A1`, `NOTE_AS1`, `NOTE_B1` // Notes of octave 1
- `NOTE_C2`, `NOTE_CS2`, `NOTE_D2`, `NOTE_DS2`, `NOTE_E2`, `NOTE_F2`, `NOTE_FS2`, `NOTE_G2`, `NOTE_GS2`, `NOTE_A2`, `NOTE_AS2`, `NOTE_B2` // Notes of octave 2
- `NOTE_C3`, `NOTE_CS3`, `NOTE_D3`, `NOTE_DS3`, `NOTE_E3`, `NOTE_F3`, `NOTE_FS3`, `NOTE_G3`, `NOTE_GS3`, `NOTE_A3`, `NOTE_AS3`, `NOTE_B3` // Notes of octave 3
- `NOTE_C4`, `NOTE_CS4`, `NOTE_D4`, `NOTE_DS4`, `NOTE_E4`, `NOTE_F4`, `NOTE_FS4`, `NOTE_G4`, `NOTE_GS4`, `NOTE_A4`, `NOTE_AS4`, `NOTE_B4` // Notes of octave 4
- `NOTE_C5`, `NOTE_CS5`, `NOTE_D5`, `NOTE_DS5`, `NOTE_E5`, `NOTE_F5`, `NOTE_FS5`, `NOTE_G5`, `NOTE_GS5`, `NOTE_A5`, `NOTE_AS5`, `NOTE_B5` // Notes of octave 5
- `NOTE_C6`, `NOTE_CS6`, `NOTE_D6`, `NOTE_DS6`, `NOTE_E6`, `NOTE_F6`, `NOTE_FS6`, `NOTE_G6`, `NOTE_GS6`, `NOTE_A6`, `NOTE_AS6`, `NOTE_B6` // Notes of octave 6
- `NOTE_C7`, `NOTE_CS7`, `NOTE_D7`, `NOTE_DS7`, `NOTE_E7`, `NOTE_F7`, `NOTE_FS7`, `NOTE_G7`, `NOTE_GS7`, `NOTE_A7`, `NOTE_AS7`, `NOTE_B7` // Notes of octave 7
- `NOTE_C8`, `NOTE_CS8`, `NOTE_D8`, `NOTE_DS8` // Notes of octave 8
- `Cassette()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither
- `bool update()` // Refresh the cached state from the port, keeping its write-only bits; false if refused
- `bool writeRaw(bool value1, bool value2)` // Write raw values to cassette interface; false if refused
- `bool readRaw()` // Read raw boolean value from cassette input and reset its flip-flop; false as well if refused
- `bool readRaw(bool &level)` // Read the cassette input into level and reset its flip-flop; false if refused, with level left as it was
- `bool play(uint16_t frequency, uint32_t durationMs)` // Play tone at specific frequency and duration; false if refused
- `bool playSong(const int* melody, const float* durations, size_t numNotes, int bpm)` // Play song from RAM arrays; false if refused
- `bool playSongPGM(const int* melody, const float* durations, size_t numNotes, int bpm)` // Play song from PROGMEM arrays; false if refused
- `bool activateRemote()` // Activate cassette remote control; false if refused
- `bool deactivateRemote()` // Deactivate cassette remote control; false if refused
- `bool isRemoteActive() const` // Check if the remote control was last set active; the port is not read
- `bool setCharGenA()` // Set character generator to set A; false if refused
- `bool setCharGenB()` // Set character generator to set B; false if refused
- `bool isCharGenB() const` // Check if the character generator was last set to set B; the port is not read
- `bool is64CharacterMode()` // Check if display is in 64-character mode; not const, as it refreshes the cached state from the port. If refused, the mode last read, and true for an object that never read the port
- `bool is64CharacterMode(bool &is64)` // Read whether the display is in 64-character mode into is64; false if refused, with is64 left as it was
- `bool set32CharacterMode()` // Set 32-character display mode; false if refused
- `bool set64CharacterMode()` // Set 64-character display mode; false if refused

## ROM (ROM.h)

- `typedef void (*ContentPrinter)(const uint8_t *data, uint16_t length, uint16_t offset)` // Signature of a function that takes a block of content, its length and its offset; printROMContents() hands it a ROM block by block
- `ROM()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1; nullptr when there is neither
- `uint16_t getROMStartAddress(uint8_t rom) const` // Get start address for ROM number
- `uint16_t getROMLength(uint8_t rom) const` // Get length for ROM number
- `uint32_t getChecksum(uint8_t rom) const` // Calculate checksum for ROM number; 0 if refused
- `const __FlashStringHelper* identifyROM() const` // Identify ROM contents and return description string; nullptr if unknown or refused
- `bool dumpROMToSD(uint8_t rom, const char* filename) const` // Dump single ROM contents as binary to SD card file, replacing the file; needs #include <SDCard.h> in the sketch
- `bool dumpROMToSD(uint8_t rom, String filename) const` // Dump single ROM contents to SD card file named by a String object; needs #include <SDCard.h> in the sketch
- `bool dumpROMToSDF(uint8_t rom, const __FlashStringHelper* filename) const` // Dump single ROM contents to SD card file named by a FlashString; needs #include <SDCard.h> in the sketch
- `bool dumpAllROMsToSD(const char* filename) const` // Dump all ROMs combined as binary to SD card file, replacing the file; needs #include <SDCard.h> in the sketch
- `bool dumpAllROMsToSD(String filename) const` // Dump all ROMs combined to SD card file named by a String object; needs #include <SDCard.h> in the sketch
- `bool dumpAllROMsToSDF(const __FlashStringHelper* filename) const` // Dump all ROMs combined to SD card file named by a FlashString; needs #include <SDCard.h> in the sketch
- `bool printROMContents(uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32) const` // Print ROM contents to the logger in use; false without a logger or if refused
- `bool printROMContents(Print &output, uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32) const` // Print ROM contents to custom output; false if refused
- `bool printROMContents(uint8_t rom, ContentPrinter printer) const` // Hand ROM contents to a function in blocks of up to 64 bytes, in order, each with its offset in the ROM; false if refused or printer is null

## ROM Signatures (ROMSignatures.h)

The table `ROM::identifyROM()` searches. `ROM.cpp` alone includes it; it is a header of its own so that the native tests search the table the library ships with.

- `struct ROMSignature` // A ROM set: `name` and the checksums `romA`, `romB`, `romC`, `romD`
- `DIAG_ROM`, `SYS80_ROM5`, `SYS80_ROM4`, `SYS80_ROM3`, `SYS80_ROM2`, `SYS80_ROM1`, `LNW80_ROM2`, `LNW80_ROM1`, `HT1080Z`, `L2V1_3_TEC_KANA`, `L2V1_3_TEC`, `L2V1_3_HD_PATCH`, `L2V1_3_LC_PATCH`, `L2V1_3`, `L2V1_2_DELAY_PATCH`, `L2V1_2`, `L2V1_1B`, `L2V1_1A`, `L2V1_0`, `L1V1_2`, `L1V1_1`, `L1V1_0` // List of system ROM names. A name has 21 characters at most, a line of the smallest display. LI and LII are Level I and Level II BASIC; "Black" and "Blue" are the label of a System-80 ROM, "LC" is lower case.
- `ROM_SIGNATURES` // The known ROM sets, in flash; a romB, romC or romD of 0 stands for any checksum
- `static inline const char *findROMName(uint16_t a, uint16_t b, uint16_t c, uint16_t d)` // Name of the ROM set with these checksums, the entry that names more of B, C and D first; nullptr when unknown

## AddressBus (AddressBus.h)

Internal: used by Model1; a sketch reaches the bus through Model1.

(begin, end, setLogger, getLogger, isReadable, isWritable, setAsReadable, setAsWritable, tryWrite come from `BusBase`)

- `uint16_t readMemoryAddress() const` // Read 16-bit memory address from bus
- `void writeMemoryAddress(uint16_t address)` // Write 16-bit memory address to bus
- `void writeRefreshAddress(uint8_t address)` // Write 8-bit refresh address for DRAM operations; the bus is not checked for being writable
- `uint8_t readIOAddress() const` // Read 8-bit I/O address from bus
- `void writeIOAddress(uint8_t address)` // Write 8-bit I/O address to bus
- `char* getState() const` // Get current bus state for debugging as a new string that the caller must free(); nullptr when memory is out

## BusBase (BusBase.h)

Internal: used by Model1; a sketch reaches the bus through Model1.

Shared base for `AddressBus` and `DataBus`. CRTP rather than virtual, so it
inlines away on the bus-cycle path.

- `ILogger *_logger` // Protected: logger instance for debugging output
- `volatile bool _writable` // Protected: flag indicating if bus is configured for writing
- `void _setBus(bool writableOption)` // Protected: switch all pins to outputs or to inputs, unless the flag says they are: all ones for output, all zeros for input
- `void _release()` // Protected: make the pins inputs whatever the flag says: the direction register may have been written without it; then clear the latches, which leaves no pull-up on
- `char *_getState(const __FlashStringHelper *owner, const __FlashStringHelper *label, size_t size, char status, TWidth value) const` // Protected: get the state of the bus as a new string of `size` bytes that the caller frees: label, direction status, flag and the pin levels `value` in binary; nullptr, logged under the class name `owner`, when memory is out
- `BusBase()` // Constructor: no logger, bus taken as readable
- `void begin()` // Initialize bus pins and configuration: inputs, written to the port whatever the flag says
- `void end()` // Reset bus to default state: inputs, written to the port whatever the flag says
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get logger instance; nullptr when none is set
- `bool isReadable() const` // Check if bus is in read mode
- `bool isWritable() const` // Check if bus is in write mode
- `void setAsReadable()` // Configure bus pins as inputs
- `void setAsWritable()` // Configure bus pins as outputs
- `bool tryWrite(TWidth value)` // Put a value on the lines of the bus if it is writable; false, with nothing driven and nothing logged, if it is not

## DataBus (DataBus.h)

Internal: used by Model1; a sketch reaches the bus through Model1.

(begin, end, setLogger, getLogger, isReadable, isWritable, setAsReadable, setAsWritable, tryWrite come from `BusBase`)

- `uint8_t readData() const` // Read 8-bit data from bus
- `void writeData(uint8_t data)` // Write 8-bit data to bus
- `char* getState() const` // Get current bus state for debugging as a new string that the caller must free(); nullptr when memory is out

## Model1LowLevel (Model1LowLevel.h)

- `static void configWriteRAS(uint8_t outputMode)` // Configure RAS pin as INPUT or OUTPUT
- `static void configWriteCAS(uint8_t outputMode)` // Configure CAS pin as INPUT or OUTPUT
- `static void configWriteMUX(uint8_t outputMode)` // Configure MUX pin as INPUT or OUTPUT
- `static void configWriteRD(uint8_t outputMode)` // Configure RD pin as INPUT or OUTPUT
- `static void configWriteWR(uint8_t outputMode)` // Configure WR pin as INPUT or OUTPUT
- `static void configWriteIN(uint8_t outputMode)` // Configure IN pin as INPUT or OUTPUT
- `static void configWriteOUT(uint8_t outputMode)` // Configure OUT pin as INPUT or OUTPUT
- `static void configWriteINT(uint8_t outputMode)` // Configure INT pin as INPUT or OUTPUT
- `static void configWriteTEST(uint8_t outputMode)` // Configure TEST pin as INPUT or OUTPUT
- `static void configWriteWAIT(uint8_t outputMode)` // Configure WAIT pin as INPUT or OUTPUT
- `static void configWriteSYS_RES(uint8_t outputMode)` // Configure SYS_RES pin direction; input only: the Model I drives the line
- `static void configWriteINT_ACK(uint8_t outputMode)` // Configure INT_ACK pin direction; input only: the Model I drives the line
- `static void writeRAS(uint8_t value)` // Set RAS signal HIGH or LOW
- `static void writeCAS(uint8_t value)` // Set CAS signal HIGH or LOW
- `static void writeMUX(uint8_t value)` // Set MUX signal HIGH or LOW
- `static void writeRD(uint8_t value)` // Set RD signal HIGH or LOW
- `static void writeWR(uint8_t value)` // Set WR signal HIGH or LOW
- `static void writeIN(uint8_t value)` // Set IN signal HIGH or LOW
- `static void writeOUT(uint8_t value)` // Set OUT signal HIGH or LOW
- `static void writeINT(uint8_t value)` // Set INT signal HIGH or LOW
- `static void writeTEST(uint8_t value)` // Set TEST signal HIGH or LOW
- `static void writeWAIT(uint8_t value)` // Set WAIT signal HIGH or LOW
- `static void writeSYS_RES(uint8_t value)` // Switch the pull-up of the SYS_RES pin; the pin has to stay an input
- `static void writeINT_ACK(uint8_t value)` // Switch the pull-up of the INT_ACK pin; the pin has to stay an input
- `static uint8_t configReadRAS()` // Read RAS pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadCAS()` // Read CAS pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadMUX()` // Read MUX pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadRD()` // Read RD pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadWR()` // Read WR pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadIN()` // Read IN pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadOUT()` // Read OUT pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadINT()` // Read INT pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadTEST()` // Read TEST pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadWAIT()` // Read WAIT pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadSYS_RES()` // Read SYS_RES pin configuration (INPUT/OUTPUT)
- `static uint8_t configReadINT_ACK()` // Read INT_ACK pin configuration (INPUT/OUTPUT)
- `static uint8_t readRAS()` // Read RAS signal current state (HIGH/LOW)
- `static uint8_t readCAS()` // Read CAS signal current state (HIGH/LOW)
- `static uint8_t readMUX()` // Read MUX signal current state (HIGH/LOW)
- `static uint8_t readRD()` // Read RD signal current state (HIGH/LOW)
- `static uint8_t readWR()` // Read WR signal current state (HIGH/LOW)
- `static uint8_t readIN()` // Read IN signal current state (HIGH/LOW)
- `static uint8_t readOUT()` // Read OUT signal current state (HIGH/LOW)
- `static uint8_t readINT()` // Read INT signal current state (HIGH/LOW)
- `static uint8_t readTEST()` // Read TEST signal current state (HIGH/LOW)
- `static uint8_t readWAIT()` // Read WAIT signal current state (HIGH/LOW)
- `static uint8_t readSYS_RES()` // Read SYS_RES signal current state (HIGH/LOW)
- `static uint8_t readINT_ACK()` // Read INT_ACK signal current state (HIGH/LOW)
- `static void writeAddressBus(uint16_t address)` // Write 16-bit address to address bus
- `static uint16_t readAddressBus()` // Read 16-bit address from address bus
- `static inline void configWriteAddressBus(uint16_t outputMode)` // Set the direction of the address bus pins, a bit for each: 1 for output, 0 for input
- `static void writeDataBus(uint8_t data)` // Write 8-bit data to data bus
- `static uint8_t readDataBus()` // Read 8-bit data from data bus
- `static inline void configWriteDataBus(uint8_t outputMode)` // Set the direction of the data bus pins, a bit for each: 1 for output, 0 for input
- `static uint16_t configReadAddressBus()` // Get the direction of the address bus pins, a bit for each: 1 for output, 0 for input
- `static uint8_t configReadDataBus()` // Get the direction of the data bus pins, a bit for each: 1 for output, 0 for input
- `static uint64_t getStateData()` // Get the levels of all lines as packed data: the address bus in bits 63-48, the data bus in bits 47-40, every control signal at its bit of the signal list and DETECT_5V in bit 32; the other bits are 0
- `static uint64_t getStateConfigData()` // Get the direction of all lines (INPUT=0, OUTPUT=1) as packed data, each at the bits its level has in getStateData(); the other bits are 0

## SDCardClass (SDCard.h)

The shield's SD card slot, as the global `SDCard`. Every mount in the library goes through it.

- `enum SDCardStatus : uint8_t` // What the card in the slot amounts to: SD_CARD_STATUS_OK, SD_CARD_STATUS_NO_CARD, SD_CARD_STATUS_CARD_ERROR, SD_CARD_STATUS_NO_FAT_VOLUME
- `static constexpr uint8_t SELECT_PIN = 49` // Chip select pin of the slot on the shield
- `static const char FOR_WRITING_HINT[]` // End of a line about a file that cannot be opened for writing, held in flash: " for writing (8.3 names only, in a folder that exists)"; a char array, so cast it to const __FlashStringHelper * for print() and log it with %S
- `uint8_t getSelectPin() const` // Get SD card chip select pin number
- `bool mount()` // Mount the card unless a mount is remembered
- `bool remount()` // Mount the card again whatever is remembered; false when it cannot be mounted: no card, a card that fails, or no FAT volume (getStatus() says which)
- `bool isMounted() const` // Check if a mount is remembered, without touching the card
- `SDCardStatus getStatus()` // Get what the card amounts to: ok while a mount is remembered, without touching the card; otherwise the card is asked, and mounted if it can be
- `const __FlashStringHelper* getStatusText(SDCardStatus status) const` // Get a status as text held in flash, for a log line or a display: "card mounted", "no card", "card error" or "no FAT volume"
- `File open(const char *path, uint8_t mode = FILE_READ)` // Open a file, mounting the card first if needed or if it does not answer; a closed file, card untouched, for a null or empty path
- `File open(String path, uint8_t mode = FILE_READ)` // Open a file named by an Arduino String object; a String that could not be allocated opens nothing
- `File openF(const __FlashStringHelper *path, uint8_t mode = FILE_READ)` // Open a file named by a FlashString (F() macro); a path that cannot be copied into RAM opens nothing
- `extern SDCardClass SDCard` // Global instance for the shield's SD card slot

## ILogger (ILogger.h)

- `static const size_t LOG_MESSAGE_SIZE = 255` // Bytes a message is formatted into, the terminating zero included; a longer message is cut off
- `enum Level : uint8_t` // Levels of a log line, from the least to the most severe: LOGGER_LEVEL_DEBUG, LOGGER_LEVEL_INFO, LOGGER_LEVEL_WARN, LOGGER_LEVEL_ERROR
- `virtual ~ILogger()` // Lets a logger be deleted through this interface
- `void mute()` // Drop everything from now on: lines of every level and the Print path
- `void unmute()` // Log again, from the minimum level up
- `bool isMuted() const` // Check if the logger is muted
- `void setMinimumLevel(Level level)` // Drop the lines below a level; LOGGER_LEVEL_DEBUG, the default, lets every line pass; the Print path has no level and is not affected
- `Level getMinimumLevel() const` // Get the lowest level that is logged
- `virtual void info(const char* fmt, ...) = 0` // Log info message with printf-style formatting
- `virtual void warn(const char* fmt, ...) = 0` // Log warning message with printf-style formatting
- `virtual void err(const char* fmt, ...) = 0` // Log error message with printf-style formatting
- `virtual void debug(const char* fmt, ...) = 0` // Log debug message with printf-style formatting
- `void info(String message)` // Log info message from String object
- `void warn(String message)` // Log warning message from String object
- `void err(String message)` // Log error message from String object
- `void debug(String message)` // Log debug message from String object
- `void infoF(const __FlashStringHelper *fmt, ...)` // Log informational message from FlashString (F() macro)
- `void warnF(const __FlashStringHelper *fmt, ...)` // Log warning message from FlashString (F() macro)
- `void errF(const __FlashStringHelper *fmt, ...)` // Log error message from FlashString (F() macro)
- `void debugF(const __FlashStringHelper *fmt, ...)` // Log debug message from FlashString (F() macro)
- `static bool isSet(const ILogger *logger)` // Whether a logger pointer is set, not nullptr; in a sketch that makes no logger object it is false without a test, so that the compiler drops every line logged behind it
- `static bool accepts(const ILogger *logger, Level level)` // Whether a line of a level would be logged: the pointer is set, the logger is not muted and the level is not below its minimum level; asks that logger alone, not the loggers a CompositeLogger holds; false without a test, as isSet() is, in a sketch that makes no logger object
- `template <typename... Args> static inline void logInfoF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)` // Log info message from F() format to a logger pointer that may be nullptr, which logs nothing; takes the place of `if (ILogger::isSet(logger)) logger->infoF(...)`
- `template <typename... Args> static inline void logWarnF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)` // Log warning message from F() format to a logger pointer that may be nullptr
- `template <typename... Args> static inline void logErrF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)` // Log error message from F() format to a logger pointer that may be nullptr
- `template <typename... Args> static inline void logDebugF(ILogger *logger, const __FlashStringHelper *fmt, Args... args)` // Log debug message from F() format to a logger pointer that may be nullptr
- `virtual size_t write(uint8_t ch) = 0` // Write single character (Print interface)
- `virtual size_t write(const uint8_t *buffer, size_t size) = 0` // Write buffer of characters (Print interface)
- `using Print::write` // Keep write(const char*) and write(const char*, size_t) of Print beside the two above, which hide them
- `size_t write(unsigned long n)`, `size_t write(long n)`, `size_t write(unsigned int n)`, `size_t write(int n)` // Write the low byte of a number, or a character, as one character, as Serial does; with them write(0) is a byte
- `ILogger()` // Protected: every logger is made through it; it notes that the sketch has a logger, for isSet()
- `bool _accepts(Level level) const` // Protected: whether a line of a level is logged, which is when the logger is not muted and the level is not below its minimum level
- `virtual void _logFormatted(Level level, const char* message)` // Protected: log a message that is already formatted; the default hands it to the level methods as the argument of "%s"
- `static void _forwardFormatted(ILogger &logger, Level level, const char *message)` // Protected: hand a formatted message to another logger, unless that logger drops the lines of the level
- `static const uint8_t LEVEL_PREFIX_SIZE = 8` // Protected: bytes of the prefix of a level, the terminating zero included
- `static const __FlashStringHelper *_levelPrefix(Level level)` // Protected: prefix the loggers of the library start a line of a level with, as "[INFO] ". It is held in flash, once for all of them
- `void _dispatch(Level level, const char *message)` // Protected: hand a formatted message to the level method of its level, as the argument of "%s"
- `virtual void _format(Level level, const char *fmt, va_list args, bool inFlash)` // Protected: format a line into the one buffer a line takes up and log the result, from a format held in RAM or, with inFlash, in flash; a null format logs nothing, and a line that the logger drops is not formatted. Virtual, so that a sketch that makes no logger links no formatter
- `void _formatFlash(Level level, const __FlashStringHelper *fmt, va_list args)` // Protected: format a format string held in flash into the one buffer a line takes up and log the result; a line that the logger drops is not formatted

## FormatLogger (ILogger.h)

`FormatLogger` - the abstract base of `SerialLogger`, `SDCardLogger`,
`CompositeLogger` and the adapter of `LoggerScreen::asLogger()`. Its four
level methods, defined once in `ILogger.cpp`, format a line with `_format()`
and hand it to `_logFormatted()`. A logger built on it implements
`_logFormatted()` and the two `write()` methods. It has no data members and
no destructor of its own.

- `void _logFormatted(Level level, const char* message) override = 0` // Protected: log a message the level methods formatted; pure, because the default of ILogger hands it back to them, which recurses
- `void info(const char* fmt, ...) override` // Format an informational line and log it through _logFormatted()
- `void warn(const char* fmt, ...) override` // Format a warning and log it through _logFormatted()
- `void err(const char* fmt, ...) override` // Format an error line and log it through _logFormatted()
- `void debug(const char* fmt, ...) override` // Format a debug line and log it through _logFormatted()
- `using ILogger::debug`, `using ILogger::err`, `using ILogger::info`, `using ILogger::warn` // Keep the String overloads of ILogger beside the overrides above

## SerialLogger (SerialLogger.h)

- `void _logFormatted(Level level, const char *message) override` // Protected: write a formatted message as one line, unless muted or below the minimum level; while Serial does not transmit, a line that does not fit in the room the core has left is dropped whole
- `size_t write(uint8_t ch)` // Write single character to serial output, a line feed as CR LF; 0 when muted, or while Serial does not transmit and the core has no room left for it
- `size_t write(const uint8_t* buffer, size_t size)` // Write buffer of characters to serial output; 0 when muted or for a null buffer; while Serial does not transmit, characters the core has no room for are dropped
- `void flush()` // Wait until Serial has sent what was written to it; returns at once while Serial does not transmit
- `using ILogger::write` // Keep the other forms of write() of ILogger beside the two overrides above: a text, a buffer of char and a number
- `void setTimestampEnabled(bool enabled)` // Start each log line with the time since power-on as HH:MM:SS (off by default); the Print path is written as it is
- `bool isTimestampEnabled() const` // Check if log lines start with a timestamp

(info, warn, err and debug with a format come from `FormatLogger`; mute, unmute, isMuted, setMinimumLevel, getMinimumLevel from `ILogger`)

## SDCardLogger (SDCardLogger.h)

- `enum SDCardLoggerFailure : uint8_t` // Why an SDCardLogger takes no lines: SD_LOGGER_OK, SD_LOGGER_NO_NAME, SD_LOGGER_NO_CARD, SD_LOGGER_NO_OPEN, SD_LOGGER_NO_WRITE
- `void _logFormatted(Level level, const char *message) override` // Protected: append a formatted message as one line, unless muted or below the minimum level
- `explicit SDCardLogger(const char* filename = "log.txt")` // Constructor with optional filename, which is copied (up to 31 characters)
- `explicit SDCardLogger(String filename)` // Constructor with filename from String object, which is copied (up to 31 characters)
- `explicit SDCardLogger(const __FlashStringHelper* filename)` // Constructor with filename from FlashString (F() macro), which is copied without the heap (up to 31 characters)
- `explicit SDCardLogger(decltype(nullptr))` // Constructor for nullptr, which leaves the logger without a file as a null filename does
- `bool begin()` // Initialize SD card and open the log file for writing once; false when either fails, which is said on Serial if the sketch has started it
- `bool isFailed() const` // Check if the logger has stopped: begin() failed, or the file could not be opened or written since; every line is dropped until a begin() succeeds
- `const char* getFilename() const` // Get the path of the log file as it was copied; empty when the one given was missing or did not fit
- `SDCardLoggerFailure getFailure() const` // Get why the logger has stopped, SD_LOGGER_OK while it has not; isFailed() is true for every other value
- `size_t write(uint8_t ch)` // Write single character to SD card when its line ends; 0 when muted or failed
- `size_t write(const uint8_t* buffer, size_t size)` // Write buffer of characters to SD card, one open per line; 0 when muted or failed; a failure inside the call drops the characters behind it
- `void flush()` // Write a line of the Print path that has not ended yet to SD card
- `using ILogger::write` // Keep the other forms of write() of ILogger beside the two overrides above: a text, a buffer of char and a number
- `void setTimestampEnabled(bool enabled)` // Start each log line with the time since power-on as HH:MM:SS, and each run with one session marker line (off by default); the Print path is written as it is
- `bool isTimestampEnabled() const` // Check if log lines start with a timestamp

(info, warn, err and debug with a format come from `FormatLogger`; mute, unmute, isMuted, setMinimumLevel, getMinimumLevel from `ILogger`)

## CompositeLogger (CompositeLogger.h)

- `void _logFormatted(Level level, const char *message) override` // Protected: forward a formatted message to all registered loggers, unless muted or below the minimum level
- `CompositeLogger()` // Constructor initializing empty logger list
- `bool addLogger(ILogger* logger)` // Add a logger to the composite logger (max 8 loggers); false for no logger, this logger itself, one that is registered already or a full list
- `bool addLogger(ILogger& logger)` // Add logger given by reference, with the same refusals
- `bool removeLogger(ILogger* logger)` // Remove specific logger from composite; true when it was registered
- `bool removeLogger(ILogger& logger)` // Remove specific logger given by reference; true when it was registered
- `void clearLoggers()` // Remove all registered loggers
- `uint8_t getLoggerCount() const` // Get number of registered loggers
- `bool hasLogger(const ILogger* logger) const` // Check if specific logger is registered
- `bool hasLogger(const ILogger& logger) const` // Check if specific logger given by reference is registered
- `size_t write(uint8_t ch)` // Write single character to all registered loggers that are not muted; 1 when a logger took it, 0 when none did or when muted
- `size_t write(const uint8_t* buffer, size_t size)` // Write buffer to all registered loggers that are not muted; size when a logger took any of it, 0 when none did or when muted
- `void flush()` // Flush all registered loggers, so that one that holds text back writes it
- `using ILogger::write` // Keep the other forms of write() of ILogger beside the two overrides above: a text, a buffer of char and a number

(info, warn, err and debug with a format come from `FormatLogger`; mute, unmute, isMuted, setMinimumLevel, getMinimumLevel from `ILogger`)

## DisplayProviderBase (DisplayProviderBase.h)

`DisplayProviderBase<TDisplay>` - driver ownership shared by every provider.
Holds the driver pointer, implements `getGFX()` and `destroy()` and cannot be
copied. It has no destructor: the class that derives from it calls `destroy()`
from its own.

The surface of 0 by 0 pixels that `getGFX()` returns without a driver, and
`M1Shield.getGFX()` without a display, is `m1NullGFX()` in `src/NullGFX.cpp`,
the one source of the library without a header: each place that uses it
declares it, so that it is no name of the interface, and the file is built
only into a sketch with the GFX library.

- `TDisplay* _display` // Protected: the driver, null before create() and after destroy()
- `bool _reset(TDisplay* created)` // Protected: replace the driver with one allocated by new (std::nothrow); false when that is null. Called after destroy(), which frees the old driver before the new one is allocated
- `DisplayProviderBase()` // Constructor: no driver yet
- `Adafruit_GFX &getGFX() override` // Get the driver as Adafruit_GFX; without one, before create() succeeded or after destroy(), a surface of 0 by 0 pixels that draws nothing
- `void destroy() override` // Delete the driver object, if there is one

## DisplayProviderTFT (DisplayProviderTFT.h)

`DisplayProviderTFTCore<TDisplay>` - shared base for seven SPI TFT providers,
on top of `DisplayProviderBase`. Implements `display()` and `convertColor()`;
each provider supplies `create()`, `getName()`, `getScreenWidth()`,
`getScreenHeight()` and a destructor that calls `destroy()`, so that the
template keeps no vtable of its own in RAM.

- `bool display() override` // Check that there is a driver; a TFT has nothing to push out
- `uint16_t convertColor(uint16_t color) override` // Return the RGB565 color as it is

`DisplayProviderTFT<TDisplay>` - `DisplayProviderTFTCore` with the destructor
that releases the driver, for a provider that declares none: `Display_ILI9325`
and providers written for a sketch.

- `~DisplayProviderTFT() override` // Releases the driver on behalf of the providers, which declare no destructor

## DisplayProviderMono (DisplayProviderMono.h)

`DisplayProviderMono<TDisplay, litColor, unlitColor>` - shared base for the
monochrome providers `Display_SSD1306` and `Display_SH1106`, on top of
`DisplayProviderBase`. Implements `display()`, `convertColor()` (lit or unlit
by `rgb565IsMonoForeground()`) and `isMonochrome()`; each provider supplies
`create()`, `getName()`, `getScreenWidth()`, `getScreenHeight()` and a
destructor that calls `destroy()`.

- `bool _started(bool begun)` // Protected: last step of create(), given the result of the driver's begin(): frees the driver on failure, clears the buffer on success
- `bool display() override` // Push the framebuffer out to the panel; false when there is no driver
- `uint16_t convertColor(uint16_t color) override` // Convert an RGB565 color to the value the driver calls lit or unlit
- `bool isMonochrome() const override` // Report a panel that only has lit and unlit pixels

## DisplayProvider (DisplayProvider.h)

- `virtual bool create(int8_t cs, int8_t dc, int8_t rst) = 0` // Create display instance on the pins given; an I2C panel ignores cs and dc
- `virtual void destroy() = 0` // Destroy display instance and free resources
- `virtual ~DisplayProvider() = default` // Virtual destructor
- `virtual Adafruit_GFX& getGFX() = 0` // Get Adafruit_GFX interface for drawing
- `virtual bool display() = 0` // Update display with buffered content (for buffered displays)
- `virtual uint16_t convertColor(uint16_t color) = 0` // Convert RGB565 color to display-specific format
- `virtual bool isMonochrome() const` // Default false; true in Display_SSD1306 and Display_SH1106
- `virtual const char* getName() const = 0` // Get display driver name
- `virtual uint16_t getScreenWidth() const = 0` // Get display width in pixels
- `virtual uint16_t getScreenHeight() const = 0` // Get display height in pixels

**Available Display Drivers:**

One class for each panel, in the header of its name; a sketch includes the header of the panel it uses.

**Display_ST7789_240x240 (Display_ST7789_240x240.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_ST7789_240x240() override` // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)

**Display_ST7789_320x170 (Display_ST7789_320x170.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_ST7789_320x170() override` // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)

**Display_ST7789_320x240 (Display_ST7789_320x240.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_ST7789_320x240() override` // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)

**Display_ST7796 (Display_ST7796.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_ST7796() override` // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)

**Display_ST7735 (Display_ST7735.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_ST7735() override` // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)

**Display_ILI9341 (Display_ILI9341.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_ILI9341() override` // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)

**Display_ILI9325 (Display_ILI9325.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels

**Display_HX8357 (Display_HX8357.h):**

- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create the driver with the given pins and initialize the panel; false without a data/command pin or when memory is out
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_HX8357() override` // Releases the driver: the core base leaves that to the provider (DisplayProviderTFT.h)

**Display_SSD1306 (Display_SSD1306.h):**

- `explicit Display_SSD1306(bool useSPI = true, uint8_t i2cAddress = 0x3C)` // Constructor with SPI/I2C mode selection and the address used in I2C mode
- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create SSD1306 display instance on the selected bus (I2C mode ignores cs and dc, SPI mode needs both); on I2C false when no panel answers at the address
- `bool createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1)` // Select I2C mode at the given address and create the display instance
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_SSD1306() override` // Releases the driver: the bases leave that to the provider (DisplayProviderBase.h)

**Display_SH1106 (Display_SH1106.h):**

- `explicit Display_SH1106(bool useSPI = false, uint8_t i2cAddress = 0x3C)` // Constructor with SPI/I2C mode selection and the address used in I2C mode
- `bool create(int8_t cs, int8_t dc, int8_t rst) override` // Create SH1106 display instance on the selected bus (I2C mode ignores cs and dc, SPI mode needs dc)
- `bool createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1)` // Select I2C mode at the given address and create the display instance
- `const char *getName() const override` // Get display provider name
- `uint16_t getScreenWidth() const override` // Get display width in pixels
- `uint16_t getScreenHeight() const override` // Get display height in pixels
- `~Display_SH1106() override` // Releases the driver: the bases leave that to the provider (DisplayProviderBase.h)

## Port Configuration (port_config.h)

Hardware pin mappings and port bit masks for TRS-80 Model I signal connections to Arduino Mega 2560 pins.

- `BUS_ADDR_LOW_PORT`, `BUS_ADDR_HIGH_PORT` // Low- and high-byte port for Address Bus
- `BUS_DATA_PORT` // Byte port for Data Bus
- `BUS_ADDR_FIRST_PIN`, `BUS_ADDR_LAST_PIN`, `BUS_DATA_FIRST_PIN`, `BUS_DATA_LAST_PIN` // Arduino pins of the buses: 22 to 37 for the address bus, A0 to A7 for the data bus
- `PIN_SYS_RES_ON`, `PIN_SYS_RES_OFF`, `PIN_SYS_RES_NUMBER`, `PIN_SYS_RES_PORT` // Port L, Bit(0) 4, Pin 45
- `PIN_INT_ACK_ON`, `PIN_INT_ACK_OFF`, `PIN_INT_ACK_NUMBER`, `PIN_INT_ACK_PORT` // Port L, Bit(0) 5, Pin 44
- `PIN_RAS_ON`, `PIN_RAS_OFF`, `PIN_RAS_NUMBER`, `PIN_RAS_PORT` // Port E, Bit(0) 4, Pin 2
- `PIN_CAS_ON`, `PIN_CAS_OFF`, `PIN_CAS_NUMBER`, `PIN_CAS_PORT` // Port E, Bit(0) 5, Pin 3
- `PIN_MUX_ON`, `PIN_MUX_OFF`, `PIN_MUX_NUMBER`, `PIN_MUX_PORT` // Port H, Bit(0) 1, Pin 16
- `PIN_RD_ON`, `PIN_RD_OFF`, `PIN_RD_NUMBER`, `PIN_RD_PORT` // Port D, Bit(0) 2, Pin 19
- `PIN_WR_ON`, `PIN_WR_OFF`, `PIN_WR_NUMBER`, `PIN_WR_PORT` // Port J, Bit(0) 0, Pin 15
- `PIN_IN_ON`, `PIN_IN_OFF`, `PIN_IN_NUMBER`, `PIN_IN_PORT` // Port D, Bit(0) 3, Pin 18
- `PIN_OUT_ON`, `PIN_OUT_OFF`, `PIN_OUT_NUMBER`, `PIN_OUT_PORT` // Port J, Bit(0) 1, Pin 14
- `PIN_INT_ON`, `PIN_INT_OFF`, `PIN_INT_NUMBER`, `PIN_INT_PORT` // Port L, Bit(0) 1, Pin 48
- `PIN_TEST_ON`, `PIN_TEST_OFF`, `PIN_TEST_NUMBER`, `PIN_TEST_PORT` // Port L, Bit(0) 2, Pin 47
- `PIN_WAIT_ON`, `PIN_WAIT_OFF`, `PIN_WAIT_NUMBER`, `PIN_WAIT_PORT` // Port L, Bit(0) 3, Pin 46
- `PIN_DETECT_5V_ON`, `PIN_DETECT_5V_OFF`, `PIN_DETECT_5V_NUMBER`, `PIN_DETECT_5V_PORT` // Pin 17 (PH0), which the shield wires to edge pin 39; read by Model1.isPowered(), never an output and without a pull-up

## Port Macros (port_macros.h)

- `PORT_CONCAT(a, b)`, `PORT_EXPAND(a, b)` // Utility macros: join two tokens, as they are or after their own expansion
- `PIN_CONFIG_OUTPUT(_port, _pin)`, `PIN_CONFIG_INPUT(_port, _pin)`, `PIN_CONFIG_READ(_port, _pin)`, `PIN_WRITE_HIGH(_port, _pin)`, `PIN_WRITE_LOW(_port, _pin)`, `PIN_READ(_port, _pin)` // Macros for pin mode and pin operations on a port and a pin of port_config.h; the main macros below expand to them
- `pinConfigWrite(_pin, _mode)` // Configure pin as INPUT or OUTPUT using direct port manipulation
- `pinConfigRead(_pin)` // Read pin configuration state using direct port access
- `pinWrite(_pin, _value)` // Write HIGH/LOW to pin using direct port manipulation
- `pinRead(_pin)` // Read HIGH/LOW from pin using direct port access
- `busConfigWrite(_bus, _config)` // Configure entire bus direction using direct port manipulation
- `busConfigRead(_bus)` // Read entire bus configuration using direct port access
- `busWrite(_bus, _value)` // Write value to entire bus using direct port manipulation
- `busRead(_bus)` // Read value from entire bus using direct port access

## FlashBuffer (FlashBuffer.h)

Copy of a flash string in RAM for the duration of a scope, for code that has to hand a flash string to a function that reads from RAM. It cannot be copied. `utils.h` includes the file.

- `explicit FlashBuffer(const __FlashStringHelper* text)` // Copy a flash string into RAM; there is no copy for nullptr or when memory is out
- `~FlashBuffer()` // Free the copy
- `const char* c_str() const` // The copy; nullptr if there is none
- `bool valid() const` // Check if there is a copy

## BusText (BusText.h)

The text of bus values and of pin and bus directions, for the state strings of the buses and of `Model1`, and the guard that the lines of the bus classes about a failed allocation go through. The bus headers include this file and not `utils.h`; `utils.h` includes it, and `utils.cpp` holds the definitions.

- `char* uint8ToBinary(uint8_t value, char* buffer)` // Write value as eight '0'/'1' digits, most significant first, into a buffer of 9 bytes; nullptr without a buffer
- `char* uint16ToBinary(uint16_t value, char* buffer)` // Write value as sixteen '0'/'1' digits, most significant first, into a buffer of 17 bytes; nullptr without a buffer
- `char* uint8ToHex(uint8_t value, char* buffer)` // Convert 8-bit value to two upper-case hex digits, zero-padded, into a buffer of 3 bytes; nullptr without a buffer
- `char* uint16ToHex(uint16_t value, char* buffer)` // Convert 16-bit value to four upper-case hex digits, zero-padded, into a buffer of 5 bytes; nullptr without a buffer
- `char pinStatus(bool value)` // Convert boolean to pin status character
- `char busStatus(uint8_t value)` // Convert the direction of an 8-bit bus to a status character; '?' for a mix of inputs and outputs
- `char busStatus16(uint16_t value)` // Convert the direction of a 16-bit bus to a status character; '?' for a mix of inputs and outputs
- `bool canLogAllocFailure(ILogger* logger)` // Whether a line about a failed allocation can go to a logger now: there is one, and ALLOC_FAILURE_LOG_STACK (utils.h) bytes are free for the frames of the line. A line that cannot is counted, and the first one that can is preceded by a line with that count; out of line, so it is called behind ILogger::isSet(logger)

## Utils (utils.h)

- `asmShortNoop()` // Wait exactly 1 CPU cycle (62.5ns @ 16MHz)
- `asmNoop()` // Wait exactly 2 CPU cycles (125ns @ 16MHz)
- `void asmWait(uint16_t wait)` // Wait 4 * wait + 16 CPU cycles of 62.5 ns (16 MHz ATmega), the call with a constant included; wait is 1 to 65535, and 0 returns at once
- `void asmWait(uint16_t outerLoopCount, uint16_t innerLoopCount)` // Kept for sketches written for 1.3.2: asmWait(innerLoopCount) once for each outer pass, so about outerLoopCount * innerLoopCount * 4 cycles, approximate; 0 in either count waits nothing
- `uint16_t chunkLength(uint32_t offset, uint32_t total, uint16_t chunkSize)` // Length of the chunk at an offset, 0 when the range is exhausted
- `bool dumpProgressDue(uint32_t written, uint32_t length)` // Whether a dump of length bytes logs its progress once written bytes are on the card: every 4096 bytes of a dump longer than that, not at its end
- `bool copyOverlapsAhead(uint16_t source, uint16_t destination, uint16_t length)` // Whether a copy's destination starts inside its source range past the first byte, so that the copy has to run downwards; addresses wrap at 64 KB
- `enum class CopyDirection : uint8_t` // Which way a copy of a range runs, as copyDirection() says: COPY_FORWARD, COPY_BACKWARD, COPY_REFUSED
- `CopyDirection copyDirection(uint16_t source, uint16_t destination, uint16_t length)` // Which way a copy of length bytes has to run so that it reads every source byte before it overwrites it; COPY_REFUSED when no direction does, as for ranges that overlap at both ends; addresses wrap at 64 KB
- `uint16_t textPartLength(const char* text, uint16_t maxLength)` // Length of the leading part of a text that fits maxLength, ending before a ", " where one is in reach; 0 when there is nothing to take
- `uint8_t clampIndex(uint8_t index, uint8_t count)` // The index, or the last one a range of count has when it lies past it; 0 for an empty range
- `bool nextCursorRow(uint8_t &y, uint8_t height)` // Move a row index one row down; false on the last of height rows, where it stays
- `bool advanceCursor(uint8_t &x, uint8_t &y, uint8_t width, uint8_t height)` // Move a cursor one cell on, row by row; false from the last cell, where it rests at the start of the last row
- `uint8_t tabSpaces(uint8_t column, uint8_t width)` // Spaces a tab writes from a column of a row of width columns: up to the next tab stop, every 4 columns, or to the end of the row where that comes first; 0 from a column past the row
- `uint8_t videoColumns(bool wideCharacters)` // Columns of a row of the Model 1 screen: 64, or 32 when text is laid out for the 32-character mode
- `uint16_t videoColumnOffset(uint16_t column, bool wideCharacters)` // Offset of a column into the 64 cells of its row: the column, or twice the column when text is laid out for the 32-character mode
- `char videoCharacterToLocal(uint8_t code)` // ASCII character that stands for a code of Model 1 video memory in text for people to read: codes below 0x20 as '@' to '_', the empty graphics cells 0x80 and 0xC0 as a space, every other graphics code as '#'
- `uint32_t toneHalfPeriod(uint16_t frequency)` // Microseconds in half a period of a tone; 0 for a frequency of 0
- `uint32_t toneCycles(uint32_t durationMs, uint32_t halfPeriod)` // Whole periods of a tone in a duration, at least one when there is a duration; 0 when there is nothing to play; a duration past 4294967 ms (71 minutes) counts as that
- `bool isExactMicrosecondDelay(uint32_t us)` // Whether delayMicroseconds() waits a time exactly: up to 16383 us on a 16 MHz ATmega
- `uint32_t noteDurationMs(int16_t bpm, float fraction)` // Milliseconds of a note that is a fraction of a whole note of four beats; 0 when the tempo or the fraction is not positive
- `bool romChecksumIsEmpty(uint32_t checksum, uint16_t length)` // Whether a ROM checksum is that of a slot of length bytes that reads the same byte, 0xFF or 0x00, at every address: no ROM, or one that does not answer
- `bool needsCarriageReturn(char c, bool &afterCarriageReturn)` // Whether a carriage return has to be written in front of a character so that every line ends in CR LF; afterCarriageReturn carries the state from one character to the next
- `ELAPSED_TIME_SIZE` // Bytes formatElapsedTime() writes, the terminating zero included (9)
- `void formatElapsedTime(uint32_t milliseconds, char* buffer)` // Write a time span as HH:MM:SS, always 8 characters and the terminating zero; the hours count past 24 and start again at 00 after 99
- `FILE_SIZE_TEXT_SIZE` // Bytes formatFileSize() writes at most, the terminating zero included (6)
- `void formatFileSize(uint32_t size, char* buffer)` // Write the size of a file as a file browser row shows it: "600B" below 1024 bytes, else whole kilobytes, "12K", below 1 MB and whole megabytes, "3M", each rounded down; nothing without a buffer
- `uint8_t logLineIndent(uint16_t columns, uint8_t prefixLength)` // Columns the rows a log line wraps onto are indented by: the length of the prefix when that leaves the message half a row or more, else 2; 0 when a row has no room behind the prefix
- `uint16_t logRowLength(const char* text, uint16_t room)` // Length of the leading part of a text that one row with room columns takes: up to and including a line feed, or up to the last character that fits; characters a console does not show take no column
- `uint16_t logLineRows(const char *message, uint16_t columns, uint8_t prefixLength, uint8_t tabSize)` // Rows of a console with that many columns that a log line takes, its message behind a prefix of that length: in rows of logRowLength() indented as logLineIndent() says, or, with a tab or without an indent, as the console wraps it
- `enum LEDChannelDrive : uint8_t` // How a channel of an LED is driven: LED_CHANNEL_PWM, LED_CHANNEL_OFF, LED_CHANNEL_ON
- `LEDChannelDrive ledChannelDrive(int refreshTimer, int pinTimer, uint8_t intensity)` // How an LED channel is driven at an intensity: by PWM, unless its pin is a PWM output of the timer (1 or 2) that memory refresh runs from; then it is switched, on from half intensity (128) up
- `ILogger* loggerInUse(ILogger* own, ILogger* fallback)` // The logger an object logs to: its own or, when it has none, the fallback; nullptr when there is neither
- `ALLOC_FAILURE_LOG_STACK` // Bytes free between the heap and the stack below which a line about a failed allocation is not logged: the deepest logging path of the library, about 670 bytes as compiled, and a margin (800)
- `bool heapHasRoom(size_t bytes)` // Whether the heap has a free block of bytes and 512 more, kept for the stack and what is drawn and logged next; false for a size that cannot be represented with them
- `bool heapBlockClearOfStack(const void *block, size_t bytes)` // Whether a block of bytes that was just allocated ends 512 bytes or more below the stack, which what is drawn and logged next needs; a block in a hole low in the heap is clear however near the top of the heap is
- `bool hasAllocFailureLogStack()` // Whether ALLOC_FAILURE_LOG_STACK bytes are free between the heap and the stack now, for a line that a failed allocation leads to without being about it; counts and logs nothing
- `int freeMemory()` // Bytes of SRAM free between the heap and the stack at this moment; 0 or less when they have met, and always 0 where there is no AVR to measure; weak, so that a sketch's own definition takes its place
- `bool normalizePath(const char *path, char *out, size_t outSize)` // Collapse "." and ".." segments, a ".." above the top folder staying there; returns false for a null argument, an outSize below 2, or a result that does not fit
- `bool normalizeRootPath(const char* path, char* out, size_t outSize)` // Normalize a folder to confine a browser to; false and an empty result when it is empty, has a ".." segment or does not fit
- `bool pathIsWithin(const char *path, const char *root)` // Component-wise containment test for two normalized paths; nothing is within an empty root
- `bool pathNamesFile(const char *path)` // Whether the last part of a path may name a file: it has a dot in it and is neither "." nor ".."
- `void pathToUpperCase(char *path)` // Put the small letters of a path in capitals, as the card lists its short names; nothing for a null path
- `uint16_t saturatingSubtract(uint16_t a, uint16_t b)` // a - b, or 0 when b is larger
- `uint16_t centeredOffset(uint16_t outer, uint16_t inner)` // Start of something centered in outer, 0 when it does not fit
- `uint16_t overlayTextY(uint16_t bandTop, uint16_t bandHeight, uint16_t textHeight)` // Y of text centered in a band, the top of the band when the text is higher than it
- `bool rowsOverlap(uint16_t firstTop, uint16_t firstHeight, uint16_t secondTop, uint16_t secondHeight)` // Whether two runs of rows of a panel share a row; a run of no rows shares none
- `bool stepIndex(uint8_t &index, uint8_t count, bool forward)` // One step through a list with wrap-around; false when the list is empty
- `uint32_t pageCount(uint32_t total, uint16_t perPage)` // Pages needed for total items, 0 when either is 0
- `uint32_t pageOfIndex(uint32_t index, uint16_t perPage)` // Page (0-based) an item index falls on
- `uint32_t pageFirstIndex(uint32_t page, uint16_t perPage)` // Index of the first item on a page
- `uint16_t pageItemCount(uint32_t page, uint16_t perPage, uint32_t total)` // Items on a page, 0 for a page past the end
- `uint32_t pageClamp(uint32_t page, uint32_t pages)` // The page, or the last one when it lies past the end; 0 when there are no pages
- `typedef bool (*IndexEnabledFn)(uint8_t index, const void* context)` // Whether a list item can be selected; only asked about items the list has
- `bool findEnabledIndex(uint8_t &index, uint8_t count, bool forward, IndexEnabledFn isEnabled, const void* context)` // Settle on the item at index or, if it cannot be selected, the next one that can; false when there is none
- `bool stepEnabledIndex(uint8_t &index, uint8_t count, bool forward, IndexEnabledFn isEnabled, const void* context)` // One step to the next item that can be selected, with wrap-around; false when there is none
- `struct ListPage` // The part of a list one page shows: `firstIndex`, `itemCount`, `hasMore`
- `ListPage listPageOf(uint8_t index, uint8_t count, uint8_t perPage)` // The page that holds an item of a list, at perPage rows to a page
- `struct ListWindow` // The part of a list a row of cells shows: `firstIndex`, `itemCount`, and whether the list goes on at either end, `hasBefore`, `hasAfter`
- `ListWindow listWindowOf(uint8_t start, uint8_t index, uint8_t count, uint8_t visible)` // The window of visible cells that holds an item, moved from start only as far as that takes
- `ListWindow buttonWindowOf(uint8_t start, uint8_t index, uint8_t count, uint8_t visible, uint8_t lastSelectable)` // That of listWindowOf() for a row of buttons; where no button after it can be selected, slid towards the end as far as the item stays in it, and without a mark for what lies beyond
- `LIST_POSITION_SIZE` // Bytes formatListPosition() writes at most, the terminating zero included (8)
- `uint8_t formatListPosition(uint8_t index, uint8_t count, uint8_t perPage, char *buffer)` // Write where item index stands in a list of count items as "n/N", n counted from 1, and return its length; a list that fits a page of perPage items has no position to show: an empty text and 0
- `struct HeaderSplit` // How a header line is shared by a title and the position of a list: `titleWidth` from its left end, `positionWidth` at its right end
- `HeaderSplit headerSplit(uint16_t width, uint16_t titleLength, uint8_t titleCharWidth, uint8_t count, uint8_t perPage, uint8_t positionCharWidth)` // Share a line between a title and the position in a list of count items: room for the longest position, "N/N", at the right end, and the title where it stands without one when that stays a character clear of the room, else in what is left of it
- `enum HeaderRefresh : uint8_t` // What a header draws again after the list of its screen changed: HEADER_REFRESH_NONE, HEADER_REFRESH_POSITION, HEADER_REFRESH_ALL
- `HeaderRefresh headerRefreshOf(uint8_t shownIndex, uint8_t shownCount, uint8_t index, uint8_t count, uint8_t perPage, bool textChanged)` // What a header that was drawn for item shownIndex of shownCount has to draw again now that the selection is item index of count, on a display whose page holds perPage items: all of it also when the text it shows beside the position is another one
- `struct HexViewLayout` // How a hex dump divides a content area: `addressDigits`, `bytesPerRow`, `rowsPerPage`, `margin`, `showAscii`, `statusRow`
- `HEX_STATUS_ROWS` // Rows an area has to hold for a hex dump to give the last of them to its status line (8)
- `HEX_ROW_BYTES` // Bytes a row of a hex dump holds at most, however wide the area (16)
- `HexViewLayout hexViewLayout(uint16_t contentWidth, uint16_t contentHeight, uint8_t charWidth, uint8_t charHeight, uint32_t fileSize)` // Rows and columns of a hex dump of a file that fit a content area whole, and whether its last row is the status line
- `struct ConfirmLayout` // Where the message of a confirmation goes: `messageX`, `messageWidth`
- `ConfirmLayout confirmLayout(uint16_t panelWidth, uint16_t leftLabelWidth, uint16_t rightLabelWidth, uint8_t glyphWidth)` // Region for the message between the two labels of a confirmation, of no width when they leave none
- `uint8_t rgb565Luminance(uint16_t color)` // Luminance (0-255) of an RGB565 color, integer arithmetic
- `bool rgb565IsMonoForeground(uint16_t color)` // Whether a 1-bit panel lights the pixel for a color
- `uint16_t rgb565TextColorOn(uint16_t background, bool monochrome)` // Black or white, whichever reads on a background
- `enum PageWaitStep : uint8_t` // What a console page that waits to be turned does next: PAGE_WAIT_KEEP, PAGE_WAIT_PAUSE, PAGE_WAIT_TURN
- `PageWaitStep pageWaitStep(bool usesTimeout, bool usesButtons, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, bool left, bool right, bool other)` // Next step of a waiting page, from what its paging mode listens to, the time it has waited and the buttons pressed
- `struct PinUse` // A run of pins that follow each other and what they are used for: `first`, `last`, `use`
- `const char *pinUseOf(int8_t pin, const PinUse *table, uint8_t count)` // What a table of runs says a pin is used for; nullptr for a pin it does not list and for a negative pin, which is not connected
- `struct LabelSlot` // The part of a footer one of its labels is drawn in: `x`, `width`
- `LabelSlot footerLabelSlot(const char *const *labels, uint8_t count, uint8_t index, uint16_t panelWidth, uint8_t charWidth)` // Slot of one label in a row across a footer: the label itself, centered at an equal distance from its neighbors, or an equal share of the width when the labels would run into each other or off the panel, and also when they would stand less than half a character apart and each fits its share
- `struct ConsolePage` // The page a console lays its text out on, in pixels: `width`, `height`, `charWidth`, `lineHeight`, `tabSize`
- `struct ConsoleCursor` // Where a console places its next character: `x`, `y`, and `full` when the page has no room for that line
- `enum ConsoleCharStep : uint8_t` // What a character does on a console page: CONSOLE_CHAR_SKIP, CONSOLE_CHAR_MOVE, CONSOLE_CHAR_DRAW, CONSOLE_CHAR_TURN
- `ConsoleCharStep consoleCharStep(ConsoleCursor &cursor, const ConsolePage &page, char c, uint16_t &x, uint16_t &y)` // Take one character of console text: move the cursor as it asks and say what it does; x and y are where it is shown, set for CONSOLE_CHAR_DRAW alone
- `enum PageFullStep : uint8_t` // What a console does about a page that is full: PAGE_FULL_KEEP, PAGE_FULL_WAIT, PAGE_FULL_TURN
- `PageFullStep pageFullStep(bool usesTimeout, bool usesButtons, bool needsRoom)` // What happens to a full page, from what its paging mode listens to and whether a character is waiting for room on it
- `uint16_t consoleLineTop(uint16_t pageTop, uint16_t lineHeight, uint16_t row)` // Top row of the console line that holds a row of pixels, on a page whose lines of lineHeight start at pageTop: the top of the page for a row above it, and the row itself for lines of no height
- `bool areaTextPosition(uint16_t areaLeft, uint16_t areaTop, uint16_t areaWidth, uint16_t areaHeight, uint16_t &x, uint16_t &y)` // Turn a position relative to an area of a panel into the position on the panel; false, position untouched, when it lies outside the area, as every position does in an area without a size
- `bool isListedEntryName(const char* name, bool isDirectory)` // Whether a directory listing has a place for an entry: not for one whose name starts with a dot, ".." aside, and not for a file without a name. The SD library reports no name with a dot in front: it leaves out . and .., and a long name such as .Trashes comes as its 8.3 short name, TRASHE~1
- `void fitPathTail(const char* path, char* buffer, size_t size)` // Fit a path into a buffer of that size, the terminator included: the path itself when it is short enough, else "..." and the end of the path, from the first folder boundary that fits where there is one
- `bool copyStringAt(const void* strings, uint8_t index, bool inFlash, bool keepEmpty, char*& copy)` // Copy the string at an index of an array into a block of its own, which the caller frees; the array holds const char*, or const __FlashStringHelper* when inFlash is set. An entry without text, null or (unless keepEmpty is set) empty, gives a null copy; false, with a null copy, when there is no memory for the block. strings must be given: the caller checks it
- `void freeStringList(char** list, uint8_t count)` // Free a list of count texts that its owner keeps, each from malloc() or null, and then the list itself, also from malloc(); a null list frees nothing
- `bool copyText(const char* text, bool inFlash, bool keepEmpty, char*& copy)` // Copy a text in RAM, or in flash when inFlash is set, into a block of its own, which the caller frees. No text, and (unless keepEmpty is set) an empty one, gives a null copy; false, with a null copy, when there is no memory for the block
- `struct TextFit` // The part of a text that is shown where it has to fit a width: `length`, `dots`
- `TextFit textFit(uint16_t textLength, uint16_t availableWidth, uint8_t charWidth)` // What is shown of a text in a width: all of it when it fits, else as many characters as leave room for "..." behind them, the dots alone where only three characters fit, and nothing where fewer do
- `uint16_t rowValueWidth(uint16_t room, uint16_t labelWidth, uint16_t valueWidth)` // Width a value at the right of a row takes in the room it shares with a label at the left: all it needs where both fit, else what leaves the label its own width up to half the room
- `struct WrappedLine` // A line of a text that is wrapped to a number of columns: `start`, `length`, `dots`
- `uint8_t wrappedLineCount(const char* text, uint16_t columns, uint8_t maxLines)` // Lines a text takes when it is wrapped to columns, never more than maxLines: it breaks at a line feed, also one behind a carriage return, and at spaces, and a word longer than a line is split
- `WrappedLine wrappedLine(const char* text, uint16_t columns, uint8_t maxLines, uint8_t line)` // One of those lines, read from the text without a copy; the last line allowed ends in "..." when text is left behind it
- `struct LabelPair` // The characters each of two labels has in a row that they share: `left`, `right`
- `LabelPair labelPairFit(uint16_t columns, uint16_t leftLength, uint16_t rightLength)` // Share a row of columns between two labels: each has its length where both fit; else one of up to half the row keeps its length and the other has the rest, and two longer ones have half each
- `uint8_t hintTexts(UIHintSet hints, bool compact, char separator, char* buffer, uint8_t size)` // Write the texts of a set of hints into a buffer in the order of UIHint, with the separator between two of them; compact leaves out the space behind the key. Returns how many were written: a hint whose full text the buffer has no room for is left out, and so is every hint after it
- `UIHintSet backHint(bool hasBack)` // What every screen shows for the menu button: UI_HINT_BACK where it leads back, nothing where it does not
- `UIHintSet menuHints(bool hasBack, bool canMove, bool canActivate, UIHint activate)` // Hints of a list of items: back, UI_HINT_MOVE where another item can be selected, and the activate hint where the selected one can be activated
- `UIHintSet fileBrowserHints(bool isLoading, bool canRetry, bool hasBack, UIHintSet listing, bool canGoUp = false)` // Hints of a file browser: none while the card is read, back and UI_HINT_RETRY while SELECT reads the card again, after a reason that reading can change or on an empty top folder, and otherwise those of its listing; UI_HINT_UP besides where no back screen is set and a folder above can be gone to
- `UIHintSet textViewerHints(bool hasBack, bool canPage, bool canScroll, bool rereads = false)` // Hints of a text viewer: back, UI_HINT_PAGE, UI_HINT_SCROLL and UI_HINT_AUTO, each where its buttons do something; where rereads, up and down read again a file that has no page: UI_HINT_REREAD in place of UI_HINT_PAGE, and no UI_HINT_SCROLL
- `UIHintSet binaryViewerHints(bool hasBack, bool canPage, bool canRetry = false)` // Hints of a hex viewer: back, where the buttons have a page to turn to or to read again UI_HINT_PAGE and UI_HINT_ENDS, and UI_HINT_RETRY where the select button reads the file again
- `UIHintSet pagingHints(bool usesTimeout, bool usesButtons, bool paused)` // Hints of a console page that waits to be turned: UI_HINT_PAUSE and UI_HINT_NEXT while a timeout runs, UI_HINT_NEXT while it is held, UI_HINT_ANY where only the buttons turn it
- `uint8_t headerTextSize(uint16_t width, uint16_t titleLength, uint8_t charWidth, uint8_t largestSize, uint8_t count, uint8_t perPage, uint8_t positionCharWidth)` // Largest text size, from largestSize down, at which a title is whole in the part of a header line that headerSplit() gives it beside the position of a list; size 1 where it is whole at none
- `const __FlashStringHelper* uiText(UIText text)` // One of the texts of UITexts.h in flash, as the F() forms of the screens take it; the last one for a value that is none of them
- `UIText fileOpenText(bool isNamed, bool isCardMounted)` // What a viewer says of a file that did not open: UI_TEXT_NO_CARD where a file is named and no card is mounted, else UI_TEXT_NO_FILE
- `UIText cardStatusText(uint8_t status)` // What a file screen says of a card that nothing had mounted, from what SDCard.getStatus() answered, as its value: UI_TEXT_COUNT where the question mounted it, UI_TEXT_CARD_ERROR for a card that does not work, UI_TEXT_NO_FAT for one without a FAT volume, else UI_TEXT_NO_CARD
- `const char* pathBaseName(const char* path)` // The name behind the last slash of a path: the path itself when it has no slash, and an empty text for a path that ends in one or is null
- `VIEWER_STATUS_SIZE` // Bytes that hold the longest status line of a file viewer, the terminating zero included (64)
- `uint8_t formatTextViewerStatus(char* buffer, uint8_t size, uint32_t page, uint32_t pages, uint16_t scrolled, bool autoPaging, bool more, bool compact)` // Write the status line of a text viewer, "Page 3/12  Col 11  Auto" or compact "3/12 C11 A >", and return its length; a part that does not fit the size is left out with all behind it
- `uint8_t formatHexViewerStatus(char* buffer, uint8_t size, uint32_t page, uint32_t pages, uint32_t first, uint16_t shown, uint32_t fileSize, uint8_t digits, bool compact)` // Write the status line of a hex viewer, "Page 3/74  0150-01F7 of 3000" or compact "3/74 0150-01F7/3000", and return its length; "File is empty" (UI_TEXT_FILE_EMPTY) or "Empty" for a file without bytes
- `uint8_t viewerStatusSize(uint16_t width, uint16_t margin, uint8_t bufferSize)` // The size to give a viewer's status helper for its line of size-1 text from a margin across a width: a character for each whole 6-pixel column behind the margin, the terminator, and no more than the buffer holds
- `uint16_t textWholeColumns(uint16_t width, uint8_t margin, uint8_t textSize)` // Columns of text of a size whose glyph shows whole in a width behind a margin: the last one needs the five pixels of its glyph, not the sixth that parts it from the next; 0 without room for one, or for size 0
- `HEX_ROW_SIZE` // Bytes that hold the three texts of the longest row of a hex view, an 8-digit address and HEX_ROW_BYTES bytes with their characters, each with its terminator (80)
- `struct HexRowLengths` // Lengths of the three texts formatHexRow() writes: `address`, `bytes`, `chars`
- `HexRowLengths formatHexRow(char* buffer, uint32_t address, uint8_t digits, const uint8_t* bytes, uint8_t count, uint8_t perRow, bool chars)` // Write a row of a hex view into a buffer of HEX_ROW_SIZE bytes as three texts: the address in upper-case hex and ": ", "HH " for each byte and "-- " for each place behind them, and with chars a space and the characters, 0x20 to 0x7E as they are and '.' for any other byte. Nothing without a buffer, every length 0; null bytes count as none
- `inline bool isPrintableAscii(uint8_t c)` // Whether a byte is a printable ASCII character: 0x20, the space, to 0x7E, the tilde
- `uint16_t formatDumpRow(char* buffer, uint16_t address, const uint8_t* bytes, uint16_t count, uint16_t perLine, bool hex, bool ascii)` // Write a row of a memory dump as Model1.printMemoryContents() prints it and return its length: the address in four upper-case hex digits and ": "; with hex, "HH " for each of count bytes and three spaces for each of the perLine places behind them; with hex and ascii both, " |"; with ascii, each byte itself from 0x20 to 0x7E and '.' for any other, a short row unpadded, and with both a closing '|'; nothing and 0 without a buffer, null bytes count as none and a count above perLine is cut to perLine. The buffer takes 4 * perLine + 10 bytes at the most
- `bool pageHasNext(uint32_t first, uint16_t perPage, uint32_t total)` // Whether items lie behind the page of perPage items that starts at item first of total, compared without the sum first + perPage, which wraps for a total near 4 GiB
- `uint16_t actionAlongStrongerAxis(uint16_t action, int8_t offsetX, int8_t offsetY)` // An ActionTaken as a viewer takes it: a diagonal of the stick becomes the straight direction of the axis its offsets are further out on, and nothing where they are as far out on both; buttons and straight directions stay
- `TEXT_PAGE_INDEX_SIZE` // Page starts a TextPageIndex holds (32)
- `struct TextPageIndex` // What is known of a text file that is shown a page at a time: `offsets` of the pages that are multiples of 1 << `shift`, `count` of them, `lines` counted, `lineStart`, `readEnd`, `linesPerPage`, and `afterCR` while the last byte counted is a carriage return
- `void textPageIndexReset(TextPageIndex& index, uint16_t linesPerPage)` // Forget the file: no line is counted, and only page 0 is known to start at 0
- `void textPageIndexSetLayout(TextPageIndex& index, uint16_t linesPerPage)` // Set the lines of a page; when they change, the page starts are forgotten and the count is kept
- `bool textPageIndexContinues(const TextPageIndex& index, uint32_t fileSize)` // Whether a file of that size can be the one counted, as it was or longer, so that the count goes on from lineStart
- `void textPageIndexCount(TextPageIndex& index, uint32_t position, const uint8_t* bytes, uint16_t length)` // Count the lines that end in a block that was read from a position, at a line feed, a carriage return or CR LF, and note the pages that start in it
- `uint32_t textPageIndexLines(const TextPageIndex& index)` // Lines of the file as far as it has been counted, a last line without a line end included
- `void textPageIndexNote(TextPageIndex& index, uint32_t page, uint32_t offset)` // Note where a page starts; a full index gives up every second page start to make room
- `uint32_t textPageIndexFind(const TextPageIndex& index, uint32_t page, uint32_t& offset)` // The nearest page at or before a page whose start is held, and where it starts
- `uint8_t percentOf(uint32_t part, uint32_t whole)` // Percent that a part is of a whole, 0 to 100, where part * 100 would not fit 32 bits as well
- `uint16_t progressBarWidth(uint16_t width, uint8_t percent)` // Pixels of a bar of a width that a percentage fills, rounded down, in 32-bit arithmetic: the whole width from 100 up
- `uint8_t pageWaitSeconds(uint32_t elapsedMs, uint16_t timeoutMs)` // Seconds left of the timeout of a waiting page, as its prompt counts them: rounded up, and 1 from the last second on, also once the time is up
- `bool pageCountdownStep(bool usesTimeout, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, uint8_t &seconds)` // Bring the count the prompt of a waiting page shows up to date: pageWaitSeconds() while a timeout runs, 0 where there is none or it is held; true when the count changed, so that the prompt has to be drawn again
- `PAGE_PROMPT_SIZE` // Characters of the longest paging prompt, "Next in 255s - [<] Pause [>] Next", and its terminator (34)
- `bool pagePromptText(bool usesTimeout, bool usesButtons, bool paused, uint8_t seconds, uint16_t timeoutMs, uint16_t columns, char* buffer, uint8_t size)` // Write the prompt of a waiting page in the longest form that fits the columns: "Next in 5s - [<] Pause [>] Next", "5s [<] Pause [>] Next" or "5s [<]Pause [>]Next" while the timeout runs, "Paused - " and the hint while it is held, the hint alone without a timeout; false, with the shortest form written, when none fits
- `uint8_t countdownBarValue(uint32_t elapsedMs, uint32_t durationMs)` // Progress value that shows how much of a countdown has run: 5 as it starts, 5 more for each twentieth of its time, and 100 from the last twentieth on
- `bool ringMakeRoom(uint16_t size, uint16_t &count)` // Make room in a ring of size slots for an entry at its head: a full ring gives up its oldest entry, which lies there, and holds one fewer; true when it did, and the caller releases that entry
- `void ringStored(uint16_t size, uint16_t &head, uint16_t &count)` // Count the entry that was stored at the head of a ring: the head moves on to the next slot, the first one behind the last
- `uint16_t ringSlot(uint16_t size, uint16_t head, uint16_t count, uint16_t index)` // Slot of an entry of a ring by its age, 0 for the oldest: the count entries lie in the slots before the head

## UI Hints (UIHints.h)

The control hints of the UI screens in one vocabulary, `[key] Verb`, held once in flash. A screen shows a hint only in a state in which its control does something. Constants only, so it also compiles on the host; the helpers that choose and write hints are in `utils.h`.

- `enum UIHint : uint8_t` // UI_HINT_BACK "[M] Back", UI_HINT_UP "[M] Up", UI_HINT_MOVE "[^v] Move", UI_HINT_PAGE "[^v] Page", UI_HINT_REREAD "[^v] Retry", UI_HINT_SCROLL "[<>] Scroll", UI_HINT_ENDS "[<>] Ends", UI_HINT_SELECT "[S] Select", UI_HINT_OPEN "[S] Open", UI_HINT_RETRY "[S] Retry", UI_HINT_AUTO "[S] Auto", UI_HINT_PAUSE "[<] Pause", UI_HINT_NEXT "[>] Next", UI_HINT_ANY "[Any] Next"; UI_HINT_COUNT is their number
- `UI_HINT_TEXTS` // The text of every hint in flash, one after the other in the order of UIHint, each with its terminator
- `typedef uint16_t UIHintSet` // A set of hints, one bit for each; they are shown in the order of UIHint
- `constexpr UIHintSet uiHintBit(UIHint hint)` // The set that holds one hint
- `UI_HINT_FULL_WIDTH` // A panel narrower than this (264 pixels) shows a hint in its compact form, without the space behind the key: "[M]Back"
- `UI_HINT_ROW_COUNT`, `UI_HINT_ROW_SIZE` // Most hints a footer shows (4), and the characters of the fullest row of hints with a terminator behind each (40)

## UI Texts (UITexts.h)

What the screens say when there is nothing to show or something cannot be shown, and what they notify, in one wording and held once in flash. Every screen that meets a condition shows the text of that condition, and each text fits the content area and the notification band of every display at the size it is drawn there. Constants only, so it also compiles on the host; `uiText()` in `utils.h` gives a text as the `F()` forms of the screens take it.

- `enum UIText : uint8_t` // UI_TEXT_LOADING "Loading...", UI_TEXT_NO_CARD "No SD card", UI_TEXT_NO_FOLDER "Cannot open folder", UI_TEXT_NO_FILE "Cannot open file", UI_TEXT_NO_READ "Cannot read file", UI_TEXT_NO_MEMORY "Out of memory", UI_TEXT_NO_ROOT "Invalid root folder", UI_TEXT_OUTSIDE_ROOT "Outside root folder", UI_TEXT_FOLDER_EMPTY "Folder is empty", UI_TEXT_FILE_EMPTY "File is empty", UI_TEXT_PAGE_EMPTY "Page is empty", UI_TEXT_AUTO_ON "Auto-paging on", UI_TEXT_AUTO_OFF "Auto-paging off", UI_TEXT_NOT_ALL_SHOWN "Not all files shown", UI_TEXT_NO_ITEMS "No items", UI_TEXT_NO_MATCH "No matching files", UI_TEXT_CARD_ERROR "SD card not working", UI_TEXT_NO_FAT "Card not FAT16/32", UI_TEXT_SHOWN_OF "Showing %u of %u", which stays last; UI_TEXT_COUNT is their number
- `UI_TEXTS` // The texts in flash, one after the other in the order of UIText, each with its terminator
- `UI_TEXT_SIZE` // Characters of the longest text, and its terminator (20)

## UI Theme (UITheme.h)

Text metrics, the chrome metrics of `ContentScreen` and the color palette every screen draws with. Constants and inline selection only, so it also compiles on the host. Colors are raw RGB565; screens pass them through `M1Shield.convertColor()`.

- `UI_CHAR_WIDTH`, `UI_CHAR_HEIGHT` // Character cell of the classic font at text size 1 (6x8)
- `constexpr uint16_t uiCharWidth(uint8_t textSize)`, `constexpr uint16_t uiCharHeight(uint8_t textSize)` // Character cell at a text size
- `UI_SHORT_DISPLAY_HEIGHT` // Height (200) below which a display that is not small is short
- `struct UIChrome` // The regions around the content areas, in pixels: `headerHeight`, `headerTextSize`, `footerHeight`, `progressBarHeight`, `padding`
- `UIChrome uiChrome(bool small, uint16_t height)` // Chrome of a display: 10-pixel header, no footer and a 2-pixel progress bar when small; else a footer of 20 and a progress bar of 10 with a header of 34 for a size-3 title, or of 20 for a size-2 title on a short display
- `UI_COLOR_SCREEN_BG`, `UI_COLOR_SCREEN_FG` // Content area, borders and messages drawn on it
- `UI_COLOR_HEADER_BG`, `UI_COLOR_HEADER_FG`, `UI_COLOR_FOOTER_BG`, `UI_COLOR_FOOTER_FG` // Header and footer
- `UI_COLOR_PROGRESS_BG`, `UI_COLOR_PROGRESS_FG`, `UI_COLOR_PROGRESS_SMALL_FG` // Progress bar
- `UI_COLOR_NOTIFICATION_BG` // Default notification background; its text comes from rgb565TextColorOn()
- `UI_COLOR_ALERT_BG`, `UI_COLOR_ALERT_FG`, `UI_COLOR_CONFIRM_BG`, `UI_COLOR_CONFIRM_FG`, `UI_COLOR_PAGING_BG`, `UI_COLOR_PAGING_FG` // Alert, confirmation and console paging prompt
- `UI_COLOR_ROW_BG`, `UI_COLOR_ROW_ALT_BG`, `UI_COLOR_ROW_FG` // Menu rows
- `UI_COLOR_SELECTED_BG`, `UI_COLOR_SELECTED_FG`, `UI_COLOR_DISABLED_BG`, `UI_COLOR_DISABLED_ALT_BG`, `UI_COLOR_DISABLED_FG` // Selected and disabled rows and buttons
- `UI_COLOR_PAGE_INDICATOR_FG` // Dots that announce a further menu page
- `UI_COLOR_BUTTON_BG`, `UI_COLOR_BUTTON_FG`, `UI_COLOR_BUTTON_CONFIG_FG`, `UI_COLOR_BUTTON_DIVIDER` // Footer buttons of ButtonScreen
- `UI_COLOR_TEXT_BG`, `UI_COLOR_TEXT_FG`, `UI_COLOR_STATUS_FG`, `UI_COLOR_ERROR_FG`, `UI_COLOR_HEX_ADDRESS_FG`, `UI_COLOR_HEX_BYTES_FG` // Console and file viewers
- `UI_COLOR_LOG_INFO_FG`, `UI_COLOR_LOG_WARN_FG`, `UI_COLOR_LOG_ERROR_FG`, `UI_COLOR_LOG_DEBUG_FG`, `UI_COLOR_LOG_TIMESTAMP_FG` // LoggerScreen levels
- `UI_COLOR_LOG_INFO_ON_LIGHT_FG`, `UI_COLOR_LOG_WARN_ON_LIGHT_FG`, `UI_COLOR_LOG_DEBUG_ON_LIGHT_FG` // LoggerScreen levels on a light console background; errors and timestamps keep their colors
- `UI_MONO_ROW_BG`, `UI_MONO_ROW_FG`, `UI_MONO_SELECTED_BG`, `UI_MONO_SELECTED_FG` // Rows and buttons on a 1-bit panel: light on dark, selection inverted, disabled in the colors of enabled
- `struct UIColorPair` // A background and the text drawn on it: `background`, `foreground`
- `UIColorPair uiMonoColors(bool selected, bool enabled)` // Row or button colors on a 1-bit panel
- `char uiMenuSelector(bool monochrome, bool selected, bool enabled)` // Character in the selector column of a menu row: '>' selected, '-' disabled on a 1-bit panel, else a blank
- `UIColorPair uiMenuRowColors(bool monochrome, bool alternate, bool selected, bool enabled)` // Colors of a menu row
- `UIColorPair uiButtonColors(bool monochrome, bool selected, bool enabled)` // Colors of a footer button
- `uint16_t uiButtonValueColor(bool monochrome, bool selected, bool enabled)` // Color of the value under a button label: the label's on the selected and on a disabled button, else UI_COLOR_BUTTON_CONFIG_FG

## Input Kernel (InputKernel.h)

What the buttons and the stick of the shield amount to, as a state machine on plain values. It reads no pin and no clock, so it also compiles on the host. `M1Shield.loop()`, the `was...Pressed()` methods, `wasJoystickMoved()`, `dropHeldInput()`, every change of screen and `getJoystickDirection()` go through it.

- `enum JoystickDirection` // Where the stick points: CENTER, LEFT, RIGHT, UP, DOWN, UP_LEFT, UP_RIGHT, DOWN_LEFT, DOWN_RIGHT
- `enum InputButton : uint8_t` // The buttons in the order they are polled: INPUT_BUTTON_JOYSTICK, INPUT_BUTTON_MENU, INPUT_BUTTON_SELECT, INPUT_BUTTON_LEFT, INPUT_BUTTON_RIGHT, INPUT_BUTTON_UP, INPUT_BUTTON_DOWN; INPUT_BUTTON_COUNT is their number
- `struct InputState` // What the kernel remembers between two passes, 32 bytes: `holdUntil`, `repeatSent`, `directionSent`, `centeredAt`, `pressed`, `repeatArmed`, `repeatRunning`, `direction`, `repeat`, `reboundFrom`
- `struct InputEvents` // What one pass over the inputs amounts to: `pressed`, `repeated`, `direction`, `offsetX`, `offsetY`, `dispatch`
- `JoystickDirection inputJoystickDirection(uint8_t x, uint8_t y)` // Direction two stick readings (0-255) amount to
- `bool inputButtonStep(InputState &state, InputButton button, bool down, uint16_t now)` // Advance one button by one reading; true on the reading that is its press. A value outside InputButton is no press and leaves the state as it was
- `void inputDropHeld(InputState &state)` // What the state holds as held at this moment sends nothing more until it has been let go; M1Shield calls it when a screen takes over
- `JoystickDirection inputStickStep(InputState &state, uint8_t x, uint8_t y, uint16_t now, bool repeats, bool sidesOnly = false)` // Advance the stick by one reading, as a pass does; the direction it sends, CENTER when none. Without repeats a direction sent is taken: nothing more until the stick has been at the center. With sidesOnly as well, straight up or down is followed, not sent or taken, and a lean from it into the diagonal beside it is sent
- `InputEvents inputPoll(InputState &state, uint8_t buttonsDown, bool joystickActive, uint8_t joystickX, uint8_t joystickY, uint16_t now)` // Advance every button and the stick by one pass; times are millis() cut to 16 bits

## Native Tests (extras/test/)

Host-compiled tests, run with `make -C extras/test`; [extras/test/README.md](extras/test/README.md) says what each check covers.
Everything else in `src/` reaches AVR registers or the Arduino core and can only be compile-checked. The binaries, in the
order of `TESTS` in `extras/test/Makefile`:

- `test_RenderManager.cpp` - the render-target registry, the render pass, what `displayAll()` reports, and what a target answers by default
- `test_utils.cpp` - the pure helpers in `utils` that the screens share: paths and what a folder listing shows, saturating and centering arithmetic, overlay text position, confirm layout, list stepping and windows, page maths, the header, hex view layout and rows, RGB565 luminance, pin use, footer slots and label pairs, console layout and paging, the paging prompt and its countdown, the control hints of every screen and state and their fit in a footer, the texts of `UITexts.h`, the page index of the text viewer, wrapped lines, file sizes, and the ring of a logger screen
- `test_version.cpp` - the version in `M1Version.h`, in the placeholders of the issue forms and in the newest heading of `CHANGELOG.md` against the one in `library.properties`
- `test_SDCard.cpp` - the SD mount helper: remembered mounts, a card pulled, swapped or put back between two operations, the path as a C string, a String and a flash string, and the status of an empty slot, a faulty card and a card without a FAT volume
- `test_UITheme.cpp` - the UI palette: every background and text pair is readable on a 1-bit panel, color panel values are pinned, notification text follows its background; the character cell, the rule for a small display and the chrome of each display
- `test_hardware.cpp` - the pure helpers behind the hardware classes: chunked walks of all 65536 bytes of the address space and the progress of a dump, the order of overlapping memory copies, cutting the state text into log lines, the Video cursor, the columns of the 64- and 32-character layouts, the ROM signature search and the names of the ROM sets, the checksum of an empty ROM slot, tone and note timing, `KeyboardChangeIterator` itself, which LED channels give up PWM to a refresh timer, and the memory map by name against the numbers it replaced, for all 65536 addresses
- `test_input.cpp` - the input kernel: stick regions, one report per press, the 40 ms after a press, contact bounce on release, tap rhythms, repeat timing of a held direction and of a held direction button, the stick taken on its own, a stick or a button held while a screen opens, a button asked for on its own, what a screen is sent on each pass
- `test_loggers.cpp` - the three loggers with a serial port and a card the test supplies: line ends, muting and minimum level, timestamps, what `write()` takes and returns, `flush()`, the list of a `CompositeLogger`, an `SDCardLogger` that fails, the formatter of `ILogger`, and the layout of the lines of a `LoggerScreen`
- `test_text.cpp` - binary and hex strings, the status characters of the buses, the line ends of the loggers, `FlashBuffer`, and paths in the smallest buffers
- `test_screens.cpp`, with `test_screens_flow.cpp`, `test_screens_lists.cpp`, `test_screens_viewers.cpp` and `test_screens_trace.cpp` - `M1Shield` and the screens on a board the test plays: what the displays record, the pins, a change of screens, the dialogs, menus and rows of buttons, the file browser and the two viewers; `make -C extras/test trace` writes the draw-call trace
- `test_screens.h` - the probe screens and the helpers the sources of `test_screens` share
- `content_area.h` - the content area of a `ContentScreen` on a display of a size, for the tests that work it out without a screen
- `stub/` - the Arduino core, `Adafruit_GFX`, `Print`, `String` and the SD library as far as the tests use them; `FakeRenderTarget.h`, a render target without a display; `FakeShield.h` and `FakeShield.cpp`, the board, the card, the tape of inputs and a display that records; `Model1Stub.cpp`, the part of `Model1` that `M1Shield` asks for
- `check.h` - the `CHECK` macro and `checkSummary()` that every test includes
