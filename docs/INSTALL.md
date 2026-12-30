# Installing SPOONER-VI

## What you need

1. **Your own copy of GTA VI**, build 1.0.2.1, already running on your PC through VODKA. SPOONER-VI has no game files and can't help you get them.
2. **ViceHook 0.37.0 or newer**, from [its releases page](https://github.com/0x000NULL/vicehook/releases). It is what loads the mod. VODKA has no modding SDK of its own: it only loads native mods from a folder, and ViceHook is one.
3. **SPOONER-VI-1.0.0.zip**, from this project's releases or [built by you](BUILDING.md).

Watch out for copies: Vodka Continued's own page warns that `vodkacontinued.com` spreads password-stealing malware. Take each part only from its project's own page.

## Steps

1. Make a copy of your saves.
2. Install ViceHook as its page says and start the story once, to see that ViceHook works by itself.
3. Close the game. Open the folder that has `ViceHook.dll` in it:

   | You use | The folder |
   |---|---|
   | VODKA | `mods` beside `vodka.exe`, or `%LOCALAPPDATA%\VODKA\mods` |
   | VODKA from AmericasLauncher | `%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods` |
   | Vodka Continued | `mods` beside `vodka-continued.exe`. In its launcher, turn on **Native mods** and `ViceHook.dll` on the Mods page |

   ViceHook's authors have tested it on VODKA, but say they have not tried it on Vodka Continued.
4. Copy everything in the zip's `mods` folder there. It should look like this:

   ```
   mods\
     ViceHook.dll
     SpoonerVI.asi
     SpoonerVI.manifest.ini
     SpoonerVI\
       catalog\   ten .tsv files
   ```
5. Start the story. "SPOONER-VI is ready. F3 opens it" shows when you have control of your character. Press **F3**.

## Updating and removing

**Update:** copy the new files over the old ones. Your saves and settings are in `SpoonerVI\saves` and `SpoonerVI\settings.json`, which the zip doesn't have.

**Remove:** delete `SpoonerVI.asi`, `SpoonerVI.manifest.ini` and the folder `SpoonerVI`. Copy `SpoonerVI\saves` somewhere first if you want to keep your scenes.

## When something is wrong

- **Nothing shows, F3 does nothing.** Look in `ViceHook.log`. Lines from this mod have `[SPOONER-VI]` in them. No such line: the file is not in the folder ViceHook loads from. "needs ViceHook ...": update ViceHook.
- **"catalog" or a `.tsv` in the message.** The folder `SpoonerVI\catalog` is missing or not whole. Copy it again.
- **An option says it can't, or does nothing.** See Settings > Diagnostics and [FEATURES.md](FEATURES.md). Some things the game has no function for.
- **F3 is taken by another mod.** Change it in `SpoonerVI\settings.json`: `"open": "F11"`. F5 to F10 belong to VODKA, F4 to ViceMenu, Insert and the key left of 1 to ViceHook.
- **The game stops at a black window.** This can happen on the first start of VODKA 0.8.1 right after another runner, with or without mods. Start it again. To check, hold F8 while it starts: ViceHook then loads no mods.
- **The game crashes with the mod.** Take `SpoonerVI.asi` out and try again. If that helps, please open an issue with `ViceHook.log`, what you pressed, and your versions from Diagnostics.
