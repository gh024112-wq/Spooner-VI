# SPOONER-VI

A trainer and scene editor for GTA VI's story mode on Windows through VODKA, in the spirit of Menyoo PC: one vertical menu, fifteen sections, and an object spooner that everything else works with.

![The menu](docs/pictures/menu.png)

> **Not tested in the game yet.** The plugin builds, and its tests run the real `SpoonerVI.asi` against a stand-in for ViceHook. Nobody has run it in GTA VI itself so far. Expect some options to need fixing, and back up your saves first. [docs/FEATURES.md](docs/FEATURES.md) says how sure each part is.

The pictures here were drawn by the plugin in that test stand-in, over a plain backdrop. They are not from the game.

## What it does

| Menu | |
|---|---|
| **Player** | Invincible, heal, regeneration, running speed, super jump, free flight, wanted level, invisible, clothes, body shape, other models |
| **Vehicle** | Spawn 325 models, paint, tint, wheels, parts, plate, handling, repair, doors, engine, power, drive itself |
| **Weapon** | Give one, a group or all; ammunition; one-shot kills, explosive shots, a gun that deletes, pushes, freezes or selects |
| **Teleport** | Waypoint, 50+ places, your own places, coordinates |
| **Ped** | Spawn 2,700 models with a behaviour, take over the game's own, clothes, weapons |
| **Object Spooner** | 26,500 objects. Move and turn by steps or typed numbers, on the world's or its own axes; attach; groups; duplicate; a build mode that carries things with the camera |
| **World** | Gravity, slow motion, traffic, people, waves, presets |
| **Time & Weather** | Clock, weather, rain, wind, lightning, 1,000+ screen looks |
| **Scenarios**, **Animations** | 1,200 scenarios and 6,900 sets of clips, on you or any spawned ped |
| **Saved Vehicles**, **Outfits**, **Objects** | Save, load, rename, overwrite |
| **Scene Builder** | Objects, vehicles, peds, what they do, what is attached to what, and the world, in one file. Export and import |
| **Settings** | Every key, hotkeys, colours, size, other plugins' pages, diagnostics |

Tab searches every option, object, vehicle and ped at once. F2 gives any option a hotkey.

## Install

You need your own copy of the game running through VODKA, and [ViceHook](https://github.com/0x000NULL/vicehook/releases) 0.37.0 or newer. Copy what is in the zip's `mods` folder into the same folder as `ViceHook.dll`, start the story, and press **F3**.

The folders for each VODKA version, and what to do when nothing opens: [docs/INSTALL.md](docs/INSTALL.md).

## Build

Windows, Visual Studio 2022 or newer with the C++ tools, then:

```powershell
.\scripts\setup-deps.ps1
.\scripts\build.ps1 -Test -Package
```

The zip is in `dist`. More: [docs/BUILDING.md](docs/BUILDING.md).

## Documents

- [INSTALL](docs/INSTALL.md): installing, updating, removing, troubleshooting
- [USING](docs/USING.md): keys, build mode, scenes, files
- [FEATURES](docs/FEATURES.md): what works, how sure that is, and **what is not possible**
- [API](docs/API.md): every game function called, with its id and how sure its name is
- [BUILDING](docs/BUILDING.md), [ARCHITECTURE](docs/ARCHITECTURE.md): for changing it, or adding a menu
- [SCENE-FORMAT](docs/SCENE-FORMAT.md), [CATALOGS](docs/CATALOGS.md): the files

## Story mode only

ViceHook, and so SPOONER-VI, works in offline story mode only. It does nothing about anti-cheat or online play, and nobody should add that here.

MIT licence. Credits: [THIRD-PARTY.md](THIRD-PARTY.md). Not affiliated with Rockstar Games, Take-Two, VODKA, ViceHook or Menyoo.
