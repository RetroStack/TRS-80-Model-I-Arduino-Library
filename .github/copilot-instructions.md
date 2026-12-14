# GitHub Copilot Instructions for the TRS-80 Model1 Library

## Project Overview

This Arduino library provides hardware interface capabilities for the TRS-80 Model I computer via the 40-pin edge connector. The library enables control of memory, video, keyboard, and bus signals for creating ROM dumpers, RAM testers, and other utilities.

**Hardware Requirement:** Arduino Mega 2560 (only board with sufficient GPIO pins)

## Key Library Components

### Core Hardware Classes

- **Model1** - High-level TRS-80 interface, which should be the main interface for most uses
- **Model1LowLevel** - Advanced low-level bus control which can be risky to use when the user doesn't understand the hardware
- **M1Shield** - Hardware abstraction layer for Arduino shield, giving basic access to buttons, LEDs, and other pins not specific to the Model I. It also provides the access point for the UI framework, enabling adding screens to it one at a time, and relaying keypresses.
- **Video, Keyboard, ROM, Cassette** - Specialized hardware interfaces, all of which use the Model1 class to access the Model I. These are just high-level abstractions.
- **KeyboardChangeIterator** - Walks the keys that changed between two scans of the keyboard, one at a time. `Keyboard::changes()` returns one.
- **SDCard** - The SD card slot of the shield. It mounts the card once and opens files for the rest of the library.

### UI Framework Classes

- **Screen** - Abstract base class for all UI screens. This enables full control of the UI with still being compatible with the UI framework
- **ContentScreen** - Structured layout template with header/content/footer/progressbar. This is useful if you want some structure, but still want to define custom views within the content area
- **MenuScreen** - Complete menu framework with pagination and navigation, simplifying menu implementation (based on ContentScreen class)
- **ButtonScreen** - A row of buttons in the footer, selected with left and right, with a content area above it (based on ContentScreen class)
- **ConsoleScreen** - A screen based on the ContentScreen class that functions like a computer terminal or console. You can simply type one text line at a time, simplifying implementation if you simply want to write something to the screen.
- **LoggerScreen** - A ConsoleScreen that shows log lines. Its `asLogger()` hands out an ILogger that writes to it.
- **FileBrowser** - A MenuScreen that lists the folders and files of the SD card and opens a file in one of the two viewers
- **TextFileViewer, BinaryFileViewer** - ContentScreens that show a file of the SD card a page at a time, as text or as hex

### Display and Rendering Classes

- **DisplayProvider** - Interface to one display panel. There is one `Display_...` class per supported panel, each in a header of its own name.
- **RenderTarget** - Interface for something a screen can be drawn to
- **DisplayRenderTarget** - The RenderTarget for a panel behind a DisplayProvider
- **RenderManager** - The registry of render targets and the render pass that draws a screen to each of them

### Logger Classes

- **ILogger** - The logging interface: `info()`, `warn()`, `err()` and `debug()`, each in the three string forms
- **FormatLogger** - The abstract `ILogger`, declared in `ILogger.h`, whose level methods format a line and hand it to `_logFormatted()`; the three loggers below are built on it
- **SerialLogger, SDCardLogger, CompositeLogger** - Loggers that write to `Serial`, to a file on the SD card, and to several other loggers at once

### ContentScreen Secondary Content Pattern

**Secondary Content Area Support** - ContentScreen supports an optional secondary content area positioned below the primary content area:

```cpp
class MyDualContentScreen : public ContentScreen
{
protected:
    void _drawContent() override
    {
        // Primary content rendering (height auto-adjusts for secondary area)
        drawTextF(10, 10, F("Main Content"), 0xFFFF);
    }

    void _drawSecondaryContent() override
    {
        // Secondary content rendering (only called if height > 0)
        drawSecondaryTextF(10, 5, F("Status Info"), 0xFFFF);
    }

    uint16_t _getSecondaryContentHeight() const override
    {
        return 40; // Enable secondary area with 40 pixels height
    }

    // The constructor and actionTaken() are left out here
};
```

`drawTextF()` and `drawSecondaryTextF()`, like the other forms of `drawText()` and `drawSecondaryText()`, take a position inside their own area, with (0, 0) as its top left corner; text that starts outside the area is not drawn. The color is a raw RGB565 value, which they convert for the panel when they draw.

