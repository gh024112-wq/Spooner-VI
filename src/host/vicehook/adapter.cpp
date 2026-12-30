// The adapter for every host with ViceHook's plugin interface: ViceHook itself and VISE's ViceHook bridge.
//
// How it is loaded. The .asi imports a small set of calls that such hosts have had for long (the ones used by plain name
// below). That import is what VISE recognises a ViceHook plugin by, and it makes a load with no host fail in Windows,
// before any code of ours runs: a runtime that loads every file of its mods folder by name (Tequila) may try the .asi
// first, and the host loads it again later. Every other call is looked up by name when it is first used, so a host that
// lacks one still runs all the rest. An import of all of them would stop the whole plugin for one missing call.
#pragma warning(push, 0)
#include "main.h"
#pragma warning(pop)

#include <cstddef>
#include <mutex>
#include <set>
#include <string>

#include "core/text.h"
#include "host/igame.h"
#include "plugin.h"

namespace {

HMODULE g_self;

// The host the imports went to: with two DLLs of that name loaded, the name alone would not say which.
HMODULE hostModule() {
    static HMODULE m = [] {
        HMODULE h = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&::getHookVersion), &h);
        return h;
    }();
    return m;
}
FARPROC look(const char* name) { return GetProcAddress(hostModule(), name); }

// One line in the log for each call the host turns out not to have.
void lacking(const char* name) {
    static std::mutex m;
    static std::set<std::string> said;
    const std::lock_guard lock(m);
    if (said.insert(name).second) ::logLine((std::string("[SPOONER-VI] this host has no ") + name + ": what needs it is off").c_str());
}

// The core's structures are the SDK's under other names.
#define SAME(ours, theirs) static_assert(sizeof(sv::ours) == sizeof(::theirs) && alignof(sv::ours) >= alignof(::theirs))
SAME(Entity, Entity);
SAME(Vector3, Vector3);
SAME(Mouse, VhMouse);
SAME(RayHit, VhRayHit);
SAME(WornPiece, VhWornPiece);
SAME(WornPieceKey, VhWornKey);
SAME(BodyControl, VhBodyControl);
SAME(Ammo, VhAmmo);
SAME(PluginItem, VhMenuItem);
#undef SAME
static_assert(offsetof(sv::Mouse, wheel) == offsetof(::VhMouse, wheel) && offsetof(sv::RayHit, entity) == offsetof(::VhRayHit, entity));
static_assert(offsetof(sv::WornPieceKey, hasKey) == offsetof(::VhWornKey, hasKey) && offsetof(sv::Ammo, total) == offsetof(::VhAmmo, total));
static_assert(offsetof(sv::PluginItem, link) == offsetof(::VhMenuItem, link) && offsetof(sv::PluginItem, value) == offsetof(::VhMenuItem, value));
static_assert(sv::NearPeds == VH_WORLD_PEDS && sv::NearVehicles == VH_WORLD_VEHICLES && sv::NearObjects == VH_WORLD_OBJECTS);
static_assert(sv::BlockKeyboard == VH_BLOCK_KEYBOARD && sv::BlockMouse == VH_BLOCK_MOUSE);
static_assert(sv::RayAll == VH_RAY_ALL && sv::RayThroughGlass == VH_RAY_THROUGH_GLASS);
static_assert(sv::ItemAction == VH_ITEM_ACTION && sv::ItemToggle == VH_ITEM_TOGGLE && sv::ItemChoice == VH_ITEM_CHOICE &&
              sv::ItemSlider == VH_ITEM_SLIDER && sv::ItemLink == VH_ITEM_LINK && sv::ItemInfo == VH_ITEM_INFO);
