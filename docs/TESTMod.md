# TRS-80 Model I Bus Request Design Flaw (and Hardware Fix)

**Note:** The modification is needed where the Model I has to carry on with its program after a sketch has held its bus: without it, taking the bus can crash or reset the Model I. Where the state of the Model I does not have to survive, as when it is reset afterwards, it can do without.

## Table of Contents

- [Background](#background)
- [Root Cause](#root-cause)
- [Observed Behavior](#observed-behavior)
- [Hardware Fix](#hardware-fix)
  - [Result](#result)
  - [The WAIT Signal Has to Be Released First](#the-wait-signal-has-to-be-released-first)
  - [The Model I Has to Be Out of Reset](#the-model-i-has-to-be-out-of-reset)
- [Legacy Use Case: Screen Printers](#legacy-use-case-screen-printers)
- [See Also](#see-also)

## Background

The TRS-80 Model I (all revisions, including the G revision and later TEC/Japanese versions) contains a **hardware design flaw** related to the TEST* signal and how it interacts with the CPU's bus control lines. This flaw can intermittently **corrupt memory or crash the CPU** when external devices attempt to take over the bus.

## Root Cause

When the TEST* signal is asserted:

- It directly drives the **bus request**, /BUSRQ (pin 25 of the Z80), of the CPU.
- This tells the CPU to relinquish control of its data, address, and control buses.
- However, the **bus acknowledge**, /BUSAK (pin 23 of the Z80), is **ignored**. The CPU gives it at the end of its current machine cycle, once it has let go of the bus.

As a result, the system **immediately disconnects buffers** and reconfigures `DBIN`/`DBOUT`, possibly in the middle of a machine cycle. This can corrupt data transfers or cause crashes if the CPU is in the middle of a read/write operation.

## Observed Behavior

- Often, asserting TEST* works without a problem.
- In the other cases, especially while a bus access is under way, the Model I crashes or resets.
- This behavior is intermittent and unpredictable. How often each happens has not been measured, and nothing in this repository records it.

## Hardware Fix

To correct this issue:

1. **Disconnect the TEST* signal from directly gating the bus buffers and DBIN/DBOUT logic.**
2. **Rewire the gating control to use the /BUSAK signal instead.**

   - This ensures that the CPU has fully released the bus before peripherals take over.
   - It also means that the buffers stay switched on for as long as the CPU does not release the bus. See [The WAIT Signal Has to Be Released First](#the-wait-signal-has-to-be-released-first).

In hardware, following steps need to be followed. The photo shows the solder side of a Model I main board at the Z80, with /BUSRQ and /BUSAK labelled BUSREQ and BUSACK. Neither the photo nor this repository names the revision of that board.

![TEST Mod](../Images/TESTMod.png)

1. Cut the TEST* trace (orange circle): Locate the trace that carries TEST* (yellow arrow) from the edge connector (cyan arrow) to the /BUSRQ pin of the CPU, pin 25 (red arrow). Make a precise cut after it reaches the CPU but before it continues on to other circuitry. Use a continuity tester to verify that the CPU still receives TEST*, but that the downstream buffers are now disconnected (at the via the lower magenta arrow points to).
2. Add a jumper wire (magenta arrows): Solder a jumper from the /BUSAK pin of the CPU, pin 23 (red arrow), to the via or trace formerly driven by TEST*. This ensures the gating logic is only activated after the CPU has fully relinquished control of the bus.

### Result

- Prevents mid-instruction bus contention.
- Eliminates data corruption or crashes during TEST* signal use.

### The WAIT Signal Has to Be Released First

With the modification the buffers follow /BUSAK, and the CPU gives /BUSAK only when it has ended a machine cycle. A CPU that the WAIT* signal holds in a wait state does not end its cycle. If TEST* is asserted then, /BUSAK does not come and the buffers of the Model I stay switched on. A device that starts to drive the bus a few microseconds after it asserted TEST*, without looking at /BUSAK, then drives against the Model I, which can damage both.

The library is such a device: `Model1.activateTestSignal()` waits 5 microseconds and drives the address bus and the bus control lines, and no line tells it whether the CPU has granted the bus. So on a modified Model I the WAIT* signal has to be released before TEST* is asserted. `Model1.activateTestSignal()` is refused, with one error in the log, while the Arduino itself holds WAIT* active; see [WAIT Signal Control](Model1.md#wait-signal-control). A WAIT* that another device holds low is not refused, because a Model I that is switched off reads low there as well: with a logger that takes warnings the call logs one warning, once after each `begin()`, and takes the bus.

This follows from the timing diagrams of the Z80 and from the circuit above. It has not been tried on a Model I.

### The Model I Has to Be Out of Reset

A CPU in reset gives no /BUSAK either: its outputs are switched off, and it runs no machine cycle at whose end it could grant the bus. If TEST* is asserted while SYS_RES* holds the CPU in reset, the buffers of a modified Model I stay switched on until the reset has ended and the CPU has granted the bus. Their inputs, the outputs of the CPU that are switched off, float high, while the library drives the address lines low 5 microseconds after TEST*: the buffers and the Arduino then drive against each other. During the reset the CPU holds RD*, WR*, IN* and OUT* high, the level the Arduino drives as well, so the fight is on the address lines.

`Model1.activateTestSignal()` is therefore refused, with one error in the log, while pin 17 reads HIGH, so that the Model I is switched on, and SYS_RES* reads LOW; see [Test Signal Control](Model1.md#test-signal-control). Two cases are not caught:

- **Pin 17 cannot tell.** On revision G edge pin 39 is ground, and with direct wiring pin 17 may not be wired. `isPowered()` is then `false` also on a Model I that is on, and the call takes the bus without reading SYS_RES*.
- **TEST* is already held when the Model I is switched on.** A sketch that took the bus before the Model I was on, as the Model1 examples do after their 10 seconds where pin 17 cannot tell, holds TEST* through the reset at power-on and drives against the buffers until that reset ends. Switch the Model I on before the sketch takes the bus, as the [Power Order](PinMapping.md#power-order) says.

SYS_RES* on edge pin 2 is taken to be the reset of the CPU at power-on. The Model I of Patchbay, the bench simulator, also holds it low while its RESET button is pressed and for 42 ms after, and while its CPU is halted; no page of this repository says what a real Model I does there. Like the section above, this follows from the Z80 manual and the circuit, and has not been tried on a Model I.

## Legacy Use Case: Screen Printers

- Devices like early TRS-80-compatible **screen printers** used the TEST* signal to dump video RAM to paper.
- Under the original flawed design, this occasionally would cause instability.

## See Also

- [Model1](Model1.md) - `activateTestSignal()` and `deactivateTestSignal()`, which drive TEST*
- [Pin Mapping](PinMapping.md) - where TEST* is on the edge connector and on the Arduino
