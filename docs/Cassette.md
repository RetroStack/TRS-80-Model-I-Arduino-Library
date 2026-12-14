# Cassette

The `Cassette` class provides control over the TRS-80 Model I cassette interface, reading bits from the input, allowing you to play audio signals to the cassette port, control the cassette motor relay, and switch video character modes. This class builds on the `Model1` class to issue I/O commands: everything it does is a read or a write of I/O port 0xFF.

## Table of Contents

- [Constructor](#constructor)
- [Configuration Methods](#configuration-methods)
  - [setLogger](#void-setloggerilogger-logger)
  - [getLogger](#ilogger-getlogger-const)
- [Port and Sound Methods](#port-and-sound-methods)
  - [update](#bool-update)
  - [writeRaw](#bool-writerawbool-value1-bool-value2)
  - [readRaw](#bool-readraw)
  - [readRaw (level)](#bool-readrawbool-level)
  - [play](#bool-playuint16_t-frequency-uint32_t-durationms)
  - [playSong](#bool-playsongconst-int-melody-const-float-durations-size_t-numnotes-int-bpm)
  - [playSongPGM](#bool-playsongpgmconst-int-melody-const-float-durations-size_t-numnotes-int-bpm)
  - [activateRemote](#bool-activateremote)
  - [deactivateRemote](#bool-deactivateremote)
  - [isRemoteActive](#bool-isremoteactive-const)
- [Video Methods](#video-methods)
  - [setCharGenA](#bool-setchargena)
  - [setCharGenB](#bool-setchargenb)
  - [isCharGenB](#bool-ischargenb-const)
  - [is64CharacterMode](#bool-is64charactermode)
  - [is64CharacterMode (is64)](#bool-is64charactermodebool-is64)
  - [set32CharacterMode](#bool-set32charactermode)
  - [set64CharacterMode](#bool-set64charactermode)
- [Note Constants](#note-constants)
- [Notes](#notes)
- [Example](#example)
  - [More Examples](#more-examples)
- [See Also](#see-also)

## Constructor

```cpp
Cassette();
```

Creates a Cassette instance. The constructor touches no hardware, so a `Cassette` can be a global object: `Cassette cassette;`, which is the object the samples on this page use. An object takes 4 bytes of SRAM, as the compiler counts them.

Every method that reads or writes the port needs the bus: call `Model1.begin()` and `Model1.activateTestSignal()` first.

## Configuration Methods

### `void setLogger(ILogger &logger)`

Sets the logger used for errors and warnings.

**Parameters:**

- `logger`: Reference to an ILogger implementation

_This is often useful for debugging as it tells what went wrong._

Without a logger of its own, a Cassette logs to the logger of `Model1`, so `Model1.setLogger()` alone is enough to see its errors and warnings.

### `ILogger *getLogger() const`

Returns the logger in use: the one set with `setLogger()`, else the one of `Model1`.

**Returns:** The logger, or `nullptr` when neither has one

## Port and Sound Methods

Every method here and under [Video Methods](#video-methods) that returns `bool`, apart from `readRaw()` and `is64CharacterMode()` without an argument and the two queries `isRemoteActive()` and `isCharGenB()`, returns `false` when it was refused: the bus is not mutable, or an argument is invalid. A bus that is not mutable is logged as one error per call, nothing is written to the port, and a tone or a song returns at once. The error names the method that made the check, as in `Cassette: update(): bus is not mutable; call Model1.activateTestSignal() first`. That is `update()` wherever a method reads the port through it first: for `play()`, for the six methods that switch the remote, the character generator or the video mode, for `is64CharacterMode()` and for a `writeRaw()` before the state was read.

The port has one meaning when it is written and another when it is read:

| Bit | Written                                             | Read                                        |
| --- | --------------------------------------------------- | ------------------------------------------- |
| 0   | Cassette output 1 (`value1` of `writeRaw()`)        |                                             |
| 1   | Cassette output 2 (`value2` of `writeRaw()`)        |                                             |
| 2   | Cassette remote: 1 switches it on                   |                                             |
| 3   | Display mode: 1 selects 32 characters, 0 selects 64 |                                             |
| 6   |                                                     | Display mode: 0 for 32 characters, 1 for 64 |
| 7   | Character generator: 1 selects B, 0 selects A       | Cassette input                              |

A write sets all of the written bits at once, and most of them cannot be read back. The object therefore keeps the byte it last wrote and writes that byte again with one bit changed. That is why two `Cassette` objects in one sketch get in each other's way: each writes its own idea of the bits it did not change.

### `bool update()`

Synchronizes the internal cassette state with the hardware I/O port: it reads the port and takes the display mode from it. The output bits, the remote and the character generator are kept as the object last wrote them, because the port does not give them back. Nothing is written.

_This should be done once for initialization or whenever a change is expected._

The port holds the display mode next to the cassette bits, and every write to it writes the internal state. `writeRaw()` and `readRaw()` therefore call `update()` themselves when the state has never been read, so that their first write does not switch a machine in 32-character mode to 64 characters. `play()`, the remote, the character generator and the display mode methods call it on every call.

The remote and the character generator are not read back, so `update()` cannot keep them. The first write of a new `Cassette` object writes them as the object holds them: the remote off and character generator A, unless the sketch set them through that object before. A sketch that wants the remote on or character generator B calls `activateRemote()` or `setCharGenB()` first.

### `bool writeRaw(bool value1, bool value2)`

Sets the two cassette audio output bits directly, with one write of the port.

Here a list of output values you can get at the cassette output:

- `value1=false`, `value2=false` => ~0.46V
- `value1=false`, `value2=true` => ~0V
- `value1=true`, `value2=false` => ~0.85V
- `value1=true`, `value2=true` => ~0V

_These voltages have not been measured for this library._

### `bool readRaw()`

Reads a raw bit from the cassette input port: bit 7 of the port. After the read it writes the kept state back to the port, which by the comment in the source resets the flip-flop that holds the input, so that the next pulse can set it again.

**Returns:** `true` if the input bit is set, `false` if it is clear or, after one error in the log, when the bus is not mutable.

_This method allows direct reading of the cassette input signal for custom tape decoding routines. A call is two or three I/O cycles; how fast a signal it can follow has not been measured._

### `bool readRaw(bool &level)`

Reads the input bit as `readRaw()` does and puts it into `level`: `true` if it is set, `false` if it is clear. The flip-flop is reset in the same way.

**Returns:** `true` when the port was read; `false`, after one error in the log, when the bus is not mutable. `level` is then left as it was. Use this form where a refusal must not be taken for a clear input bit.

```cpp
bool level;
if (!cassette.readRaw(level)) {
    // Refused: the bus is not mutable
}
```

### `bool play(uint16_t frequency, uint32_t durationMs)`

Plays a tone at the specified frequency and duration: a square wave on output 2, with output 1 held at 1. The call returns when the tone is over.

A tone lasts a whole number of periods, and at least one: a duration shorter than one period plays one. A duration past 4294967 ms, 71 minutes, plays as 4294967 ms. From 31 Hz, the lowest note constant, half a period is timed with `delayMicroseconds()`. A lower frequency, down to 1 Hz, is longer than that function waits exactly and is timed against `micros()`. 0 Hz is refused, with an error in the log. A frequency above 10000 Hz is played, after a warning. A duration of 0 plays nothing, is a warning and returns `true`.

Half a period is 500000 / `frequency` microseconds, rounded down, plus the time of the port write that ends it, so a tone is a little lower than asked. By how much has not been measured. A refresh interrupt stretches the half periods it falls into: for a clean tone call `Model1.begin()` without a refresh timer, and expect that the Model I's dynamic RAM does not keep its contents while the bus is held. See [DRAM Refresh While the TEST Signal Is Active](Model1.md#dram-refresh-while-the-test-signal-is-active).

### `bool playSong(const int* melody, const float* durations, size_t numNotes, int bpm)`

Plays a melody sequence given note frequencies and note durations. The call returns when the last note is over.

**Parameters:**

- `melody`: Array of note frequencies in Hz (use the [note constants](#note-constants)); `REST` (0) is a pause
- `durations`: Array of note durations as fractions of a whole note (0.25 = quarter note, 0.5 = half note, etc.)
- `numNotes`: Number of notes in the melody; both arrays have to hold that many
- `bpm`: Beats per minute for tempo control, a beat being a quarter note

A whole note lasts 240000 / `bpm` milliseconds: at 120 beats per minute a quarter note takes 500 ms. Each note sounds for nine tenths of its time and is silent for the last tenth.

`playSong()` and `playSongPGM()` refuse a tempo of 0 or less, and a null array, with an error in the log and return `false`. The error names the array that is null, as `Cassette: playSongPGM(): durations is null`, and the melody when both are. A note whose duration is 0 or less is left out. A song of 0 notes is a warning and returns `true`, even while the bus is not mutable. What `play()` logs for a tone, a note of a song logs under the name of the song function, as `Cassette: playSong(): duration is 0 ms; nothing played` for a note too short to sound.

### `bool playSongPGM(const int* melody, const float* durations, size_t numNotes, int bpm)`

Plays a melody sequence stored in program memory (PROGMEM) to save RAM.

**Parameters:**

- `melody`: Array of note frequencies stored in PROGMEM (use NOTE\_\* constants)
- `durations`: Array of note durations stored in PROGMEM as fractions
- `numNotes`: Number of notes in the melody
- `bpm`: Beats per minute for tempo control

_Use this method when storing large melodies to conserve RAM by keeping the data in program memory: a note takes 6 bytes, 2 for its frequency and 4 for its duration. The arrays have to be global or `static` to be placed in flash._

### `bool activateRemote()`

Activates the cassette motor relay to start tape movement: it reads the port, sets the remote bit and writes the port.

### `bool deactivateRemote()`

Deactivates the cassette motor relay.

### `bool isRemoteActive() const`

Returns `true` if the motor relay was last switched on with `activateRemote()`. The answer comes from the state this object keeps; the port cannot be read back for this bit and no bus access takes place. It is `false` for a new object and after a refused `activateRemote()`.

## Video Methods

The cassette port also carries the display mode and the selection of the character generator, so the methods for them are in this class.

### `bool setCharGenA()`

Selects Character Generator A. Requires hardware jumpers configured accordingly.

_This only works on the Japanese (TEC) versions of the Model I._

### `bool setCharGenB()`

Selects Character Generator B. Requires hardware jumpers configured accordingly.

_This only works on the Japanese (TEC) versions of the Model I._

### `bool isCharGenB() const`

Returns `true` if Character Generator B was last selected with `setCharGenB()`, `false` for A. Like `isRemoteActive()` it answers from the state this object keeps, without a bus access, and says nothing about the jumpers of the machine. It is `false` for a new object.

### `bool is64CharacterMode()`

Reads the port and returns `true` if the video is in 64-character mode. When the bus is not mutable, one error is logged and the answer is the mode that was last read; for an object that never read the port that is `true`.

### `bool is64CharacterMode(bool &is64)`

Reads the port as `is64CharacterMode()` does and puts the mode into `is64`: `true` for 64 characters, `false` for 32.

**Returns:** `true` when the port was read; `false`, after one error in the log, when the bus is not mutable. `is64` is then left as it was, where the form without an argument answers with the mode last read.

### `bool set32CharacterMode()`

Switches video mode to 32 characters per line.

The Model I then shows every other cell of video memory at double width. To print text for that mode with the [`Video`](Video.md#void-set32characterlayoutbool-enabled) class, switch its layout as well with `video.set32CharacterLayout(true)`, and back with `video.set32CharacterLayout(false)` after `set64CharacterMode()`. The layout of a `Video` never writes this port; the mode is switched here only.

### `bool set64CharacterMode()`

Switches video mode to 64 characters per line.

## Note Constants

A set of note frequency constants is also available for use with `play` and `playSong`, for example `NOTE_C4`, `NOTE_A4`, `NOTE_G5`, etc. These constants cover notes from B0 (31 Hz) up to DS8 (4978 Hz). In a name, `S` stands for sharp: `NOTE_CS4` is C sharp 4.

These constants are defined as macros in `Cassette.h`, mapping note names to their frequencies in Hertz. You can use them like this:

```cpp
cassette.play(NOTE_A4, 500);
```

`REST` is 0 and stands for a pause in a melody: `playSong()` and `playSongPGM()` stay silent for the duration of that note. It is not a frequency for `play()`, which refuses 0 Hz.

```cpp
int melody[] = {NOTE_C4, NOTE_E4, REST, NOTE_G4};
float durations[] = {0.25, 0.25, 0.25, 0.5};
cassette.playSong(melody, durations, 4, 120); // Two quarter notes, a quarter rest, a half note
```

The full list:

| Note     | Frequency (Hz) |
| -------- | -------------- |
| NOTE_B0  | 31             |
| NOTE_C1  | 33             |
| NOTE_CS1 | 35             |
| NOTE_D1  | 37             |
| NOTE_DS1 | 39             |
| NOTE_E1  | 41             |
| NOTE_F1  | 44             |
| NOTE_FS1 | 46             |
| NOTE_G1  | 49             |
| NOTE_GS1 | 52             |
| NOTE_A1  | 55             |
| NOTE_AS1 | 58             |
| NOTE_B1  | 62             |
| NOTE_C2  | 65             |
| NOTE_CS2 | 69             |
| NOTE_D2  | 73             |
| NOTE_DS2 | 78             |
| NOTE_E2  | 82             |
| NOTE_F2  | 87             |
| NOTE_FS2 | 93             |
| NOTE_G2  | 98             |
| NOTE_GS2 | 104            |
| NOTE_A2  | 110            |
| NOTE_AS2 | 117            |
| NOTE_B2  | 123            |
| NOTE_C3  | 131            |
| NOTE_CS3 | 139            |
| NOTE_D3  | 147            |
| NOTE_DS3 | 156            |
| NOTE_E3  | 165            |
| NOTE_F3  | 175            |
| NOTE_FS3 | 185            |
| NOTE_G3  | 196            |
| NOTE_GS3 | 208            |
| NOTE_A3  | 220            |
| NOTE_AS3 | 233            |
| NOTE_B3  | 247            |
| NOTE_C4  | 262            |
| NOTE_CS4 | 277            |
| NOTE_D4  | 294            |
| NOTE_DS4 | 311            |
| NOTE_E4  | 330            |
| NOTE_F4  | 349            |
| NOTE_FS4 | 370            |
| NOTE_G4  | 392            |
| NOTE_GS4 | 415            |
| NOTE_A4  | 440            |
| NOTE_AS4 | 466            |
| NOTE_B4  | 494            |
| NOTE_C5  | 523            |
| NOTE_CS5 | 554            |
| NOTE_D5  | 587            |
| NOTE_DS5 | 622            |
| NOTE_E5  | 659            |
| NOTE_F5  | 698            |
| NOTE_FS5 | 740            |
| NOTE_G5  | 784            |
| NOTE_GS5 | 831            |
| NOTE_A5  | 880            |
| NOTE_AS5 | 932            |
| NOTE_B5  | 988            |
| NOTE_C6  | 1047           |
| NOTE_CS6 | 1109           |
| NOTE_D6  | 1175           |
| NOTE_DS6 | 1245           |
| NOTE_E6  | 1319           |
| NOTE_F6  | 1397           |
| NOTE_FS6 | 1480           |
| NOTE_G6  | 1568           |
| NOTE_GS6 | 1661           |
| NOTE_A6  | 1760           |
| NOTE_AS6 | 1865           |
| NOTE_B6  | 1976           |
| NOTE_C7  | 2093           |
| NOTE_CS7 | 2217           |
| NOTE_D7  | 2349           |
| NOTE_DS7 | 2489           |
| NOTE_E7  | 2637           |
| NOTE_F7  | 2794           |
| NOTE_FS7 | 2960           |
| NOTE_G7  | 3136           |
| NOTE_GS7 | 3322           |
| NOTE_A7  | 3520           |
| NOTE_AS7 | 3729           |
| NOTE_B7  | 3951           |
| NOTE_C8  | 4186           |
| NOTE_CS8 | 4435           |
| NOTE_D8  | 4699           |
| NOTE_DS8 | 4978           |

## Notes

- You must call `Model1.activateTestSignal()` before using cassette operations.
- Some methods require correct hardware configuration (jumpers) to take effect.
- `play()`, `playSong()` and `playSongPGM()` need the bus for as long as they sound, and a refresh interrupt stretches their tones. See `play()` for what that means for the Model I's RAM.
- Use one `Cassette` object in a sketch, so that there is one copy of the bits that cannot be read back.
- The [M1Shield](M1Shield.md#cassette-interface) has methods with "cassette" in their names as well: `readCassetteOut()`, `writeCassetteIn()` and the CR1 and CR2 methods. They use pins of the shield's cassette connector and are independent of this class, which reaches the cassette port of the Model I over the bus.

## Example

```cpp
#include <Model1.h>
#include <Cassette.h>

Cassette cassette;

void setup()
{
    Serial.begin(115200);

    // Runs at reset: switch the Arduino on, then the Model I, and press reset once the Model I runs (PinMapping.md#power-order)
    // No refresh timer: its interrupt would stretch the tone. The Model I's RAM
    // is not refreshed while the bus is held, so reset the Model I afterwards.
    Model1.begin();

    if (!Model1.activateTestSignal())
    {
        Serial.println(F("The bus was not taken; attach a logger to see why"));
        return;
    }

    // Play a 1 kHz tone for 2 seconds
    if (!cassette.play(1000, 2000))
    {
        Serial.println(F("The tone was refused"));
    }

    // Switch to 32-character mode
    cassette.set32CharacterMode();

    Model1.deactivateTestSignal();
}

void loop()
{
}
```

### More Examples

Here are more specific examples:

```cpp
// Play middle C for 1 second
cassette.play(NOTE_C4, 1000);

// Play a short beep at 880 Hz (A5) for 200 ms
cassette.play(NOTE_A5, 200);

// Play a melody
int melody[] = { NOTE_E4, NOTE_D4, NOTE_C4 };
float durations[] = { 0.25, 0.25, 0.5 };
cassette.playSong(melody, durations, 3, 120);

// Read cassette input
bool inputSignal = cassette.readRaw();
if (inputSignal) {
  Serial.println(F("Cassette input is HIGH"));
}

// Play a melody from PROGMEM to save RAM
static const int pgmMelody[] PROGMEM = { NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5 };
static const float pgmDurations[] PROGMEM = { 0.25, 0.25, 0.25, 0.5 };
cassette.playSongPGM(pgmMelody, pgmDurations, 4, 100);
```

## See Also

- [Model1](Model1.md) - takes the bus and runs the I/O cycles of port 0xFF; what holding the bus means for the Model I's RAM
- [Video](Video.md) - lays text out for the 32-character mode that this class switches
- [M1Shield](M1Shield.md#cassette-interface) - the cassette connector of the shield, which is something else
- [ILogger](ILogger.md) - the loggers that `setLogger()` takes
- [Cassette examples](../examples/Model1/Cassette) - sketches for tones, songs and the display modes
- [Troubleshooting](Troubleshooting.md) - what to check when the Model I does not answer, and what each log line means
