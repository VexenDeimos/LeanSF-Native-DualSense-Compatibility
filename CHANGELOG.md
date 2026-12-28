# Changelog

## v1.0.3 - LeanSF 2.9.0

- Added separate version checks and controller/menu references for the 2.9.0 and 2.7.2 release DLLs.
- Updated PlayStation prompts for the new controller text in Modify and the inline confirmation bar, including remapped single buttons.
- Preserved automatic cover lean, optional shoulder swapping and Showcase behavior in the original LeanSF plugin.
- Added a Windows build script and offline tests for the release layouts, input routing and glyph restoration.
- All 28 in-game checks passed on the test build, including USB, Bluetooth with SAD and backward compatibility with 2.7.2.

## v1.0.2 - LeanSF 2.7.2 compatibility

- Updated exact binary verification and runtime references for LeanSF 2.7.2.
- Corrected the moved controller Layout binding offset.
- Verified inline confirmation label and input references; added prompt policy tests for Pay, Revert and Keep Editing.
- Preserved the existing HID, contextual Favorites/crouch guards and optional SAD V1 mapped-controller behavior.
- Offline binary and portable tests passed.

## v1.0.1

- Added optional SAD V1 mapped-controller integration and mapped-button merge tests.
- Preserved standalone USB support. See CHANGELOG_v1.0.1.md for prior validation.

## v1.0.0 - Initial public release

- Native DualSense and DualSense Edge support for LeanSF 2.7.1, independent of SAD for USB.
- Scoped native input translation and contextual Favorites suppression for leaning and modification.
- D-pad modification navigation, preserving original right-stick controls.
- PlayStation controller glyphs for supported configured buttons, including optional Layout.
- Prevents the Back button from also crouching during modification.
- Synchronous prompt reconciliation to avoid keyboard glyph flicker when navigating, selecting or returning from a category.
- Exact binary/runtime verification with conservative inactive/fallback paths.
- Standalone companion DLL; no original files replaced.

All v0.x builds were internal development revisions, not public releases. Runtime code and test sources are unchanged from the validated v0.1.5 development build.
