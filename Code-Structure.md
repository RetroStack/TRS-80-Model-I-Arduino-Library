# Code Structure Reference

This document provides a comprehensive reference of all classes and functions available in the M1Shield Arduino Library.

## M1ShieldClass (M1Shield.h)

- `M1ShieldClass()` // Default constructor
- `~M1ShieldClass()` // Destructor with cleanup
- `bool begin()` // Initialize hardware without a display (standard no-argument entry point)
- `bool begin(DisplayProvider &provider)` // Initialize hardware and display
- `void activateJoystick()` // Enable joystick input
- `void deactivateJoystick()` // Disable joystick input
- `bool isJoystickActive() const` // Check if joystick input is activated
- `bool isDisplayInitialized() const` // Check display initialization status
- `Adafruit_GFX& getGFX()` // Get direct graphics context
- `uint16_t getScreenWidth() const` // Get display width in pixels
- `uint16_t getScreenHeight() const` // Get display height in pixels
- `DisplayProvider& getDisplayProvider() const` // Get display provider reference
- `bool display()` // Update/refresh display
- `uint16_t convertColor(uint16_t color)` // Convert color for current display
- `bool isMonochrome() const` // Whether the current display only has lit and unlit pixels
- `bool setScreen(Screen *screen)` // Set active screen with lifecycle management
- `Screen* getScreen() const` // Get the active screen, nullptr when there is none; M1Shield keeps owning it
- `void setLogger(ILogger &logger)` // Set logger for debugging output; the active screen takes it as well if it has none
- `ILogger* getLogger() const` // Get logger instance
- `void setLEDColor(uint8_t r, uint8_t g, uint8_t b) const` // Set RGB LED with individual channels
- `void setLEDColor(LEDColor color, uint8_t intensity = 255) const` // Set LED with predefined color
- `bool isMenuPressed() const` // Check menu button current state
- `bool isSelectPressed() const` // Check select button current state
- `bool isLeftPressed() const` // Check left button current state
- `bool isRightPressed() const` // Check right button current state
- `bool isUpPressed() const` // Check up button current state
- `bool isDownPressed() const` // Check down button current state
- `bool isJoystickPressed() const` // Check joystick button current state
- `bool wasMenuPressed()` // Check and consume menu button press event
- `bool wasSelectPressed()` // Check and consume select button press event
- `bool wasLeftPressed()` // Check and consume left button press event
- `bool wasRightPressed()` // Check and consume right button press event
- `bool wasUpPressed()` // Check and consume up button press event
- `bool wasDownPressed()` // Check and consume down button press event
- `bool wasJoystickPressed()` // Check and consume joystick button press event
- `JoystickDirection getJoystickDirection() const` // Get 8-directional joystick state
- `bool isJoystickCentered() const` // Check if joystick is in center position
- `uint8_t getJoystickX() const` // Get raw X-axis analog value (0-255)
- `uint8_t getJoystickY() const` // Get raw Y-axis analog value (0-255)
- `void setCR1Mode(bool isOutput) const` // Configure CR1 pin as input/output
- `void setCR2Mode(bool isOutput) const` // Configure CR2 pin as input/output
- `void writeCR1(bool value) const` // Write digital value to CR1 pin
- `void writeCR2(bool value) const` // Write digital value to CR2 pin
- `bool readCR1() const` // Read digital value from CR1 pin
- `bool readCR2() const` // Read digital value from CR2 pin
- `void writeCassetteIn(uint8_t value) const` // Write analog to Model 1 cassette input
- `uint16_t readCassetteOut() const` // Read analog from Model 1 cassette output
- `uint8_t getSDCardSelectPin() const` // Get SD card chip select pin number
- `bool isSDCardInserted() const` // Check if SD card is inserted and can be initialized
- `SDCardStatus getSDCardStatus() const` // Get what the SD card amounts to: ok, no card, a card that does not answer correctly or no FAT volume; the value of SDCard.getStatus(), whose names are in SDCard.h
- `void buzzerOn() const` // Activate buzzer sound
- `void buzzerOff() const` // Deactivate buzzer sound
- `void buzz(unsigned int durationMs) const` // Buzz for specified duration
- `RenderManager& getRenderManager()` // Get the render target manager
- `bool addDisplay(DisplayRenderTarget &target, int8_t cs, int8_t dc, int8_t rst = -1)` // Initialize and register an additional panel
- `template <typename F> void renderAll(F draw)` // Run a drawing operation once per enabled render target
- `void loop()` // Main update loop for all shield operations

**Enums:**

- `enum LEDColor` // RGB LED color definitions: COLOR_OFF, COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE
- `enum JoystickDirection` // 8-directional joystick states: CENTER, UP, DOWN, LEFT, RIGHT, UP_LEFT, UP_RIGHT, DOWN_LEFT, DOWN_RIGHT (declared in InputKernel.h, which M1Shield.h includes)

## RenderTarget (RenderTarget.h)

Abstract destination that screens are drawn to.

- `const char* getName() const` // Human-readable target name
- `bool isEnabled() const` // Whether the target is drawn to and presented
- `void setEnabled(bool enabled)` // Enable or disable the target
- `Adafruit_GFX& getGFX()` // Graphics context to draw into
- `uint16_t getScreenWidth() const` // Target width in pixels
- `uint16_t getScreenHeight() const` // Target height in pixels
- `uint16_t convertColor(uint16_t color)` // Convert a color to the target's format
- `bool isMonochrome() const` // Virtual, default false; whether the target only has lit and unlit pixels
- `bool display()` // Push what was drawn to the physical device
- `bool isSmallDisplay() const` // Non-virtual; whether isSmallSize() holds for the width and height of the target
- `static bool isSmallSize(uint16_t width, uint16_t height)` // The small-display rule: whether either dimension is 128 pixels or less

## RenderManager (RenderManager.h)

Holds registered render targets and drives them as a group. Target 0 is the primary.

- `bool addRenderTarget(RenderTarget *target)` // Register a target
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

- `constexpr uint8_t MAX_RENDER_TARGETS = 8` // Registration capacity

## DisplayRenderTarget (DisplayRenderTarget.h)

RenderTarget backed by a DisplayProvider. Created and registered by `M1Shield::begin()`.

- `explicit DisplayRenderTarget(DisplayProvider &provider)` // Provider is required, not owned
- `bool begin(int8_t cs, int8_t dc, int8_t rst = -1)` // Reset and create the panel
- `void setDisplayProvider(DisplayProvider &provider)` // Swap the backing provider
- `DisplayProvider& getDisplayProvider() const` // Get the backing provider
- `bool isMonochrome() const` // Forwards to the provider

## Model1Class (Model1.h)

- `Model1Class()` // Constructor
- `void begin()` // Initialize TRS-80 interface
- `void end()` // Deinitialize TRS-80 interface
- `void setLogger(ILogger &logger)` // Set logger for debugging; it is told what begin() had to warn of before there was one
- `ILogger* getLogger() const` // Get logger instance; nullptr when none is set
- `uint8_t readMemory(uint16_t address)` // Read byte from memory address
- `bool writeMemory(uint16_t address, uint8_t data)` // Write byte to memory address
- `void readMemory(uint16_t address, uint8_t *buffer, uint16_t length)` // Read buffer from memory
- `bool writeMemory(uint16_t address, const uint8_t *buffer, uint16_t length)` // Write buffer to memory
- `bool fillMemory(uint8_t fillData, uint16_t address, uint16_t length)` // Fill memory range with value
- `bool copyMemory(uint16_t sourceAddress, uint16_t destinationAddress, uint16_t length)` // Copy memory range
- `uint8_t readIO(uint8_t address)` // Read from I/O port
- `bool writeIO(uint8_t address, uint8_t data)` // Write to I/O port
- `bool readSystemResetSignal() const` // Read system reset signal state
- `bool readInterruptAcknowledgeSignal() const` // Read interrupt acknowledge signal state
- `bool isPowered() const` // Check if the DETECT_5V line (pin 17, edge pin 39 on the shield) reads high: a Model 1 that supplies +5V there is switched on
- `bool triggerInterrupt(uint8_t interrupt, uint16_t timeoutPolls = 1000)` // Trigger interrupt; the timeout counts polls of INT_ACK*; false if not acknowledged or TEST* is active
- `void activateInterruptRequestSignal()` // Activate interrupt request signal
- `void deactivateInterruptRequestSignal()` // Deactivate interrupt request signal
- `bool hasActiveInterruptRequestSignal() const` // Check if interrupt request signal is active
- `bool hasActiveTestSignal()` // Check if test signal is active
- `bool isMutable() const` // Check if the bus was taken with activateTestSignal() and can be driven
- `void activateTestSignal()` // Activate test signal (enables bus access)
- `void deactivateTestSignal()` // Deactivate test signal
- `void activateWaitSignal()` // Activate wait signal
- `void deactivateWaitSignal()` // Deactivate wait signal
- `bool hasActiveWaitSignal() const` // Check if wait signal is active
- `void nextUpdate()` // Execute next system update cycle
- `int getRefreshTimer() const` // Get the refresh timer selected in begin(): 1 or 2, -1 for none
- `bool isMemoryRefreshActive() const` // Check if memory refresh cycles are running
- `char* getState() const` // Get human-readable state string
- `uint64_t getStateData()` // Get packed state data
- `uint64_t getStateConfigData()` // Get packed configuration data
- `void logState()` // Log current state to logger
- `uint8_t getVersionMajor()` // Get major version number
- `uint8_t getVersionMinor()` // Get minor version number
- `uint8_t getVersionRevision()` // Get revision number
- `char* getVersion() const` // Get version string

**Version macros (M1Version.h):**

- `M1_VERSION_MAJOR`, `M1_VERSION_MINOR`, `M1_VERSION_REVISION` // Library version parts, available at compile time
- `M1_VERSION` // major * 10000 + minor * 100 + revision, for #if comparisons
- `bool printMemoryContents(uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)` // Print memory contents to the logger; false without a logger or if refused
- `bool printMemoryContents(Print &output, uint16_t start, uint16_t length, PRINT_STYLE style = BOTH, bool relative = false, uint16_t bytesPerLine = 32)` // Print memory contents to custom output; false if refused
- `bool dumpMemoryToSD(uint16_t address, uint32_t length, const char *filename)` // Dump up to 65536 bytes of memory to an SD card file as binary, replacing the file
- `bool dumpMemoryToSD(uint16_t address, uint32_t length, String filename)` // Dump memory to an SD card file named by a String object
- `bool dumpMemoryToSDF(uint16_t address, uint32_t length, const __FlashStringHelper *filename)` // Dump memory to an SD card file named by a FlashString

