## LeanSF 2.7.2 Compatibility

- Updated compatibility for LeanSF 2.7.2, including its revised binary layout and R1 parts-layout binding.
- Retains PlayStation prompts, native controller navigation, contextual Favorites and crouch suppression, and optional SAD mapped-controller integration.
- Supports the original mod's new inline Pay, Revert and Keep Editing confirmation flow using its configured controller bindings.

Requires LeanSF 2.7.2, Starfield 1.16.244.0, matching SFSE and Address Library. SAD is optional for USB and required for native Bluetooth. Keep the original LeanSF files enabled. Optional R1 layout switching: set `iModifyLayout=0x0200` under `[Controller]` in `LeanSF.ini` and retain `[Inspect] iModifyLayout=1`.

Release draft: confirm Windows compilation and in-game regression testing before publishing.
