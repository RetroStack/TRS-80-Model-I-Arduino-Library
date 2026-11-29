# Sizes

The flash and SRAM each example sketch takes, and the size of the larger objects of the library, as a baseline to compare a change with.

## How They Were Measured

On 29 November 2026, at commit `a105259` of `main` (version 2.1.0 in `library.properties`), on the maintainer's machine:

- `arduino-cli` 1.4.1, the one the Arduino IDE brings, with `arduino:avr` 1.8.7 and its avr-gcc 7.3.0
- each sketch compiled as the warning gate compiles it: `arduino-cli compile --fqbn arduino:avr:mega --library . --warnings default --clean`
- the libraries installed on that machine. Three are older than the floors of `depends=` and the versions CI installs: Adafruit GFX Library 1.12.5 (CI 1.12.6), Adafruit SSD1306 2.5.16 (CI 2.5.17) and Adafruit SH110X 2.1.14 (CI 2.1.15). ST7735 and ST7789 1.11.0, BusIO 1.17.4 and SD 1.3.0 are the versions CI installs. Every sketch compiles the GFX library, also one that draws nothing ([Compatibility](../../docs/Compatibility.md#dependencies) says why), so these numbers may differ from CI's by what GFX 1.12.6 changed.

Flash is what `Sketch uses` reports, SRAM what `Global variables use` reports: the static data, without the heap and the stack.

CI keeps its own numbers. The example job compares every sketch with the parent commit on a push and with the base branch on a pull request, and on a pull request from this repository the size-deltas job writes that comparison into a comment. Those comparisons start with the first run after the push; until then this table is the only record.

**ComprehensiveFileBrowser, the largest sketch, lies just under the size at which avr-gcc's link-time optimisation splits the program into one more partition.** Crossing that size costs about 44 bytes of SRAM at once, with nothing in the code to explain it. A jump of about that size in its SRAM line, after a change elsewhere in the library, is that step.

## Sketches

| Sketch                                                     | Flash (bytes) | SRAM (bytes) |
| ---------------------------------------------------------- | ------------: | -----------: |
| examples/Logger/CompositeLogger                            |        45,284 |        1,644 |
| examples/Logger/SDCardLogger                               |        32,202 |        1,529 |
| examples/Logger/SerialLogger                               |        15,910 |        1,043 |
| examples/M1Shield/ComprehensiveM1Shield                    |        30,822 |        1,367 |
| examples/M1Shield/SimpleM1Shield                           |        25,418 |        1,288 |
| examples/M1Shield/SupportReport                            |        32,232 |        1,321 |
| examples/Model1/Cassette/ComprehensiveCassette             |        23,114 |        1,160 |
| examples/Model1/Cassette/SimpleCassette                    |        17,604 |        1,042 |
| examples/Model1/Keyboard/ComprehensiveKeyboard             |        19,974 |        1,130 |
| examples/Model1/Keyboard/SimpleKeyboard                    |        15,878 |        1,010 |
| examples/Model1/Model1/ComprehensiveModel1                 |        23,082 |        1,059 |
| examples/Model1/Model1/SimpleModel1                        |        16,258 |        1,004 |
| examples/Model1/RAM/ComprehensiveRAM                       |        22,066 |        1,071 |
| examples/Model1/RAM/SimpleRAM                              |        18,612 |        1,018 |
| examples/Model1/ROM/ComprehensiveROM                       |        20,448 |        1,035 |
| examples/Model1/ROM/ROMDumper                              |        35,696 |        1,343 |
| examples/Model1/ROM/SimpleROM                              |        16,028 |          992 |
| examples/Model1/Video/ComprehensiveVideo                   |        22,034 |        1,077 |
| examples/Model1/Video/SimpleVideo                          |        17,464 |        1,022 |
| examples/Model1/ViewPort/ComprehensiveViewPort             |        22,486 |        1,101 |
| examples/Model1/ViewPort/SimpleViewPort                    |        18,108 |        1,026 |
| examples/UI/BinaryFileViewer/ComprehensiveBinaryFileViewer |        49,456 |        1,561 |
| examples/UI/BinaryFileViewer/SimpleBinaryFileViewer        |        44,638 |        1,446 |
| examples/UI/ButtonScreen/ComprehensiveButtonScreen         |        46,218 |        1,756 |
| examples/UI/ButtonScreen/SimpleButtonScreen                |        42,068 |        1,586 |
| examples/UI/ConsoleScreen/ComprehensiveConsole             |        47,156 |        1,562 |
| examples/UI/ConsoleScreen/SimpleConsole                    |        41,564 |        1,482 |
| examples/UI/ContentScreen/ComprehensiveContent             |        52,882 |        1,406 |
| examples/UI/ContentScreen/SimpleContent                    |        38,858 |        1,434 |
| examples/UI/FileBrowser/ComprehensiveFileBrowser           |        68,242 |        1,629 |
| examples/UI/FileBrowser/SimpleFileBrowser                  |        67,460 |        1,601 |
| examples/UI/LoggerScreen/ComprehensiveLoggerScreen         |        42,230 |        1,486 |
| examples/UI/LoggerScreen/SimpleLoggerScreen                |        40,252 |        1,478 |
| examples/UI/MenuScreen/ComprehensiveMenu                   |        47,502 |        1,510 |
| examples/UI/MenuScreen/SimpleMenu                          |        38,582 |        1,466 |
| examples/UI/RenderTargets/ComprehensiveRenderTargets       |        40,022 |        1,676 |
| examples/UI/RenderTargets/SimpleRenderTargets              |        40,656 |        1,590 |
| examples/UI/Screen/ComprehensiveScreen                     |        43,186 |        1,449 |
| examples/UI/Screen/SimpleScreen                            |        26,050 |        1,320 |
| examples/UI/TextFileViewer/ComprehensiveTextFileViewer     |        52,652 |        1,561 |
| examples/UI/TextFileViewer/SimpleTextFileViewer            |        48,906 |        1,446 |
| All 41 sketches                                            |     1,409,300 |       54,727 |

## Objects

`Sizes/Sizes.ino` makes the compiler print these sizes: it does not compile, and each of its errors names one size. The comment at its top says how to run it.

| Class                    | Bytes |
| ------------------------ | ----: |
| `Screen`                 |     7 |
| `ContentScreen`          |    45 |
| `MenuScreen`             |    50 |
| `ButtonScreen`           |    47 |
| `ConsoleScreen`          |   100 |
| `LoggerScreen`           |   117 |
| `FileBrowser`            |    91 |
| `TextFileViewer`         |   244 |
| `BinaryFileViewer`       |    72 |
| `M1ShieldClass`          |    64 |
| `RenderManager`          |    19 |
| `DisplayRenderTarget`    |     5 |
| `Display_ST7789_320x240` |     4 |
| `Display_SH1106`         |    24 |
| `Display_SSD1306`        |    25 |

A screen is created with `new` when it opens, so its size counts against the heap, not against the SRAM column above.
