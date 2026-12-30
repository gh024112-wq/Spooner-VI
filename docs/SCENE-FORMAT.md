# Save files

All are UTF-8 JSON. Places are metres, angles are degrees (pitch, roll, yaw), model keys are 64-bit hex, other keys 32-bit hex.

## Scene (`saves\scenes`, `saves\objects`, `exports`, `imports`)

```json
{
  "format": "spooner-vi-scene",
  "version": 1,
  "name": "Beach party",
  "origin": [100, 206, 0],
  "heading": 0,
  "world": { "weather": "SUNNY", "hour": 18, "minute": 30, "gravity": 3 },
  "things": [
    {
      "id": 1, "kind": "vehicle", "name": "banshee", "model": "0x4892BE1F9E76DE37",
      "position": [100, 206, 0], "rotation": [0, 0, 90],
      "frozen": false, "collision": true, "visible": true, "invincible": false, "gravity": true, "alpha": 255,
      "vehicle": { "parts": ["0x1E999670"], "plate": "BEACH", "dirt": 0, "engineOn": true, "locked": false, "lights": 0 }
    },
    {
      "id": 2, "kind": "object", "name": "prop_am_evac_chair_01a", "model": "0x0000000000000001",
      "position": [100, 206, 1.5], "rotation": [0, 0, 0],
      "attached": { "to": 1, "bone": 0, "offset": [0, 0, 1.5], "rotation": [0, 0, 0] }
    }
  ]
}
```

(The second model key is made up. The real ones are the MurmurHash3 x64_128 of the lower-case name, low 64 bits.)

| Field of a thing | |
|---|---|
| `id` | Whole number above 0, used once in the file |
| `kind` | `object`, `vehicle`, `ped` |
| `model` | What is spawned. `name` is for people |
| `label`, `group` | The player's own name for it, and its group |
| `lod` | Draw distance in metres; left out: the game's own |
| `attached.to` | The `id` of another thing in the file. No circles |
| `vehicle.parts` | Every part. When it is there, parts that aren't listed are taken off |
| `vehicle.handling` | `{ "0x<field>": value }`, only what was changed |
| `ped.behaviour` | See `kBehaviourNames` in `src/core/scene.cpp` |
| `ped.outfit` | `model`, `pieces` (24 hex digits each), `body` |
| `ped.scenario`, or `ped.animDict` with `ped.animClip` | What it does |
| `ped.weapon` | |

`world` can also have `clockPaused`, `timeScale`, `traffic`, `pedestrians`, `rain`, `wind`, `waves`, `timecycle`, `timecycleStrength`. What is left out isn't changed.

Limits: 2,000 things. A file is refused as a whole, with the reason, when the format or version is wrong, a number is out of range, a key isn't hex, an id is used twice, or an attachment goes nowhere or in a circle. Fields it doesn't know are ignored. A later change that old versions can't read raises `version`.

## The others

```json
{ "format": "spooner-vi-vehicle", "version": 1, "model": "0x...", "name": "banshee", "vehicle": { } }
{ "format": "spooner-vi-outfit",  "version": 1, "outfit": { "model": "0x...", "modelName": "", "pieces": [] } }
{ "format": "spooner-vi-world",   "version": 1, "world": { } }
{ "format": "spooner-vi-place",   "version": 1, "position": [0, 0, 0], "heading": 0 }
```