**Enums:**

- `enum PRINT_STYLE` // Memory display formatting: HEXADECIMAL, ASCII, BOTH

**Memory map constants (M1MemoryMap.h):**

The Model 1 address space range by range, as `constexpr` values. `Model1.h` includes the file; `Model1`, `Video`, `Keyboard` and `ROM` take their addresses from it. It has no other dependency, so it also compiles on the host.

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

- `Screen()` // Default constructor (inactive state)
- `virtual ~Screen()` // Virtual destructor for proper cleanup
- `bool isActive() const` // Check if screen is currently active
- `bool isSmallDisplay() const` // Check if display is small (either dimension <= 128px)
- `void setLogger(ILogger &logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get logger instance
- `void setTitle(const char *title)` // Set screen title/name
- `void setTitle(String title)` // Set screen title from Arduino String
- `void setTitleF(const __FlashStringHelper *title)` // Set screen title from FlashString
- `void clearTitle()` // Clear current title
- `const char* getTitle() const` // Get current screen title
- `void refresh()` // Force complete screen redraw
- `virtual bool open()` // Activate screen and perform initial setup
- `virtual void close()` // Deactivate screen and cleanup
- `virtual void _drawScreen() = 0` // Pure virtual: initial screen rendering
- `virtual void loop() = 0` // Pure virtual: main update loop
- `virtual Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0` // Pure virtual: input handling

**Enums:**

- `enum ActionTaken : uint16_t` // Input action bit flags: BUTTON_LEFT, BUTTON_RIGHT, BUTTON_UP, BUTTON_DOWN, BUTTON_MENU, JOYSTICK_LEFT, JOYSTICK_RIGHT, JOYSTICK_UP, JOYSTICK_DOWN, JOYSTICK_BUTTON

## ContentScreen (ContentScreen.h)

- `ContentScreen()` // Constructor with structured layout initialization
- `virtual ~ContentScreen()` // Destructor with memory cleanup
- `virtual void loop() = 0` // Pure virtual: main update loop for content logic
- `virtual Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY) = 0` // Pure virtual: input handler within structured layout
- `void setProgressValue(int value)` // Set progress bar value (0-100)
- `uint8_t getProgressValue() const` // Get current progress bar value
- `void setButtonItems(const char* const* buttonItems, uint8_t buttonItemCount)` // Set button labels for footer with dynamic allocation
- `void setButtonItemsF(const __FlashStringHelper* const* buttonItems, uint8_t buttonItemCount)` // Set button labels from FlashString array
- `void clearButtonItems()` // Clear all button labels and free memory
- `void clearContentArea()` // Clear content area to background color
- `void clearSecondaryContentArea()` // Clear secondary content area to background color
- `void drawText(uint16_t x, uint16_t y, const char* text, uint16_t color, uint8_t size = 1)` // Draw text within content area with clipping
- `void drawText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1)` // Draw text in content area from String object
- `void drawTextF(uint16_t x, uint16_t y, const __FlashStringHelper* text, uint16_t color, uint8_t size = 1)` // Draw text from FlashString
- `void drawSecondaryText(uint16_t x, uint16_t y, const char* text, uint16_t color, uint8_t size = 1)` // Draw text within secondary content area with clipping; nothing on a screen or display without one
- `void drawSecondaryText(uint16_t x, uint16_t y, String text, uint16_t color, uint8_t size = 1)` // Draw text in secondary content area from String object
- `void drawSecondaryTextF(uint16_t x, uint16_t y, const __FlashStringHelper* text, uint16_t color, uint8_t size = 1)` // Draw text in secondary content area from FlashString, read from flash as it is drawn
- `void notify(const char* text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)` // Show notification with customizable background color (default: yellow)
- `void notify(String text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)` // Show notification from String object with custom background
- `void notifyF(const __FlashStringHelper* text, unsigned long durationMs = 3000, uint16_t backgroundColor = 0xFFE0)` // Show notification from FlashString with custom background
- `bool isNotificationActive() const` // Check if notification is currently active
- `void dismissNotification()` // Manually dismiss current notification
- `void alert(const char* text)` // Show blocking alert dialog with cyan background, the message wrapped to as many lines as it needs; any button dismisses it
- `void alert(String text)` // Show blocking alert from String object
- `void alertF(const __FlashStringHelper* text)` // Show blocking alert from FlashString
- `ConfirmResult confirm(const char* text, const char* leftText = "Cancel", const char* rightText = "OK")` // Show blocking confirmation dialog with magenta background, the message wrapped to as many lines as it needs; LEFT answers the left choice, RIGHT and SELECT the right one
- `ConfirmResult confirm(String text, String leftText = "Cancel", String rightText = "OK")` // Show confirmation with String objects
- `ConfirmResult confirmF(const __FlashStringHelper* text)` // Show confirmation with a FlashString and the buttons "Cancel" and "OK"
- `ConfirmResult confirmF(const __FlashStringHelper* text, const __FlashStringHelper* leftText, const __FlashStringHelper* rightText)` // Show confirmation with FlashStrings
- `typedef Screen* (*BackScreenFactory)(void* context)` // Builds the screen the menu button goes back to; owns the context it is handed
- `typedef void (*BackScreenContextFree)(void* context)` // Releases a back context that no factory received
- `void setBackScreen(BackScreenFactory factory, void* context = nullptr, BackScreenContextFree freeContext = nullptr)` // Set where the menu button leads; the screen owns the context until back is taken
- `bool hasBackScreen() const` // Check if a back destination is set

**Layout Methods for Content Positioning:**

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
- `virtual uint16_t _getFooterTop() const` // Get Y coordinate of footer region (virtual for ButtonScreen override)
- `virtual uint16_t _getFooterHeight() const` // Get height of footer region (virtual for ButtonScreen override)
- `uint16_t _getProgressBarTop() const` // Get Y coordinate of progress bar region
- `uint16_t _getProgressBarHeight() const` // Get height of progress bar region
- `uint16_t _getOverlayTop() const` // Get Y coordinate of the band notifications and dialogs draw into (the footer; the bottom of the content area on small displays)
- `uint16_t _getOverlayHeight() const` // Get height of the overlay band
- `uint8_t _getOverlayTextSize() const` // Get the text size the overlay band can carry

**Protected Methods for Derived Classes:**

- `virtual void _drawContent() = 0` // Pure virtual: render primary content area
- `virtual void _drawSecondaryContent()` // Virtual: render secondary content area below primary (default: empty)
- `void _drawMainContent()` // Combines primary and secondary content areas with automatic borders and layout
- `void _refreshContent()` // Redraw just the content areas on every enabled render target and push them; nothing is cleared first. The list position of a header that shows another one is drawn again with them
- `void _drawFooterHints(UIHintSet hints)` // Draw the footer region: the button labels where the sketch set or cleared them, else these control hints, compact on a display narrower than UI_HINT_FULL_WIDTH
- `void _syncFooterHints(UIHintSet hints)` // Draw the footer again unless these are the hints it was last drawn for
- `virtual const char* _getHeaderText(char* buffer, uint8_t size) const` // Text the header shows: the title, unless a subclass builds another in the buffer, which has room for the characters the header holds at text size 1 and a terminator
- `virtual ListPosition _getListPosition() const` // Virtual: where the selection stands in a list the screen shows a page at a time, with the items a page holds on the display being drawn; the header shows it as "n/N" when the list does not fit one page (default: no list)
- `void _setErrorState(const char* message)` // Show a copy of a message in place of the content, as the FlashString form shows a message held in flash
- `void _setErrorState(String message)` // Show a copy of a String object in place of the content
- `bool _findEnabledItem(uint8_t& index, bool forward, uint8_t itemCount) const` // Settle on the item at index or, if it cannot be selected, the next one that can; false, index untouched, when there is none
- `bool _stepEnabledItem(uint8_t& index, bool forward, uint8_t itemCount) const` // Move to the next item that can be selected, wrapping at either end; false, index untouched, when there is none
- `static ItemAction _itemActionOf(ActionTaken action, int8_t offsetX, int8_t offsetY, bool vertical)` // What an input asks of a list whose items follow each other from top to bottom (vertical) or from left to right
- `const char* _flashTextOrLog(const char* copy, const __FlashStringHelper* failureFormat) const` // The copy made of a flash string as it is given; when it is nullptr, for want of memory, the line given is logged, which takes the title of the screen
- `bool _beginAction(ActionTaken action, Screen*& result)` // Begin to handle an input on a screen whose menu button only leads back; false, with what actionTaken() has to return in result, when the screen is not active or the back screen was built
- `uint8_t _getButtonItemCount() const` // Get number of button items (for derived classes like ButtonScreen)
- `const char* _getButtonItem(uint8_t index) const` // Get button item text by index (for derived classes like ButtonScreen)
- `void _drawOverlayBand(uint16_t top, uint16_t height, uint16_t backgroundColor, uint16_t textColor, uint8_t textSize)` // Fill a full-width band and select the color and size of the text drawn into it
- `void _drawTruncatedText(const char* text, uint16_t x0, uint16_t y, uint16_t availableWidth, uint8_t charWidth, bool centered)` // Draw text truncated with "..." to a region, from its left edge or centered in it, without allocating a copy
- `void _restoreOverlayBand()` // Put back what an overlay band covered on every enabled render target and push them: the footer, or the content on a display without one
- `virtual void _restoreOverlayContent(uint16_t top, uint16_t height)` // Draw again what an overlay band covered of the primary content area, after the rows it took above the footer were cleared (default: the primary content; ConsoleScreen blanks its rows among them)
- `uint16_t _pollButtons(uint16_t buttons)` // Poll the buttons named by their ActionTaken bits, once each, and return the bits of those that were pressed; alert(), confirm() and the console paging prompt wait through it
- `void _releaseBackScreen(BackScreenFactory& factory, void*& context, BackScreenContextFree& freeContext)` // Hand the back destination to the caller, who owns its context from then on

**Enums:**

- `enum ConfirmResult` // Confirmation dialog result: CONFIRM_LEFT, CONFIRM_RIGHT
- `enum ItemAction` // Protected. What an input asks of a list of items: ITEM_ACTION_NONE, ITEM_ACTION_ACTIVATE, ITEM_ACTION_BACK, ITEM_ACTION_PREVIOUS, ITEM_ACTION_NEXT

**Constants:**

- `constexpr int ITEM_INDEX_BACK = -1` // Index that MenuScreen and ButtonScreen ask their subclass for a screen with when the menu button is pressed and no back screen is set

**Structs:**

- `struct ListPosition` // Where the selection stands in a list a screen shows a page at a time, as `_getListPosition()` answers: `index`, `count`, `perPage`

## MenuScreen (MenuScreen.h)

- `MenuScreen()` // Constructor with default menu state; the footer shows control hints unless button labels are set
- `virtual ~MenuScreen()` // Destructor with dynamic memory cleanup
- `virtual void loop()` // Main loop processing for menu screen updates
- `Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)` // Handle user input for menu navigation (up/down/select/back)
- `void setMenuItems(const char* const* menuItems, uint8_t menuItemCount)` // Set menu items from C-string array with deep copy
- `void setMenuItems(const String* menuItems, uint8_t menuItemCount)` // Set menu items from String array with deep copy
- `void setMenuItemsF(const __FlashStringHelper* const* menuItems, uint8_t menuItemCount)` // Set menu items from FlashString array with deep copy
- `void clearMenuItems()` // Clear and free all dynamically allocated menu items
- `void _freeMenuItems()` // Free the menu items and reset the selection without redrawing
- `UIHintSet _getMenuHints() const` // Hints for the items as they are now: back where the menu button leads back, move where another item can be selected, and the activate hint where the selected one is enabled
- `void _setActivateHint(UIHint hint)` // Set the hint the footer shows for activating the selected item (UI_HINT_SELECT unless set)
- `uint8_t _getStoredMenuItemCount() const` // Get the number of menu items that hold text: fewer than were set with text when memory ran out while they were copied
- `ListPosition _getListPosition() const override` // Where the selection stands in the menu, for the header: shown as "n/N" on a display whose page does not hold every item
- `virtual Screen* _getSelectedMenuItemScreen(int index) = 0` // Pure virtual: get screen for selected menu item; ITEM_INDEX_BACK asks where the menu button leads when no back screen is set
- `virtual const char* _getMenuItemConfigValue(uint8_t index)` // Optional: get configuration value string for menu item
- `virtual const __FlashStringHelper* _getMenuItemConfigValueF(uint8_t index)` // Optional: get configuration FlashString for menu item
- `virtual bool _isMenuItemEnabled(uint8_t index) const` // Optional: check if menu item is enabled/selectable

## ButtonScreen (ButtonScreen.h)

- `ButtonScreen()` // Constructor with horizontal button defaults
- `virtual ~ButtonScreen()` // Destructor - ContentScreen handles button items cleanup
- `bool open()` // Open with a button selected: one selected beforehand if it is enabled, otherwise the next enabled one
- `virtual void loop()` // Main loop processing for horizontal button screen updates
- `Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)` // Handle user input for horizontal navigation (left/right/select/back)
- `void refreshButtons()` // Refresh the horizontal button display
- `uint16_t _getFooterHeight() const override` // Override to provide expanded footer height for horizontal buttons
- `virtual Screen* _getSelectedButtonItemScreen(int index) = 0` // Pure virtual: get screen for selected button item; ITEM_INDEX_BACK asks where the menu button leads when no back screen is set
- `virtual const char* _getButtonItemConfigValue(uint8_t index)` // Optional: get configuration value string for button item
- `virtual const __FlashStringHelper* _getButtonItemConfigValueF(uint8_t index)` // Optional: get configuration FlashString for button item
- `virtual bool _isButtonItemEnabled(uint8_t index) const` // Optional: check if button item is enabled/selectable

**Note**: Uses ContentScreen's `setButtonItems()` methods for button content since footer buttons aren't visible when horizontal button display is active.

## ConsoleScreen (ConsoleScreen.h)

- `ConsoleScreen()` // Constructor with default console settings
- `virtual ~ConsoleScreen()` // Destructor
- `bool open()` // Override to initialize timing for one-time execution
- `void loop()` // Main loop processing for console screen updates
- `Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)` // Handle user input actions with standard navigation
- `size_t write(uint8_t c)` // Write single character to console (Print interface requirement)
- `size_t write(const uint8_t* buffer, size_t size)` // Write buffer of characters for bulk operations
- `void cls()` // Clear screen and reset cursor to top-left
- `void refresh()` // Refresh screen and reset cursor to top-left
- `void setTextColor(uint16_t foreground)` // Set text color for subsequent output, drawn on the console background
- `void setTextColor(uint16_t foreground, uint16_t background)` // Set text color and a background color of its own for subsequent output
- `void setBackgroundColor(uint16_t color)` // Set console background color (raw RGB565, converted at draw time)
- `void setConsoleBackground(uint16_t color)` // Same as setBackgroundColor()
- `void setTextSize(uint8_t size)` // Set text size multiplier for subsequent output
- `void setTabSize(uint8_t size)` // Set tab size in characters
- `uint16_t getTextColor() const` // Get the text color set for output (raw RGB565)
- `uint16_t getBackgroundColor() const` // Get the console background color (raw RGB565)
- `uint8_t getTextSize() const` // Get the text size asked for (a small display always shows size 1)
- `uint8_t getTabSize() const` // Get the tab size in characters
- `void setPagingMode(ConsolePagingMode mode)` // Set console paging behavior mode
- `void setPagingTimeout(uint16_t timeoutMs)` // Set paging timeout duration
- `ConsolePagingMode getPagingMode() const` // Get current paging mode
- `uint16_t getPagingTimeout() const` // Get current paging timeout
- `bool isWaitingForPaging() const` // Check if console is waiting for paging action
- `void continuePaging()` // Manually trigger page continuation
- `void setAutoForward(bool enabled, unsigned long delayMs = 5000)` // Enable/disable auto-forward functionality
- `bool isAutoForwardEnabled() const` // Check if auto-forward is enabled
- `unsigned long getAutoForwardDelay() const` // Get current auto-forward delay
- `virtual void _executeOnce()` // Optional one-time execution method called 1 second after console opens
- `uint16_t _getTextColor() const` // Get the text foreground color set for output
- `uint16_t _getTextBackground() const` // Get the text background color output is drawn on: the one set for text, else that of the console
- `bool _hasTextBackground() const` // Check if text has a background color of its own, set with setTextColor(foreground, background)
- `uint16_t _getConsoleBackground() const` // Get the background color of the console area
- `void _setPagingBlocking(bool blocking)` // Set whether write() holds its caller while a page waits to be turned (default) or turns that page and writes on

**Enums:**

- `enum ConsolePagingMode` // Auto-paging behavior: PAGING_AUTO_CLEAR, PAGING_WAIT_TIMEOUT, PAGING_WAIT_BUTTON, PAGING_WAIT_BOTH

## TextFileViewer (TextFileViewer.h)

- `explicit TextFileViewer(const char* filename)` // Constructor with filename to display
- `explicit TextFileViewer(String filename)` // Constructor with filename from String object
- `explicit TextFileViewer(const __FlashStringHelper* filename)` // Constructor with filename from FlashString
- `virtual ~TextFileViewer()` // Destructor
- `void setAutoPagingEnabled(bool enabled)` // Enable/disable auto-paging for log files
- `void setAutoPaging(bool enabled)` // Same as setAutoPagingEnabled()
- `void setTextColor(uint16_t color)` // Set text color
- `void setBackgroundColor(uint16_t color)` // Set background color of the content area (raw RGB565)
- `void setTextSize(uint8_t size)` // Set text size (affects line height and character width)
- `uint16_t getTextColor() const` // Get the text color (raw RGB565)
- `uint16_t getBackgroundColor() const` // Get the background color of the content area (raw RGB565)
- `uint8_t getTextSize() const` // Get the text size
- `bool nextPage()` // Go to next page
- `bool previousPage()` // Go to previous page
- `bool goToPage(uint32_t page)` // Go to specific page (0-based)
- `bool goToLastPage()` // Go to last page
- `void scrollLeft()` // Scroll left horizontally
- `void scrollRight()` // Scroll right horizontally
- `void resetHorizontalScroll()` // Reset horizontal scroll to beginning
- `uint32_t getCurrentPage() const` // Get current page number (1-based for display)
- `uint32_t getTotalPages() const` // Get total number of pages
- `bool isAutoPagingEnabled() const` // Check if auto-paging is enabled
- `bool isFileLoaded() const` // Check if file is loaded
- `bool refreshFile()` // Refresh file information and current page

## BinaryFileViewer (BinaryFileViewer.h)

- `explicit BinaryFileViewer(const char* filename)` // Constructor with filename to display
- `explicit BinaryFileViewer(String filename)` // Constructor with filename from String object
- `explicit BinaryFileViewer(const __FlashStringHelper* filename)` // Constructor with filename from FlashString
- `virtual ~BinaryFileViewer()` // Destructor
- `uint32_t getCurrentOffset() const` // Get current file offset
- `uint32_t getFileSize() const` // Get total file size
- `bool isFileOpen() const` // Check if the file could be opened the last time a page was read
- `uint32_t getCurrentPage() const` // Get current page number (1-based)
- `uint32_t getTotalPages() const` // Get total number of pages
- `bool nextPage()` // Go to next page
- `bool previousPage()` // Go to previous page
- `bool goToPage(uint32_t page)` // Go to specific page (0-based)
- `bool goToOffset(uint32_t offset)` // Go to specific file offset
- `bool goToLastPage()` // Go to last page

## FileBrowser (FileBrowser.h)

- `explicit FileBrowser(String directoryOrPath = "/", String targetFile = "", bool restrictToRoot = false)` // Unified constructor with intelligent parameter handling (supports file path parsing)
- `virtual ~FileBrowser()` // Destructor
- `void addTextExtension(String extension)` // Add file extension to open with TextFileViewer
- `void clearTextExtensions()` // Empty the list of text extensions: every file then opens with BinaryFileViewer
- `void resetTextExtensions()` // Put the built-in list of text extensions back: log and txt
- `void setTextExtensions(const String* extensions, uint8_t count)` // Set text extensions array
- `bool navigateToDirectory(String directory)` // Public method to navigate to directory
- `String getCurrentDirectory() const` // Get current directory path
- `void reloadDirectory()` // Mount the card again and reload the current directory; the selected entry stays selected if it is still there
- `Screen* actionTaken(ActionTaken action, int8_t offsetX, int8_t offsetY)` // Handle input as a menu does; SELECT reads the card again while the browser shows that it could not
- `virtual bool _isValidFile(const String& filename)` // Protected hook: whether a file is listed, asked once for each file of a folder that is being listed; every file by default. Folders are not asked about and are always listed

## LoggerScreen (LoggerScreen.h)

- `explicit LoggerScreen(const char* title = "Logger")` // Constructor with optional title
- `explicit LoggerScreen(String title)` // Constructor with title from String object
- `explicit LoggerScreen(const __FlashStringHelper* title)` // Constructor with title from FlashString
- `virtual ~LoggerScreen()` // Destructor
- `bool open() override` // Override to replay buffered entries when opening
- `void setTimestampEnabled(bool enabled)` // Enable/disable timestamp display in log messages
- `bool isTimestampEnabled() const` // Check if timestamps are enabled
- `void setColorCodingEnabled(bool enabled)` // Enable/disable color coding for different log levels
- `bool isColorCodingEnabled() const` // Check if color coding is enabled
- `void resetTimestamp()` // Reset timestamp reference point to current time

### Rotational Buffer Management

- `void setLogBufferSize(uint16_t size)` // Set size of rotational log buffer (0 = disabled)
- `uint16_t getLogBufferSize() const` // Get current buffer size
- `void clearLogBuffer()` // Clear all entries from log buffer
- `uint16_t getLogBufferCount() const` // Get number of entries currently in buffer

### Logging Interface

- `void info(const char* fmt, ...)` // Log info message with printf-style formatting
- `void warn(const char* fmt, ...)` // Log warning message with printf-style formatting
- `void err(const char* fmt, ...)` // Log error message with printf-style formatting
- `void debug(const char* fmt, ...)` // Log debug message with printf-style formatting
- `ILogger* asLogger()` // Get ILogger adapter for CompositeLogger compatibility; created by the first call, outlives the screen and then does nothing; nullptr when out of memory

## Keyboard (Keyboard.h)

- `Keyboard()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1
- `bool isKeyPressed() const` // Check if any key is currently pressed; false if refused
- `bool isKeyPressed(uint8_t row, uint8_t column) const` // Check if the key at a row and column (0-7 each) is pressed now, leaving changes() as it is; false if refused or out of range
- `uint8_t readRow(uint8_t row) const` // Read the keys of a row (0-7) as they are now, bit 0 for column 0, leaving changes() as it is; 0 if refused or out of range
- `bool isShiftPressed() const` // Check if the shift key is pressed now, leaving changes() as it is; false if refused
- `void update()` // Update keyboard state and detect changes; the state stays as it is if refused
- `uint8_t getFirstJustPressedKey()` // Get first key that was just pressed; 0 if none or refused
- `KeyboardChangeIterator changes()` // Get iterator for recent keyboard changes; no changes if refused

