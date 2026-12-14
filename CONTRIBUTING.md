# Contributing

Bug reports, fixes and additions are welcome. Open an issue for a bug or an idea, and a pull request for a change; each has a template that asks for what is needed. A defect that can damage hardware or corrupt memory goes through [SECURITY.md](SECURITY.md) instead.

## Build and Test

The library targets the Arduino Mega 2560 (`arduino:avr:mega`) and no other board.

### Native Tests

```sh
make -C extras/test
```

This builds the parts of the library that touch no hardware with the host compiler and runs them. [extras/test/README.md](extras/test/README.md) says what is covered and how to add a test. Logic that can run on the host gets its test there. A change that is to keep behaviour, such as a refactor, proves it with the draw-call trace of the screens: [The Draw-Call Trace](extras/test/README.md#the-draw-call-trace) says how.

CI also runs them under the sanitizers (`SANITIZE=1`) and once more at `-O2` with GCC's overflow warnings and `-Wformat-security` as errors; the step in `.github/workflows/build.yml` shows the flags. Run that build before a change to buffers or formatting in `src/`. It needs GCC, such as `g++-14` as in CI or `g++-15`: on macOS `g++` is Apple clang, which does not know these warnings, so the build checks nothing there.

### Compiling Sketches

Everything else can only be compiled. Install the `arduino:avr` core and the libraries at the versions CI builds with: one `arduino-cli lib install "<name>@<version>"` for each entry of `LIBRARIES` in `.github/workflows/build.yml`, in its order. Each install also fetches what the library depends on at its newest release and replaces a copy installed before, so the drivers come first and Adafruit GFX Library, Adafruit BusIO and SD last; in another order a driver can leave GFX at a newer release than its pin. `extras/ci/own-warnings.sh`, below, warns about a library that is not at its pin. Then compile a sketch against your working copy from its root:

```sh
arduino-cli compile --fqbn arduino:avr:mega --library . --warnings default --clean -v examples/M1Shield/SimpleM1Shield
```

`--library .` is not optional. If a copy of this library is also installed in the Arduino libraries folder, by the Library Manager or by hand, a compile without `--library` builds that copy and says nothing. Your change is then not compiled at all, or the sketch fails on names the installed copy does not have. With `-v` the output has the line `Using library TRS-80 Model1 at version ... in folder: ...`; the folder has to be your working copy. The Arduino IDE has no such switch and builds the copy in the libraries folder.

Compile every example that uses the code you changed. The display providers (`src/Display_*.h`) are headers only: nothing compiles one but a sketch that includes it, and most examples include `Display_ST7789_320x240.h` alone. For a provider you changed, compile a sketch of a few lines that includes it; `.github/workflows/build.yml` shows the one CI generates.

### Docs and Indexes

```sh
python3 extras/tools/index-check.py
python3 extras/tools/sig-check.py
python3 extras/tools/doc-check.py
python3 extras/tools/doc-check.py --links
python3 extras/tools/readme-check.py
python3 extras/tools/deps-check.py
python3 extras/tools/panels-check.py
```

Run them from the root of your working copy; they need python3 and nothing else. `index-check.py` compares `keywords.txt` and `Code-Structure.md` with the public names of `src/`, `sig-check.py` the signatures quoted in `docs/` (a `cpp` block of declarations, a heading of one code span, a list item that starts with a bold code span of a declaration) with the headers, `doc-check.py` the links and the shape of the docs pages and the object sizes they quote "as the compiler counts them" against the table of `extras/sizes/README.md`, and with `--links` only the links of the other pages (those at the root but `CHANGELOG.md`, those under `.github/` with the issue forms, the READMEs under `extras/` and those of `Shield/` and `Case/`; a relative link in the pull request template or an issue form is reported, as it leads nowhere in a new pull request or issue); a link to a file of this repository on GitHub (`.../blob/main/<path>#<anchor>`, `.../issues/new?template=<form>`) is checked as a link into the working copy, `readme-check.py` the links, sections and code excerpts of the example READMEs and that every sketch folder under `examples/` holds a `README.md` and its `<Sketch>.wbench`, `deps-check.py` the library versions of the workflow, `library.properties`, `platformio.ini` and `docs/Compatibility.md`, and the versions of the core, `arduino-cli` and Arduino Lint of the workflow with the Board and Core table of `docs/Compatibility.md`, and `panels-check.py` that the block listing the display providers is the same in every example sketch and names every provider of `src/`, as the provider job of the workflow and the provider tables of `docs/Compatibility.md` and `docs/DisplayProvider.md` do. Each takes a working tree of the library as an optional first argument, and without one checks the tree it is part of; `doc-check.py` also takes a docs folder in its place. Each prints one line per finding, ends with a line whose last words are `findings:` and their number, and exits 1 when there is one; a call it does not understand prints its usage and exits 2. The top of each script says what it checks. `extras/tools/index-add.py` writes the index lines for a new name from its declaration and comment.

### PlatformIO

`platformio.ini` describes the library by itself and is there for code completion. `pio run` compiles `src/` and then fails to link, because a library has no `setup()` and no `loop()`. It is not a build check.

### CI

`.github/workflows/build.yml` runs Arduino Lint, the native tests, the checkers above, every example and one generated sketch per display provider, on pull requests and on pushes to `main`. `Display_ILI9325` is left out, because the library with its driver is not published.

A compiler warning in a file of this repository fails the run; warnings of the Adafruit drivers and of the Arduino core do not. The check uses `--warnings default`, as the command above does, and adds `-Wreturn-type`, `-Wformat` and `-Wformat-security`, which that level leaves out: a function that ends without returning its value, a format a logger call does not fit, and a format that is not a literal and has no arguments, such as a file name passed as the format. The two format warnings read the format string forms (`info()` and its siblings), whose formats the loggers declare; the library's own lines use `F()` formats, which no compiler reads, so a review compares their conversions with their arguments. The level stays at `default` as long as `src/` warns at `more` (`-Wall`); the comment of `OWN_WARNINGS_LEVEL` in the workflow names the warnings known there. It compiles with `--clean`: a file that is not compiled again repeats no warning, so a second compile without it looks clean whatever the first one said. Both compile jobs run that check as `extras/ci/own-warnings.sh`, which also runs on your machine with the `arduino-cli` on your PATH: `SKETCH_ROOT=examples bash extras/ci/own-warnings.sh`. There it first names each installed library that is not at the version CI pins, as a warning that fails nothing. The example job then runs `extras/ci/must-fail.sh`, which builds five sketches that must not build and fails unless each stops at the error that names its fix: a call of `Model1.dumpMemoryToSD()`, `video.captureToSD()`, `M1Shield.isSDCardInserted()` or `M1Shield.getSDCardStatus()` in a sketch without `SDCard.h`, a sketch for each, ends in an undefined reference to `sketch_needs_include_SDCard_h_for_the_SD_card()`, and `Model1.h` built for the Uno ends at the `#error` of `src/port_config.h` that names the Mega 2560. It runs on your machine as `bash extras/ci/must-fail.sh`. Last, `extras/ci/no-logger-cost.sh` reads the ELF file of every example, which `own-warnings.sh` keeps in the folder `OWN_WARNINGS_ELF_DIR` names, and fails when a sketch that makes no logger object holds a log line of the library, links a member of `ILogger` that formats one or `hasAllocFailureLogStack()`, or calls `canLogAllocFailure()` or `Screen::_logAllocFailure()`; the byte `ILogger::_anyCreated` is the one residue it allows, by name. On your machine: `OWN_WARNINGS_ELF_DIR=/tmp/elf SKETCH_ROOT=examples bash extras/ci/own-warnings.sh`, then `bash extras/ci/no-logger-cost.sh /tmp/elf/*.elf`. The log of the example job also shows, per sketch, what the change does to flash and SRAM; on a pull request from a branch of this repository the size-deltas job writes that into a comment. [extras/sizes/README.md](extras/sizes/README.md) has the sizes measured before CI first ran.

## Conventions

The project standard is [.github/copilot-instructions.md](.github/copilot-instructions.md). It is addressed to Copilot and holds for people as well, except its line on compiling, which is for Copilot alone: the string forms, naming, header guards, the layout of an example, the rules for screens, and what is documented where. Read it before a first change.

Four things from it are easy to forget:

- A public name that is added, renamed or removed is updated in `Code-Structure.md`, in `keywords.txt` and on the page of its class in `docs/`. `keywords.txt` follows the rule below.
- A function that takes text has three forms: `const char *`, `String`, and one ending in `F` for `F()` strings. A constructor, and the few protected helpers the standard names, take the `F()` string through an overload instead, and a set whose forms take a pointer by type has a `decltype(nullptr)` form beside them, so that a call with `nullptr` stays unambiguous; the Implementation Rules of the standard name the two sets that have fewer forms.
- A log line reads `<Class>: <function>(): <what is wrong>[; <what was done or what to do>]`, in an `F()` format, and a screen writes its title in brackets behind the class; the Log Lines section of the standard has the rest.
- Most examples come as a Simple and a Comprehensive sketch; see [examples/README.md](examples/README.md).

**SD and GFX are compiled only where a sketch brings them in.** A `.cpp` in `src/` that needs the SD library or the Adafruit GFX Library starts, before its first include, with `#if __has_include(<SD.h>)` or `#if __has_include(<Adafruit_GFX.h>)` and ends with `#endif`; a file that needs only a part of it gates that part and its includes, and gives a function that a sketch can call a stub in the `#else` that leaves a link error naming the fix, as `Model1.dumpMemoryToSD()` does. Never put `__has_include` into a header: avr-gcc 7.3 skips a later `#include` of a header that an earlier `__has_include` did not find (GCC bug 80753), so a sketch that included the header first would never have the library added to its build. The header of a gated class includes the library itself, so that a sketch that includes it brings the library in. `Screen.h` is the exception and must stay without `Adafruit_GFX.h`: `utils.cpp`, which is not gated and is compiled into every sketch, includes it for `ActionTaken`, so the include would bring GFX, BusIO, Wire and SPI into every sketch, also one that uses only `Model1`. A `Screen` subclass gets GFX through `M1Shield.h`, which every sketch with a screen includes. [Compatibility](docs/Compatibility.md#dependencies) says which sketches compile what.

**A sketch that makes no logger object pays for no log code.** A log line stands behind `ILogger::isSet()` or one of the helpers of [ILogger](docs/ILogger.md), which the compiler folds to `false` in such a sketch; a helper of your own that reads that flag is `__attribute__((always_inline))`, since as a call its body folds and its callers keep their code. A call of an out-of-line helper that tests the flag inside, such as `Screen::_logAllocFailure()`, stands behind `ILogger::isSet()` itself where its format is chosen at run time, as by `?:`: a large sketch, which the compiler splits into parts, otherwise keeps the call and every text it may pass. For the same reason a line about a failed allocation reads `if (ILogger::isSet(logger) && canLogAllocFailure(logger))`. The link drops whole sections only: the `F()` forms of `ILogger` and `_formatFlash()` stay in `ILogger.cpp`, and `canLogAllocFailure()` and `hasAllocFailureLogStack()` in `utils.cpp`, each in a section of its own on the ATmega, and their bodies must not move into a header, where the link loses those sections. Compile SimpleModel1 after a change to logging; it must not grow. `extras/ci/no-logger-cost.sh`, below, checks every example without a logger for the rest.

`keywords.txt` names what the Arduino IDE colors. A line is a name, one tab and the token of its kind; a line with spaces is not recognised.

| Token      | Names                                                                                                                |
| ---------- | -------------------------------------------------------------------------------------------------------------------- |
| `KEYWORD1` | Classes, structs, enums and typedefs, and the three global instances `Model1`, `M1Shield` and `SDCard`               |
| `KEYWORD2` | Functions and methods, a name a `using` declaration brings into a class, such as `print`, and macros with parameters |
| `LITERAL1` | Constants, enumerators and macros without parameters                                                                 |

Constructors, destructors and data members have no line, and a name has one line however many headers declare it. The lines stand under a heading that names their header, such as `# Video (Video.h)`; a name that several headers declare stands under one of them or under `# Names that several headers declare`. `index-check.py` reports a public name without a line, a line whose token is not the one of its kind, a second line for a name and a line that is not a name, one tab and a token.

## Commits

The log shows the style:

```
fix: BinaryFileViewer shows every byte
fix(examples): colours are passed raw
feat: mute and minimum level on every logger
```

A type (`fix`, `feat`, `refactor`, `perf` for smaller or faster code that does the same, `build` for `library.properties`, linkage and compile flags, `docs`, `test`, `ci`, `chore`, `style`, and `release` for the commit that sets a version, see [RELEASING.md](RELEASING.md)), a scope in parentheses where it helps, a colon, and then what is true once the commit is in. No capital to start it unless it is a name, and no full stop. `!` after the type marks a breaking change. The body says what changed and why, wrapped at 72 columns. Older commits also use `strings`, `index` and `logging`; a new commit takes one of the types above.

## Changelog

A change a user can notice, a fix, an addition or a change of behaviour, adds one bullet to the entry at the top of `CHANGELOG.md`, under `### Breaking`, `### Fixed`, `### Added` or `### Changed`; a correction of the pages alone that a user should know of goes under `### Docs`. A bullet under Breaking is a change that can stop a sketch from compiling or make it behave differently; where a sketch has to change, it says how. Between releases that entry is headed `## Unreleased`; the release commit gives it the version, the date and a title ([RELEASING.md](RELEASING.md), step 3). Until then `library.properties` and `src/M1Version.h` keep the number of the last release, so the issue forms ask a report from `main` for its commit. A change to the tests, to CI or to the tooling alone needs no bullet. A Breaking bullet that asks a sketch to change also gets its row or its lines in `docs/Migration.md`, in the same commit: in the section of the coming release, headed `## Unreleased` until the release as the entry is, with the compiler message the change causes where it causes one.

## Hardware

Nothing in CI runs on a Model I, on a shield or on a panel. CI shows that the code compiles and that the logic the native tests reach is right. It cannot show that a bus cycle, a pin or a drawing is.

- Say in the pull request what you tested on: board, shield revision, display provider and panel, Model I revision, with or without the TEST modification. Say as plainly what you could not test.
- A change to bus access, timing or pin use cannot be judged from CI. If you could not run it on a Model I, say so.
- The Arduino shares the bus with a running Z80. Read [docs/TESTMod.md](docs/TESTMod.md) and [docs/PinMapping.md](docs/PinMapping.md) before you connect anything.
- What nobody has measured yet is listed in [extras/bench/README.md](extras/bench/README.md): one entry for each check, with its set-up and the expected reading. If you have a Model I on the bench, run one and fill in its result.
