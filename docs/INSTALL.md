# Installing SPOONER-VI

## What you need

1. **Your own copy of GTA VI**, build 1.0.2.1, already running on your PC through one of the [runtimes](COMPATIBILITY.md). SPOONER-VI has no game files and can't help you get them.
2. **A plugin host**: ViceHook, VISE, or Keystone with VISE. One of them, not two.
3. **The SPOONER-VI zip**, from [this project's releases](https://github.com/gh024112-wq/Spooner-VI/releases) or [built by you](BUILDING.md). The one in the releases is named `SPOONER-VI-v1.0.0.zip`, but the mod in it is version 1.1.0, and it has ViceHook 0.38.0 in its `ViceHook` folder. The zip for Keystone isn't in the releases: [build it](BUILDING.md).

Watch out for copies: Vodka Continued's own page warns that `vodkacontinued.com` spreads password-stealing malware. Take each part only from its project's own page.

**First, make a copy of your saves.** Then start the story once with only the host, to see that it works by itself, and close the game.

## With ViceHook

[ViceHook](https://github.com/0x000NULL/vicehook/releases) 0.34.0 or newer. Its installer finds your runtime's folder. Copy everything in the zip's `mods` folder to the folder that has `ViceHook.dll` in it:

| You use | The folder |
|---|---|
| VODKA | `mods` beside `vodka.exe`, or `%LOCALAPPDATA%\VODKA\mods` |
| VODKA from AmericasLauncher | `%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods` |
| Vodka Continued | `mods` beside `vodka-continued.exe`. In its launcher, turn on **Native mods** and `ViceHook.dll` on the Mods page |
| LarpCity, LarpMoreBetter | `mods` beside `larp.exe` or beside its `bin` folder, or `%LOCALAPPDATA%\larp\mods` |
| CNF-Larp | It loads no mods by itself. Use VISE, or [ViceHook's own loader](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md) |
| Tequila | `mods` beside `merlin.exe`, or `%LOCALAPPDATA%\xbox\mods` |
| VIctory and most forks | `%LOCALAPPDATA%\victory\mods` |
| VIctory Suspect | drop the zip on its Mods page, or `%LOCALAPPDATA%\Suspect\mods` |
| darner | `%LOCALAPPDATA%\darner\mods`. ViceHook's authors could not get ViceHook to load there |

It should look like this:

```
mods\
  ViceHook.dll
  SpoonerVI.asi
  SpoonerVI.manifest.ini
  SpoonerVI\
    catalog\   ten .tsv files
```

## With VISE

[VISE](https://github.com/letilav0/VISE/releases) comes with its own `ViceHook.dll`. Don't add the other one.

1. Install VISE as its page says. `xinput1_4.dll`, `vise_core.dll` and `ViceHook.dll` are then beside your runtime's program.
2. Copy everything in the zip's `mods` folder to the **`plugins`** folder there.
3. In `vise.ini`, `enable_overlay` must be `true` (a new install has that). Without it the menu can't be drawn.

Gravity is off there: VISE's bridge has no function for it.

## With Keystone

[Keystone](https://github.com/dazacode/keystone) runs this mod through VISE, so its VISE mod has to be installed and on. Unpack the `-keystone` zip into the game's `mods` folder, which gives `mods\gh024112-wq.spooner-vi\mod.json`, and start the game with Keystone.

This package follows Keystone's written format, and its loader was tested. **Keystone's tool has not been run with it.** If it refuses the mod, use VISE by itself.

Your scenes and settings are then in the VISE mod's folder: `plugins\SpoonerVI`.

## Then

Start the story. "SPOONER-VI is ready. F3 opens it" shows when you have control of your character. In a runtime that uses F3 itself, such as VIctory, it says F11. **Settings > Compatibility** lists what works where you are.

## Updating and removing

**Update:** copy the new files over the old ones. Your saves and settings are in `SpoonerVI\saves` and `SpoonerVI\settings.json`, which the zip doesn't have.

**Remove:** delete `SpoonerVI.asi`, `SpoonerVI.manifest.ini` and the folder `SpoonerVI`. Copy `SpoonerVI\saves` somewhere first if you want to keep your scenes.

## When something is wrong

- **Nothing shows, the key does nothing.** Look in `ViceHook.log`, or `vise.log` with VISE. Lines from this mod have `[SPOONER-VI]` in them, and the first says which runtime, host and game build it found. No such line: the file is not in the folder the host loads from. "needs ViceHook ...": update ViceHook.
- **The runtime's own log says `SpoonerVI.asi` failed with error 126.** Harmless when ViceHook is in the same folder: the runtime tried it before its host was there, and ViceHook loads it after. Without ViceHook, that is what is missing.
- **Error 127.** The host is too old, or the plugin is SPOONER-VI 1.0.0 in VISE. `SpoonerVI.manifest.ini` says which version you have. Update.
- **"Unknown game build".** Your game isn't build 1.0.2.1. Only Settings opens. You can go on under Settings > Compatibility, at your own risk.
- **"can't show the menu".** The host has no function to draw text. Update it.
- **"catalog" or a `.tsv` in the message.** The folder `SpoonerVI\catalog` is missing or not whole. Copy it again.
- **An option says it can't, or does nothing.** See Settings > Compatibility and [FEATURES.md](FEATURES.md). Some things the game has no function for.
- **The key is taken by another mod.** Change it in `SpoonerVI\settings.json`: `"open": "F11"`. ViceMenu uses F4, ViceHook Insert and the key left of 1. What each runtime takes: [COMPATIBILITY.md](COMPATIBILITY.md#folders-and-keys).
- **The game stops at a black window.** This can happen on the first start of VODKA 0.8.1 right after another runner, with or without mods. Start it again. To check, hold F8 while it starts: ViceHook then loads no mods.
- **The game crashes with the mod.** Take `SpoonerVI.asi` out and try again. If that helps, please open an issue with `ViceHook.log`, what you pressed, and what Settings > Compatibility says.