## KeyboardChangeIterator (KeyboardChangeIterator.h)

- `KEY_SPACE`, `KEY_SHIFT`, `KEY_ENTER`, `KEY_BREAK`, `KEY_CLEAR`, `KEY_RIGHT`, `KEY_LEFT`, `KEY_DOWN`, `KEY_UP` // Values of keyValue() for the keys without a character; enumerators of the class, used as `KeyboardChangeIterator::KEY_ENTER`
- `static const uint8_t ROWS = 8` // Rows of the keyboard matrix; a keyboard state is one byte for each of them
- `KeyboardChangeIterator(const uint8_t* previous, const uint8_t* current)` // Constructor with previous and current keyboard states
- `bool hasNext() const` // Check if the iterator is on a change; the accessors answer 0, false and an empty name once it is not
- `void next()` // Advance to next keyboard change
- `uint8_t keyIndex() const` // Get current key index in iteration
- `uint8_t row() const` // Get keyboard row for current key
- `uint8_t column() const` // Get keyboard column for current key
- `uint8_t keyValue() const` // Get the character of the current key or its KEY_* value; a released key with the shift state it was held in
- `String keyName() const` // Get human-readable name for current key
- `bool wasPressed() const` // Check if key was pressed in previous state
- `bool isPressed() const` // Check if key is pressed in current state
- `bool wasJustPressed() const` // Check if key was just pressed (transition from released to pressed)
- `bool wasReleased() const` // Check if key was just released (transition from pressed to released)
- `bool isShiftPressed() const` // Check if shift key is currently pressed

