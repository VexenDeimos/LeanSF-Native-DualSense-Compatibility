# LeanSF Native DualSense Compatibility v1.0.3

## In-game verification

The author reported 28 passes, no failures and no skipped checks on v1.0.3 Test 1. The primary run used LeanSF 2.9.0. No issues were reported.

| Check | USB | Bluetooth with SAD |
|---|---|---|
| Launch through SFSE | Pass | Pass |
| Manual lean in both directions | Pass | Pass |
| Normal Favorites access | Pass | Pass |
| First-person edge lean | Pass | Pass |
| Third-person low cover | Pass | Pass |
| Inspect and rotate a weapon | Pass | Pass |
| Modify controls and glyphs | Pass | Pass |
| D-pad navigation | Pass | Pass |
| Keep Editing and Revert | Pass | Pass |
| Crouch and shoulder behavior on exit | Pass | Pass |
| Keyboard and controller switching | Pass | Pass |

## Additional checks

| Check | Result |
|---|---|
| Shoulder swapping in both views | Pass |
| R1 parts layout binding | Pass |
| Showcase mode | Pass |
| DualSense Edge mapping through SAD | Pass |
| Controller reconnection | Pass |
| LeanSF 2.7.2 regression | Pass |

## Release scope

The only change under `src/` after in-game testing removes “Test 1” from the startup log. The release package also updates the build script and documentation. The in-game results above apply to the tested DLL. The rebuilt release DLL can be identified by its [startup message](../BUILD_RELEASE.md).
