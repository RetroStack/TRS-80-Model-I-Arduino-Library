# Sizes

The flash and SRAM each example sketch takes, and the size of the larger objects of the library, as a baseline to compare a change with.

## How They Were Measured

On 29 November 2026, at the release commit of 2.2.0 (version 2.2.0 in `library.properties`), on the maintainer's machine:

- `arduino-cli` 1.4.1, the one the Arduino IDE brings, with `arduino:avr` 1.8.7 and its avr-gcc 7.3.0
- each sketch compiled as the warning gate compiles it: `arduino-cli compile --fqbn arduino:avr:mega --library . --warnings default --clean`
- the libraries installed on that machine. Three are older than the floors of `depends=` and the versions CI installs: Adafruit GFX Library 1.12.5 (CI 1.12.6), Adafruit SSD1306 2.5.16 (CI 2.5.17) and Adafruit SH110X 2.1.14 (CI 2.1.15). ST7735 and ST7789 1.11.0, BusIO 1.17.4 and SD 1.3.0 are the versions CI installs. Every sketch compiles the GFX library, also one that draws nothing ([Compatibility](../../docs/Compatibility.md#dependencies) says why), so these numbers may differ from CI's by what GFX 1.12.6 changed.

Flash is what `Sketch uses` reports, SRAM what `Global variables use` reports: the static data, without the heap and the stack.

CI keeps its own numbers. The example job compares every sketch with the parent commit on a push and with the base branch on a pull request, and on a pull request from this repository the size-deltas job writes that comparison into a comment. Those comparisons start with the first run after the push; until then this table is the only record.

**ComprehensiveFileBrowser, the largest sketch, lies just under the size at which avr-gcc's link-time optimisation splits the program into one more partition.** Crossing that size costs about 44 bytes of SRAM at once, with nothing in the code to explain it. A jump of about that size in its SRAM line, after a change elsewhere in the library, is that step.

## Sketches

| Sketch                                                     | Flash (bytes) | SRAM (bytes) |
| ---------------------------------------------------------- | ------------: | -----------: |
| examples/Logger/CompositeLogger                            |        47,812 |        1,618 |
| examples/Logger/SDCardLogger                               |        32,448 |        1,501 |
| examples/Logger/SerialLogger                               |        15,786 |        1,040 |
| examples/M1Shield/ComprehensiveM1Shield                    |        30,908 |        1,339 |
| examples/M1Shield/SimpleM1Shield                           |        25,528 |        1,260 |
| examples/M1Shield/SupportReport                            |        32,506 |        1,293 |
| examples/Model1/Cassette/ComprehensiveCassette             |        22,818 |        1,157 |
| examples/Model1/Cassette/SimpleCassette                    |        17,388 |        1,039 |
| examples/Model1/Keyboard/ComprehensiveKeyboard             |        19,748 |        1,127 |
| examples/Model1/Keyboard/SimpleKeyboard                    |        15,704 |        1,007 |
| examples/Model1/Model1/ComprehensiveModel1                 |        22,892 |        1,056 |
| examples/Model1/Model1/SimpleModel1                        |        16,058 |        1,001 |
| examples/Model1/RAM/ComprehensiveRAM                       |        21,714 |        1,068 |
| examples/Model1/RAM/SimpleRAM                              |        18,356 |        1,015 |
| examples/Model1/ROM/ComprehensiveROM                       |        20,166 |        1,032 |
| examples/Model1/ROM/ROMDumper                              |        35,688 |        1,316 |
| examples/Model1/ROM/SimpleROM                              |        15,834 |          989 |
| examples/Model1/Video/ComprehensiveVideo                   |        21,888 |        1,075 |
| examples/Model1/Video/SimpleVideo                          |        17,356 |        1,020 |
| examples/Model1/ViewPort/ComprehensiveViewPort             |        22,464 |        1,099 |
| examples/Model1/ViewPort/SimpleViewPort                    |        17,980 |        1,024 |
| examples/UI/BinaryFileViewer/ComprehensiveBinaryFileViewer |        52,502 |        1,535 |
| examples/UI/BinaryFileViewer/SimpleBinaryFileViewer        |        46,284 |        1,420 |
| examples/UI/ButtonScreen/ComprehensiveButtonScreen         |        48,148 |        1,730 |
| examples/UI/ButtonScreen/SimpleButtonScreen                |        44,082 |        1,560 |
| examples/UI/ConsoleScreen/ComprehensiveConsole             |        49,028 |        1,536 |
| examples/UI/ConsoleScreen/SimpleConsole                    |        43,330 |        1,456 |
| examples/UI/ContentScreen/ComprehensiveContent             |        54,410 |        1,380 |
| examples/UI/ContentScreen/SimpleContent                    |        40,266 |        1,408 |
| examples/UI/FileBrowser/ComprehensiveFileBrowser           |        72,424 |        1,603 |
| examples/UI/FileBrowser/SimpleFileBrowser                  |        71,210 |        1,575 |
| examples/UI/LoggerScreen/ComprehensiveLoggerScreen         |        44,656 |        1,460 |
| examples/UI/LoggerScreen/SimpleLoggerScreen                |        42,766 |        1,452 |
| examples/UI/MenuScreen/ComprehensiveMenu                   |        49,792 |        1,484 |
| examples/UI/MenuScreen/SimpleMenu                          |        41,176 |        1,440 |
| examples/UI/RenderTargets/ComprehensiveRenderTargets       |        41,508 |        1,624 |
| examples/UI/RenderTargets/SimpleRenderTargets              |        42,262 |        1,564 |
| examples/UI/Screen/ComprehensiveScreen                     |        43,868 |        1,423 |
| examples/UI/Screen/SimpleScreen                            |        26,686 |        1,294 |
| examples/UI/TextFileViewer/ComprehensiveTextFileViewer     |        55,768 |        1,535 |
| examples/UI/TextFileViewer/SimpleTextFileViewer            |        51,438 |        1,420 |
| All 41 sketches                                            |     1,452,646 |       53,975 |

## Objects

`Sizes/Sizes.ino` makes the compiler print these sizes: it does not compile, and each of its errors names one size. The comment at its top says how to run it.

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
