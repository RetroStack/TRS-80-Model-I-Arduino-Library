# Sizes

The flash and SRAM each example sketch takes, and the size of the larger objects of the library, as a baseline to compare a change with.

## How They Were Measured

On 13 December 2026, at the release commit of 2.5.0 (version 2.5.0 in `library.properties`), on the maintainer's machine:

- `arduino-cli` 1.6.0, the one the Arduino IDE brings, with `arduino:avr` 1.8.8 and its avr-gcc 7.3.0. CI pins `arduino-cli` 1.4.1 and `arduino:avr` 1.8.7, with which the table of 2.4.1 was measured; the release commit of 2.4.1, compiled here with 1.6.0 and 1.8.8, takes the flash and SRAM of that table in every sketch
- each sketch compiled as the warning gate compiles it: `arduino-cli compile --fqbn arduino:avr:mega --library . --warnings default --clean`
- every library at the version CI pins, installed as [CONTRIBUTING.md](../../CONTRIBUTING.md#compiling-sketches) shows: Adafruit GFX Library 1.12.6, Adafruit BusIO 1.17.4, SD 1.3.0, Adafruit ST7735 and ST7789 Library 1.11.0, Adafruit ILI9341 1.6.3, Adafruit HX8357 Library 1.1.20, Adafruit SSD1306 2.5.17 and Adafruit SH110X 2.1.15. They were installed into a sketchbook folder of their own, which `directories.user` of a configuration file given with `--config-file` names, as the libraries folder of that machine holds newer releases: with those, Adafruit GFX Library 2.0.1 among them, each sketch of 2.4.1 that has a display takes 1,374 to 1,536 bytes more flash and 18 to 32 more SRAM. A sketch compiles the GFX library when it includes `M1Shield.h`, a screen header other than `Screen.h` or a display provider ([Compatibility](../../docs/Compatibility.md#dependencies) says which sketch compiles which library); the sketches that use only `Model1` and the classes of the Model I compile none of the Adafruit libraries.

Flash is what `Sketch uses` reports, SRAM what `Global variables use` reports: the static data, without the heap and the stack.

CI keeps its own numbers. The example job compares every sketch with the parent commit on a push and with the base branch on a pull request, and on a pull request from this repository the size-deltas job writes that comparison into a comment. Those comparisons start with the first run after the push; until then this table is the only record.

**At 2.2.0 ComprehensiveFileBrowser, then the largest sketch, lay just under the size at which avr-gcc's link-time optimisation splits the program into one more partition.** Crossing that size costs about 44 bytes of SRAM at once, with nothing in the code to explain it. At 2.3.0 that sketch became 4.8 KB smaller; at 2.5.0 the largest is SimpleFileBrowser, which keeps a logger, at 73,894 bytes. A jump of about 44 bytes in an SRAM line, after a change elsewhere in the library, is still most likely that step.

## Sketches

| Sketch                                                     | Flash (bytes) | SRAM (bytes) |
| ---------------------------------------------------------- | ------------: | -----------: |
| examples/Logger/CompositeLogger                            |        45,786 |          993 |
| examples/Logger/SDCardLogger                               |        32,920 |        1,503 |
| examples/Logger/SerialLogger                               |        11,228 |          265 |
| examples/M1Shield/ComprehensiveM1Shield                    |        25,020 |          729 |
| examples/M1Shield/SimpleM1Shield                           |        22,826 |        1,257 |
| examples/M1Shield/SupportReport                            |        34,930 |        1,301 |
| examples/Model1/Cassette/ComprehensiveCassette             |        12,326 |          373 |
| examples/Model1/Cassette/SimpleCassette                    |         6,884 |          255 |
| examples/Model1/Keyboard/ComprehensiveKeyboard             |        10,032 |          343 |
| examples/Model1/Keyboard/SimpleKeyboard                    |         5,716 |          223 |
| examples/Model1/Model1/ComprehensiveModel1                 |        20,724 |          279 |
| examples/Model1/Model1/SimpleModel1                        |         5,934 |          217 |
| examples/Model1/RAM/ComprehensiveRAM                       |        18,136 |          291 |
| examples/Model1/RAM/SimpleRAM                              |         8,184 |          231 |
| examples/Model1/ROM/ComprehensiveROM                       |        17,234 |          263 |
| examples/Model1/ROM/ROMDumper                              |        37,718 |        1,320 |
| examples/Model1/ROM/SimpleROM                              |         5,848 |          205 |
| examples/Model1/Video/ComprehensiveVideo                   |        19,086 |          286 |
| examples/Model1/Video/SimpleVideo                          |         6,836 |          236 |
| examples/Model1/ViewPort/ComprehensiveViewPort             |        18,228 |          322 |
| examples/Model1/ViewPort/SimpleViewPort                    |         7,630 |          240 |
| examples/UI/BinaryFileViewer/ComprehensiveBinaryFileViewer |        47,190 |        1,504 |
| examples/UI/BinaryFileViewer/SimpleBinaryFileViewer        |        48,062 |        1,408 |
| examples/UI/ButtonScreen/ComprehensiveButtonScreen         |        41,334 |        1,090 |
| examples/UI/ButtonScreen/SimpleButtonScreen                |        36,268 |          920 |
| examples/UI/ConsoleScreen/ComprehensiveConsole             |        41,314 |          896 |
| examples/UI/ConsoleScreen/SimpleConsole                    |        35,850 |          816 |
| examples/UI/ContentScreen/ComprehensiveContent             |        45,924 |          740 |
| examples/UI/ContentScreen/SimpleContent                    |        31,544 |          768 |
| examples/UI/FileBrowser/ComprehensiveFileBrowser           |        67,588 |        1,626 |
| examples/UI/FileBrowser/SimpleFileBrowser                  |        73,894 |        1,559 |
| examples/UI/LoggerScreen/ComprehensiveLoggerScreen         |        38,904 |          814 |
| examples/UI/LoggerScreen/SimpleLoggerScreen                |        37,168 |          806 |
| examples/UI/MenuScreen/ComprehensiveMenu                   |        41,846 |          844 |
| examples/UI/MenuScreen/SimpleMenu                          |        33,096 |          800 |
| examples/UI/RenderTargets/ComprehensiveRenderTargets       |        39,364 |        1,001 |
| examples/UI/RenderTargets/SimpleRenderTargets              |        35,100 |          924 |
| examples/UI/Screen/ComprehensiveScreen                     |        41,560 |          802 |
| examples/UI/Screen/SimpleScreen                            |        19,476 |          654 |
| examples/UI/TextFileViewer/ComprehensiveTextFileViewer     |        50,802 |        1,504 |
| examples/UI/TextFileViewer/SimpleTextFileViewer            |        52,786 |        1,408 |
| All 41 sketches                                            |     1,232,296 |       32,016 |

## Objects

`Sizes/Sizes.ino` makes the compiler print these sizes: it does not compile, and each of its errors names one size. The comment at its top says how to run it. 2.4.0 added a byte to `ContentScreen`, for the stick's step through a list, and so to every screen built on it; `MenuScreen`, `LoggerScreen` and `BinaryFileViewer` gained one more each; 2.4.1 leaves every size as it was. The release commit of 2.5.0 measured every size of the table again, with the libraries above. 2.5.0 adds two bytes to `ConsoleScreen`, and so to `LoggerScreen`: one for a Menu that ends a page wait, one for a page turn pushed with the text after it. 2.5.0 also has the probe measure the loggers, the bus classes and `TextPageIndex`, the page index of a text viewer, whose sizes the pages had given without one; each was as the page said. The pages of Screen, ContentScreen, MenuScreen, ButtonScreen, ConsoleScreen, LoggerScreen, FileBrowser, TextFileViewer, BinaryFileViewer, M1Shield, RenderManager, RenderTarget, DisplayRenderTarget, DisplayProvider, ILogger, SerialLogger, SDCardLogger, CompositeLogger, Video, Keyboard, KeyboardChangeIterator, ROM and Cassette in `docs/` quote these sizes, "as the compiler counts them", and `extras/tools/doc-check.py` checks each of those lines against this table: a new measurement updates the table, and the check then names every page that still quotes the old size.

| Class                    | Bytes |
| ------------------------ | ----: |
| `Screen`                 |     7 |
| `ContentScreen`          |    46 |
| `MenuScreen`             |    55 |
| `ButtonScreen`           |    48 |
| `ConsoleScreen`          |   103 |
| `LoggerScreen`           |   121 |
| `FileBrowser`            |    96 |
| `TextFileViewer`         |   247 |
| `BinaryFileViewer`       |    74 |
| `M1ShieldClass`          |    61 |
| `RenderManager`          |    19 |
| `DisplayRenderTarget`    |     5 |
| `Display_ST7789_320x240` |     4 |
| `Display_SH1106`         |    24 |
| `Display_SSD1306`        |    25 |
| `ILogger`                |     5 |
| `SerialLogger`           |     7 |
| `SDCardLogger`           |   106 |
| `CompositeLogger`        |    23 |
| `Video`                  |    17 |
| `Keyboard`               |    10 |
| `KeyboardChangeIterator` |    19 |
| `ROM`                    |     2 |
| `Cassette`               |     4 |
| `TextPageIndex`          |   145 |

A screen is created with `new` when it opens, so its size counts against the heap, not against the SRAM column above.
