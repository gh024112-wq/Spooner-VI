# What works, and what can't

SPOONER-VI has **not been run in GTA VI yet**. This page says what each part is built on, so you know what to expect. What your runtime and its plugin host add to that: [COMPATIBILITY.md](COMPATIBILITY.md), and **Settings > Compatibility** in the menu.

- **A**: built on a ViceHook function or native that others have seen work in the game. Most likely works.
- **B**: built on a native whose name fits the game's code, but that nobody is known to have checked in the game. Should work; some may do nothing or something else.
- **C**: there is a known doubt, given in the last column.

The mod's own part of all of these (menus, saves, scenes, moving, attaching) is tested against a stand-in for ViceHook. [API.md](API.md) has every function with its rating.

## Player

| Feature | | |
|---|---|---|
| Invincible, heal, vitals | A | |
| Regeneration, never fall over, freeze, invisible | B | |
| Running speed | B | |
| Super jump | B | The game has no such native: an upward push when you jump |
| Never out of breath | C | Uses a third-party native name |
| Free flight | B | Moves you each frame, frozen |
| Clear wanted level, never wanted | A | |
| Set the wanted level | C | In ViceHook's own test every number gave 5 stars. The menu tells you what the game made of it |
| Police or everyone ignore you | B | |
| Take clothes off, copy the nearest ped's outfit, body shape | A | Body controls have numbers only: the game's files don't name them |
| Play as another ped | A | Saving is held off until you change back, so the story isn't saved with the wrong character |

## Vehicle

| Feature | | |
|---|---|---|
| Spawn | A | 98 at a time for all mods together |
| Paint, tint, neon, wheels, parts | A | A part made for another model may not show |
| Paint nearest to a colour | A | From the game's palette |
| Number plate | C | Only in the first second after a spawn, so it is a spawn setting |
| Handling | A | |
| Repair, clean, dirt, doors, locks, engine, lights, flip, boost | B | |
| Siren, engine power | B | |
| Drive itself around or to the waypoint | B | |
| Save, load, copy to another car | A | |

## Weapon, Teleport, Ped

| Feature | | |
|---|---|---|
| Give weapons, fill ammunition | A | |
| Never reload, gun modes, explosive shots, one-shot kills | B | |
| Waypoint | C | Reading the waypoint uses a third-party native name |
| Places, coordinates, your places, steps | A | |
| Spawn peds, clothes, body, weapons | A | 120 at a time for all mods together |
| Behaviours: stand, walk, follow, guard, hands up | B | |
| Take over the game's own peds and vehicles | A | Let go, not deleted, when the mod unloads |

## Object Spooner and Scene Builder

| Feature | | |
|---|---|---|
| Spawn, move, turn, duplicate, delete, groups | A | |
| Turning on several axes at once | C | The angles' order is taken to be GTA V's. If a tilted thing looks wrong after loading, this is why |
| Attach | C | The SDK doesn't say how the angles are given: the mod tries, measures, and tries the other way |
| Attach to a bone | C | By number: the bones' names aren't known |
| Opacity, draw distance, solid, gravity | B | |
| Pick up what the map is made of | no | The game gives mods no handle for most of it |
| Save, load, export, import | A | |

## World, Time & Weather, Scenarios, Animations

| Feature | | |
|---|---|---|
| Gravity | A | 1.6 to 9.8 only. Not with VISE |
| Clock, weather, screen looks | A | |
| Slow motion, stop the clock, rain, wind, lightning, waves | B | |
| Traffic, people, no police, no trains, no boats | B | |
| Scenarios | B | |
| Animations | B | Played the way ViceMenu does it |

## Not possible now

Looked for in the SDK's list of natives and exports for build 1.0.2.1, and not there, or known to do nothing:

| | |
|---|---|
| Your own RGB paint colours | The game paints from a fixed palette |
| Change a plate later, or its style | The game reads the plate once, just after the spawn |
| Armour | No native for it is known |
| Training levels, criminal profile | Can't be read or set |
| Clothes from a list by name | Pieces are keys read from a ped that wears them. There is no list of names: save outfits or copy from peds |
| GTA V's component, prop, vehicle mod and colour natives | They are not in this game. ScriptHookV mods don't work either |
| `SET_GRAVITY_LEVEL`, `SET_PLAYER_MODEL` | They exist and do nothing. Other ways are used |
| Gravity above normal or below the moon's | ViceHook doesn't take it |
| Snow | The game has no such weather |
| An exact number of stars | See above |
| Editing the map's own objects | See above |
| Online | Never. ViceHook only works in offline story mode |

## Compared with Menyoo PC

Not here, though Menyoo has it: its XML files (GTA V models and hashes mean nothing in this game), particle effects, object animations, spooner task sequences, IPLs and interiors, and voice changer. Some may be possible later; none is faked in the menu.