## Video (Video.h)

- `Video()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1
- `void setViewPort(ViewPort viewPort)` // Set display viewport area
- `uint16_t getRowAddress(uint8_t y) const` // Get video memory address for row
- `uint16_t getColumnAddress(uint16_t rowAddress, uint8_t x) const` // Get column address within row
- `uint16_t getAddress(uint8_t x, uint8_t y) const` // Get video memory address for coordinates
- `uint8_t getX()` // Get current cursor X position
- `void setX(uint8_t x)` // Set cursor X position
- `uint8_t getY()` // Get current cursor Y position
- `void setY(uint8_t y)` // Set cursor Y position
- `void setXY(uint8_t x, uint8_t y)` // Set cursor X and Y position
- `uint8_t getStartX()` // Get viewport start X coordinate
- `uint8_t getEndX()` // Get viewport end X coordinate
- `uint8_t getStartY()` // Get viewport start Y coordinate
- `uint8_t getEndY()` // Get viewport end Y coordinate
- `uint8_t getWidth()` // Get viewport width
- `uint8_t getHeight()` // Get viewport height
- `uint16_t getSize()` // Get total viewport size
- `uint8_t getAbsoluteX(uint8_t x) const` // Convert relative to absolute X coordinate
- `uint8_t getAbsoluteY(uint8_t y) const` // Convert relative to absolute Y coordinate
- `bool cls()` // Clear screen with spaces; false if refused
- `bool cls(char character)` // Clear screen with specific character; false if refused
- `bool cls(const char* characters)` // Clear screen with character array; false if refused
- `bool cls(String characters)` // Clear screen with the characters of a String object; false if refused
- `bool clsF(const __FlashStringHelper* characters)` // Clear screen with the characters of a FlashString, read from flash as they are written; false if refused
- `bool cls(const char* characters, uint16_t length)` // Clear screen with character array of specific length; false if refused
- `bool clsRaw(uint8_t code)` // Clear screen with a character code written as it is, graphics codes included; false if refused
- `bool scroll()` // Scroll screen up by one row; false if refused
- `bool scroll(uint8_t rows)` // Scroll screen up by specified rows; false if refused
- `size_t write(uint8_t ch)` // Write single character (Print interface)
- `size_t write(const uint8_t* buffer, size_t size)` // Write character buffer (Print interface)
- `bool print(const char character, bool raw)` // Print character with optional raw mode; false if refused
- `bool print(uint8_t x, uint8_t y, const char* str)` // Print string at specific coordinates; false if refused
- `bool print(uint8_t x, uint8_t y, String str)` // Print String object at specific coordinates; false if refused
- `bool printF(uint8_t x, uint8_t y, const __FlashStringHelper* str)` // Print FlashString at specific coordinates, read from flash as it is written; false if refused
- `bool print(uint8_t x, uint8_t y, const char* str, uint16_t length)` // Print string with length limit; false if refused
- `bool writeRaw(uint8_t x, uint8_t y, const uint8_t* data, uint16_t length)` // Write character codes at specific coordinates as they are, graphics and control codes included; false if refused
- `char* read(uint8_t x, uint8_t y, uint16_t length, bool raw)` // Read characters from video memory
- `void setAutoScroll(bool autoScroll)` // Enable/disable automatic scrolling
- `void setLowerCaseMod(bool hasLowerCaseMod)` // Configure lowercase character support
- `bool isAutoScroll() const` // Check if automatic scrolling is enabled
- `bool hasLowerCaseMod() const` // Check if lowercase character support is set as available
- `void set32CharacterLayout(bool enabled)` // Lay text out for the 32-character mode, in 32 columns on every other cell, or for 64 columns; a change puts the viewport back to the whole screen. The mode itself is switched with Cassette::set32CharacterMode()
- `bool is32CharacterLayout() const` // Check if text is laid out for the 32-character mode
- `bool captureToSD(const char* filename, bool useLocalCharacterSet = true)` // Capture current viewport to SD card file
- `bool captureToSD(String filename, bool useLocalCharacterSet = true)` // Capture current viewport to SD card file named by a String object
- `bool captureToSDF(const __FlashStringHelper* filename, bool useLocalCharacterSet = true)` // Capture current viewport to SD card file named by a FlashString
- `char convertModel1CharacterToLocal(char character) const` // Convert Model 1 character to local encoding
- `char convertLocalCharacterToModel1(char character) const` // Convert local character to Model 1 encoding

**Structs:**

- `struct ViewPort` // Viewport area definition with x, y, width, height

## Cassette (Cassette.h)

- `Cassette()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1
- `bool update()` // Update cassette state; false if refused
- `bool writeRaw(bool value1, bool value2)` // Write raw values to cassette interface; false if refused
- `bool readRaw()` // Read raw value from cassette interface
- `bool play(uint16_t frequency, uint32_t durationMs)` // Play tone at specific frequency and duration; false if refused
- `bool playSong(const int* melody, const float* durations, size_t numNotes, int bpm)` // Play song from RAM arrays; false if refused
- `bool playSongPGM(const int* melody, const float* durations, size_t numNotes, int bpm)` // Play song from PROGMEM arrays; false if refused
- `bool activateRemote()` // Activate cassette remote control; false if refused
- `bool deactivateRemote()` // Deactivate cassette remote control; false if refused
- `bool isRemoteActive() const` // Check if the remote control was last set active; the port is not read
- `bool setCharGenA()` // Set character generator to set A; false if refused
- `bool setCharGenB()` // Set character generator to set B; false if refused
- `bool isCharGenB() const` // Check if the character generator was last set to set B; the port is not read
- `bool is64CharacterMode()` // Check if in 64-character display mode
- `bool set32CharacterMode()` // Set 32-character display mode; false if refused
- `bool set64CharacterMode()` // Set 64-character display mode; false if refused

## ROM (ROM.h)

- `ROM()` // Constructor
- `void setLogger(ILogger& logger)` // Set logger for debugging output
- `ILogger* getLogger() const` // Get the logger in use: the one set here, else the one of Model1
- `uint16_t getROMStartAddress(uint8_t rom) const` // Get start address for ROM number
- `uint16_t getROMLength(uint8_t rom) const` // Get length for ROM number
- `uint32_t getChecksum(uint8_t rom)` // Calculate checksum for ROM number
- `const __FlashStringHelper* identifyROM()` // Identify ROM type from checksum
- `bool dumpROMToSD(uint8_t rom, const char* filename)` // Dump single ROM contents as binary to SD card file
- `bool dumpROMToSD(uint8_t rom, String filename)` // Dump single ROM contents to SD card file named by a String object
- `bool dumpROMToSDF(uint8_t rom, const __FlashStringHelper* filename)` // Dump single ROM contents to SD card file named by a FlashString
- `bool dumpAllROMsToSD(const char* filename)` // Dump all ROMs combined as binary to SD card file
- `bool dumpAllROMsToSD(String filename)` // Dump all ROMs combined to SD card file named by a String object
- `bool dumpAllROMsToSDF(const __FlashStringHelper* filename)` // Dump all ROMs combined to SD card file named by a FlashString
- `bool printROMContents(uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32)` // Print ROM contents to the logger in use; false without a logger or if refused
- `bool printROMContents(Print &output, uint8_t rom, PRINT_STYLE style = BOTH, bool relative = true, uint16_t bytesPerLine = 32)` // Print ROM contents to custom output; false if refused

