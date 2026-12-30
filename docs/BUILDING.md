# Building

## You need

- Windows 10 or 11, x64
- Visual Studio 2022 or newer, or its Build Tools, with **Desktop development with C++**. A Windows SDK is optional: the setup script can fetch one
- About 1 GB of free space

No CMake, Python or packages. The scripts call `cl` and `link` themselves.

## Steps

```powershell
.\scripts\setup-deps.ps1
```

Once. It downloads into `.deps`, which git ignores, and checks each file's hash:

- ViceHook 0.38.0, for its SDK (headers and import library). Only `test-hosts.ps1` runs something from it: its DLL, without the game
- Microsoft's Windows SDK packages from nuget.org. By using them you accept Microsoft's licence. `-SkipWindowsSdk` leaves them out when you have a Windows SDK installed

If PowerShell doesn't run scripts, start it with `powershell -ExecutionPolicy Bypass -File scripts\setup-deps.ps1`.

```powershell
.\scripts\build.ps1 -Test -Package
```

| | |
|---|---|
| `build\out` | `SpoonerVI.asi` and what goes beside it. Copy it all to the mods folder |
| `dist` | The release zip, the one for Keystone, and their SHA-256 (`-Package`) |
| `build\SpoonerVI.pdb` | Symbols for a crash report |

`-Clean` starts over. The runtime is linked in, so players need no redistributable.

## Tests

`.\scripts\test.ps1` builds and runs them; `-Only scene` runs those with "scene" in the name.

- **unit** (`tests\unit`): maths, JSON, the scene format and its refusals, saves, keys, catalogs, the menu's behaviour and drawing.
- **host** (`tests\sim`): loads the real `SpoonerVI.asi` into a stand-in `ViceHook.dll` that has a small world of its own, and uses it by pressing keys: spawns, edits, attaches, saves, clears and loads a scene, runs every option on foot and in a car, reloads the plugin. The stand-in fails a test when a native gets the wrong number of arguments, degrees for radians, an entity that is gone, an unaligned pointer, or a wait where waiting isn't allowed. It also saves pictures of the menu to `build\tests\pictures`.

`.\scripts\test-hosts.ps1` runs the same plugin in other projects' own code: VISE's core, plugin manager and ViceHook bridge, Keystone's loader, and the released ViceHook DLL. It fetches VISE and Keystone from GitHub at fixed commits into `.deps\hosts` and builds them, which takes a minute or two the first time. They are in no release of ours. Run `build.ps1 -Test` first.

What they **can't** show is what the game does with a call. Only a run in the game shows that.

### A first run in the game

1. Settings > Compatibility: the right runtime, host and game, and "works" on every line but what [your host lacks](COMPATIBILITY.md#what-is-off-where).
2. Spawn a car, paint it, save it, delete it, spawn it from its save.
3. Spawn an object, turn it on two axes, then compare the numbers with how it looks.
4. Attach it to the car and drive.
5. Save the scene, clear it, load it.
6. Insert (reload plugins): everything spawned goes, and nothing stays changed.

## Other scripts

- `scripts\gen-catalog.ps1` makes `data\catalog` from ViceMenu's lists again
- `scripts\gen-natives.ps1` makes `src\host\natives.gen.h`. Run it after using a native for the first time
- `scripts\gen-api.ps1` makes `docs\API.md`. Run it after calling something new
