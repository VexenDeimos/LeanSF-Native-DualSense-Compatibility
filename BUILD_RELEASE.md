# Build v1.0.2

Use Windows x64, Visual Studio C++ tools, xmake 3.0.0 or newer and C++23. Use the existing project directory `C:\Projects\Starfield\LeanSFCompatibility` and sibling CommonLibSF dependency at `C:\Projects\Starfield\CommonLibSF-libxse`, pinned to commit `b5817cfbc2459661760e9b03ada702aa706369a8` with submodules. The dependency is unchanged from v0.1.5.

Back up the working companion DLL and apply this update over the existing v1.0.1 project.

```powershell
Set-Location C:\Projects\Starfield\LeanSFCompatibility
xmake f -c -p windows -a x64 -m releasedbg
xmake build lean-input-tests
xmake run lean-input-tests
xmake build lean-menu-tests
xmake run lean-menu-tests
xmake build lean-sad-mapping-tests
xmake run lean-sad-mapping-tests
xmake build LeanSF_DualSenseCompatibility
```

Optional reference verification against the original binary (Python 3):

```powershell
py -3 tests/reference.py "C:\Games\Steam\steamapps\common\Starfield\Data\SFSE\Plugins\LeanSF.dll"
```

Install only `build\windows\x64\releasedbg\LeanSF_DualSenseCompatibility.dll`, replacing the prior companion. Verify the startup log reports `v1.0.2.0` and the scoped XInput bridge, contextual guards, and synchronous prompt reconciliation activate. Smoke test with and without SAD, including the new inline Pay, Revert and Keep Editing prompts and optional native message box.

Manually assemble your distribution archive using the companion DLL under `SFSE\Plugins` relative to the game's Data directory. Keep the license notice and corresponding source available in accordance with GPL-3.0-or-later. Do not include original LeanSF files, build caches, or debug symbols in the end-user mod archive. No distribution archive creation script is supplied.
