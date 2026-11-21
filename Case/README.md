# Case

The enclosure for the shield in [Shield/](../Shield/), as models for a 3D printer.

Nothing in this folder is part of the Arduino library. A sketch compiles `src/` and nothing else.

## Files

Twelve parts, one per file:

- `Bottom_Case.stl`: the bottom
- `Top_Case.stl`, `Top_Case_USB_C.stl`, `Top_Case_Split.stl`, `Top_Case_Split_USB_C.stl`: four variants of the top. The file names are all this repository says about how they differ.
- `Button_Arrow.stl`, `Button_Menu.stl`, `Button_Select.stl`, `Button_Reset.stl`: the buttons
- `Joystick_Pin.stl`: the pin for the joystick
- `Activity_Badge.stl`, `Status_Badge.stl`: two badges

## Fabrication Output, Without Its Source

All twelve are fabrication outputs: meshes in binary STL, which a slicer opens as they are. Each file starts with the header `STLB ATF 14.17.0.0`, which is how the Autodesk Translation Framework signs the files it exports.

The CAD model they were exported from is not in this repository. A part can be printed from here, but its design cannot be changed here. Print settings and assembly notes are not in the repository either.