## ROM Signatures (ROMSignatures.h)

The table `ROM::identifyROM()` searches. `ROM.cpp` alone includes it; it is a header of its own so that the native tests search the table the library ships with.

- `struct ROMSignature` // A ROM set: `name` and the checksums `romA`, `romB`, `romC`, `romD`
- `ROM_SIGNATURES` // The known ROM sets, in flash; a romC or romD of 0 stands for any checksum
- `const char* findROMName(uint16_t a, uint16_t b, uint16_t c, uint16_t d)` // Name of the ROM set with these checksums, the entry that names more of C and D first; nullptr when unknown

## AddressBus (AddressBus.h)

- `AddressBus()` // Constructor
(begin, end, setLogger, getLogger, isReadable, isWritable, setAsReadable, setAsWritable, tryWrite come from `BusBase`)
- `uint16_t readMemoryAddress() const` // Read 16-bit memory address from bus
- `void writeMemoryAddress(uint16_t address)` // Write 16-bit memory address to bus
- `void writeRefreshAddress(uint8_t address)` // Write refresh address to bus
- `uint8_t readIOAddress() const` // Read 8-bit I/O address from bus
- `void writeIOAddress(uint8_t address)` // Write 8-bit I/O address to bus
- `char* getState() const` // Get human-readable bus state string

## BusBase (BusBase.h)

Shared base for `AddressBus` and `DataBus`. CRTP rather than virtual, so it
inlines away on the bus-cycle path.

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

- `DataBus()` // Constructor
(begin, end, setLogger, getLogger, isReadable, isWritable, setAsReadable, setAsWritable, tryWrite come from `BusBase`)
- `uint8_t readData() const` // Read 8-bit data from bus
- `void writeData(uint8_t data)` // Write 8-bit data to bus
- `char* getState() const` // Get human-readable bus state string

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
- `static void configWriteSYS_RES(uint8_t outputMode)` // Configure SYS_RES pin as INPUT or OUTPUT
- `static void configWriteINT_ACK(uint8_t outputMode)` // Configure INT_ACK pin as INPUT or OUTPUT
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
- `static void writeSYS_RES(uint8_t value)` // Set SYS_RES signal HIGH or LOW
- `static void writeINT_ACK(uint8_t value)` // Set INT_ACK signal HIGH or LOW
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
- `static void configWriteAddressBus(uint16_t config)` // Configure address bus pin directions
- `static void configWriteDataBus(uint8_t config)` // Configure data bus pin directions
- `static uint16_t configReadAddressBus()` // Read address bus pin configurations
- `static uint8_t configReadDataBus()` // Read data bus pin configurations
- `static void writeAddressBus(uint16_t address)` // Write 16-bit address to address bus
- `static void writeDataBus(uint8_t data)` // Write 8-bit data to data bus
- `static uint16_t readAddressBus()` // Read 16-bit address from address bus
- `static uint8_t readDataBus()` // Read 8-bit data from data bus
- `static uint64_t getStateData()` // Get packed 64-bit state data
- `static uint64_t getStateConfigData()` // Get packed 64-bit configuration data

## SDCardClass (SDCard.h)

The shield's SD card slot, as the global `SDCard`. Every mount in the library goes through it.

- `uint8_t getSelectPin() const` // Get SD card chip select pin number
- `bool mount()` // Mount the card unless a mount is remembered
- `bool remount()` // Mount the card again whatever is remembered; false if no card answered
- `bool isMounted() const` // Check if a mount is remembered, without touching the card
- `SDCardStatus getStatus()` // Get what the card amounts to: ok while a mount is remembered, without touching the card; otherwise the card is asked, and mounted if it can be
- `const __FlashStringHelper* getStatusText(SDCardStatus status) const` // Get a status as text held in flash, for a log line or a display: "card mounted", "no card", "card error" or "no FAT volume"
- `enum SDCardStatus : uint8_t` // What the card in the slot amounts to: SD_CARD_STATUS_OK, SD_CARD_STATUS_NO_CARD, SD_CARD_STATUS_CARD_ERROR, SD_CARD_STATUS_NO_FAT_VOLUME
- `File open(const char *path, uint8_t mode = FILE_READ)` // Open a file, mounting the card first if needed or if it does not answer

## ILogger (ILogger.h)

- `static const size_t LOG_MESSAGE_SIZE = 255` // Bytes a message is formatted into, the terminating zero included; a longer message is cut off
- `enum Level` // Levels of a log line, from the least to the most severe: LOGGER_LEVEL_DEBUG, LOGGER_LEVEL_INFO, LOGGER_LEVEL_WARN, LOGGER_LEVEL_ERROR
- `virtual ~ILogger()` // Lets a logger be deleted through this interface
- `void mute()` // Drop everything from now on: lines of every level and the Print path
- `void unmute()` // Log again, from the minimum level up
- `bool isMuted() const` // Check if the logger is muted
- `void setMinimumLevel(Level level)` // Drop the lines below a level; LOGGER_LEVEL_DEBUG, the default, lets every line pass; the Print path has no level and is not affected
- `Level getMinimumLevel() const` // Get the lowest level that is logged
- `bool _accepts(Level level) const` // Protected: whether a line of a level is logged, which is when the logger is not muted and the level is not below its minimum level
- `virtual void _logFormatted(Level level, const char* message)` // Protected: log a message that is already formatted; the default hands it to the level methods as the argument of "%s"
- `virtual void info(const char* fmt, ...) = 0` // Log info message with printf-style formatting
- `virtual void warn(const char* fmt, ...) = 0` // Log warning message with printf-style formatting
- `virtual void err(const char* fmt, ...) = 0` // Log error message with printf-style formatting
- `virtual void debug(const char* fmt, ...) = 0` // Log debug message with printf-style formatting
- `void info(String message)` // Log info message from String object
- `void warn(String message)` // Log warning message from String object
- `void err(String message)` // Log error message from String object
- `void debug(String message)` // Log debug message from String object
- `static void logInfoF(ILogger* logger, const __FlashStringHelper* fmt, ...)` // Log info message from F() format to a logger pointer that may be nullptr, which logs nothing; takes the place of `if (logger) logger->infoF(...)`
- `static void logWarnF(ILogger* logger, const __FlashStringHelper* fmt, ...)` // Log warning message from F() format to a logger pointer that may be nullptr
- `static void logErrF(ILogger* logger, const __FlashStringHelper* fmt, ...)` // Log error message from F() format to a logger pointer that may be nullptr
- `static void logDebugF(ILogger* logger, const __FlashStringHelper* fmt, ...)` // Log debug message from F() format to a logger pointer that may be nullptr

## SerialLogger (SerialLogger.h)

- `void info(const char* fmt, ...)` // Log info message to Serial
- `void warn(const char* fmt, ...)` // Log warning message to Serial
- `void err(const char* fmt, ...)` // Log error message to Serial
- `void debug(const char* fmt, ...)` // Log debug message to Serial
- `size_t write(uint8_t ch)` // Write single character to Serial
- `size_t write(const uint8_t* buffer, size_t size)` // Write character buffer to Serial
- `void setTimestampEnabled(bool enabled)` // Start each log line with the time since power-on as HH:MM:SS (off by default); the Print path is written as it is
- `bool isTimestampEnabled() const` // Check if log lines start with a timestamp

(mute, unmute, isMuted, setMinimumLevel, getMinimumLevel come from `ILogger`)

## SDCardLogger (SDCardLogger.h)

- `explicit SDCardLogger(const char* filename = "log.txt")` // Constructor with optional filename, which is copied (up to 31 characters)
- `explicit SDCardLogger(String filename)` // Constructor with filename from String object, which is copied (up to 31 characters)
- `bool begin()` // Initialize SD card and open the log file for writing once; false when either fails
- `void flush()` // Write a line of the Print path that has not ended yet to SD card
- `void info(const char* fmt, ...)` // Log info message to SD card
- `void warn(const char* fmt, ...)` // Log warning message to SD card
- `void err(const char* fmt, ...)` // Log error message to SD card
- `void debug(const char* fmt, ...)` // Log debug message to SD card
- `size_t write(uint8_t ch)` // Write single character to SD card
- `size_t write(const uint8_t* buffer, size_t size)` // Write character buffer to SD card
- `void setTimestampEnabled(bool enabled)` // Start each log line with the time since power-on as HH:MM:SS, and each run with one session marker line (off by default); the Print path is written as it is
- `bool isTimestampEnabled() const` // Check if log lines start with a timestamp

(mute, unmute, isMuted, setMinimumLevel, getMinimumLevel come from `ILogger`)

## CompositeLogger (CompositeLogger.h)

- `CompositeLogger()` // Constructor initializing empty logger list
- `bool addLogger(ILogger* logger)` // Add logger to composite (max 8 loggers); false for the composite itself
- `bool addLogger(ILogger& logger)` // Add logger given by reference, with the same refusals
- `bool removeLogger(ILogger* logger)` // Remove specific logger from composite
- `bool removeLogger(ILogger& logger)` // Remove specific logger given by reference
- `void clearLoggers()` // Remove all registered loggers
- `uint8_t getLoggerCount() const` // Get number of registered loggers
- `bool hasLogger(ILogger* logger) const` // Check if specific logger is registered
- `bool hasLogger(ILogger& logger) const` // Check if specific logger given by reference is registered
- `void info(const char* fmt, ...)` // Forward info message to all registered loggers
- `void warn(const char* fmt, ...)` // Forward warning message to all registered loggers
- `void err(const char* fmt, ...)` // Forward error message to all registered loggers
- `void debug(const char* fmt, ...)` // Forward debug message to all registered loggers
- `size_t write(uint8_t ch)` // Forward character write to all registered loggers
- `size_t write(const uint8_t* buffer, size_t size)` // Forward buffer write to all registered loggers
- `void flush()` // Flush all registered loggers, so that one that holds text back writes it

(mute, unmute, isMuted, setMinimumLevel, getMinimumLevel come from `ILogger`)

## DisplayProviderBase (DisplayProviderBase.h)

`DisplayProviderBase<TDisplay>` - driver ownership shared by every provider.
Holds the driver pointer, implements `getGFX()` and `destroy()` and cannot be
copied. It has no destructor: the class that derives from it calls `destroy()`
from its own.

