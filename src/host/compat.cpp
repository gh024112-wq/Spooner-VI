#include "host/compat.h"

#include <algorithm>
#include <set>

#include "core/text.h"
#include "host/natives.gen.h"

namespace sv {
namespace {
IGame* g_host;
std::vector<uint64_t> g_left;  // sorted
}  // namespace

IGame& host() { return *g_host; }
void setHost(IGame* game) { g_host = game; }

bool native::left(uint64_t id) { return !g_left.empty() && std::binary_search(g_left.begin(), g_left.end(), id); }

const std::vector<CapInfo>& capabilities() {
    static const std::vector<CapInfo> all = {
        {Cap::SpawnObjects, "Spawning objects", {"spawnObject"}},
        {Cap::SpawnVehicles, "Spawning vehicles", {"spawnVehicle"}},
        {Cap::SpawnPeds, "Spawning peds", {"spawnPed"}},
        {Cap::Weapons, "Giving weapons", {"giveWeapon"}},
        {Cap::Ammo, "Filling ammunition", {"pedAmmo", "pedAmmoSet"}},
        {Cap::Parts, "Vehicle parts", {"getVehicleParts", "addVehiclePart", "removeVehiclePart"}},
        {Cap::Paint, "Paint by colour", {"vehiclePaintNearest", "addVehiclePart"}},
        {Cap::Plates, "Number plates", {"vehiclePlateGet", "vehiclePlateSet"}},
        {Cap::Handling, "Handling", {"vehicleHandlingGet", "vehicleHandlingSet", "vehicleHandlingReset"}},
        {Cap::ReadClothes, "Reading clothes", {"pedWorn", "pedWornKeys"}},
        {Cap::WearClothes, "Putting clothes on", {"pedWornKeys", "pedWornEquip", "pedWornRemove"}},
        {Cap::Outfits, "Copying outfits", {"outfitSave", "outfitApply", "outfitRelease"}},
        {Cap::ReadBody, "Reading body shape", {"pedBody"}},
        {Cap::BodyShape, "Body shape", {"pedBody", "pedBodySet"}},
        {Cap::Gravity, "Gravity", {"gravityGet", "gravitySet", "gravityReset"}},
        {Cap::ScreenLooks, "Screen looks", {"timecycleSet", "timecycleClear"}},
        {Cap::Aiming, "Aiming at things", {"raycast"}},
        {Cap::Near, "Finding things near", {"worldGetNear"}},
        {Cap::ChangeModel, "Change model (holding saves)", {"spawnPed", "holdGameSaves", "holdPauseSave", "autosaveRunning"}},
    };
    return all;
}

Compat& compat() {
    static Compat one;
    return one;
}

void Compat::start() {
    *this = {};
    host = sv::host().info();
    runtime = findRuntime(host.program, host.layer);
    build = findBuild(host.build);
    g_left.clear();
    std::set<uint64_t> gone;
    for (const native::Name& n : kNativesUsed)
        if (!sv::host().nativeExists(n.id)) missing.push_back(n.name), gone.insert(n.id);
    g_left.assign(gone.begin(), gone.end());
}

Feature Compat::state(Cap c) {
    Known& k = known_[static_cast<int>(c)];
    const unsigned long long now = GetTickCount64();
    if (k.at && now - k.at < 1000) return k.state;
    k = {FeatureWorks, std::max(now, 1ull)};
    for (const CapInfo& i : capabilities())
        if (i.cap == c)
            for (const char* call : i.calls) k.state = std::min(k.state, sv::host().feature(call));
    return k.state;
}

std::string Compat::why(Cap c) {
    switch (state(c)) {
    case FeatureMissing: return hostText() + " does not have this";
    case FeatureNotHere: return "Not available on this version of the game";
    default: return {};  // it works, or the host doesn't say: trying is safe, a refusal is told
    }
}

std::string Compat::hostText() const {
    return format("%s %u.%u.%u", host.name.c_str(), host.version >> 16, host.version >> 8 & 0xFF, host.version & 0xFF);
}

std::string Compat::buildText() const {
    if (build) return build->name;
    if (!host.build) return "a build the host can't tell";
    return host.buildName.empty() ? format("unknown build %u", host.build) : format("%s (%u)", host.buildName.c_str(), host.build);
}

std::string Compat::report() {
    std::string s = format("runs in %s (%s), %s, game: %s%s", host.program.empty() ? "?" : host.program.c_str(),
        runtime ? runtime->name : "a runtime SPOONER-VI does not know", hostText().c_str(), buildText().c_str(), build ? "" : ", not one SPOONER-VI knows");
    for (const CapInfo& i : capabilities())
        if (const std::string no = why(i.cap); !no.empty()) s += "\n" + std::string(i.title) + ": " + no;
    for (size_t i = 0; i < missing.size(); i++) s += (i ? ", " : "\nnatives this game does not have: ") + missing[i];
    return s;
}

}  // namespace sv
