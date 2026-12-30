# Compatibility

**Nobody has run SPOONER-VI in GTA VI yet, in any runtime.** This page says what was checked for each one, how, and what is left. A runtime counts as supported only after someone has played with the mod in it. None has that mark today.

## One plugin, one adapter

Every runtime here runs the same game program, and mods reach the game through a *plugin host*: ViceHook, or VISE's own `ViceHook.dll`. So there is one `SpoonerVI.asi` for all of them, and no loader of our own:

- **VISE** comes with a bridge that has ViceHook's functions. The same file runs on it. A second build for VISE's own SDK would add nothing the mod uses.
- **Keystone** puts mods where a framework finds them. It needs a small `mod.json`, not other code.
- The **runtimes** differ in which folder they load from and which keys they take. The mod doesn't depend on how it was loaded.

How that looks in the code: [ARCHITECTURE.md](ARCHITECTURE.md).

## The matrix

What the columns mean:

- **Way in**: how the mod gets loaded there. "Source" = read in the runtime's own source at the commit named below. "Docs" = only what its or another project's documents say.
- **Checked by us**: *own code* = the real plugin ran in that project's own code, built from its source or as released, with a made-up game behind it. *Stand-in* = the real plugin ran in our imitation of it.
- **In the game**: played with the mod in GTA VI.

| | Way in | Known from | Checked by us | In the game |
|---|---|---|---|---|
| **ViceHook 0.38.0** (host) | loads the `.asi` files beside it | its SDK and docs | Own code: the released DLL takes the plugin. Stand-in: every option | not yet |
| **VISE** (host) | its `ViceHook.dll` loads `plugins\*.asi` | source | Own code: loads, opens, draws, takes keys, spawns, reloads, unloads | not yet |
| **Keystone** 0.3 (mod manager) | copies the mod's `plugins` into VISE's folder | source | Own code: its loader. Its tool was **not** run | not yet |
| **VODKA** | ViceHook in `mods`, or VISE beside `vodka.exe` | docs: its repository can't be read any more | Stand-in: program name, keys | not yet |
| **LarpCity** | ViceHook in `mods`, or VISE beside `larp.exe` | docs: its public repository has no loader code | Stand-in: program name, keys | not yet |
| **CNF-Larp** | VISE beside `larp.exe`, or ViceHook's own loader there. It has no mods folder | source | Stand-in: program name, keys | not yet |
| **LarpMoreBetter** | ViceHook in `mods` | source | Stand-in: load order, program name, keys | not yet |
| **Tequila** | ViceHook in `mods` | source | Stand-in: load order, program name, keys | not yet |
| **VIctory** | ViceHook in `mods` | source of its forks | Stand-in: program name, keys | not yet |
| **VIctory Suspect** | ViceHook in `mods` | source | Stand-in: load order, program name, keys | not yet |
| **VIctory-Hydra** | ViceHook in `mods`. It loads only `.dll` files itself, so ViceHook must load the mod | source | Stand-in: program name, keys | not yet |
| **foxhound** | ViceHook in VIctory's `mods` | docs: its public repository has no loader code | nothing of its own | not yet |
| **rorodev's VIctory** | none: its source loads no mods | source | nothing | no way in |
| **darner** | ViceHook in `mods` | docs only: no public source. ViceHook's authors say theirs did **not** load there | Stand-in: program name, keys | not yet |

ViceHook's authors report full self-tests of ViceHook 0.20.0 in the game on VODKA, LarpCity and VIctory-NVIDIA. VISE's list of runners names VODKA, Tequila, LarpCity, CNF-Larp, VIctory, foxhound and darner. That is about ViceHook and VISE, not about this mod, but it makes those the best places to try first.

## What is off where

The mod asks its host for each feature when it starts and says why one is off: **Settings > Compatibility**.

| Host | Off |
|---|---|
| ViceHook 0.38.0 | Nothing by itself. A feature can be off on a game build ViceHook doesn't know |
| ViceHook 0.34.0 to 0.37.x | What that version doesn't have. The mod looks; we ran 0.38.0 only |
| ViceHook before 0.34.0 | Not tried. The manifest asks for 0.34.0, and ViceHook says so |
| VISE 1.2.2 (commit `f7af7c8`), bridge 0.34.0 | **Gravity**. The bridge doesn't have those three functions. What else is on depends on what VISE finds in the running game, so look at the Compatibility page there |

Some of VISE's own pages still give its bridge as 0.10.1. The source at that commit reports 0.34.0, and that is what was tested.

