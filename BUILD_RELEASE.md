# Build v1.0.3

Use Windows x64, Visual Studio C++ tools, xmake 3.0.0 or newer and C++23. Use the existing project directory `C:\Projects\Starfield\LeanSFCompatibility` and sibling CommonLibSF dependency at `C:\Projects\Starfield\CommonLibSF-libxse`, pinned to commit `b5817cfbc2459661760e9b03ada702aa706369a8` with submodules. The dependency is unchanged from v0.1.5.

Extract the source overlay into the existing project root beside xmake.lua. Keep the original mod installed separately. Run in PowerShell 7.

```powershell
Set-Location "C:\Projects\Starfield\LeanSFCompatibility"
.\Build-LeanSFCompatibility-v1.0.3.ps1
```

The script checks the sibling dependency, backs up an existing output DLL by hash under build-backups, configures x64, runs four C++ test targets and builds the companion. It reports the result and SHA256. To check your original LeanSF.dll before building, supply its actual file path using `-LeanDll`. The path can point to your mod manager's staging folder.

Optional independent verification with Python 3, using the location of your original DLL in place of the example path.

```powershell
py -3 .\tests\reference.py "C:\Games\Starfield\Data\SFSE\Plugins\LeanSF.dll"
```

On Linux, `sh tests/sim/run.sh /path/to/LeanSF.dll` runs the display and input simulations. Supply both original DLL paths to cover both versions. Requires g++ with C++23 and OpenSSL development headers. Only the simulation build uses the test headers in `tests/sim`.

Install the rebuilt `build\windows\x64\releasedbg\LeanSF_DualSenseCompatibility.dll` in the companion mod. Keep the original LeanSF mod enabled. Launch through SFSE and check for `v1.0.3 verified LeanSF 2.9.0 | scoped XInput bridge ACTIVE` in `LeanSF_DualSenseCompatibility.log` when running 2.9.0.

The Windows version number is the same for the test and release builds. Use the startup message to confirm you installed the new DLL. With a firearm drawn in first person, stand still, press L3 to inspect, then Square to open Modify. Check the PlayStation glyphs and close the menu.

Manually assemble your distribution archive using the companion DLL under `SFSE\Plugins` relative to the game's Data directory. Keep the license notice and corresponding source available in accordance with GPL-3.0-or-later. Do not include original LeanSF files, build caches, or debug symbols in the end-user mod archive. No distribution archive creation script is supplied.