- `TDisplay* _display` // Protected: the driver, null before create() and after destroy()
- `bool _reset(TDisplay* created)` // Protected: replace the driver with one allocated by new (std::nothrow); false when that is null

## DisplayProviderTFT (DisplayProviderTFT.h)

`DisplayProviderTFT<TDisplay>` - shared base for the eight SPI TFT providers,
on top of `DisplayProviderBase`. Implements `display()`, `convertColor()` and
the destructor that releases the driver; each provider supplies `create()`,
`getName()`, `getScreenWidth()` and `getScreenHeight()`.

## DisplayProviderMono (DisplayProviderMono.h)

`DisplayProviderMono<TDisplay, litColor, unlitColor>` - shared base for the
monochrome providers `Display_SSD1306` and `Display_SH1106`, on top of
`DisplayProviderBase`. Implements `display()`, `convertColor()` (lit or unlit
by `rgb565IsMonoForeground()`) and `isMonochrome()`; each provider supplies
`create()`, `getName()`, `getScreenWidth()`, `getScreenHeight()` and a
destructor that calls `destroy()`.

- `bool _started(bool begun)` // Protected: last step of create(), given the result of the driver's begin(): frees the driver on failure, clears the buffer on success

## DisplayProvider (DisplayProvider.h)

- `virtual bool create(int8_t cs, int8_t dc, int8_t rst) = 0` // Create display instance with SPI pins
- `virtual void destroy() = 0` // Destroy display instance and free resources
- `virtual Adafruit_GFX& getGFX() = 0` // Get Adafruit_GFX interface for drawing
- `virtual bool display() = 0` // Update display with buffered content (for buffered displays)
- `virtual uint16_t convertColor(uint16_t color) = 0` // Convert RGB565 color to display-specific format
- `virtual bool isMonochrome() const` // Default false; true in Display_SSD1306 and Display_SH1106
- `virtual const char* getName() const = 0` // Get display driver name
- `virtual uint16_t getScreenWidth() const = 0` // Get display width in pixels
- `virtual uint16_t getScreenHeight() const = 0` // Get display height in pixels

**Available Display Drivers:**

- `Display_ST7789_240x240, Display_ST7789_320x170, Display_ST7789_320x240, Display_ST7796, Display_ST7735, Display_ILI9341, Display_ILI9325, Display_HX8357, Display_SSD1306, Display_SH1106`
- `explicit Display_SSD1306(bool useSPI = true, uint8_t i2cAddress = 0x3C)` // SPI by default; false selects I2C at the given address
- `bool Display_SSD1306::createI2C(uint8_t i2cAddress = 0x3C, int8_t rst = -1)` // Select I2C and create the display; later create() calls stay on I2C

## Port Configuration (port_config.h)

Hardware pin mappings and port bit masks for TRS-80 Model 1 signal connections to Arduino Mega 2560 pins.

- `PIN_DETECT_5V_ON`, `PIN_DETECT_5V_OFF`, `PIN_DETECT_5V_PORT` // Pin 17 (PH0), which the shield wires to edge pin 39; read by Model1.isPowered(), never an output and without a pull-up

## Port Macros (port_macros.h)

- `pinConfigWrite(_pin, _mode)` // Configure pin as INPUT or OUTPUT using direct port manipulation
- `pinConfigRead(_pin)` // Read pin configuration state using direct port access
- `pinWrite(_pin, _value)` // Write HIGH/LOW to pin using direct port manipulation
- `pinRead(_pin)` // Read HIGH/LOW from pin using direct port access
- `busConfigWrite(_bus, _config)` // Configure entire bus direction using direct port manipulation
- `busConfigRead(_bus)` // Read entire bus configuration using direct port access
- `busWrite(_bus, _value)` // Write value to entire bus using direct port manipulation
- `busRead(_bus)` // Read value from entire bus using direct port access
- `asmShortNoop()` // Single CPU cycle delay (62.5ns @ 16MHz)
- `asmNoop()` // Two CPU cycle delay (125ns @ 16MHz)

## FlashBuffer (FlashBuffer.h)

Copy of a flash string in RAM for the duration of a scope, for code that has to hand a flash string to a function that reads from RAM. It cannot be copied. `utils.h` includes the file.

- `explicit FlashBuffer(const __FlashStringHelper* text)` // Copy a flash string into RAM; there is no copy for nullptr or when memory is out
- `~FlashBuffer()` // Free the copy
- `const char* c_str() const` // The copy; nullptr if the copy failed
- `bool valid() const` // Check if there is a copy

## Utils (utils.h)