static_assert(sv::HandlingMass == VH_HANDLING_MASS && sv::HandlingSpeedCap == VH_HANDLING_SPEED_CAP && sv::HandlingTurnCap == VH_HANDLING_TURN_CAP &&
              sv::HandlingUpshift == VH_HANDLING_UPSHIFT && sv::HandlingGrip == VH_HANDLING_GRIP && sv::HandlingBrakeForce == VH_HANDLING_BRAKE_FORCE &&
              sv::HandlingTractionBias == VH_HANDLING_TRACTION_BIAS && sv::HandlingWheelspin == VH_HANDLING_LOW_SPEED_TRACTION_LOSS &&
              sv::HandlingSteeringLock == VH_HANDLING_STEERING_LOCK && sv::HandlingHandbrake == VH_HANDLING_HANDBRAKE_FORCE &&
              sv::HandlingBrakeBias == VH_HANDLING_BRAKE_BIAS);

// A call the host may lack: NAME with PARAMS, passed on as ARGS; OTHERWISE is what a refusal returns.
#define HOST_CALL(R, name, PARAMS, ARGS, OTHERWISE)                   \
    R name PARAMS override {                                         \
        static const auto f = reinterpret_cast<R(*) PARAMS>(look(#name)); \
        if (f) return f ARGS;                                        \
        lacking(#name);                                              \
        return OTHERWISE;                                            \
    }
// The same for the calls that also take the plugin's module.
#define HOST_CALL_WITH_MODULE(R, name, PARAMS, TYPES, ARGS, OTHERWISE)     \
    R name PARAMS override {                                         \
        static const auto f = reinterpret_cast<R(*) TYPES>(look(#name)); \
        if (f) return f ARGS;                                        \
        lacking(#name);                                              \
        return OTHERWISE;                                            \
    }

namespace core = sv;

class ViceHookGame final : public sv::IGame {
    using Entity = core::Entity;
    using Ped = core::Ped;
    using Vehicle = core::Vehicle;
    using Object = core::Object;
    using Vector3 = core::Vector3;

    core::HostInfo info() override {
        core::HostInfo i;
        // Only VISE's ViceHook.dll exports this, for VISE itself to set it up.
        i.name = look("vise_compat_vicehook_init") ? "VISE's ViceHook bridge" : "ViceHook";
        i.version = ::getHookVersion();
        i.build = ::getGameVersion();
        char text[256] = {};
        if (const auto f = reinterpret_cast<int (*)(char*, int)>(look("getGameBuildName")); f && f(text, sizeof text) > 0) i.buildName = text;
        text[0] = 0;
        if (const auto f = reinterpret_cast<int (*)(char*, int)>(look("getLayerName")); f && f(text, sizeof text) > 0) i.layer = text;
        std::wstring path(32768, L'\0');
        path.resize(GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size())));
        i.program = core::narrow(path.substr(path.find_last_of(L"\\/") + 1));
        return i;
    }
    core::Feature feature(const char* call) override {
        if (!look(call)) return core::FeatureMissing;
        static const auto f = reinterpret_cast<int (*)(const char*)>(look("getHookFeature"));
        const int is = f ? f(call) : -1;
        return is == 1 ? core::FeatureWorks : is == 0 ? core::FeatureNotHere : core::FeatureUnknown;
    }
    BOOL nativeExists(uint64_t id) override { return ::nativeExists(id); }
    void native(uint64_t id, const uint64_t* args, int n, uint64_t result[2]) override {
        ::nativeInit(id);
        for (int i = 0; i < n; i++) ::nativePush64(args[i]);
        if (const uint64_t* r = ::nativeCall()) result[0] = r[0], result[1] = r[1];
    }
    void wait(DWORD ms) override { ::scriptWait(ms); }
    void showNotification(const char* s) override { ::showNotification(s); }
    void logLine(const char* s) override { ::logLine(s); }
    void drawRect(float x, float y, float w, float h, uint32_t c) override { ::drawRect(x, y, w, h, c); }

    HOST_CALL(BOOL, keyIsDown, (int vk), (vk), FALSE)
    HOST_CALL(int, keyToText, (DWORD vk, char* out, int cap), (vk, out, cap), 0)
    HOST_CALL(BOOL, getMouseState, (core::Mouse* out), (out), FALSE)
    HOST_CALL(void, blockGameInput, (uint32_t what), (what), void())
    HOST_CALL(void, blockGameKey, (int vk), (vk), void())
    HOST_CALL_WITH_MODULE(int, inputOwnerPush, (const char* name, uint32_t block), (HMODULE, const char*, uint32_t), (g_self, name, block), -1)
    HOST_CALL(BOOL, inputOwnerPop, (int id), (id), FALSE)

    HOST_CALL(void, drawGradient, (float x, float y, float w, float h, uint32_t from, uint32_t to, int across, float radius, float line),
             (x, y, w, h, from, to, across, radius, line), void())
    HOST_CALL(void, drawBlur, (float x, float y, float w, float h, float strength, uint32_t tint), (x, y, w, h, strength, tint), void())
    HOST_CALL(void, clipBegin, (float x, float y, float w, float h), (x, y, w, h), void())
    HOST_CALL(void, clipEnd, (), (), void())
    HOST_CALL(void, drawText, (const char* s, float x, float y, float size, uint32_t c, int align), (s, x, y, size, c, align), void())
    HOST_CALL(void, drawTextFont, (const char* s, float x, float y, float size, uint32_t c, int align, int font), (s, x, y, size, c, align, font), void())
    HOST_CALL(int, createFont, (const char* family, int weight, BOOL italic), (family, weight, italic), -1)
    HOST_CALL(float, getTextWidthFont, (const char* s, float size, int font), (s, size, font), 0.f)

    HOST_CALL(BOOL, spawnObject, (uint64_t model, Vector3 at, Object* out), (model, at, out), FALSE)
    HOST_CALL(BOOL, spawnVehicle, (uint64_t model, Vector3 at, float heading, Vehicle* out), (model, at, heading, out), FALSE)
    HOST_CALL(BOOL, spawnPed, (uint64_t model, Vector3 at, float heading, Ped* out), (model, at, heading, out), FALSE)
    HOST_CALL(BOOL, scriptSpawnCount, (int kind, int* count, int* limit), (kind, count, limit), FALSE)
    HOST_CALL(BOOL, entityOwnerSet, (Entity e, const char* owner), (e, owner), FALSE)
    HOST_CALL(int, worldGetNear, (int kind, const Vector3* at, float radius, Entity* out, int cap), (kind, at, radius, out, cap), -1)
    HOST_CALL(int, raycast, (const Vector3* from, const Vector3* to, int flags, Entity ignore, int options, core::RayHit* hit),
             (from, to, flags, ignore, options, hit), -1)
    HOST_CALL(BOOL, worldToScreen, (const Vector3* at, float* x, float* y), (at, x, y), FALSE)

    HOST_CALL(int, getVehicleParts, (Vehicle v, uint32_t* out, int cap), (v, out, cap), -1)
    HOST_CALL(BOOL, addVehiclePart, (Vehicle v, uint32_t part), (v, part), FALSE)
    HOST_CALL(BOOL, removeVehiclePart, (Vehicle v, uint32_t part), (v, part), FALSE)
    HOST_CALL(int, vehicleModFits, (Vehicle v, uint32_t part), (v, part), -1)
    HOST_CALL(BOOL, vehiclePaintNearest, (Vehicle v, int slot, uint32_t rgb, uint32_t* part, uint32_t* colour, float* distance),
             (v, slot, rgb, part, colour, distance), FALSE)
    HOST_CALL(BOOL, vehiclePlateGet, (Vehicle v, char* out, int cap), (v, out, cap), FALSE)
    HOST_CALL(BOOL, vehiclePlateSet, (Vehicle v, const char* text), (v, text), FALSE)
    HOST_CALL(BOOL, vehicleHandlingGet, (Vehicle v, uint32_t field, float* out), (v, field, out), FALSE)
    HOST_CALL(BOOL, vehicleHandlingSet, (Vehicle v, uint32_t field, float value), (v, field, value), FALSE)
    HOST_CALL(void, vehicleHandlingReset, (Vehicle v), (v), void())

    HOST_CALL(BOOL, giveWeapon, (Ped p, uint32_t weapon), (p, weapon), FALSE)
    HOST_CALL(int, pedAmmo, (Ped p, core::Ammo* out, int cap), (p, out, cap), -1)
    HOST_CALL(BOOL, pedAmmoSet, (Ped p, uint32_t weapon, int rounds, int total), (p, weapon, rounds, total), FALSE)
    HOST_CALL(uint32_t, outfitSave, (Ped p), (p), 0)
    HOST_CALL(BOOL, outfitApply, (Ped p, uint32_t outfit), (p, outfit), FALSE)
    HOST_CALL(void, outfitRelease, (uint32_t outfit), (outfit), void())
    HOST_CALL(int, pedWorn, (Ped p, core::WornPiece* out, int cap), (p, out, cap), -1)
    HOST_CALL(int, pedWornKeys, (Ped p, core::WornPieceKey* out, int cap), (p, out, cap), -1)
    HOST_CALL(BOOL, pedWornEquip, (Ped p, const uint8_t* key), (p, key), FALSE)
    HOST_CALL(BOOL, pedWornRemove, (Ped p, uint32_t item), (p, item), FALSE)
    HOST_CALL(int, pedBody, (Ped p, core::BodyControl* out, int cap), (p, out, cap), -1)
    HOST_CALL(BOOL, pedBodySet, (Ped p, uint32_t id, float value), (p, id, value), FALSE)

    HOST_CALL_WITH_MODULE(BOOL, gravitySet, (float strength), (HMODULE, float), (g_self, strength), FALSE)
    HOST_CALL_WITH_MODULE(BOOL, gravityReset, (), (HMODULE), (g_self), FALSE)
    HOST_CALL(float, gravityGet, (), (), 0.f)
    HOST_CALL(BOOL, timecycleSet, (uint32_t modifier, float strength), (modifier, strength), FALSE)
    HOST_CALL(void, timecycleClear, (), (), void())
    HOST_CALL(uint32_t, holdGameSaves, (DWORD ms), (ms), 0xFFFFFFFFu)
    HOST_CALL(BOOL, holdPauseSave, (DWORD ms, const char* why), (ms, why), FALSE)
    HOST_CALL(int, autosaveRunning, (), (), -1)

    HOST_CALL(int, menuPageList, (int* ids, int cap), (ids, cap), 0)
    HOST_CALL(int, menuPageInfo, (int page, char* title, int cap), (page, title, cap), -1)
    HOST_CALL(int, menuItemInfo, (int page, int item, core::PluginItem* out, char* label, int labelCap, char* options, int optionsCap),
             (page, item, out, label, labelCap, options, optionsCap), -1)
    HOST_CALL(BOOL, menuItemUse, (int page, int item, int value), (page, item, value), FALSE)
};

void onKey(DWORD vk, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL up) { sv::plugin::key(vk, up != FALSE, wasDown != FALSE); }

}  // namespace

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    static ViceHookGame game;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        g_self = module;
        sv::setHost(&game);
        sv::plugin::attach(module);
        ::scriptRegister(module, sv::plugin::menuFiber);
        ::scriptRegisterAdditionalThread(module, sv::plugin::jobFiber);
        ::keyboardHandlerRegister(onKey);
        ::unloadHandlerRegister(module, sv::plugin::unload);
    } else if (reason == DLL_PROCESS_DETACH) {
        ::keyboardHandlerUnregister(onKey);
        ::scriptUnregister(module);
        sv::plugin::detach();
    }
    return TRUE;
}
