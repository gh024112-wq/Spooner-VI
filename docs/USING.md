# Using SPOONER-VI

## Keys

| Key | |
|---|---|
| F3 | Open and close (F11 in a runtime that uses F3, such as VIctory) |
| Up, Down, Page Up, Page Down | Move |
| Enter | Use the option, or type its value |
| Left, Right | Change the value; star a name in a list |
| Backspace | Back |
| Tab | Search: everything from the first page, that list from a list |
| F2 (or F11, F6) | Give the option a hotkey. Then press the keys, or Backspace to take the hotkey away |

The number pad works too: 8 2 4 6, 5 to use, 0 to go back. All of these can be changed in Settings > Menu keys.

In a box you type in, the old text is selected: typing replaces it. Press an arrow key first to add to it. Ctrl+V pastes.

## Object Spooner

**Spawn an object** has every shelf of objects. The new one is placed in front of you, on the ground and frozen; Spawn settings changes that.

**Selected** is the thing you are working on. Its page moves and turns it by the step you choose, or to a number you type. **Move along** picks the world's axes or its own. An attached thing moves on what it is attached to.

**Build mode** hides you and flies the camera. Point the cross at something:

| Key | |
|---|---|
| E | Pick up, put down |
| Q, R | Turn it (Shift: slowly) |
| Wheel | Nearer, farther |
| T | Snap to what you aim at, or hang in the air |
| Z | Make it level |
| C, X | Copy, delete |
| G | Freeze or let move |
| F | Open its page |
| W A S D, Space, Ctrl, Shift | Fly, up, down, fast |

**Groups** move, turn, copy and save several things as one.

Things the map itself is made of mostly can't be picked up: the game gives mods no handle for them. Cars, peds and some objects can be taken over. They are let go, not deleted, when the mod unloads.

## Scenes

Everything you spawn from any menu is in the scene. **Scene Builder > Save the scene** writes it to one file: places, groups, attachments, paint and parts, clothes, what the peds do, and the time, weather and world settings if you want them.

**Load it where it was** puts it back in the same place: be near it, as the game only keeps what is near you. **Load it in front of me** moves the whole scene to you and turns it your way.

To share a scene, use **Export it** and send the file from `SpoonerVI\exports`. To use someone's, put it in `SpoonerVI\imports` and open **Import**. A scene file is only data: it is checked, and refused with a reason when something in it is wrong.

The game takes 98 vehicles and 120 peds from all mods together. Diagnostics shows how many are used.

## Files

In `SpoonerVI`, beside the plugin:

| | |
|---|---|
| `settings.json` | Settings, hotkeys, stars |
| `saves\scenes`, `objects`, `vehicles`, `outfits`, `worlds`, `places` | One `.json` for each save. What you delete goes to `deleted` in the same folder |
| `exports`, `imports` | Scenes to give and to take |
| `catalog` | The lists of names |

## When the mod unloads

ViceHook reloads its plugins with Insert, VISE with the key in its `ViceHook.ini`. SPOONER-VI then deletes what it spawned and puts back gravity, time, weather, your visibility and your character. Save your scene first.
