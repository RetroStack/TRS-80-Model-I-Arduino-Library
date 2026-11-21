# Shield

The design files of the shield that the `M1Shield` class drives: "TRS-80 Model I - Arduino Mega 2560 Shield", revision 1.5, a board that sits on an Arduino Mega 2560 and connects it to the Model I. [docs/M1Shield.md](../docs/M1Shield.md) describes the board from the side of a sketch, and [docs/PinMapping.md](../docs/PinMapping.md) lists which pin carries which signal.

Nothing in this folder is part of the Arduino library. A sketch compiles `src/` and nothing else.

## Sources

The board is designed in KiCad, and these three files are what to edit:

| File                                          | Content                                      | Saved by                    |
| --------------------------------------------- | -------------------------------------------- | --------------------------- |
| `TRS80_Model_I_Arduino_Mega_Shield.kicad_pro` | Project: design rules, net classes           | KiCad (project format 3)    |
| `TRS80_Model_I_Arduino_Mega_Shield.kicad_sch` | Schematic, revision 1.5, dated 2025-08-31    | KiCad 9.0 (format 20250114) |
| `TRS80_Model_I_Arduino_Mega_Shield.kicad_pcb` | Board layout, revision 1.5, dated 2025-07-26 | KiCad 9.0 (format 20241229) |

Open the project file with KiCad 9.0 or later; the schematic and the board open with it.

All three are text. `.gitattributes` keeps git from changing their line endings and from merging them line by line, and a change to one shows as a diff.

## Fabrication Output

`Arduino_M1_Shield_Gerber_Rev_1_5_JLCPCB.zip` is plotted from the board file and is not edited by hand. The headers of the files in it name KiCad Pcbnew 9.0.2, revision 1.5 and 2025-09-01. It holds a folder `JLCPCB` with thirteen files, each named `TRS80_Model_I_Arduino_Mega_Shield-` and then:

- `F_Cu.gtl`, `B_Cu.gbl`: the two copper layers
- `F_Mask.gts`, `B_Mask.gbs`: solder mask
- `F_Silkscreen.gto`, `B_Silkscreen.gbo`: silkscreen
- `F_Paste.gtp`, `B_Paste.gbp`: solder paste
- `Edge_Cuts.gm1`: the outline of the board
- `PTH.drl`, `NPTH.drl`: plated and non-plated holes, in Excellon format
- `PTH-drl_map.gbr`, `NPTH-drl_map.gbr`: the drill maps

The archive is what goes to the board house. To change the board, change the KiCad files and plot a new archive: the archive cannot be turned back into a design.