**Key Design Principles:**

- **Height-only override** - Only override `_getSecondaryContentHeight()` for most use cases
- **Automatic positioning** - Secondary area appears below primary content automatically
- **Auto-adjusting layout** - Primary content height reduces when secondary content is enabled
- **Full-width default** - Secondary area spans full screen width by default

## String Function Standards

**CRITICAL: All text-related functions support three string formats:**

1. **C-strings** (`const char*`) - For simple static text
2. **Arduino Strings** (`String`) - For dynamic content built at runtime
3. **F-strings** (`F()` macro) - For memory-efficient static text stored in Flash. Functions which accept the F macro should have the format <functionName>F, like "alert" and "alertF"

The Implementation Rules below say how a constructor and a few protected helpers take the `F()` form instead, and name the two sets that have fewer forms.

### String Function Patterns

All string functions follow this consistent API pattern:

```cpp
// Example: Title functions
void setTitle(const char *title);              // C-string version
void setTitle(String title);                   // Arduino String version
void setTitleF(const __FlashStringHelper *title); // F-string version
```

**Applied to:**

- `setTitle()` / `setTitleF()`
- `drawText()` / `drawTextF()`
- `notify()` / `notifyF()`
- `alert()` / `alertF()`
- `confirm()` / `confirmF()`
- `setMenuItems()` / `setMenuItemsF()`
- `addTextExtension()` / `addTextExtensionF()` and `navigateToDirectory()` / `navigateToDirectoryF()` of `FileBrowser`, whose constructor overloads by type

### Implementation Rules

1. **No mixed parameter types** - Don't create functions like `confirmF(F(), "Cancel", "OK")`
2. **Simple pass-by-value** - Use `String title` not `const String &title`. This holds for the parameters of public methods, not for a function-pointer typedef. A private helper may take `const String &`, which saves a copy of the string on every call. A protected virtual hook keeps the signature it has, because subclasses override it: `FileBrowser::_isValidFile(const String &filename)` is asked once for every file of a folder that is listed and takes `const String &`.
3. **Consistent naming** - F-string versions always end with `F`
4. **Memory efficient delegation** - String versions call `.c_str()` and delegate to C-string version
5. **Constructors overload by type** - A constructor cannot carry the `F` suffix, so it takes a FlashString through an overload: `explicit LoggerScreen(const __FlashStringHelper *title)` beside `explicit LoggerScreen(const char *title)` and `explicit LoggerScreen(String title)`.
6. **Stated exceptions** - A short list of protected helpers takes a FlashString through an overload as well, with no `F` name, because a new name would add a protected name to classes whose size is watched:
   - `ContentScreen::_setErrorState(const __FlashStringHelper *message)`, beside its `const char *` and `String` forms, with `_setErrorState(decltype(nullptr))` so that a call with `nullptr` stays unambiguous; there is no `_setErrorStateF()`, and the file screens call the overload.
   - `ContentScreen::_drawContentMessage(const __FlashStringHelper *message)`, beside its `const char *` form, with `_drawContentMessage(decltype(nullptr))` so that a call with `nullptr` stays unambiguous. It has no `String` form.
   - `MenuScreen::_setMenuItems(const __FlashStringHelper *const *menuItems, uint8_t menuItemCount, uint8_t selected)`, beside its `const char *const *` form, with a `decltype(nullptr)` form for the same reason and no `String` form.
7. **Every text overload set takes `nullptr`** - Where two forms of a set take a pointer for the same text, a call with `nullptr` would be ambiguous between them, so the set has a `decltype(nullptr)` member that does what its `const char *` form does with a null pointer. The constructors of `LoggerScreen`, `TextFileViewer`, `BinaryFileViewer`, `FileBrowser` and `SDCardLogger`, `setMenuItems()` and `setButtonItems()`, and the protected helpers of rule 6 have one. A new overload by type beside an existing pointer form comes with it. A form whose name ends in `F` overloads nothing, so it needs none. The `print()` forwarders of `Video`, `print(uint8_t code, bool raw)`, `print(int code, bool raw)` and `print(char character, int base)`, take a character code or a number, not a text: they are no text forms, and this rule does not apply to them.
8. **Fewer forms on purpose** - Two sets do not have the three forms:
   - The static helpers `ILogger::logInfoF()`, `logWarnF()`, `logErrF()` and `logDebugF()`, for a logger pointer that may be `nullptr`, take an `F()` format only. They exist for the lines of the library, whose formats are `F()` strings (see Log Lines). A `const char *` form would lose the format check that `info()` and its siblings have and warn under `-Wformat-security` where it has no arguments, and a `String` form would take an `F()` text through a copy on the heap. A sketch with a C string or a `String` tests the pointer with `ILogger::isSet()` and calls `info()`, `warn()`, `err()` or `debug()` of the logger.
   - `FileBrowser::setTextExtensions(const String *extensions, uint8_t count)` takes a `String` array only. Its `const char *` and `F()` array forms were left out in 2.4.0, and adding them is the owner's decision.

