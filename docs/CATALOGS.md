# The lists in `SpoonerVI\catalog`

Plain text, UTF-8, read when the mod starts. You can add to them.

```
# a comment
@Shelf/Group        starts a group; "Shelf/" can be left out
name                an entry
name<TAB>extra      an entry with more to it
```

| File | `extra` |
|---|---|
| `vehicles`, `peds`, `props` | Nothing, or the model's key as `0x` and 16 digits when it isn't the hash of the name |
| `looks` (paint, tint, parts) | The part's key |
| `weapons` | The weapon's key, then `<TAB>every` if "Give every weapon" gives it |
| `scenarios` | The scenario's key, then `<TAB>animal` |
| `animations` | The set's clips, with `|` between them |
| `places` | x, y, z with tabs between them |
| `weather`, `timecycles` | Nothing |

An add-on model from a mod: put its name in `vehicles.tsv` under a group of your own, such as `@Add-ons`.

A file that can't be read is named in Settings > Diagnostics, with the line. The rest of the mod still works.

The shipped lists come from ViceMenu's, for game build 1.0.2.1: see [THIRD-PARTY.md](../THIRD-PARTY.md). `scripts\gen-catalog.ps1` makes them again.
