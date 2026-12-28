## LeanSF Native DualSense Compatibility v1.0.3

This update adds support for LeanSF 2.9.0 and keeps support for 2.7.2. The Modify menu and its confirmation bar now display PlayStation glyphs with LeanSF’s updated controller prompts.

Tested with DualSense over USB and Bluetooth, including cover leaning, shoulder switching in both views, R1 layout switching, Showcase mode and DualSense Edge mappings through SAD. All 28 checks passed on the test build.

### Installation

Replace only `LeanSF_DualSenseCompatibility.dll` in `Data/SFSE/Plugins`. Keep the original LeanSF mod enabled. SAD is optional for USB and required for native Bluetooth.

If updating LeanSF reset your INI, set `iModifyLayout=0x0200` under `[Controller]` to restore R1 layout switching. Keep `iModifyLayout=1` under `[Inspect]` for icon mode.

Requires Starfield 1.16.244.0, matching SFSE and Address Library. The companion stays inactive with unverified builds, including LeanSF 2.8.0.
