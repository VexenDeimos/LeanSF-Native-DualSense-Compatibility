# LeanSF Native DualSense Compatibility

**v1.0.2 | LeanSF 2.7.2 compatibility**

Standalone SFSE companion plugin for [Manual Leaning And Weapon Inspect (LeanSF)](https://www.nexusmods.com/starfield/mods/18955) 2.7.2. Adds native DualSense and DualSense Edge input, PlayStation prompts, and context-aware weapon modification controls without replacing the original mod. SAD is optional for native USB; native Bluetooth requires [Starfield Advanced DualSense (SAD)](https://github.com/VexenDeimos/Starfield-Advanced-DualSense).

## Features

- Optional runtime integration with SAD builds exposing the V1 mapped-controller interface. Without SAD, or with an older SAD build, the original physical controller path is retained. No additional DLL dependency is introduced.

- Native controller translation scoped to LeanSF, without Steam Input, DSX, virtual Xbox controllers, or simulated keyboard input.
- Lean while aiming with D-pad Left/Right using the default bindings, without opening Favorites. Custom lean bindings and ADS settings remain under LeanSF's control.
- Weapon inspection and weapon rotation/tilt with the original controller behavior.
- D-pad navigation during weapon modification, with normal Favorites access preserved outside modification (including ordinary inspection).
- Context-aware Back/crouch suppression, including a menu-owned Back press held through menu exit and release.
- PlayStation glyphs for supported single-button controller bindings, with keyboard/mouse prompt restoration and synchronous prompt reconciliation after the original menu task to prevent redraw flicker.
- Original right-stick navigation, modification, confirmation and layout behavior retained.
- Original LeanSF DLL, INI and ESM remain untouched by the companion. The companion uses verified runtime pointer exchanges and original in-memory menu state; it does not rewrite the original executable instructions or disk files.

## Requirements

- Starfield 1.16.244.0 (Steam runtime tested in this project)
- Matching Starfield Script Extender (SFSE)
- Address Library for SFSE Plugins
- Original LeanSF 2.7.2 and its requirements
- DualSense or DualSense Edge, with Steam Input and controller emulation disabled
- SAD only for native Bluetooth support

## Installation

1. Install original LeanSF and its requirements normally. Retain its DLL, INI and any original assets/ESM you use.
2. Install the companion DLL as a separate mod, or manually place it at `Starfield/Data/SFSE/Plugins/LeanSF_DualSenseCompatibility.dll`.
3. Keep `[Controller] bEnable=1` in the original `LeanSF.ini`. Do not convert its XInput masks to native PlayStation event IDs.
4. Connect the controller and launch Starfield through SFSE.

When upgrading from an internal standalone build, replace only `LeanSF_DualSenseCompatibility.dll`. Do not install the withdrawn v0.1.1 replacement LeanSF.dll. No new profile generation or companion INI is required.

## Default controls

| Action | DualSense |
|---|---|
| Lean left/right | L2 + D-pad Left/Right |
| Inspect | L3 while standing still |
| Rotate/tilt inspected weapon | Right stick |
| Open/finish modification | Square |
| Navigate modification menu | D-pad or right stick |
| Select | Cross |
| Back | Circle |
| Switch parts layout | Optional R1 assignment, see below |

These are the original default bindings except for D-pad modification navigation and the suggested Layout assignment. The companion reads the original configuration rather than forcing these assignments.

### Optional Layout binding

The original mod leaves the controller Layout button unassigned. To enable it, edit the existing section in `Data/SFSE/Plugins/LeanSF.ini` (do not add duplicate sections):

```ini
[Controller]
iModifyLayout=0x0200
```

This assigns R1 and enables the R1 prompt. Leave `[Inspect] iModifyLayout=1` for icon mode (0 selects the old ring menu). The Layout action switches available parts of the selected category between one row and a grid; the category row does not change. On a short parts list both layouts can look identical. If unbound, the original MMB (middle mouse button) prompt is retained. The companion never silently edits the INI. Other supported free single-button assignments can be used.

## LeanSF 2.7.2 confirmation controls

The original mod now defaults to an inline confirmation prompt when leaving modification with changes. With the original default controller bindings, Cross pays, Circle reverts, and Square keeps editing. The companion maps these prompts using the original configured bindings. If you prefer the original message box, set `[Inspect] iModifyConfirm=1` in LeanSF.ini. No INI changes are required solely to update this companion; retain the optional R1 setting above if you use it.

## Validation and known limitations

- v1.0.2 updates the exact binary references for LeanSF 2.7.2, including the moved Layout binding and menu callback. The portable input, menu policy and SAD mapping tests, and the new binary reference checks passed offline. Windows compilation and in-game regression tests for this version are pending. The following hardware results refer to earlier builds with LeanSF 2.7.1.

- Internal SAD Build 5 testing passed all seven targeted checks on each of USB and Bluetooth with DualSense Edge, including mapped inspection and StarPhone coexistence. All 15 standalone USB regression checks passed on the v1.0.1 release DLL with SAD absent. The optional mapping interface is part of SAD v0.10.0 development and is not required for standalone USB operation.

- The final development build v0.1.5 passed user-reported live testing with the standard DualSense without SAD, and with SAD and DualSense Edge. Cross/Circle and D-pad glyph flicker and Back/crouch overlap were reported resolved. The v1.0.1 release DLL passed native USB, Bluetooth through SAD, and DSX Xbox 360 emulation testing.
- The R1 input and actual grid/row state transitions were verified in v0.1.4 logs. The tested Grendel's short part lists did not show a visible layout difference. A visibly multi-row list was not independently verified.
- Bluetooth decoding is covered by portable tests and was hardware-tested with SAD Build 5 and DualSense Edge. Xbox/XInput hardware testing is outside scope; an available real/virtual XInput device takes precedence over the synthetic state scoped to LeanSF.
- Only the exact reviewed LeanSF 2.7.2 DLL and Starfield runtime are supported. Unknown binaries leave the patch inactive. Other hook ownership may prevent the contextual hooks from activating. The synchronous glyph hook falls back to periodic reconciliation if its verified slot is unavailable.
- D-pad navigation moves one step per press; holding does not repeat. Custom D-pad assignments for modify/select/back/layout take precedence. Payment decisions and transactions remain under the original UI's control. Multi-button/unsupported bindings retain original prompts. Pure relative mouse movement may not switch prompts reliably until a PC key or mouse button is used.
- Opening Favorites during ordinary inspection may end inspection (original behavior). The original middle mouse button perspective conflict is not addressed by this controller patch.

Log: `Documents/My Games/Starfield/SFSE/Logs/LeanSF_DualSenseCompatibility.log`. If reporting an issue, include this log, original `LeanSF.log`, game/mod versions, controller model, connection type, and whether SAD is enabled.

## Build from source

See [BUILD_RELEASE.md](BUILD_RELEASE.md) for reproducible build instructions and [binary reference notes](docs/binary-reference.md) for reviewed runtime references. The source is GPL-3.0-or-later (see LICENSE). No original LeanSF DLL, INI, ESM or full source is bundled.

## Credits

- LX6R: original LeanSF
- VexenDeimos: native DualSense compatibility
- CommonLibSF, SFSE and Address Library contributors

This is an independent companion project, not an official update to LeanSF.
