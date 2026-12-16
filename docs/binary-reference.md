# LeanSF 2.7.2 reference analysis (companion v1.0.2)

The user-supplied LeanSF 2.7.2 x64 DLL was inspected using PE headers, import tables, and x86-64 disassembly. No original LeanSF 2.7.2 source archive was provided. The previous 2.7.1 reference document is retained in `binary-reference-2.7.1.md` for historical context only. All addresses below are RVAs, not preferred-image absolute addresses.

- SHA256: `5f62a2ae9f7e416205b8eb80076696199b0a515107790bc93cdc80e044b6c5fc`
- File size: 1,390,592 bytes; image size: `0x166000`.
- XINPUT1_4 import descriptor `0x141ddc`, lookup table `0x142688`, name `0x1429f0`, ordinal 2, IAT `0xdc718`, jump stub `0xcfd2d`.
- Exact on-disk hash and mapped import/stub checks remain required. Unreviewed DLLs, including 2.7.1 in this build, are not enabled.

| Reference | 2.7.2 observation |
|---|---|
| Favorites hook installation | `0x637f9` game slot `0x4d095a8`; `0x63805` original game target `0x1ebeff0`; `0x6398d` stores original at `0x14df48`; `0x63994` installs `0x8a320` |
| Favorites thunk | `0x8a320`; device +8, button ID +0x30, pad config at `0x14d87c`, `0x14d880`, `0x14d884`, `0x14d888`, `0x14d88c` |
| Inspect and modify state | inspect `0x14de66` (read `0x62f0d`); modify `0x14de6d` (set `0x8ac5e`, clear `0x874ca`) |
| Wheel and grid stride | wheel `0x14def8` (mouse wheel `0x7a016` and lock add `0x7a045`, Frame exchange `0x58b6c`); stride `0x14deec` (write `0x43a86`) |
| Configuration | base `0x14d720`; Frame reads modify/select/back at +`0x51c`/`0x524`/`0x528` and Layout at **+`0x548`**, not +`0x544` (instructions `0x5895a` through `0x58975`) |
| Layout | icon/ring mode `0x14dc58`, configured grid flag `0x14dc5c`; actual grid flag `0x14df8d`, initialized `0x8ac6b`, toggled `0x8af21` |
| Confirmation | original native box flag `0x14de67`; inline confirm flag `0x14df8f` (branch `0x8a8bd`, set `0x8b381`); original `iModifyConfirm` mode check `0x14dc64` |
| Synchronous reconciliation | Frame constructs callable at `0x58bfb`, queues at `0x58c79` (target `0x438a0`); task Run at `0x842a0` dispatches slot 2 at `0x842b4`; callable table `0x1036e8`, slot 2 `0x1036f8`, invoke `0x93710` adjusts this by 8 and jumps to Tick `0x8a540` |

The current callable's six entries are `0x92840, 0x92840, 0x93710, 0x95bd0, 0x92df0, 0x94630`. The companion verifies the live code and relocated table before swapping the invocation slot; the original callback runs first. The game-owned Favorites and Sneak pointer guards remain intact. The Sneak handler's game implementation was not re-disassembled because no Starfield executable was supplied; the target runtime is unchanged and the existing runtime ownership checks remain.

## New confirmation UI

The original 2.7.2 changelog and INI document `[Inspect] iModifyConfirm=0` (default inline prompt bar) and `1` (original message box). The disassembly shows the existing native Select, Back, and Modify edges routed to the inline confirmation branch at `0x8a8b0` onward. Prompt construction at `0x48d5e` uses `PAY`/`LMB`, `REVERT`/`RMB`, and `KEEP EDITING` with the configured modify key. The existing companion prompt policy already maps those exact labels to the configured controller bindings. Tests now explicitly cover those mappings and custom bindings. The existing D-pad gate excludes both native-box and inline confirmation states, so no new wheel navigation is injected while deciding. Original LeanSF remains responsible for transactions and confirmation; no artificial payment input or changes to costs are added.

`tests/reference.py` verifies the exact new binary and its reference operands, the confirmation prompt strings and the callable table. Portable C++ tests verify input decoding, controller policy and SAD mapped-button merge. Neither a Windows DLL build nor live 2.7.2 UI rendering is verified by these offline tests. In particular, confirm actual prompt visibility, successful payment, revert, keep-editing, insufficient funds and the optional native message box in-game before publication.
