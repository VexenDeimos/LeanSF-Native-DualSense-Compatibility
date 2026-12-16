# LeanSF 2.7.1 reference analysis (v1.0.0)

Original user-supplied binary and original source archive were compared, using PE headers and x86-64 disassembly. All offsets are RVAs relative to the respective module, not preferred-image absolute addresses. `tests/reference.py` checks the supplied file and instruction operands. Exact hash remains mandatory. Runtime mapped code spans are compared with that same file before the extra adapter is enabled.

| Original source location | Reference RVA / observation |
|---|---|
| `QuickkeyBlock::Install` | 0x63600; compares game vtable slot 0x4D095A8 to original game RVA 0x1EBEFF0; stores original handler in LeanSF 0x14DF48, installs LeanSF 0x8A110 |
| `QuickkeyBlock::Thunk` | 0x8A110; device field +0x08, ID +0x30, raw Xbox comparison, controller enable/left/right/ADS/threshold at 0x14D87C/0x14D880/0x14D884/0x14D888/0x14D88C |
| `InspectCapturing` | 0x62D40; reads `g_inspectActive` 0x14DE66 |
| `ModUI::Tick` | `ModCursor::on` set at 0x8AA1A, cleared by `Stop` at 0x872BA; atom at 0x14DE6D |
| `ModCursor::MouseLL` | `WM_MOUSEWHEEL` at 0x79DBD; normal wheel add resolves to 0x14DEF8 |
| `ModUI::Frame` | `wheel.exchange(0)` at 0x589AC, consumes exactly the above counter; controller assignments read from config +0x51C/+0x524/+0x528/+0x544 (instructions 0x5879A..0x587B5) |
| `ModUI::Aim` | grid stride atom at 0x14DEEC, write at 0x43AC6 |
| `ModUI::Draw` | global config base 0x14D720, reference at 0x51EEC; original `Prompts` always uses PC key text |
| `ModUI` confirmation | native box flag 0x14DE67 (0x7A7C1), fallback confirm 0x14DF8F (0x8B0FB) |

`PromptOverlay.cpp` uses the original source's public Scaleform access pattern, identifies the existing `LeanSFModUI_mc` in `HUDMessagesMenu`, and checks visible `LocationText_mc.LocationText_tf` labels near the known prompt line. In v0.1.3 the glyph child is attached to the individual label clip, rather than the enclosing UI. `ModUI::Place` resets outer `l->w.alpha` on redraw but does not reset `l->tf.alpha`; the companion hides the latter only after drawing successfully. This addresses the keyboard text reappearing on redraw. Original prompt text is retained for measurement and restored on keyboard mode or label reuse. `ModUI::DrawRows` only advertises Layout when the keyboard layout key is nonzero; `ModUI::Frame` independently checks `padLayout`, default zero. A controller Layout glyph therefore requires an actual nonzero supported binding in the original INI. No new binary references, detours, or code writes were added in v0.1.3. The v0.1.5 development build subsequently passed user-reported live prompt rendering and transition tests.

The game button event layout and Sony ID mapping reuse the verified prior SFSE Menu Framework companion mapping. The contextual Favorites behavior subsequently passed user-reported live testing. If the original game handler pointer does not match, the extra hook stays inactive.

## v0.1.4 crouch guard and Layout diagnostics

The pinned CommonLibSF header `include/RE/IDs_VTABLE.h` identifies `PlayerControls__SneakHandler[0]` as REL::ID(433620). Following the original LeanSF weapon input hooks, use BSInputEventUser button slot 8. No game executable was supplied for offline checking of this handler's actual implementation; the runtime verifies the slot and current target belong to the executable, refusing third-party DLL targets. No original code instructions are written. The guard is independent from the existing Favorites handler and does not suppress the HID input presented to LeanSF. The native Back input is latched across menu close and its release; tests cover a missing game release and the game press arriving before the HID poll.

Original Layout state references: configuration base +0x538 (0x14DC58) is icon/ring mode, +0x53C (0x14DC5C) is the configured grid flag; `ModUI::Tick` initializes the actual grid flag at 0x14DF8D via 0x8AA20/0x8AA27 and toggles it via 0x8ACD7/0x8ACE0 under the 0x8ACCA mode check. `ModUI::Frame` reads the controller mask at config +0x544, tests it against XInput button bits, debounces layout presses at 250 ms, and submits Tick. The companion only logs the observed binding, native press and state change; no extra layout request is generated. Live span and exact binary checks were expanded for these references.

## v0.1.5 synchronous glyph reconciliation

`ModUI::Frame` creates the std::function target for `[in]() { Tick(in); }` with vtable RVA 0x103658 (LEA at 0x58A3B) and passes it to task creation (call 0x58AB9 -> 0x438E0). The SFSE task Run implementation at 0x84090 obtains the target at +0x40 and dispatches its slot 2 (0x840A4). The callable's slot 2 is at RVA 0x103668, containing RVA 0x934D0, which adjusts the object pointer by 8 and tail-jumps to Tick at 0x8A330. The other five vtable entries are verified against the relocated exact reference. Only that read-only data slot is exchanged in memory using VirtualProtect and compare-exchange; the original invocation is called first, then the existing overlay reconciles prompts on the same task thread. No original DLL file or executable instruction is changed. If the verified slot is unavailable, periodic behavior remains. The v0.1.5 development build passed user-reported live testing with and without SAD; independent performance measurements and interoperability with arbitrary mods checking mapped read-only data remain unverified.