- `asmShortNoop()` // Wait exactly 1 CPU cycle (62.5ns @ 16MHz)
- `asmNoop()` // Wait exactly 2 CPU cycles (125ns @ 16MHz)
- `void asmWait(uint16_t wait)` // Assembly-based precise delay: 4 * wait - 1 cycles in the loop, for 1 to 65535
- `void asmWait(uint16_t outerLoopCount, uint16_t innerLoopCount)` // Nested loop delay
- `char* uint8ToBinary(uint8_t value, char* buffer)` // Convert 8-bit value to binary string
- `char* uint16ToBinary(uint16_t value, char* buffer)` // Convert 16-bit value to binary string
- `char pinStatus(bool value)` // Convert boolean to pin status character
- `char busStatus(uint8_t value)` // Convert bus value to status character
- `bool copyOverlapsAhead(uint16_t source, uint16_t destination, uint16_t length)` // Whether a copy's destination starts inside its source range past the first byte, so that the copy has to run downwards; addresses wrap at 64 KB
- `uint16_t textPartLength(const char* text, uint16_t maxLength)` // Length of the leading part of a text that fits maxLength, ending before a ", " where one is in reach; 0 when there is nothing to take
- `uint8_t clampIndex(uint8_t index, uint8_t count)` // The index, or the last one a range of count has when it lies past it; 0 for an empty range
- `bool nextCursorRow(uint8_t &y, uint8_t height)` // Move a row index one row down; false on the last of height rows, where it stays
- `bool advanceCursor(uint8_t &x, uint8_t &y, uint8_t width, uint8_t height)` // Move a cursor one cell on, row by row; false from the last cell, where it rests at the start of the last row
- `uint8_t videoColumns(bool wideCharacters)` // Columns of a row of the Model 1 screen: 64, or 32 when text is laid out for the 32-character mode
- `uint16_t videoColumnOffset(uint16_t column, bool wideCharacters)` // Offset of a column into the 64 cells of its row: the column, or twice the column when text is laid out for the 32-character mode
- `char busStatus16(uint16_t value)` // Convert the direction of a 16-bit bus to a status character; '?' for a mix of inputs and outputs
- `uint32_t toneHalfPeriod(uint16_t frequency)` // Microseconds in half a period of a tone; 0 for a frequency of 0
- `uint32_t toneCycles(uint32_t durationMs, uint32_t halfPeriod)` // Whole periods of a tone in a duration, at least one when there is a duration; 0 when there is nothing to play; a duration past 4294967 ms (71 minutes) counts as that
- `bool isExactMicrosecondDelay(uint32_t us)` // Whether delayMicroseconds() waits a time exactly: up to 16383 us on a 16 MHz ATmega
- `uint32_t noteDurationMs(int16_t bpm, float fraction)` // Milliseconds of a note that is a fraction of a whole note of four beats; 0 when the tempo or the fraction is not positive
- `bool needsCarriageReturn(char c, bool &afterCarriageReturn)` // Whether a carriage return has to be written in front of a character so that every line ends in CR LF; afterCarriageReturn carries the state from one character to the next
- `ELAPSED_TIME_SIZE` // Bytes formatElapsedTime() writes, the terminating zero included (9)
- `void formatElapsedTime(uint32_t milliseconds, char* buffer)` // Write a time span as HH:MM:SS, always 8 characters and the terminating zero; the hours count past 24 and start again at 00 after 99
- `uint8_t logLineIndent(uint16_t columns, uint8_t prefixLength)` // Columns the rows a log line wraps onto are indented by: the length of the prefix when that leaves the message half a row or more, else 2; 0 when a row has no room behind the prefix
- `uint16_t logRowLength(const char* text, uint16_t room)` // Length of the leading part of a text that one row with room columns takes: up to and including a line feed, or up to the last character that fits; characters a console does not show take no column
- `enum LEDChannelDrive` // How a channel of an LED is driven: LED_CHANNEL_PWM, LED_CHANNEL_OFF, LED_CHANNEL_ON
- `LEDChannelDrive ledChannelDrive(int refreshTimer, int pinTimer, uint8_t intensity)` // How an LED channel is driven at an intensity: by PWM, unless its pin is a PWM output of the timer (1 or 2) that memory refresh runs from; then it is switched, on from half intensity (128) up
- `ILogger* loggerInUse(ILogger* own, ILogger* fallback)` // The logger an object logs to: its own or, when it has none, the fallback; nullptr when there is neither
- `int freeMemory()` // Bytes of SRAM free between the heap and the stack at this moment; 0 or less when they have met, and always 0 where there is no AVR to measure
- `bool normalizeRootPath(const char* path, char* out, size_t outSize)` // Normalize a folder to confine a browser to; false and an empty result when it is empty, has a ".." segment or does not fit
- `uint16_t saturatingSubtract(uint16_t a, uint16_t b)` // a - b, or 0 when b is larger
- `uint16_t centeredOffset(uint16_t outer, uint16_t inner)` // Start of something centered in outer, 0 when it does not fit
- `uint16_t overlayTextY(uint16_t bandTop, uint16_t bandHeight, uint16_t textHeight)` // Y of text centered in a band, the top of the band when the text is higher than it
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
- `LIST_POSITION_SIZE` // Bytes formatListPosition() writes at most, the terminating zero included (8)
- `uint8_t formatListPosition(uint8_t index, uint8_t count, uint8_t perPage, char *buffer)` // Write where item index stands in a list of count items as "n/N", n counted from 1, and return its length; a list that fits a page of perPage items has no position to show: an empty text and 0
- `struct HeaderSplit` // How a header line is shared by a title and the position of a list: `titleWidth` from its left end, `positionWidth` at its right end
- `HeaderSplit headerSplit(uint16_t width, uint16_t titleLength, uint8_t titleCharWidth, uint8_t count, uint8_t perPage, uint8_t positionCharWidth)` // Share a line between a title and the position in a list of count items: room for the longest position, "N/N", at the right end, and the title where it stands without one when that stays a character clear of the room, else in what is left of it
- `enum HeaderRefresh` // What a header draws again after the list of its screen changed: HEADER_REFRESH_NONE, HEADER_REFRESH_POSITION, HEADER_REFRESH_ALL
- `HeaderRefresh headerRefreshOf(uint8_t shownIndex, uint8_t shownCount, uint8_t index, uint8_t count, uint8_t perPage)` // What a header that was drawn for item shownIndex of shownCount has to draw again now that the selection is item index of count, on a display whose page holds perPage items
- `struct HexViewLayout` // How a hex dump divides a content area: `addressDigits`, `bytesPerRow`, `rowsPerPage`, `margin`, `showAscii`, `statusRow`
- `HEX_STATUS_ROWS` // Rows an area has to hold for a hex dump to give the last of them to its status line (8)
- `HexViewLayout hexViewLayout(uint16_t contentWidth, uint16_t contentHeight, uint8_t charWidth, uint8_t charHeight, uint32_t fileSize)` // Rows and columns of a hex dump of a file that fit a content area whole, and whether its last row is the status line
- `struct ConfirmLayout` // Where the message of a confirmation goes: `messageX`, `messageWidth`
- `ConfirmLayout confirmLayout(uint16_t panelWidth, uint16_t leftLabelWidth, uint16_t rightLabelWidth, uint8_t glyphWidth)` // Region for the message between the two labels of a confirmation, of no width when they leave none
- `uint8_t rgb565Luminance(uint16_t color)` // Luminance (0-255) of an RGB565 color, integer arithmetic
- `bool rgb565IsMonoForeground(uint16_t color)` // Whether a 1-bit panel lights the pixel for a color
- `uint16_t rgb565TextColorOn(uint16_t background, bool monochrome)` // Black or white, whichever reads on a background
- `enum PageWaitStep` // What a console page that waits to be turned does next: PAGE_WAIT_KEEP, PAGE_WAIT_PAUSE, PAGE_WAIT_TURN
- `PageWaitStep pageWaitStep(bool usesTimeout, bool usesButtons, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, bool left, bool right, bool other)` // Next step of a waiting page, from what its paging mode listens to, the time it has waited and the buttons pressed
- `struct PinUse` // A run of pins that follow each other and what they are used for: `first`, `last`, `use`
- `const char *pinUseOf(int8_t pin, const PinUse *table, uint8_t count)` // What a table of runs says a pin is used for; nullptr for a pin it does not list and for a negative pin, which is not connected
- `struct LabelSlot` // The part of a footer one of its labels is drawn in: `x`, `width`
- `LabelSlot footerLabelSlot(const char *const *labels, uint8_t count, uint8_t index, uint16_t panelWidth, uint8_t charWidth)` // Slot of one label in a row across a footer: the label itself, centered at an equal distance from its neighbors, or an equal share of the width when the labels would run into each other or off the panel
- `struct ConsolePage` // The page a console lays its text out on, in pixels: `width`, `height`, `charWidth`, `lineHeight`, `tabSize`
- `struct ConsoleCursor` // Where a console places its next character: `x`, `y`, and `full` when the page has no room for that line
- `enum ConsoleCharStep` // What a character does on a console page: CONSOLE_CHAR_SKIP, CONSOLE_CHAR_MOVE, CONSOLE_CHAR_DRAW, CONSOLE_CHAR_TURN
- `ConsoleCharStep consoleCharStep(ConsoleCursor &cursor, const ConsolePage &page, char c, uint16_t &x, uint16_t &y)` // Take one character of console text: move the cursor as it asks and say what it does; x and y are where it is shown, set for CONSOLE_CHAR_DRAW alone
- `enum PageFullStep` // What a console does about a page that is full: PAGE_FULL_KEEP, PAGE_FULL_WAIT, PAGE_FULL_TURN
- `PageFullStep pageFullStep(bool usesTimeout, bool usesButtons, bool needsRoom)` // What happens to a full page, from what its paging mode listens to and whether a character is waiting for room on it
- `bool areaTextPosition(uint16_t areaLeft, uint16_t areaTop, uint16_t areaWidth, uint16_t areaHeight, uint16_t &x, uint16_t &y)` // Turn a position relative to an area of a panel into the position on the panel; false, position untouched, when it lies outside the area, as every position does in an area without a size
- `bool isListedEntryName(const char* name, bool isDirectory)` // Whether a directory listing has a place for an entry: not for one whose name starts with a dot, ".." aside, and not for a file without a name
- `void fitPathTail(const char* path, char* buffer, size_t size)` // Fit a path into a buffer of that size, the terminator included: the path itself when it is short enough, else "..." and the end of the path, from the first folder boundary that fits where there is one
- `bool copyStringAt(const void* strings, uint8_t index, bool inFlash, bool keepEmpty, char*& copy)` // Copy the string at an index of an array into a block of its own, which the caller frees; the array holds const char*, or const __FlashStringHelper* when inFlash is set. An entry without text, null or (unless keepEmpty is set) empty, gives a null copy; false, with a null copy, when there is no memory for the block
- `struct TextFit` // The part of a text that is shown where it has to fit a width: `length`, `dots`
- `TextFit textFit(uint16_t textLength, uint16_t availableWidth, uint8_t charWidth)` // What is shown of a text in a width: all of it when it fits, else as many characters as leave room for "..." behind them, the dots alone where only three characters fit, and nothing where fewer do
- `struct WrappedLine` // A line of a text that is wrapped to a number of columns: `start`, `length`, `dots`
- `uint8_t wrappedLineCount(const char* text, uint16_t columns, uint8_t maxLines)` // Lines a text takes when it is wrapped to columns, never more than maxLines: it breaks at a line feed and at spaces, and a word longer than a line is split
- `WrappedLine wrappedLine(const char* text, uint16_t columns, uint8_t maxLines, uint8_t line)` // One of those lines, read from the text without a copy; the last line allowed ends in "..." when text is left behind it
- `struct LabelPair` // The characters each of two labels has in a row that they share: `left`, `right`
- `LabelPair labelPairFit(uint16_t columns, uint16_t leftLength, uint16_t rightLength)` // Share a row of columns between two labels: each has its length where both fit; else one of up to half the row keeps its length and the other has the rest, and two longer ones have half each
- `uint8_t hintTexts(UIHintSet hints, bool compact, char separator, char* buffer, uint8_t size)` // Write the texts of a set of hints into a buffer in the order of UIHint, with the separator between two of them; compact leaves out the space behind the key. Returns how many were written: a hint whose full text the buffer has no room for is left out, and so is every hint after it
- `UIHintSet backHint(bool hasBack)` // What every screen shows for the menu button: UI_HINT_BACK where it leads back, nothing where it does not
- `UIHintSet menuHints(bool hasBack, bool canMove, bool canActivate, UIHint activate)` // Hints of a list of items: back, UI_HINT_MOVE where another item can be selected, and the activate hint where the selected one can be activated
- `UIHintSet fileBrowserHints(bool isLoading, bool canRetry, bool hasBack, UIHintSet listing)` // Hints of a file browser: none while the card is read, back and UI_HINT_RETRY while it shows that the card could not be read, and otherwise those of its listing
- `UIHintSet textViewerHints(bool hasBack, bool canPage, bool canScroll)` // Hints of a text viewer: back, UI_HINT_PAGE, UI_HINT_SCROLL and UI_HINT_AUTO, each where its buttons do something
- `UIHintSet binaryViewerHints(bool hasBack, bool canPage)` // Hints of a hex viewer: back and, where the buttons have a page to turn to or to read again, UI_HINT_PAGE and UI_HINT_ENDS
- `UIHintSet pagingHints(bool usesTimeout, bool usesButtons, bool paused)` // Hints of a console page that waits to be turned: UI_HINT_PAUSE and UI_HINT_NEXT while a timeout runs, UI_HINT_NEXT while it is held, UI_HINT_ANY where only the buttons turn it
- `uint8_t pageWaitSeconds(uint32_t elapsedMs, uint16_t timeoutMs)` // Seconds left of the timeout of a waiting page, as its prompt counts them: rounded up, and 1 from the last second on, also once the time is up
- `bool pageCountdownStep(bool usesTimeout, bool paused, uint32_t elapsedMs, uint16_t timeoutMs, uint8_t &seconds)` // Bring the count the prompt of a waiting page shows up to date: pageWaitSeconds() while a timeout runs, 0 where there is none or it is held; true when the count changed, so that the prompt has to be drawn again
- `PAGE_PROMPT_SIZE` // Characters of the longest paging prompt, "Next in 255s - [<] Pause [>] Next", and its terminator (34)
- `bool pagePromptText(bool usesTimeout, bool usesButtons, bool paused, uint8_t seconds, uint16_t timeoutMs, uint16_t columns, char* buffer, uint8_t size)` // Write the prompt of a waiting page in the longest form that fits the columns: "Next in 5s - [<] Pause [>] Next", "5s [<] Pause [>] Next" or "5s [<]Pause [>]Next" while the timeout runs, "Paused - " and the hint while it is held, the hint alone without a timeout; false, with the shortest form written, when none fits
- `uint8_t countdownBarValue(uint32_t elapsedMs, uint32_t durationMs)` // Progress value that shows how much of a countdown has run: 5 as it starts, 5 more for each twentieth of its time, and 100 from the last twentieth on

## UI Hints (UIHints.h)

The control hints of the UI screens in one vocabulary, `[key] Verb`, held once in flash. A screen shows a hint only in a state in which its control does something. Constants only, so it also compiles on the host; the helpers that choose and write hints are in `utils.h`.

