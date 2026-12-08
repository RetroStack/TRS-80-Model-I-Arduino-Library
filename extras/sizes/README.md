# Sizes

The flash and SRAM each example sketch takes, and the size of the larger objects of the library, as a baseline to compare a change with.

## How They Were Measured

On 6 December 2026, at the release commit of 2.3.0 (version 2.3.0 in `library.properties`), on the maintainer's machine:

- `arduino-cli` 1.4.1, the one the Arduino IDE brings, with `arduino:avr` 1.8.7 and its avr-gcc 7.3.0
- each sketch compiled as the warning gate compiles it: `arduino-cli compile --fqbn arduino:avr:mega --library . --warnings default --clean`
- the libraries installed on that machine. Three are older than the floors of `depends=` and the versions CI installs: Adafruit GFX Library 1.12.5 (CI 1.12.6), Adafruit SSD1306 2.5.16 (CI 2.5.17) and Adafruit SH110X 2.1.14 (CI 2.1.15). ST7735 and ST7789 1.11.0, BusIO 1.17.4 and SD 1.3.0 are the versions CI installs. A sketch compiles the GFX library when it includes `M1Shield.h`, a screen header other than `Screen.h` or a display provider ([Compatibility](../../docs/Compatibility.md#dependencies) says which sketch compiles which library), so the numbers of those sketches may differ from CI's by what GFX 1.12.6 changed. The sketches that use only `Model1` and the classes of the Model I compile none of the Adafruit libraries. The next baseline is measured with every library at the version CI pins, installed as [CONTRIBUTING.md](../../CONTRIBUTING.md#compiling-sketches) shows; a local run of `extras/ci/own-warnings.sh` warns about one that is not.

Flash is what `Sketch uses` reports, SRAM what `Global variables use` reports: the static data, without the heap and the stack.

CI keeps its own numbers. The example job compares every sketch with the parent commit on a push and with the base branch on a pull request, and on a pull request from this repository the size-deltas job writes that comparison into a comment. Those comparisons start with the first run after the push; until then this table is the only record.

**At 2.2.0 ComprehensiveFileBrowser, then the largest sketch, lay just under the size at which avr-gcc's link-time optimisation splits the program into one more partition.** Crossing that size costs about 44 bytes of SRAM at once, with nothing in the code to explain it. At 2.3.0 that sketch is 4.8 KB smaller, and the largest is SimpleFileBrowser, which keeps a logger, at 70,434 bytes. A jump of about 44 bytes in an SRAM line, after a change elsewhere in the library, is still most likely that step.

## Sketches

| Sketch                                                     | Flash (bytes) | SRAM (bytes) |
| ---------------------------------------------------------- | ------------: | -----------: |
| examples/Logger/CompositeLogger                            |        44,028 |        1,018 |
| examples/Logger/SDCardLogger                               |        32,784 |        1,510 |
| examples/Logger/SerialLogger                               |        10,486 |          264 |
| examples/M1Shield/ComprehensiveM1Shield                    |        24,732 |          728 |
| examples/M1Shield/SimpleM1Shield                           |        23,024 |        1,258 |
| examples/M1Shield/SupportReport                            |        32,856 |        1,300 |
| examples/Model1/Cassette/ComprehensiveCassette             |        11,928 |          374 |
| examples/Model1/Cassette/SimpleCassette                    |         6,908 |          256 |
| examples/Model1/Keyboard/ComprehensiveKeyboard             |         9,632 |          344 |
| examples/Model1/Keyboard/SimpleKeyboard                    |         5,656 |          224 |
| examples/Model1/Model1/ComprehensiveModel1                 |        17,728 |          278 |
| examples/Model1/Model1/SimpleModel1                        |         5,876 |          218 |
| examples/Model1/RAM/ComprehensiveRAM                       |        16,434 |          290 |
| examples/Model1/RAM/SimpleRAM                              |         8,066 |          232 |
| examples/Model1/ROM/ComprehensiveROM                       |        14,988 |          254 |
| examples/Model1/ROM/ROMDumper                              |        36,046 |        1,321 |
| examples/Model1/ROM/SimpleROM                              |         5,568 |          206 |
| examples/Model1/Video/ComprehensiveVideo                   |        16,680 |          299 |
| examples/Model1/Video/SimpleVideo                          |         6,798 |          237 |
| examples/Model1/ViewPort/ComprehensiveViewPort             |        17,248 |          321 |
| examples/Model1/ViewPort/SimpleViewPort                    |         7,592 |          241 |
| examples/UI/BinaryFileViewer/ComprehensiveBinaryFileViewer |        47,378 |        1,531 |
| examples/UI/BinaryFileViewer/SimpleBinaryFileViewer        |        45,652 |        1,427 |
| examples/UI/ButtonScreen/ComprehensiveButtonScreen         |        41,430 |        1,117 |
| examples/UI/ButtonScreen/SimpleButtonScreen                |        36,120 |          947 |
| examples/UI/ConsoleScreen/ComprehensiveConsole             |        41,508 |          923 |
| examples/UI/ConsoleScreen/SimpleConsole                    |        35,746 |          843 |
| examples/UI/ContentScreen/ComprehensiveContent             |        46,298 |          767 |
| examples/UI/ContentScreen/SimpleContent                    |        31,930 |          795 |
| examples/UI/FileBrowser/ComprehensiveFileBrowser           |        67,606 |        1,599 |
| examples/UI/FileBrowser/SimpleFileBrowser                  |        70,434 |        1,580 |
| examples/UI/LoggerScreen/ComprehensiveLoggerScreen         |        38,214 |          839 |
| examples/UI/LoggerScreen/SimpleLoggerScreen                |        36,516 |          831 |
| examples/UI/MenuScreen/ComprehensiveMenu                   |        42,122 |          871 |
| examples/UI/MenuScreen/SimpleMenu                          |        33,462 |          827 |
| examples/UI/RenderTargets/ComprehensiveRenderTargets       |        37,942 |        1,020 |
| examples/UI/RenderTargets/SimpleRenderTargets              |        34,370 |          943 |
| examples/UI/Screen/ComprehensiveScreen                     |        40,380 |          821 |
| examples/UI/Screen/SimpleScreen                            |        19,696 |          673 |
| examples/UI/TextFileViewer/ComprehensiveTextFileViewer     |        50,598 |        1,531 |
| examples/UI/TextFileViewer/SimpleTextFileViewer            |        50,674 |        1,427 |
| All 41 sketches                                            |     1,203,134 |       32,485 |

## Objects

`Sizes/Sizes.ino` makes the compiler print these sizes: it does not compile, and each of its errors names one size. The comment at its top says how to run it. 2.3.0 changed none of them. The pages of Screen, ContentScreen, MenuScreen, ButtonScreen, ConsoleScreen, LoggerScreen, FileBrowser, TextFileViewer, BinaryFileViewer, M1Shield, RenderManager, RenderTarget, DisplayRenderTarget and DisplayProvider in `docs/` quote these sizes, "as the compiler counts them": a new measurement updates them with the table.

| Class                    | Bytes |
| ------------------------ | ----: |
| `Screen`                 |     7 |
| `ContentScreen`          |    45 |
| `MenuScreen`             |    53 |
| `ButtonScreen`           |    47 |
| `ConsoleScreen`          |   100 |
| `LoggerScreen`           |   117 |
| `FileBrowser`            |    94 |
| `TextFileViewer`         |   246 |
| `BinaryFileViewer`       |    72 |
| `M1ShieldClass`          |    61 |
| `RenderManager`          |    19 |
| `DisplayRenderTarget`    |     5 |
| `Display_ST7789_320x240` |     4 |
| `Display_SH1106`         |    24 |
| `Display_SSD1306`        |    25 |

A screen is created with `new` when it opens, so its size counts against the heap, not against the SRAM column above.
