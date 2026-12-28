# LeanSF Native DualSense Compatibility

**v1.0.3 | LeanSF 2.9.0 and 2.7.2**

Standalone SFSE companion plugin for [Manual Lean - Shoulder Swap - Weapon Inspect And Modify](https://www.nexusmods.com/starfield/mods/18955). Adds native DualSense and DualSense Edge input, PlayStation prompts, and context-aware weapon modification controls without replacing the original mod. SAD is optional for native USB; native Bluetooth requires [Starfield Advanced DualSense (SAD)](https://github.com/VexenDeimos/Starfield-Advanced-DualSense).

## LeanSF 2.9.0

The Modify menu and payment bar show PlayStation glyphs for supported single-button bindings. With default controls, both Select and Pay show Cross. Using a keyboard or mouse restores LeanSF’s own prompts.

- Aim at an eligible edge with L2 to use the new cover lean. In third person, aim over low cover while crouched to rise and release L2 to crouch again. LeanSF controls edge detection, arrows and movement.
- Shoulder switching is experimental and off by default. To try it, set `bEnabled=1` under the existing `[ShoulderSwap]` section in LeanSF.ini. With the original lean-switch settings, aim and lean Left or Right to select the side. Leave `bFirstPerson=1` for first-person switching.
- Showcase mode remains optional. LeanSF handles free swapping when `[Inspect] bShowcase=1`. Leave it at 0 to test the regular payment prompts.
- This update adds no companion INI or new hotkey and makes no edits to your original settings.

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
- Original LeanSF 2.9.0 or 2.7.2 and its requirements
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

R1 switches the parts list between a single row and a grid. The category row stays in place, and short parts lists can look identical in both layouts. In 2.9.0, LeanSF can hide the Layout prompt when it has no controller binding.

Keep `iModifyLayout=1` under `[Inspect]` for icon mode. This setting has a different purpose from the identically named R1 binding under `[Controller]`. To start in grid view, set `iModifyIconStyle=2` under `[Inspect]`. LeanSF remembers the last view you select.

If an update to the original mod replaces your INI, restore your preferred settings in the new file. Version 2.9.0 handles heavy weapon mirroring automatically and no longer uses `bHeavyWeapons`.

## Confirmation controls

The original mod now defaults to an inline confirmation prompt when leaving modification with changes. With the original default controller bindings, Cross pays, Circle reverts, and Square keeps editing. The companion maps these prompts using the original configured bindings. If you prefer the original message box, set `[Inspect] iModifyConfirm=1` in LeanSF.ini. No INI changes are required solely to update this companion; retain the optional R1 setting above if you use it.

## Tested configurations

The v1.0.3 test build passed all 28 in-game checks. This included 11 over USB, 11 over Bluetooth with SAD and 6 additional checks. The [test record](docs/validation-v1.0.3.md) lists the individual results. The release uses the same controller and gameplay code.

## Known limitations

- Only the reviewed 2.9.0 and 2.7.2 DLLs are supported. The companion stays inactive with 2.8.0 and other unrecognized builds.
- A real or virtual Xbox controller takes priority over the native DualSense path. Connect one DualSense and disable controller emulation.
- D-pad navigation moves one step per press. Custom directions assigned to Modify, Select, Back or Layout take priority. Unsupported and multi-button assignments retain their original prompts.
- Moving the mouse alone may leave controller prompts visible until a mouse click or key press.
- Opening Favorites during ordinary inspection may end inspection. A conflicting plugin can prevent the contextual input guards from activating.

For troubleshooting, include `LeanSF_DualSenseCompatibility.log` and `LeanSF.log` from `Documents/My Games/Starfield/SFSE/Logs`, along with your controller model, connection type, game and mod versions, and whether SAD is enabled.

## Build from source

See [BUILD_RELEASE.md](BUILD_RELEASE.md) for reproducible build instructions and [binary reference notes](docs/binary-reference.md) for reviewed runtime references. The source is GPL-3.0-or-later (see LICENSE). No original LeanSF DLL, INI, ESM or full source is bundled.

## Credits

- LX6R: original LeanSF
- VexenDeimos: native DualSense compatibility
- CommonLibSF, SFSE and Address Library contributors

This is an independent companion project by VexenDeimos.