**SPOONER-VI 1.0.0 does not load in VISE** (Windows error 127, as VISE's own code reports): it imported the three gravity functions by name, and Windows refuses a file when one import is missing. Since 1.1.0 only [16 functions](API.md) are needed, and the other 57 are looked up.

## Game builds

| Build | |
|---|---|
| Xbox Series 1.0.2.1 | The one the functions and lists are for |
| Anything else | The menu opens with Settings only. **Compatibility > Use it on this build anyway** turns the rest on, for that build. Functions the game doesn't have are left out one by one |

The build is told by the time stamp of the game's program, as ViceHook, VISE and Keystone do it.

## Folders and keys

| Runtime | Mods folder | Keys it takes | Turned off by |
|---|---|---|---|
| VODKA | `mods` beside `vodka.exe`, `%LOCALAPPDATA%\VODKA\mods`, `%LARP_MODS_DIR%` | F5 to F10 | its launcher's **Native mods** |
| LarpCity | `mods` beside `larp.exe` or beside its `bin` folder, `%LOCALAPPDATA%\larp\mods` | F5 to F10 | its Safe Mode, after a run that was force-closed |
| LarpMoreBetter | `mods` in its folder or beside `larp.exe`, `%LOCALAPPDATA%\larp\mods` | F2, F9, F10 | `LARP_NO_MODS=1` |
| Tequila | `mods` in its folder or beside `merlin.exe`, `%LOCALAPPDATA%\xbox\mods` | F6 to F10 | `MERLIN_NO_MODS=1` |
| VIctory, Hydra, foxhound | `%LOCALAPPDATA%\victory\mods`, `%VICTORY_HOME%\mods` (not foxhound) | F1 to F3, F7 to F9 | |
| VIctory Suspect | `mods` in its folder or beside its program, `%LOCALAPPDATA%\Suspect\mods`, `%SUSPECT_MODS_DIR%` | F1, F9, F10, End | `SUSPECT_NO_MODS=1` |
| darner | `%LOCALAPPDATA%\darner\mods`, `%DARNER_HOME%\mods` | F1, F5, F6, F8 to F10 | |

For a runtime that isn't here, see [ViceHook's launcher guide](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md): where ViceHook runs, this mod should load too.

On its first start the mod takes keys the runtime leaves alone: **F3** opens the menu, but **F11** does in VIctory. After that your own choice stays, and the menu warns when a key is taken twice.

Some runtimes load a mods folder by file name. `SpoonerVI.asi` then comes before `ViceHook.dll`, and Windows refuses it with error 126 because its host isn't there yet. That line in a runtime's log is harmless: ViceHook loads the mod right after.

Two copies in one game (say, from ViceHook and VISE at once) don't fight: the second one waits and does nothing.

## Not supported

- **VISE on Linux**, and any runtime outside Windows x64. The mod is a Windows DLL.
- **ScriptHook VI alone**. It has other functions and would need an adapter of its own.
- **PlayStation 5 builds**.
- **ViceX** is a mod like this one, not a host. Its licence allows no use of its code, so its source was not opened: only its README and licence were read. Both can be installed, but give them different keys.

## The tests

| | Shows |
|---|---|
| `scripts\test.ps1` | The plugin in the stand-in with ViceHook 0.38's functions, with those of VISE's bridge, and with only the 16 it needs. As `vodka.exe`, `larp.exe`, `tequila.exe`, `darner.exe`, `victory-nvidia.exe` and `suspect-native.exe`. On an unknown build, with natives missing, and with a host that says no |
| `scripts\test-hosts.ps1` | The plugin in VISE's core, plugin manager and bridge, and in Keystone's loader, both built from source at fixed commits; in the released ViceHook 0.38.0; and in the two orders in which runtimes load a folder |

Both run on every push. Neither has the game in it.

## Tell us

If you try it in a runtime, open an issue with the first lines of `[SPOONER-VI]` in `ViceHook.log` or `vise.log` (they name the runtime, host, build and what is off) and how the [first run](BUILDING.md#a-first-run-in-the-game) went. That is what fills the last column.

## Where this comes from

Read on 30 December 2026. No code was copied from any of them.

| | Source | Licence |
|---|---|---|
| ViceHook | [0x000NULL/vicehook](https://github.com/0x000NULL/vicehook) 0.38.0 | MIT |
| VISE | [letilav0/VISE](https://github.com/letilav0/VISE) `f7af7c8` | MIT |
| Keystone | [dazacode/keystone](https://github.com/dazacode/keystone) `2e094a9` | MIT or Apache-2.0 |
| ViceX | [DracoZs/ViceX](https://github.com/DracoZs/ViceX) `9fb6181`, README and licence only | all rights reserved |
| LarpCity | [LarpCity-GTA/larp](https://github.com/LarpCity-GTA/larp) `1884a01`, and ViceHook's launcher guide | MIT |
| CNF-Larp | [build-CNF-larp/larp](https://github.com/build-CNF-larp/larp) `bfe2024` | GPL-3.0 |
| LarpMoreBetter | [larp-more-better/larp-more-better](https://github.com/larp-more-better/larp-more-better) `8e9044a` | GPL-3.0 |
| Tequila | [neon-agi/tequila](https://github.com/neon-agi/tequila) `ee00e8c` | GPL-3.0 |
| VIctory Suspect | [DKSus17/Suspect](https://github.com/DKSus17/Suspect) `25ca103` | GPL-3.0 |
| VIctory-Hydra | [ToLIManl/VIctory-Hydra](https://github.com/ToLIManl/VIctory-Hydra) `ef9b6d6` | GPL-3.0 |
| foxhound | [foxhound-gta6/foxhound](https://github.com/foxhound-gta6/foxhound) `6e20061`, and ViceHook's launcher guide | MIT |
| rorodev's VIctory | [rorodev6/victory](https://github.com/rorodev6/victory) `8604369` | GPL-3.0 |
| VODKA, darner, the first VIctory | not readable: taken down or never public. Facts are from ViceHook's, Keystone's and ViceX's documents | |
