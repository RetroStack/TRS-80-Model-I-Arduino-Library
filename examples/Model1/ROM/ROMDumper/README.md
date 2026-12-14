# ROMDumper Example

Writes the system ROMs of the Model I to the SD card in the M1Shield: `ROMS.BIN` with all four and `ROMA.BIN` to `ROMD.BIN` with one each, and the video memory to `VIDEO.BIN`. Each outcome is printed on Serial. The sketch waits up to 10 seconds for the Model I to be switched on, and refuses to take the bus if it still appears to be off then.

## What You'll Learn

- How to write all ROMs to one file with `dumpAllROMsToSDF()` and one ROM to a file with `dumpROMToSD()`
- How to write any range of memory to a file with `Model1.dumpMemoryToSDF()`, here the video memory
- Why a sketch that writes to the card includes `SDCard.h`, also when it calls no `SDCard` method itself
- How to wait for `Model1.isPowered()` before the bus is taken, and refuse when it still reads false
- How to hold the TEST signal for a dump with the Model I's RAM refreshed by timer 2
- How to keep the log of the dumps to their outcome with `setMinimumLevel()`

## What It Does

The sketch includes `SDCard.h`. It calls no `SDCard` method itself, but the include brings the SD library into the build, and the library compiles its SD code only into a sketch that has it: without the line the sketch does not link, and the error names `sketch_needs_include_SDCard_h_for_the_SD_card()` ([SDCard](../../../../docs/SDCard.md#the-sd-library-in-a-build)).

`setup()` sets the `SerialLogger` to the info level and gives it to `M1Shield` and `Model1`, then starts the shield with the selected display provider. An SPI panel shares SCK and MOSI with the SD card; once started it holds its chip select high, so it takes no part in the card's traffic. The dump does not need the display, and a display that fails to start is reported and passed over.

It then waits for the Model I as the other Model1 examples do, since under the [Power Order](../../../../docs/PinMapping.md#power-order) the Arduino is switched on first: while `Model1.isPowered()` reads false, it waits up to 10 seconds for it to read true, and 2 seconds more once it does, while the Model I starts up. Where the other examples take the bus after the 10 seconds all the same, this sketch prints why and stops without taking it: a Model I that is off holds no ROM, and its dump would replace the files on the card with the bytes of an empty bus.

```cpp
    if (CHECK_POWER && !Model1.isPowered())
    {
        Serial.println(F("Pin 17 reads LOW: waiting up to 10 s for the Model I to be switched on"));
        for (uint8_t i = 0; i < 100 && !Model1.isPowered(); i++)
        {
            delay(100);
        }
        if (Model1.isPowered())
        {
            delay(2000);
        }
        else
        {
            Serial.println(F("Pin 17 still reads LOW: the Model I appears to be off, unless pin 17 is not wired to edge pin 39 or this Model I has no +5V there. Nothing is dumped; switch the Model I on and press reset."));
            return;
        }
    }
```

Otherwise it calls `Model1.begin(2)`, takes the bus with `Model1.activateTestSignal()` and writes six files:

| File        | What it holds                  | Bytes |
| ----------- | ------------------------------ | ----- |
| `ROMS.BIN`  | 0x0000 to 0x33FF, ROM A to D   | 13312 |
| `ROMA.BIN`  | ROM A, 0x0000 to 0x0FFF        | 4096  |
| `ROMB.BIN`  | ROM B, 0x1000 to 0x1FFF        | 4096  |
| `ROMC.BIN`  | ROM C, 0x2000 to 0x2FFF        | 4096  |
| `ROMD.BIN`  | ROM D, 0x3000 to 0x33FF        | 1024  |
| `VIDEO.BIN` | Video memory, 0x3C00 to 0x3FFF | 1024  |

The ROM files go through the `ROM` class. `VIDEO.BIN` comes from `Model1.dumpMemoryToSDF()`, which the ROM dumps use underneath and which takes any range of memory: one byte for each character cell, 64 to a row and 16 rows, the codes as video memory holds them.

For each ROM file the library logs two lines, one from `Model1` with the bytes, the start address and the file, or the reason the file was not written, and then one from `ROM` that names the ROM; `VIDEO.BIN` gets the line from `Model1`. The sketch then prints the name, the size and `written` or `not written`. Then it releases the bus and prints `Done. Press reset to dump again.`; `loop()` does nothing.

- **A file that exists is replaced**, so a file always holds one dump. A dump that fails part way has already removed the old file, and what it wrote up to then stays on the card.
- **A Model I without a ROM D** still gets `ROMD.BIN` and the last 1024 bytes of `ROMS.BIN`: the empty slot reads the same byte, 0xFF or 0x00, at every address.
- **Without a card** every dump fails after about four seconds: the card is mounted again for each dump, and then asked for the reason. The first log line of each dump says `cannot mount the SD card (no card)`.
- **On a Model I that has no +5V on edge pin 39**, `isPowered()` reads false while the machine runs. Set `CHECK_POWER` at the top of the sketch to `false` there: the sketch then neither waits nor refuses. [Power Detection](../../../../docs/Model1.md#power-detection) says which board revisions supply it.

## Hardware Requirements

- Arduino Mega 2560. The library supports no other board.
- M1Shield with an SD card formatted as FAT16 or FAT32 in its slot ([SD Cards](../../../../docs/Compatibility.md#sd-cards)). A display is not needed; if one is fitted, select its provider at the top of the sketch (uncomment exactly one and comment out the rest), so that an SPI panel stays off the card's bus.
- A TRS-80 Model I that is switched on, connected through the M1Shield. Connect it only while both machines are off, and switch them on in the [Power Order](../../../../docs/PinMapping.md#power-order).
- Serial Monitor at 115200 baud.

The TEST signal holds the Model I's CPU off the bus for the six dumps. The sketch calls `Model1.begin(2)` and defines `ISR(TIMER2_COMPA_vect)`, so the Model I's dynamic RAM is refreshed in that time.

## The Code

Each ROM goes to a file with an 8.3 name, as the SD library needs; the outcome is printed after the dump, so that the log lines of the library stand on lines of their own:

```cpp
    char filename[] = "ROMA.BIN";
    for (uint8_t slot = 0; slot < 4; slot++) // ROM A to D
    {
        filename[3] = (char)('A' + slot);
        const bool written = rom.dumpROMToSD(slot, filename);
        Serial.print(filename);
        Serial.print(F(", "));
        Serial.print(rom.getROMLength(slot));
        Serial.print(F(" bytes: "));
        printOutcome(written);
    }
```

## See Also

- [SimpleROM](../SimpleROM/README.md): the name of the ROM set and the checksum of each ROM, to compare with the files
- [ComprehensiveROM](../ComprehensiveROM/README.md): address ranges and a print of ROM A
- [ROM](../../../../docs/ROM.md#dumping-roms-to-sd-card): the dump methods
- [Model1](../../../../docs/Model1.md#dumping-memory-to-sd-card): how a dump mounts the card and replaces the file
- [ROM examples](../README.md)
