# LeanSF release references

The companion accepts the reviewed Windows x64 releases of LeanSF 2.9.0 and [LeanSF 2.7.2](binary-reference-2.7.2.md) on Starfield 1.16.244.0. The 2.7.1 document is historical. There is no 2.8.0 profile. The patch selects one complete set of addresses from `src/LeanBuilds.h` by file length and SHA256. It checks the loaded image, input import and live code before using those addresses. It never chooses a profile by version text alone.

## LeanSF 2.9.0

The reference is the user-supplied main release for Nexus 18955, dated December 23, 2026. The static checks use the shipped DLL and accompanying INI and documentation. All addresses in the table are relative to the module base. The two game addresses are relative to Starfield.exe.

- File length is 1,590,272 bytes. The mapped image size is `0x197000`.
- SHA256 is `d98e46a2e28bf15c03f75239fe65e37f893205700b495c0b5ad4ee145bd9c508`.
- The import table starts at `0x16f7b8`. The XINPUT1_4.dll descriptor names lookup table `0x170070`, name `0x1703f0`, ordinal 2 and IAT slot `0x101728`. The cached input call at `0x9671d` and slot search at `0x967db` share the stub at `0xf3d2d`.

| Area | Verified references |
|---|---|
| Favorites | Game slot `0x4d095a8` and target `0x1ebeff0` at `0x76e99` and `0x76ea5`. Original stored at `0x17c750`, callback at `0xab650`. |
| Controller | Enable, Left, Right, ADS-only and threshold at `0x17bf0c` through `0x17bf1c` in four-byte increments. Reads at `0xab68b` through `0xab6f2`. |
| Inspect / Modify | Inspect flag `0x17c50e`, Modify flag `0x17c66d`. The two flags are now in different groups. The companion validates each location. |
| Bindings | Settings base `0x17bdb0`. Modify +`0x558`, Select +`0x560`, Back +`0x564`, Layout +`0x584`. The reads begin at `0x6b28a`. |
| Navigation | Wheel `0x17c700`, stride `0x17c6f4`, layout mode `0x17c324`, configured style `0x17c328`, live grid flag `0x17c767`. |
| Confirmation | Native message box flag `0x17c50f`, inline flag `0x17c79d`, preference `0x17c330`. Both confirmation modes suspend D-pad wheel injection. |
| Prompts | `0x7a760` chooses keyboard or controller text using `0x17c508` and the configured binding. `0x96c40` uses the 16-entry label table at `0x1278d0`. The companion reads the displayed text and leaves the source flag alone. |
| Menu callback | Frame uses table `0x12e970` at `0x6b52b` and queues at `0x6b5a9`. Dispatch at `0xa1964` uses slot 2. Its original invoker `0xb7660` adjusts the object by 8 and jumps to `0xab870`. |

The six callable addresses are `0xb6770, 0xb6770, 0xb7660, 0xb9ae0, 0xb6d20, 0xb84d0`. The original callable runs first. The patch then replaces supported single-button prompts in the Modify footer. It leaves the cover arrows, Showcase text, prices, confirmation actions and other graphics to LeanSF. The game handler ownership and runtime guards remain in place.

## Checks

Run `tests/reference.py` against each original DLL. It checks the import stub, instruction operands, callback entries and confirmation paths. For 2.9.0 it also checks both input calls, action labels and all 16 native controller label entries. The simulation tests use local copies of the release data, C++ stand-ins for Windows and SFSE, and a small in-memory display list. They do not execute either original DLL. See the [v1.0.3 validation record](validation-v1.0.3.md) for the separate Windows and in-game results.
