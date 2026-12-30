// What works where SPOONER-VI is running: the runtime, the game's build, and each feature that needs more than a native.
// Modules ask why(Cap) and show the answer; nothing is assumed to work because of the host's version number.
#pragma once
#include <string>
#include <vector>

#include "host/native.h"
#include "host/runtimes.h"

namespace sv {

enum class Cap {
    SpawnObjects, SpawnVehicles, SpawnPeds, Weapons, Ammo, Parts, Paint, Plates, Handling, ReadClothes, WearClothes, Outfits,
    ReadBody, BodyShape, Gravity, ScreenLooks, Aiming, Near, ChangeModel, Count
};
struct CapInfo { Cap cap; const char* title; std::vector<const char*> calls; };  // it needs every one of CALLS
const std::vector<CapInfo>& capabilities();

class Compat {
public:
    // Reads the host and the game. On a script fiber, once the player is in the world.
    void start();

    HostInfo host;
    const Runtime* runtime = nullptr;   // nullptr = one we don't know
    const GameBuild* build = nullptr;   // nullptr = one we don't know: SPOONER-VI holds back until the player says so
    std::vector<std::string> missing;   // natives it uses that this game does not have

    Feature state(Cap c);               // the worst of its calls; asked again after a second, as a host can find more later
    std::string why(Cap c);             // why it can't be used, "" when it can
    std::string hostText() const;       // "ViceHook 0.38.0"
    std::string buildText() const;
    std::string report();               // all of it as lines, for the log

private:
    struct Known { Feature state = FeatureUnknown; unsigned long long at = 0; };
    Known known_[static_cast<int>(Cap::Count)];
};
Compat& compat();

}  // namespace sv
