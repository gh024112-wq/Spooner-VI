# Third-party material

SPOONER-VI's own code is MIT ([LICENSE](LICENSE)). It contains or is built with:

## ViceHook and ViceMenu (MIT)

https://github.com/0x000NULL/vicehook, version 0.38.0, Copyright (c) 2026 Ethan Aldrich. The licence is in
[licenses/ViceHook-LICENSE.txt](licenses/ViceHook-LICENSE.txt).

- `SpoonerVI.asi` is compiled with the SDK's headers and linked to its import library. ViceHook itself is not in this
  repository or in its releases: players install it from its own page.
- `data/catalog/*.tsv` are made from ViceMenu's lists (`menu/spawnlist.h`, `weaponlist.h`, `scenariolist.h`,
  `weatherlist.h`, `landmarks.h`, `cliplist.h`) by `tools/gen_catalog.cpp`. Changed: another file format and other shelves.
- How a scripted animation clip is described to the game (`playClip` in `src/game/things.cpp`) follows ViceMenu's.

## GTA VI NativeDB (CC BY 4.0)

The natives' names, ids and argument types in the SDK's `natives.h`, and the table in [docs/API.md](docs/API.md), come
from the GTA VI NativeDB of ScriptHook VI (`github.com/modpapi/scripthook-vi`, no longer online), licensed under
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Changed: turned into C++ wrappers by ViceHook, and into a
table here.

## VISE and Keystone (only to test with)

`scripts\test-hosts.ps1` fetches [VISE](https://github.com/letilav0/VISE) (MIT) and
[Keystone](https://github.com/dazacode/keystone) (MIT or Apache-2.0), builds them and runs the plugin in them. None of
their code is in this repository or in a release. `data/keystone/mod.json` follows Keystone's written format.

The runtimes named in [docs/COMPATIBILITY.md](docs/COMPATIBILITY.md) were read to see how they load mods. No code comes
from them, nor from ViceX, whose licence doesn't allow it.

## Not affiliated

Grand Theft Auto is a trademark of Take-Two Interactive. SPOONER-VI has nothing to do with Rockstar Games, Take-Two,
ViceHook, VISE, Keystone, ViceX, any runtime named here, or Menyoo PC. It holds no game files and no code from Menyoo, only the idea of its menu.