- `enum UIHint : uint8_t` // UI_HINT_BACK "[M] Back", UI_HINT_MOVE "[^v] Move", UI_HINT_PAGE "[^v] Page", UI_HINT_SCROLL "[<>] Scroll", UI_HINT_ENDS "[<>] Ends", UI_HINT_SELECT "[S] Select", UI_HINT_OPEN "[S] Open", UI_HINT_RETRY "[S] Retry", UI_HINT_AUTO "[S] Auto", UI_HINT_PAUSE "[<] Pause", UI_HINT_NEXT "[>] Next", UI_HINT_ANY "[Any] Next"; UI_HINT_COUNT is their number
- `UI_HINT_TEXTS` // The text of every hint in flash, one after the other in the order of UIHint, each with its terminator
- `typedef uint16_t UIHintSet` // A set of hints, one bit for each; they are shown in the order of UIHint
- `UIHintSet uiHintBit(UIHint hint)` // The set that holds one hint
- `UI_HINT_FULL_WIDTH` // A panel narrower than this (264 pixels) shows a hint in its compact form, without the space behind the key: "[M]Back"
- `UI_HINT_ROW_COUNT`, `UI_HINT_ROW_SIZE` // Most hints a footer shows (4), and the characters of the fullest row of hints with a terminator behind each (40)
- `uint8_t headerTextSize(uint16_t width, uint16_t titleLength, uint8_t charWidth, uint8_t largestSize, uint8_t count, uint8_t perPage, uint8_t positionCharWidth)` // Largest text size, from largestSize down, at which a title is whole in the part of a header line that headerSplit() gives it beside the position of a list; size 1 where it is whole at none
- `const char* pathBaseName(const char* path)` // The name behind the last slash of a path: the path itself when it has no slash, and an empty text for a path that ends in one or is null
- `VIEWER_STATUS_SIZE` // Bytes that hold the longest status line of a file viewer, the terminating zero included (64)
- `uint8_t formatTextViewerStatus(char* buffer, uint8_t size, uint32_t page, uint32_t pages, uint16_t scrolled, bool autoPaging, bool more, bool compact)` // Write the status line of a text viewer, "Page 3/12  Col 11  Auto" or compact "3/12 C11 A >", and return its length; a part that does not fit the size is left out with all behind it
- `uint8_t formatHexViewerStatus(char* buffer, uint8_t size, uint32_t page, uint32_t pages, uint32_t first, uint16_t shown, uint32_t fileSize, uint8_t digits, bool compact)` // Write the status line of a hex viewer, "Page 3/74  0150-01f7 of 3000" or compact "3/74 0150-01f7/3000", and return its length; "Empty file" for a file without bytes
- `TEXT_PAGE_INDEX_SIZE` // Page starts a TextPageIndex holds (32)
- `struct TextPageIndex` // What is known of a text file that is shown a page at a time: `offsets` of the pages that are multiples of 1 << `shift`, `count` of them, `lines` counted, `lineStart`, `readEnd`, `linesPerPage`
- `void textPageIndexReset(TextPageIndex& index, uint16_t linesPerPage)` // Forget the file: no line is counted, and only page 0 is known to start at 0
- `void textPageIndexSetLayout(TextPageIndex& index, uint16_t linesPerPage)` // Set the lines of a page; when they change, the page starts are forgotten and the count is kept
- `bool textPageIndexContinues(const TextPageIndex& index, uint32_t fileSize)` // Whether a file of that size can be the one counted, as it was or longer, so that the count goes on from lineStart
- `void textPageIndexCount(TextPageIndex& index, uint32_t position, const uint8_t* bytes, uint16_t length)` // Count the lines that end in a block that was read from a position, and note the pages that start in it
- `uint32_t textPageIndexLines(const TextPageIndex& index)` // Lines of the file as far as it has been counted, a last line without a line feed included
- `void textPageIndexNote(TextPageIndex& index, uint32_t page, uint32_t offset)` // Note where a page starts; a full index gives up every second page start to make room
- `uint32_t textPageIndexFind(const TextPageIndex& index, uint32_t page, uint32_t& offset)` // The nearest page at or before a page whose start is held, and where it starts
- `uint8_t percentOf(uint32_t part, uint32_t whole)` // Percent that a part is of a whole, 0 to 100, where part * 100 would not fit 32 bits as well

## UI Theme (UITheme.h)

Text metrics, the chrome metrics of `ContentScreen` and the color palette every screen draws with. Constants and inline selection only, so it also compiles on the host. Colors are raw RGB565; screens pass them through `M1Shield.convertColor()`.

- `UI_CHAR_WIDTH`, `UI_CHAR_HEIGHT` // Character cell of the classic font at text size 1 (6x8)
- `uint16_t uiCharWidth(uint8_t textSize)`, `uint16_t uiCharHeight(uint8_t textSize)` // Character cell at a text size
- `UI_SHORT_DISPLAY_HEIGHT` // Height (200) below which a display that is not small is short
- `struct UIChrome` // The regions around the content areas, in pixels: `headerHeight`, `headerTextSize`, `footerHeight`, `progressBarHeight`, `padding`
- `UIChrome uiChrome(bool small, uint16_t height)` // Chrome of a display: 10-pixel header, no footer and a 2-pixel progress bar when small; else a footer of 20 and a progress bar of 10 with a header of 34 for a size-3 title, or of 20 for a size-2 title on a short display
- `UI_COLOR_SCREEN_BG`, `UI_COLOR_SCREEN_FG` // Content area, borders and messages drawn on it
- `UI_COLOR_HEADER_BG`, `UI_COLOR_HEADER_FG`, `UI_COLOR_FOOTER_BG`, `UI_COLOR_FOOTER_FG` // Header and footer
- `UI_COLOR_PROGRESS_BG`, `UI_COLOR_PROGRESS_FG`, `UI_COLOR_PROGRESS_SMALL_FG` // Progress bar
- `UI_COLOR_NOTIFICATION_BG` // Default notification background; its text comes from rgb565TextColorOn()
- `UI_COLOR_ALERT_BG`, `UI_COLOR_ALERT_FG`, `UI_COLOR_CONFIRM_BG`, `UI_COLOR_CONFIRM_FG`, `UI_COLOR_PAGING_BG`, `UI_COLOR_PAGING_FG` // Alert, confirmation and console paging prompt
- `UI_COLOR_ROW_BG`, `UI_COLOR_ROW_ALT_BG`, `UI_COLOR_ROW_FG`, `UI_COLOR_PAGE_INDICATOR_FG` // Menu rows
- `UI_COLOR_SELECTED_BG`, `UI_COLOR_SELECTED_FG`, `UI_COLOR_DISABLED_BG`, `UI_COLOR_DISABLED_ALT_BG`, `UI_COLOR_DISABLED_FG` // Selected and disabled rows and buttons
- `UI_COLOR_BUTTON_BG`, `UI_COLOR_BUTTON_FG`, `UI_COLOR_BUTTON_CONFIG_FG`, `UI_COLOR_BUTTON_DIVIDER` // Footer buttons of ButtonScreen
- `UI_COLOR_TEXT_BG`, `UI_COLOR_TEXT_FG`, `UI_COLOR_STATUS_FG`, `UI_COLOR_ERROR_FG`, `UI_COLOR_HEX_ADDRESS_FG`, `UI_COLOR_HEX_BYTES_FG` // Console and file viewers
- `UI_COLOR_LOG_INFO_FG`, `UI_COLOR_LOG_WARN_FG`, `UI_COLOR_LOG_ERROR_FG`, `UI_COLOR_LOG_DEBUG_FG`, `UI_COLOR_LOG_TIMESTAMP_FG` // LoggerScreen levels
- `UI_MONO_ROW_BG`, `UI_MONO_ROW_FG`, `UI_MONO_SELECTED_BG`, `UI_MONO_SELECTED_FG` // Rows and buttons on a 1-bit panel: light on dark, selection inverted, disabled like enabled
- `struct UIColorPair` // A background and the text drawn on it
- `UIColorPair uiMonoColors(bool selected, bool enabled)` // Row or button colors on a 1-bit panel
- `UIColorPair uiMenuRowColors(bool monochrome, bool alternate, bool selected, bool enabled)` // Colors of a menu row
- `UIColorPair uiButtonColors(bool monochrome, bool selected, bool enabled)` // Colors of a footer button

## Input Kernel (InputKernel.h)

What the buttons and the stick of the shield amount to, as a state machine on plain values. It reads no pin and no clock, so it also compiles on the host. `M1Shield.loop()`, the `was...Pressed()` methods and `getJoystickDirection()` go through it.

- `enum JoystickDirection` // Where the stick points: CENTER, LEFT, RIGHT, UP, DOWN, UP_LEFT, UP_RIGHT, DOWN_LEFT, DOWN_RIGHT
- `enum InputButton : uint8_t` // The buttons in the order they are polled: INPUT_BUTTON_JOYSTICK, INPUT_BUTTON_MENU, INPUT_BUTTON_SELECT, INPUT_BUTTON_LEFT, INPUT_BUTTON_RIGHT, INPUT_BUTTON_UP, INPUT_BUTTON_DOWN; INPUT_BUTTON_COUNT is their number
- `struct InputState` // What the kernel remembers between two passes, 29 bytes: `holdUntil`, `repeatSent`, `directionSent`, `pressed`, `repeatArmed`, `repeatRunning`, `direction`, `repeat`
- `struct InputEvents` // What one pass over the inputs amounts to: `pressed`, `repeated`, `direction`, `offsetX`, `offsetY`, `dispatch`
- `JoystickDirection inputJoystickDirection(uint8_t x, uint8_t y)` // Direction two stick readings (0-255) amount to
- `bool inputButtonStep(InputState &state, InputButton button, bool down, uint16_t now)` // Advance one button by one reading; true on the reading that is its press
- `void inputDropHeld(InputState &state)` // What is held at this moment sends nothing more until it has been let go; M1Shield calls it when a screen takes over
- `InputEvents inputPoll(InputState &state, uint8_t buttonsDown, bool joystickActive, uint8_t joystickX, uint8_t joystickY, uint16_t now)` // Advance every button and the stick by one pass; times are millis() cut to 16 bits

## Native Tests (extras/test/)

Host-compiled tests, run with `make -C extras/test`. Everything else in `src/`
reaches AVR registers or the Arduino core and can only be compile-checked.

- `test_RenderManager.cpp` - the render-target registry and render-pass state
- `test_utils.cpp` - the pure helpers in `utils`: chunking, paths, saturating and centering arithmetic, overlay text position, confirm layout, list stepping, page maths, hex view layout, RGB565 luminance, pin use, the control hints of every screen and state and their fit in a footer
- `test_SDCard.cpp` - the SD mount helper: remembered mounts, a card pulled, swapped or put back between two operations, and the status of an empty slot, a faulty card and a card without a FAT volume
- `test_hardware.cpp` - the pure helpers behind the hardware classes: chunked walks of all 65536 bytes of the address space, the order of overlapping memory copies, cutting the state text into log lines, the Video cursor, the columns of the 64- and 32-character layouts, the ROM signature search, the direction of a 16-bit bus, tone and note timing, `KeyboardChangeIterator` itself, which LED channels give up PWM to a refresh timer, and the memory map by name against the numbers it replaced, for all 65536 addresses
- `test_UITheme.cpp` - the UI palette: every background and text pair is readable on a 1-bit panel, color panel values are pinned, notification text follows its background
- `test_input.cpp` - the input kernel: stick regions, one report per press, the 40 ms after a press, contact bounce on release, tap rhythms, repeat timing of a held direction and of a held direction button, a stick or a button held while a screen opens, a button asked for on its own, what a screen is sent on each pass
- `stub/` - the minimum Arduino surface those two need
- `check.h` - the `CHECK` macro and `checkSummary()` that every test includes