## Code Standards

### File Organization

- **src/** - Core library implementation
- **examples/** - Demonstration code organized by functionality
- **docs/** - Comprehensive API documentation

Every class has a header of its own name, and its code goes into a `.cpp` of the same name; two are declared beside the classes they belong to, `FormatLogger`, the base of the three loggers, in `ILogger.h`, and `DisplayProviderTFTCore` in `DisplayProviderTFT.h`. The code stays in the header for interfaces and the provider bases (`DisplayProvider`, `RenderTarget`, `DisplayProviderBase`, `DisplayProviderTFTCore`, `DisplayProviderTFT`, `DisplayProviderMono`, `BusBase`), the `static inline` pin accessors of `Model1LowLevel`, and small structs. The `Display_*` providers are header-only on purpose: the Arduino build compiles every `.cpp` in `src/`, so a `Display_X.cpp` would be compiled, and fail, in every sketch for which the driver library of that panel is not installed. As a header, a provider is compiled only into a sketch that includes it. A `.cpp` that needs the SD library or the Adafruit GFX Library is gated instead: it starts, before its first include, with `#if __has_include(<SD.h>)` or `#if __has_include(<Adafruit_GFX.h>)`, so that a sketch which does not bring that library in compiles none of it. A `.cpp` that needs only a part of it, as `Model1.cpp`, `Video.cpp` and `M1Shield.cpp` need the SD library, gates that part and its includes. Never put `__has_include` into a header (avr-gcc 7.3, GCC bug 80753, then skips a later `#include` of the same header); CONTRIBUTING.md has the rule.

Keep the "Code-Structure.md" file in the root directory up-to-date. When adding new functions, classes, files, directories, always keep it up to date. This is very important. This should be used by you as well to have a cached index of all functions and definitions and what they are used for.

Any class or method name change should be added to the keywords.txt in the project root.
The `includes=` line of the library.properties file in the root lists the two entry headers, `Model1.h` and `M1Shield.h`, and no other: it is what Sketch > Include Library pastes into a sketch, and a sketch includes the header of the display provider it uses itself.

### Where Things Live

Each of these has one home. Use it instead of writing the value or the text again:

- **Colors and metrics of the screens**: `UITheme.h`, with the palette, the character cell (`UI_CHAR_WIDTH`, `uiCharWidth()`) and the regions of the chrome
- **What the screens say** when there is nothing to show or something cannot be shown, and what they notify: `UITexts.h`
- **Footer hints** such as `[M] Back`: `UIHints.h`
- **Address ranges of the Model I**: `M1MemoryMap.h`
- **Pins**: the bus in `port_config.h` (`PIN_<SIGNAL>_NUMBER` and the runs of the two buses), the SD select pin as `SDCardClass::SELECT_PIN` in `SDCard.h` and again as `PIN_SD_SELECT` at the top of `M1Shield.cpp`, which deselects it in every build (a change goes into both: the `static_assert` between them runs only in a build with the SD library), the parts of the shield at the top of `M1Shield.cpp`
- **The version**: `M1Version.h`, together with the `version=` line of `library.properties`; the native test `test_version` compares the two, and compares with them `M1_VERSION_STRING`, the version placeholder of every issue form and the newest heading of `CHANGELOG.md`, which may also be `## Unreleased`
- **The text of bus values**, in hex, in binary and as pin directions: `BusText.h`, which the bus headers include instead of `utils.h`
- **Logic that needs no hardware**: `utils.h` and `utils.cpp`, and `InputKernel.h` for the buttons and the joystick, each with its tests in `extras/test`
- **A copy of a flash string in RAM**: `FlashBuffer`
- **A display provider**: a color TFT derives from `DisplayProviderTFTCore`, a 1-bit panel from `DisplayProviderMono`, and each declares a destructor that calls `destroy()` (one in the template would keep its vtable, 26 bytes of RAM). `create()` calls `destroy()` first, so that the old driver and the new one are never on the heap together; on SPI it then returns `false` for a data/command pin of `-1`, and for a chip select of `-1` where the driver looks that one up (`Display_SSD1306`), because the driver would look `-1` up in the pin tables of the core; and it allocates the driver with `new (std::nothrow)`: a color TFT hands it to `_reset()`, a 1-bit panel assigns it to `_display` and returns `_started()` of the outcome of the driver's `begin()`: `_started()` frees a driver that did not begin and clears the framebuffer of one that did. `DisplayProviderTFT`, which releases the driver itself, is for `Display_ILI9325` and for a provider a sketch defines. `Display_ILI9325`, whose header is not edited, is the one exception: it uses a plain `new`, and calls no `destroy()` before it

### Naming Conventions

- **Files**: Use descriptive names like `SimpleScreen.h` not `ExampleScreen.h`
- **Classes**: Match filename (e.g., `SimpleScreen` class in `SimpleScreen.h`). The three objects of the hardware are the exception: the class is named `<Name>Class` and its header declares the one object of it, `extern Model1Class Model1;` in `Model1.h`, `extern M1ShieldClass M1Shield;` in `M1Shield.h` and `extern SDCardClass SDCard;` in `SDCard.h`. A sketch uses that object and creates no second one.
- **Private and protected methods**: Start with an underscore, in the examples as in `src` (e.g., `_drawContent()`, `_backToMenu()`). An override keeps the name of the method it overrides, and a constructor the name of its class.
- **Header Guards**: Use uppercase with underscores (e.g., `#ifndef COMPREHENSIVE_SCREEN_H` for `ComprehensiveScreen.h`). Single characters should not be separated (e.g., `ILOGGER_H` not `I_LOGGER_H`). Always include matching comment: `#endif /* HEADER_NAME_H */`
- **No special characters**: ASCII-only throughout codebase
- **`begin()`**: A no-argument `begin()` is the standard way to initialize a class of this library. Such a method is defined even when its body is trivial, and it is never removed. Today `Model1` (`begin(int refreshTimer = -1)`), `M1Shield` (`begin()` and `begin(DisplayProvider &)`), `SDCardLogger` and the buses (`BusBase`) have one; `DisplayRenderTarget::begin(cs, dc, rst)` takes the pins of its panel.
- **Formatting**: Follow `.editorconfig`: four spaces per level in `.h`, `.cpp` and `.ino` and in the Python checkers, two in `.yml` and in the shell scripts, a tab in `keywords.txt` and in the `Makefile`; LF line ends, a final newline, no trailing whitespace (Markdown keeps it, where two spaces break a line). The files of the Patchbay cards in `extras/workbench/cards` are left as they are. Braces stand on a line of their own (Allman style). The code samples of this standard are laid out the same way, and so is a sample on a page of `docs/` or in a README once a change touches it; a `cpp` block of an example README is an excerpt of its sketch, laid out as the sketch is.

### Declarations

- **Copy prevention**: a class that must not be copied deletes its copy constructor and copy assignment, `= delete`, in its public section, where the compiler names them in its error.
- **Destructors**: a destructor of a class that derives from one with a virtual destructor is written `~X() override;`, without `virtual`; an overriding method is written `override`, without `virtual`, as well.
- **File-local code**: a function that only its `.cpp` uses is `static`. A class that only its `.cpp` uses goes into an anonymous namespace there.
- **Texts in flash**: every new text, a log format, a label, a message or a line an example prints, is an `F()` string or in PROGMEM. The texts of the screens have their homes in `UITexts.h` and `UIHints.h` (see Where Things Live).
- **Warnings**: no compiler warning or type error is suppressed, by a `#pragma`, a cast or a flag, without the maintainer's agreement. A warning that is a false positive gets a comment where it is reported that says why, as the one of `-Wdelete-non-virtual-dtor` in `DisplayProviderBase.h` does.
- **Text helpers**: a new helper that writes text takes its inputs first, then the buffer and its size last: `char *buffer, uint8_t size` for a buffer of up to 255 bytes and `size_t size` above, as `hintTexts()` and `fitPathTail()` do. A helper whose output has a fixed size names its `*_SIZE` constant in its comment instead of taking a size. Existing helpers keep their signatures.

