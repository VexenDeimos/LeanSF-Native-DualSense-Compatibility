## Initial Public Release

Adds native PlayStation DualSense and DualSense Edge compatibility to Manual Leaning And Weapon Inspect (LeanSF), with or without Starfield Advanced DualSense (SAD).

### Features

- Native controller input for leaning, inspection and weapon modification.
- D-pad modification navigation without opening Favorites.
- Prevents unintended Favorites activation while leaning and crouching when using Back in the modification menu.
- PlayStation controller glyphs and stable prompts during menu navigation and transitions.
- Optional R1 layout binding, configurable through the original LeanSF.ini.
- Preserves the original mod and its existing configuration.

### Requirements

Starfield 1.16.244.0, matching SFSE, Address Library, and original LeanSF 2.7.1. SAD is optional for native USB; native Bluetooth requires SAD. Disable Steam Input and controller emulation.

### Installation

Install as a separate mod or place `LeanSF_DualSenseCompatibility.dll` under `Data/SFSE/Plugins`. Keep original LeanSF files enabled. For optional R1 layout switching, set `[Controller] iModifyLayout=0x0200` in the original INI. See the README for details.

### Compatibility

Validated development baseline tested with standard DualSense without SAD and DualSense Edge with SAD. Bluetooth transport was not separately confirmed in the final live test report. Unsupported LeanSF binaries are refused; future LeanSF versions may require an updated patch. Xbox hardware support is outside testing scope.

### Credits

LX6R for the original LeanSF; VexenDeimos for the companion plugin; CommonLibSF, SFSE and Address Library contributors.
