# Architecture

```
src/core      no game, no Windows UI: maths, JSON, scene format, catalogs, saves, keys, settings
src/ui        the menu's model (menu) and how it is drawn (view) on a Canvas
src/host      the game and its host as the rest sees them: IGame, native calls, what works here
src/game      everything that calls the game: things placed, world, flying, model change, jobs, drawing
src/modules   the fifteen menus, one class each
src/app       owns all of it and runs the frame
src/plugin    the two script fibers, the keys and the unloading, whoever loads it
src/host/vicehook   the adapter: DllMain, and IGame on ViceHook's functions
```

A layer only uses the ones above it in this list. `core` and `ui` run in the unit tests as they are.

## The host

```
runtime (VODKA, larp, Tequila, VIctory ...)     loads a mods folder, or VISE's stand-in DLL
  plugin host (ViceHook, or VISE's ViceHook.dll)
    adapter   src/host/vicehook/adapter.cpp     the only file that includes the SDK
      IGame   src/host/igame.h                  what the core may ask of a host
        core  src/app, src/modules, src/game    never knows which host it is
```

- **`host()`** is the `IGame` in use. It has the calls that aren't natives: spawning, drawing, clothes, handling and so on. A call the host lacks does nothing and returns what a refusal returns.
- **Natives** go through `native::call` (`src/host/native.h`). `scripts\gen-natives.ps1` makes the wrappers for the names the source uses, and stops on a name the SDK doesn't have. One that this game lacks is skipped.
- **`compat()`** (`src/host/compat.h`) says what works here. A `Cap` is a feature and the calls it needs. `compat().why(cap)` is the reason it's off, or empty. Menus use `.unless(needs(Cap::Gravity))`.
- **`runtimes.cpp`** has what is known about runtimes: how to tell them, and their keys. Only the first choice of keys and the texts depend on it.

`build.ps1` compiles everything but the adapter without the SDK in reach, so a call past `IGame` doesn't compile. The adapter imports 16 functions by name and looks up the others with `GetProcAddress`: Windows refuses a whole DLL when one import is missing.

### Adding an adapter

Only for a host that doesn't offer ViceHook's functions, such as ScriptHook VI alone.

1. Write `src/host/<name>/adapter.cpp`: a class that implements `IGame`, and that host's entry point. It calls `setHost`, then `plugin::attach`, and starts `menuFiber` and `jobFiber` as two scripts, passes keys to `plugin::key`, and calls `plugin::unload` and `detach`.
2. Return `FeatureMissing` from `feature()` for what the host lacks. The menus follow by themselves.
3. Build it in `build.ps1` as a file of its own, and run it in that host's code in `test-hosts.ps1`.
4. Add its row to [COMPATIBILITY.md](COMPATIBILITY.md), with only what was tested.

## A frame

The host runs two fibers of ours. The **menu fiber** handles the keys pressed since the last frame, holds what has to be held (weather, density, flight), lets each module tick and draw, then draws the menu. The **job fiber** runs one job at a time from `Jobs`.

Anything that waits belongs in a job: spawning, giving weapons, changing clothes, attaching, screen looks. A callback of a menu option must not wait. Between two waits of a job the menu fiber runs, so a job finds things again by id and keeps no pointer into the list of things.

On unload, `App::stop` puts everything back and must not wait.

## Things

`Things` (src/game/things.h) is the one list of what was placed. VEHICLE, PED, OBJECT SPOONER and SCENE BUILDER are four views of it. A `Thing` is a `Placed` (what a save holds) and the game's handle. Angles are degrees in `Placed` and in the menu; `src/game/game.cpp` turns them into the game's radians and back, and nothing else does.

## Adding a menu

1. Write a class in `src/modules`:

   ```cpp
   class Fireworks : public Module {
       const char* title() const override { return "Fireworks"; }
       const char* help() const override { return "Under the title on the first page"; }
       void build(App& app, Page& page) override {
           page.action("fireworks.fire", "Fire", [] { FIRE::ADD_EXPLOSION(game::out(game::ahead(game::me(), 20)), 2, 1, TRUE, FALSE, 0); })
               .tip("Shown under the menu");
       }
   };
   std::unique_ptr<Module> makeFireworks() { return std::make_unique<Fireworks>(); }
   ```
2. Name it in `modules.h` and add it to the list in `modules.cpp`.

Search, hotkeys and the smoke test find its options by themselves. An id (`fireworks.fire`) must be unique and stay the same, as hotkeys are saved by it. `Page::live` makes a page that fills itself each time it opens. `.unless` gives the reason an option can't be used now.

Other plugins can add pages without touching this code: what they register with ViceHook's `menuPageAdd` shows under Settings > Plugins.

## Rules

- Nothing outside `src/host` may know the host or the runtime. Ask `compat()` what works.
- Natives only from the SDK's `natives.h`. If something isn't there, it goes in [FEATURES.md](FEATURES.md) under "Not possible now", not in the menu.
- Check what a file says before giving it to the game (`fromJson` in `src/core/scene.cpp`).
- What a feature changes, its module or `World` changes back on unload.