### Log Lines

- **Form**: `<Class>: <function>(): <what is wrong>[; <what was done or what to do>]`, such as `Model1: readMemory(): bus is not mutable; call Model1.activateTestSignal() first`. The text behind the function starts in lower case and ends without a full stop.
- **Screens** write their title in brackets behind the class, `<Class>[%s]` with `_logName()`: `FileBrowser[%s]: _showDirectory(): '%s' is not listed`.
- **A helper function** of `utils.cpp`, which no class has, writes `utils` in place of the class: `utils: canLogAllocFailure(): ...`.
- **Quotes**: the screens and `M1Shield` put a text, a title, a name or a path in single quotes, `'...'`. `Model1`, `Video`, `ROM` and `SDCardLogger` write the path of a file bare: `cannot open DUMP.BIN for writing`. A new line follows the class it is in.
- **Exceptions**: two kinds of line name no function. The lines `SDCardLogger` writes on `Serial` outside `begin()`, when a line or printed text cannot be written or its file name was refused, are reached from several of its methods: `SDCardLogger: cannot open session.log for writing (8.3 names only, in a folder that exists); no more lines are written until begin() succeeds`. The lines of its `begin()` follow the form: `SDCardLogger: begin(): cannot open session.log for writing (...)`. And `Model1.logState()` writes the state in parts, each an info line `Model1: State: <part>`.
- **Formats** are `F()` strings. A string in flash goes in with `%S`, a 32-bit value with `%lu` or `%ld`. A logger method that takes a `const char *` format carries `__attribute__((format(printf, 2, 3)))`, behind `override` where it has one, with 2 and 3 as its numbers, as the object counts as the first argument; an `F()` form never carries it, as no compiler reads a format in flash.
- **Cost without a logger**: a sketch that makes no logger object keeps no log code. Every line stands behind `ILogger::isSet()` or one of the `log*F()` helpers, which fold to `false` there, and a helper of your own that reads that flag is `__attribute__((always_inline))`. A function that is out of line and tests the flag inside is called behind `ILogger::isSet()` itself: a line about a failed allocation reads `if (ILogger::isSet(logger) && canLogAllocFailure(logger))`, and a call of `Screen::_logAllocFailure()` whose format is chosen at run time stands behind it as well. A line that follows from a failure and counts none itself asks `hasAllocFailureLogStack()` instead. The `F()` forms of `ILogger` and `_formatFlash()` stay in `ILogger.cpp`, and `canLogAllocFailure()` and `hasAllocFailureLogStack()` in `utils.cpp`, each in a section of its own; [CONTRIBUTING.md](../CONTRIBUTING.md) says why. SimpleModel1 must not grow after a change to logging, and `extras/ci/no-logger-cost.sh` checks every example without a logger.
- **Levels** are those of the Log Levels table of [docs/ILogger.md](../docs/ILogger.md#log-levels): an error for a call that was refused or failed, a warning for a call with nothing to do, an argument that was corrected, or a hazard or a requirement the call goes on past (a line held low, no memory refresh, the refresh timer whose interrupt has to call `Model1.nextUpdate()`), info for an outcome, debug for progress. A line about a failed allocation is an error, logged through `canLogAllocFailure()` or `Screen::_logAllocFailure()`.

### Example Structure

- Each example should have `.ino`, `.h`, `.cpp`, and `README.md` files. A sketch that defines no class, or only plain structs of data, ships its `.ino` and `README.md` only: no empty `.h` or `.cpp` is added for it.
- Each example folder also holds `<Sketch>.wbench`, its Patchbay bench, with the banner Patchbay 1.0.0 writes; Patchbay names a new bench `.patchbay`, so a new example's bench is renamed or copied from a sibling's (see `extras/workbench/README.md`).
- README files should include usage examples and learning objectives
- Documentation should be moved from `.ino` files to README files for accessibility
- Examples for the UI which use a displayProvider should already provide commented-out headers and variables as shown in the simple screen example

### Screen Object Creation Rules

**CRITICAL: Never create Screen objects as global variables**

- **Rule**: Always create Screen objects dynamically using `new (std::nothrow)` (from `<new>`), and hand the pointer to `M1Shield.setScreen()`
- **Reason**: Global object constructors run before `M1Shield.begin()`, so the screen would be built before there is a display to measure. `M1Shield` also owns the screen it is given and deletes it when another one takes its place.
- **Reason**: On AVR a plain `new` that finds no memory returns a null pointer and then runs the constructor on it. `new (std::nothrow)` returns the null pointer without running the constructor, and `setScreen()` refuses it.

```cpp
// CORRECT - in setup(), or returned from actionTaken(), when the screen is needed
M1Shield.setScreen(new (std::nothrow) SimpleMenu());

// WRONG - Global object creation
SimpleMenu mainMenu;  // Constructor runs before M1Shield.begin()
// ... and in setup():
M1Shield.setScreen(&mainMenu);  // Taken with an error in the log and never deleted; a local screen would be gone once setup() returns
```

### Serial Communication Standards

**CRITICAL: Use consistent serial baud rate across all examples**

- **Rule**: Use `Serial.begin(115200);` for all examples where serial logging is needed unless there is a specific technical need to change this
- **Reason**: Provides consistent user experience and faster communication for debugging
- **Exceptions**: Only change baud rate if:
  - Hardware limitations require a different rate
  - Specific example demonstrates baud rate configuration
  - Compatibility with external devices requires different rate

```cpp
// CORRECT - Standard baud rate
Serial.begin(115200);

// ACCEPTABLE - With documentation for specific need
Serial.begin(9600);  // Using 9600 for compatibility with older terminal software
```

### Parent Constructor and Method Calling Rules

**CRITICAL: Always call parent constructors and virtual methods properly**

- **Rule**: All derived screen classes must explicitly call parent constructors in initialization lists
- **Rule**: When overriding virtual methods (`open()`, `close()`, `loop()`), always call parent implementation first; in `close()` it comes last, after the cleanup of the class itself
- **Reason**: Ensures proper initialization, cleanup, and functionality inheritance
- **Exceptions**: Four overrides of the library call their parent later on purpose, and stay that way, because moving the call would change the order in which frames are drawn: `ButtonScreen::open()` settles its selection, `FileBrowser::open()` sets its loading state and `TextFileViewer::open()` goes back to the first page and the first column before the parent draws the first frame, and `ConsoleScreen::loop()` calls `ContentScreen::loop()` after its own work.

```cpp
// CORRECT - Constructor calls
class MyMenu : public MenuScreen
{
public:
    MyMenu() : MenuScreen() { /* custom init */ }
};

class MyContent : public ContentScreen
{
public:
    MyContent() : ContentScreen() { /* custom init */ }
};

class MyScreen : public Screen
{
public:
    MyScreen() : Screen() { /* custom init */ }

    // "override" goes on the declaration in the class, not on the definition
    bool open() override;
    void close() override;
    void loop() override;
};

// CORRECT - Virtual method overrides
bool MyScreen::open()
{
    if (!Screen::open()) // Call parent first
    {
        return false;
    }
    // Add custom logic here
    return true;
}

void MyScreen::close()
{
    // Custom cleanup here
    Screen::close(); // Call parent last for close()
}

void MyScreen::loop()
{
    // Screen::loop() is pure virtual and has no body: a class that derives
    // from Screen directly has no parent loop() to call. A ContentScreen or
    // MenuScreen subclass calls its parent first (see below).
    // Add custom logic here
}

// WRONG - Missing parent calls
class BadMenu : public MenuScreen
{
public:
    BadMenu() { /* Missing : MenuScreen() */ }
};
```

### ConsoleScreen Constructor Rules

**CRITICAL: Never perform display operations in ConsoleScreen constructors**

- **Rule**: ConsoleScreen constructors should only set configuration (title, colors, text size, etc.) - never call display methods like `print()`, `println()`, `cls()`, etc.
- **Rule**: Use the `_executeOnce()` override method for initial display operations
- **Reason**: Display operations in constructor happen before screen is properly initialized and active

```cpp
// CORRECT - ConsoleScreen constructor
class MyConsole : public ConsoleScreen
{
public:
    MyConsole() : ConsoleScreen()
    {
        setTitleF(F("My Console"));
        setTextColor(0xFFFF);  // Raw RGB565: the console converts it when it draws
        setTextSize(1);
        // NO display operations here
    }

protected:
    void _executeOnce() override
    {
        // Display operations go here - called about 100 ms after the screen opens
        cls();
        println(F("Welcome message"));
    }
};

// WRONG - Display operations in constructor
class BadConsole : public ConsoleScreen
{
public:
    BadConsole() : ConsoleScreen()
    {
        cls();                 // BAD - display operation in constructor
        println(F("Welcome")); // BAD - display operation in constructor
    }
};
```

### Parent Loop Method Calling Rules

**CRITICAL: Always call parent loop() method in derived screen classes**

- **Rule**: When overriding `loop()` method in ContentScreen or MenuScreen derivatives, always call parent `loop()` first
- **Reason**: Parent classes handle essential functionality like notification timeouts, lifecycle management, etc.

```cpp
// CORRECT - ContentScreen derivative
void MyContentScreen::loop()
{
    ContentScreen::loop(); // Handle notification timeouts
    // Add custom loop logic here
}

// CORRECT - MenuScreen derivative
void MyMenuScreen::loop()
{
    MenuScreen::loop(); // Calls ContentScreen::loop() internally
    // Add custom loop logic here
}

// WRONG - Missing parent call
void BadMenuScreen::loop()
{
    // Custom logic only - notifications will never timeout!
}
```

## Documentation Requirements

### Source Code Documentation

- **Header files (.h)**: Every declaration has a one-line comment on its line, saying what it is or does. Private members have one as well.
- **CPP files (.cpp)**: A comment says why the code does what it does where the code cannot say it: an order that matters, a hardware reason, a case that looks wrong and is not. Such a comment may run to several lines. It describes the code as it is, not the change that made it.
- **Comprehensive documentation**: Located in corresponding docs/ folder files
- **No @brief, @param, @return** tags in source code

### API Documentation

- All comprehensive method documentation must be in docs/ folder
- Use docs/ClassName.md format for each class
- Include complete API reference, usage examples, and implementation notes
- Cross-reference related classes and concepts
- One H1, then a "Table of Contents" that lists every H2 in page order, and "See Also" as the last H2; ASCII only. `python3 extras/tools/doc-check.py --toc docs/Page.md` prints the table of contents of a page, and `doc-check.py` checks these rules and every relative link of `docs/`
- The size of an object is quoted "as the compiler counts them", with the number of the Objects table of `extras/sizes/README.md`; `doc-check.py` compares the two and names a page that quotes a size it does not know

### Example Documentation

- README.md files should be primary documentation
- One H1 that ends in "Example" for a sketch, or "Examples" for the index of a folder, then these H2 sections in this order: "What You'll Learn", "What It Does", "Controls" (optional), "Hardware Requirements", "The Code" (optional), "Sample Output" (optional), "See Also". No other H2, and ASCII only
- A `cpp` block is an excerpt of a sketch file in the README's folder or below: its lines stand there one after the other, each with the same indentation added. `extras/tools/readme-check.py` checks these rules, the links, and that every sketch folder holds a README.md and its `<Sketch>.wbench`

## Testing and Validation

### Build and Test

People build and test as [CONTRIBUTING.md](../CONTRIBUTING.md) says: the native tests with `make -C extras/test`, plain, with `SANITIZE=1` and at `-O2` with GCC's overflow and format warnings as errors, as the native-tests job of the workflow runs them; every example that uses the changed code compiled with `arduino-cli compile --fqbn arduino:avr:mega --library . --warnings default --clean`; and the checkers of `extras/tools`.

### Host Tests

New logic that needs no hardware goes into `utils.*`, or into a kernel such as `InputKernel`, and gets a test in `extras/test`. An `int` has 16 bits on the Mega and 32 on the host, so the code uses fixed-width types where the width matters, and the test checks the boundaries the 16-bit arithmetic has. Run the tests plain, with `make -C extras/test SANITIZE=1` and at `-O2`, as [Native Tests](../CONTRIBUTING.md#native-tests) shows.

### Changelog

A change a user can notice gets one bullet in the entry of the coming release at the top of `CHANGELOG.md`, in the form step 3 of [RELEASING.md](../RELEASING.md) gives.

### Compilation Requirements

- For Copilot: don't run compilation yourself. The user will do that. This line is for Copilot alone; people compile as Build and Test above says.
