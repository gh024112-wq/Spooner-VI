#define VICEHOOK_BUILDING
#include "sim.h"

#include <objidl.h>
#pragma warning(push, 0)
#include <gdiplus.h>
#pragma warning(pop)

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <unordered_map>

#include "core/math.h"
// The calls get no dllexport: a .def file lists the ones this build of the stand-in has.
#define __declspec(x)
#include "main.h"
#undef __declspec
#undef VH_API
#define VH_API extern "C"

namespace {

struct SimName { uint64_t id; const char* name; };
#include "names.inc"  // from ViceHook's SDK: every native's id and name

sim::State g;
sim::Config g_config;
struct Script { void (*main)(); LPVOID fiber = nullptr; ULONGLONG wake = 0; bool done = false; };
std::vector<Script*> g_scripts;
Script* g_now = nullptr;
LPVOID g_runner = nullptr;
ULONGLONG g_clock = 1000;
bool g_unloading = false;
std::vector<KeyboardHandler> g_handlers;
std::vector<void (*)()> g_unloads;
HMODULE g_plugin = nullptr;
uint64_t g_next = 0x1000;

void error(const std::string& s) {
    if (g.errors.size() < 200) g.errors.push_back(s);
}
bool onScript(const char* what, bool waits = false) {
    if (g_now && !g_unloading) return true;
    if (g_unloading && !waits) return true;
    error(std::string(what) + (g_unloading ? " waits, and was called while unloading" : " was called off a script fiber"));
    return false;
}
void WINAPI fiber(void* p) {
    auto* s = static_cast<Script*>(p);
    s->main();
    s->done = true;
    for (;;) SwitchToFiber(g_runner);
}

sim::Thing* get(Entity e) {
    const auto it = g.things.find(e.a);
    return it != g.things.end() && it->second.handle == e ? &it->second : nullptr;
}
sv::Vec3 v3(const Vector3& v) { return {v.x, v.y, v.z}; }
Vector3 v3(const sv::Vec3& v) { return {v.x, v.y, v.z}; }
// Where a thing is, with what it is attached to or sits in.
sv::Transform placeOf(const sim::Thing& t) {
    if (const sim::Thing* on = get(t.on)) return sv::toWorld(placeOf(*on), {v3(t.off), v3(t.offRot)});
    if (const sim::Thing* car = get(t.car)) return placeOf(*car);
    return {v3(t.pos), v3(t.rot)};
}

Entity make(int kind, uint64_t model, Vector3 pos, float heading, bool ours) {
    sim::Thing t;
    t.handle = {g_next++, 0x55};
    t.kind = kind, t.model = model, t.pos = pos, t.rot.z = heading, t.ours = ours, t.madeAt = g.tick;
    if (kind == VH_WORLD_VEHICLES) t.parts = {0x1E999670, 0xB0A8AB70, 0x1A4F9A66};
    if (kind == VH_WORLD_PEDS) {
        for (uint8_t i = 1; i <= 3; i++) t.worn.push_back({i, static_cast<uint8_t>(model), 3, 4, 5, 6, 7, 8, 0x10, 10, 11, 0xFF});
        t.body = {{0x11111111, 0.f}, {0x22222222, 0.5f}};
    }
    g.things[t.handle.a] = t;
    return t.handle;
}

int featureOf(const std::string& call) {
    const auto it = g_config.feature.find(call), rest = g_config.feature.find("");
    return it != g_config.feature.end() ? it->second : rest != g_config.feature.end() ? rest->second : 1;
}
#define REFUSE_WHEN_OFF(result) if (featureOf(__func__) == 0) return result

// ---- Natives -------------------------------------------------------------------------------------------------------

uint64_t g_id = 0;
std::vector<uint64_t> g_args;
alignas(16) uint64_t g_ret[4];

struct Args {
    const char* name;
    size_t at = 0;
    uint64_t cell() {
        if (at >= g_args.size()) { error(std::string(name) + " got too few arguments"); return 0; }
        return g_args[at++];
    }
    int i() { return static_cast<int>(cell()); }
    float f() { const uint64_t c = cell(); float v; std::memcpy(&v, &c, 4); if (!std::isfinite(v)) error(std::string(name) + " got a number that isn't one"); return v; }
    Vector3 v() { uint64_t c[2] = {cell(), cell()}; Vector3 r; std::memcpy(&r, c, 16); if (!v3(r).finite()) error(std::string(name) + " got a place that isn't one"); return r; }
    Entity e() { const uint64_t a = cell(), b = cell(); return {a, b}; }
    // The entity it is about: has to be there.
    sim::Thing& t() {
        const Entity x = e();
        if (sim::Thing* p = get(x)) return *p;
        error(std::string(name) + (x.valid() ? " got an entity that is gone" : " got no entity"));
        static sim::Thing nothing;
        nothing = {};
        return nothing;
    }
    void rest(size_t n) { for (size_t k = 0; k < n; k++) cell(); }
};
template <typename T> void give(const T& v) { static_assert(sizeof(T) <= 16); std::memset(g_ret, 0, sizeof g_ret); std::memcpy(g_ret, &v, sizeof v); }

using Fn = std::function<void(Args&)>;
std::unordered_map<uint64_t, std::pair<const char*, Fn>>& table() {
    static std::unordered_map<uint64_t, std::pair<const char*, Fn>> natives = [] {
        std::unordered_map<uint64_t, std::pair<const char*, Fn>> m;
        for (const SimName& n : kNativeNames) m[n.id] = {n.name, nullptr};
        auto on = [&](const char* name, Fn f) {
            for (const SimName& n : kNativeNames)
                if (!std::strcmp(n.name, name)) return void(m[n.id].second = std::move(f));
            error(std::string("no native has the name ") + name);
        };
        on("PLAYER::PLAYER_PED_ID", [](Args&) { give(g.player); });
        on("PLAYER::GET_PLAYER_WANTED_LEVEL", [](Args& a) { a.t(); give(g.wanted); });
        on("PLAYER::CLEAR_PLAYER_WANTED_LEVEL", [](Args& a) { a.t(); g.wanted = 0; });
        on("PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL", [](Args& a) { a.t(); a.i(); g.wanted = std::min(5, g.maxWanted); });
        on("PLAYER::SET_MAX_WANTED_LEVEL", [](Args& a) { g.maxWanted = a.i(); });
        on("PLAYER::GET_MAX_WANTED_LEVEL", [](Args&) { give(g.maxWanted); });
        on("PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT", [](Args& a) {
            a.i();
            auto* to = reinterpret_cast<Entity*>(a.cell());
            if (reinterpret_cast<uintptr_t>(to) & 15) error("a pointer given to a native is not on 16 bytes");
            *to = g.aimed;
            give(g.aimed.valid() ? 1 : 0);
        });
        on("PED::IS_PED_SHOOTING", [](Args& a) { a.t(); give(g.shooting ? 1 : 0); });
        on("PED::IS_PED_JUMPING", [](Args& a) { a.t(); give(g.jumping ? 1 : 0); });
        on("ENTITY::DOES_ENTITY_EXIST", [](Args& a) { give(get(a.e()) ? 1 : 0); });
        on("ENTITY::GET_ENTITY_MODEL", [](Args& a) { give(a.t().model); });
        on("ENTITY::GET_ENTITY_COORDS", [](Args& a) { const sim::Thing& t = a.t(); a.i(); give(v3(placeOf(t).pos)); });
        on("ENTITY::GET_ENTITY_ROTATION", [](Args& a) { const sim::Thing& t = a.t(); if (a.i() != 2) error("rotation order is not 2"); give(v3(placeOf(t).rot)); });
        on("ENTITY::GET_ENTITY_HEADING", [](Args& a) { give(placeOf(a.t()).rot.z); });
        on("ENTITY::SET_ENTITY_HEADING", [](Args& a) { sim::Thing& t = a.t(); t.rot = {0, 0, a.f()}; });
        on("ENTITY::SET_ENTITY_ROTATION", [](Args& a) {
            sim::Thing& t = a.t();
            t.rot = a.v();
            if (std::fabs(t.rot.x) > 7 || std::fabs(t.rot.y) > 7 || std::fabs(t.rot.z) > 7) error("SET_ENTITY_ROTATION got degrees");
            a.rest(2);
        });
        on("ENTITY::SET_ENTITY_COORDS_NO_OFFSET", [](Args& a) { sim::Thing& t = a.t(); const Vector3 at = a.v(); a.rest(4); (get(t.car) ? *get(t.car) : t).pos = at; });
        on("ENTITY::SET_ENTITY_COORDS", [](Args& a) { sim::Thing& t = a.t(); t.pos = a.v(); a.rest(5); if (t.kind == VH_WORLD_PEDS) t.pos.z += 1; });
        on("ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS", [](Args& a) { const sim::Thing& t = a.t(); give(v3(sv::toWorld(placeOf(t), {v3(a.v()), {}}).pos)); });
        on("ENTITY::GET_ENTITY_FORWARD_VECTOR", [](Args& a) { give(v3(sv::Mat3::fromEuler(placeOf(a.t()).rot) * sv::Vec3{0, 1, 0})); });
        on("ENTITY::FREEZE_ENTITY_POSITION", [](Args& a) { sim::Thing& t = a.t(); t.frozen = a.i() != 0; });
        on("ENTITY::_IS_ENTITY_FROZEN", [](Args& a) { give(a.t().frozen ? 1 : 0); });
        on("ENTITY::SET_ENTITY_COLLISION", [](Args& a) { sim::Thing& t = a.t(); t.collision = a.i() != 0; a.rest(2); });
        on("ENTITY::SET_ENTITY_VISIBLE", [](Args& a) { sim::Thing& t = a.t(); t.visible = a.i() != 0; });
        on("ENTITY::IS_ENTITY_VISIBLE", [](Args& a) { give(a.t().visible ? 1 : 0); });
        on("ENTITY::SET_ENTITY_INVINCIBLE", [](Args& a) { sim::Thing& t = a.t(); t.invincible = a.i() != 0; });
        on("ENTITY::SET_ENTITY_CAN_BE_DAMAGED", [](Args& a) { a.t(); a.i(); });
        on("ENTITY::SET_ENTITY_HAS_GRAVITY", [](Args& a) { sim::Thing& t = a.t(); t.gravity = a.i() != 0; });
        on("VEHICLE::SET_VEHICLE_GRAVITY", [](Args& a) { sim::Thing& t = a.t(); t.gravity = a.i() != 0; });
        on("ENTITY::SET_ENTITY_ALPHA", [](Args& a) { sim::Thing& t = a.t(); t.alpha = a.i(); a.i(); });
        on("ENTITY::SET_ENTITY_VELOCITY", [](Args& a) { a.t(); a.v(); });
        on("ENTITY::GET_ENTITY_HEALTH", [](Args& a) { give(a.t().health); });
        on("ENTITY::GET_ENTITY_MAX_HEALTH", [](Args& a) { a.t(); a.i(); give(200); });
        on("ENTITY::SET_ENTITY_HEALTH", [](Args& a) { sim::Thing& t = a.t(); t.health = a.i(); a.e(); a.rest(2); });
        on("ENTITY::IS_ENTITY_DEAD", [](Args& a) { give(a.t().health <= 0 ? 1 : 0); });
        on("ENTITY::IS_ENTITY_A_PED", [](Args& a) { give(a.t().kind == VH_WORLD_PEDS ? 1 : 0); });
        on("ENTITY::IS_ENTITY_A_VEHICLE", [](Args& a) { give(a.t().kind == VH_WORLD_VEHICLES ? 1 : 0); });
        on("ENTITY::IS_ENTITY_AN_OBJECT", [](Args& a) { give(a.t().kind == VH_WORLD_OBJECTS ? 1 : 0); });
        on("ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY", [](Args& a) { const float z = a.t().pos.z; give(z < 400 ? 1 : 0); });
        on("ENTITY::SET_ENTITY_AS_MISSION_ENTITY", [](Args& a) { a.t(); a.rest(2); });
        on("ENTITY::ATTACH_ENTITY_TO_ENTITY", [](Args& a) {
            sim::Thing& t = a.t();
            const Entity to = a.e();
            if (!get(to)) return error("attached to an entity that is gone");
            t.on = to, t.bone = a.i(), t.off = a.v(), t.offRot = a.v();
            if (g.attachInDegrees) t.offRot = v3(sv::toRad(v3(t.offRot)));
            if (g.refuseAttach) t.on = {};
            a.rest(5);
        });
        on("ENTITY::DETACH_ENTITY", [](Args& a) { sim::Thing& t = a.t(); const sv::Transform w = placeOf(t); t.on = {}, t.pos = v3(w.pos), t.rot = v3(w.rot); a.rest(2); });
        on("ENTITY::IS_ENTITY_ATTACHED", [](Args& a) { give(get(a.t().on) ? 1 : 0); });
        on("ENTITY::DELETE_ENTITY", [](Args& a) {
            auto* p = reinterpret_cast<Entity*>(a.cell());
            if (reinterpret_cast<uintptr_t>(p) & 15) error("a pointer given to a native is not on 16 bytes");
            const sim::Thing* t = get(*p);
            if (!t) return error("DELETE_ENTITY got an entity that is gone");
            if (*p == g.player) return error("the player was deleted");
            for (auto& [k, o] : g.things)
                if (o.car == *p) error("a vehicle was deleted with someone in it"), o.car = {};
            g.things.erase(p->a);
            *p = {};
        });
        on("PED::IS_PED_IN_ANY_VEHICLE", [](Args& a) { const sim::Thing& t = a.t(); a.rest(3); give(get(t.car) ? 1 : 0); });
        on("PED::GET_VEHICLE_PED_IS_USING", [](Args& a) { const sim::Thing& t = a.t(); a.i(); give(t.car); });
        on("PED::SET_PED_INTO_VEHICLE", [](Args& a) { sim::Thing& t = a.t(); const Entity v = a.e(); if (!get(v)) return error("put into a vehicle that is gone"); t.car = v, t.seat = a.i(); });
        on("VEHICLE::IS_VEHICLE_SEAT_FREE", [](Args& a) {
            const sim::Thing& v = a.t();
            const int seat = a.i();
            for (const auto& [k, o] : g.things) if (o.car == v.handle && o.seat == seat) return give(0);
            give(seat < 3 ? 1 : 0);
        });
        auto leave = [](sim::Thing& t) { if (get(t.car)) t.pos = v3(placeOf(t).pos), t.car = {}; t.task.clear(); };
        on("TASK::CLEAR_PED_TASKS_IMMEDIATELY", [leave](Args& a) { leave(a.t()); a.rest(2); });
        on("TASK::CLEAR_PED_TASKS", [](Args& a) { a.t().task.clear(); a.rest(2); });
        on("TASK::TASK_STAND_STILL", [](Args& a) { a.t().task = "stand"; a.i(); });
        on("TASK::TASK_WANDER_STANDARD", [](Args& a) { a.t().task = "wander"; a.f(); a.i(); });
        on("TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY", [](Args& a) { a.t().task = "follow"; a.t(); a.v(); a.f(); a.i(); a.f(); a.rest(5); });
        on("TASK::TASK_HANDS_UP", [](Args& a) { a.t().task = "handsup"; a.i(); a.e(); a.rest(2); });
        on("TASK::TASK_COMBAT_PED", [](Args& a) { a.t().task = "combat"; a.t(); a.rest(4); });
        on("TASK::TASK_START_SCENARIO_IN_PLACE_HASH", [](Args& a) { sim::Thing& t = a.t(); t.task = "scenario " + std::to_string(static_cast<uint32_t>(a.i())); a.rest(3); a.f(); a.i(); });
        on("TASK::PLAY_ENTITY_SCRIPTED_ANIM", [](Args& a) {
            sim::Thing& t = a.t();
            const auto* b = reinterpret_cast<const uint8_t*>(a.cell());
            if (reinterpret_cast<uintptr_t>(b) & 15) error("a pointer given to a native is not on 16 bytes");
            uint32_t d[2];
            std::memcpy(d, b + 8, 8);
            t.task = "clip " + std::to_string(d[0]) + " " + std::to_string(d[1]) + (b[0x38] ? " loop" : "");
        });
        on("STREAMING::HAS_ANIM_DICT_LOADED", [](Args& a) { a.i(); give(1); });
        on("VEHICLE::SET_VEHICLE_DIRT_LEVEL", [](Args& a) { sim::Thing& t = a.t(); t.dirt = a.f(); });
        on("VEHICLE::GET_VEHICLE_DIRT_LEVEL", [](Args& a) { give(a.t().dirt); });
        on("VEHICLE::SET_VEHICLE_ENGINE_ON", [](Args& a) { sim::Thing& t = a.t(); t.engine = a.i() != 0; a.rest(2); });
        on("_UNNAMED::GET_IS_VEHICLE_ENGINE_RUNNING", [](Args& a) { give(a.t().engine ? 1 : 0); });
        on("VEHICLE::SET_VEHICLE_DOORS_LOCKED", [](Args& a) { sim::Thing& t = a.t(); t.locks = a.i(); });
        on("VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS", [](Args& a) { give(a.t().locks); });
        on("VEHICLE::SET_VEHICLE_LIGHTS", [](Args& a) { sim::Thing& t = a.t(); t.lights = a.i(); });
        auto ground = [](Args& a) { sim::Thing& t = a.t(); t.pos.z = g.ground, t.rot.x = t.rot.y = 0; give(1); };
        on("VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY", [ground](Args& a) { ground(a); a.rest(3); });
        on("OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY", [ground](Args& a) { ground(a); a.rest(2); });
        on("CLOCK::GET_CLOCK_HOURS", [](Args&) { give(g.hour); });
        on("CLOCK::GET_CLOCK_MINUTES", [](Args&) { give(g.minute); });
        on("CLOCK::SET_CLOCK_TIME", [](Args& a) { g.hour = a.i(), g.minute = a.i(); a.rest(2); if (g.hour > 23 || g.minute > 59 || g.hour < 0 || g.minute < 0) error("not a time"); });
        on("CLOCK::PAUSE_CLOCK", [](Args& a) { g.clockStopped = a.i() != 0; a.i(); });
        on("MISC::SET_WEATHER_TYPE", [](Args& a) { g.weather = static_cast<uint32_t>(a.i()); a.rest(6); });
        on("MISC::CLEAR_WEATHER_TYPE_PERSIST", [](Args&) { g.weather = 0; });
        on("MISC::SET_TIME_SCALE", [](Args& a) { g.timeScale = a.f(); });
        on("CAM::GET_GAMEPLAY_CAM_ROT", [](Args& a) { a.i(); give(g.camera); });
        on("CAM::GET_GAMEPLAY_CAM_COORD", [](Args&) { give(v3(placeOf(*get(g.player)).pos + sv::Vec3{0, 0, 0.7f})); });
        on("HUD::IS_WAYPOINT_ACTIVE", [](Args&) { give(g.waypoint ? 1 : 0); });
        on("MAP::_GET_WAYPOINT_COORDS", [](Args&) { give(g.waypointAt); });
        on("PED::VI_GET_PED_VITAL_MAX", [](Args& a) { a.t(); a.i(); give(100.f); });
        on("_UNNAMED::VI_CHANGE_PLAYER_PED", [](Args& a) { a.i(); g.player = a.t().handle; a.rest(3); give(1); });
        return m;
    }();
    return natives;
}

}  // namespace

namespace sim {

Config& config() { return g_config; }
State& state() { return g; }
Entity add(int kind, uint64_t model, Vector3 pos) { return make(kind, model, pos, 0, false); }

bool load(const wchar_t* asi) {
    table();
    g_unloading = false;
    g_plugin = LoadLibraryW(asi);
    return g_plugin != nullptr;
}

void tick() {
    if (!g_runner) g_runner = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber(nullptr);
    g.frame.clear();
    g.blockedKeyboard = 0;
    for (size_t i = 0; i < g_scripts.size(); i++) {
        Script* s = g_scripts[i];
        if (s->done || g_clock < s->wake) continue;
        if (!s->fiber) s->fiber = CreateFiber(1 << 20, fiber, s);
        g_now = s;
        SwitchToFiber(s->fiber);
        g_now = nullptr;
    }
    g_clock += 16;
    g.tick++;
}

void key(int vk, bool down) {
    const bool was = g.keys[vk];
    g.keys[vk] = down;
    for (KeyboardHandler h : g_handlers) h(static_cast<DWORD>(vk), 1, 0, FALSE, FALSE, was, !down);
}

void reset() {
    g = State{};
    g.player = make(VH_WORLD_PEDS, 0x6B13B6B43F959856ull, {100, 200, 1}, 0, false);
    g.camera = {-0.2f, 0, 0};
}

void unload() {
    g_unloading = true;
    for (auto u : g_unloads) u();
    g_unloads.clear();
    for (Script* s : g_scripts) {
        if (s->fiber) DeleteFiber(s->fiber);
        delete s;
    }
    g_scripts.clear();
    if (g_plugin) FreeLibrary(g_plugin);
    g_plugin = nullptr;
    if (!g_handlers.empty()) error("a keyboard handler was left behind");
    g_handlers.clear();
}

}  // namespace sim

// ---- ViceHook's exports, as far as SPOONER-VI uses them ------------------------------------------------------------

VH_API void scriptRegister(HMODULE, void (*main)()) { g_scripts.push_back(new Script{main}); }
VH_API void scriptRegisterAdditionalThread(HMODULE, void (*main)()) { g_scripts.push_back(new Script{main}); }
VH_API void scriptUnregister(HMODULE) {}
VH_API void scriptWait(DWORD ms) {
    if (!onScript("scriptWait", true)) return;
    g_now->wake = g_clock + ms;
    SwitchToFiber(g_runner);
}
VH_API BOOL nativeExists(uint64_t id) {
    const auto it = table().find(id);
    return it != table().end() && !g_config.noNatives.count(it->second.first);
}
VH_API void nativeInit(uint64_t id) { g_id = id, g_args.clear(); }
VH_API void nativePush64(uint64_t v) { g_args.push_back(v); }
VH_API uint64_t* nativeCall() {
    std::memset(g_ret, 0, sizeof g_ret);
    const auto it = table().find(g_id);
    if (it == table().end()) return error("a native that does not exist was called"), g_ret;
    const char* name = it->second.first;
    if (g_config.noNatives.count(name)) return error(std::string("called a native this game does not have: ") + name), g_ret;
    if (!onScript(name)) return g_ret;
    g.calls[name]++;
    if (it->second.second) {
        Args a{name};
        it->second.second(a);
        if (a.at != g_args.size()) error(std::string(name) + " got " + std::to_string(g_args.size()) + " cells and takes " + std::to_string(a.at));
    }
    return g_ret;
}
namespace sim {
void eachNative(void (*f)(uint64_t, const char*, void*), void* user) { for (const auto& [id, n] : table()) f(id, n.first, user); }
void callNative(uint64_t id, const uint64_t* args, int n, uint64_t result[4]) {
    static Script other;
    g_now = &other;
    nativeInit(id);
    for (int i = 0; i < n; i++) nativePush64(args[i]);
    std::memcpy(result, nativeCall(), sizeof g_ret);
    g_now = nullptr;
}
Entity spawn(int kind, uint64_t model, Vector3 pos, float heading) { return make(kind, model, pos, heading, true); }
}  // namespace sim
VH_API void keyboardHandlerRegister(KeyboardHandler h) { g_handlers.push_back(h); }
VH_API void keyboardHandlerUnregister(KeyboardHandler h) { std::erase(g_handlers, h); }
VH_API BOOL keyIsDown(int vk) { return vk > 0 && vk < 255 && g.keys[vk]; }
VH_API void blockGameInput(uint32_t what) { if (what & VH_BLOCK_KEYBOARD) g.blockedKeyboard = 1; }
VH_API void blockGameKey(int) {}
VH_API int keyToText(DWORD vk, char* out, int cap) {
    char c = 0;
    const bool shift = g.keys[VK_SHIFT];
    if (vk >= 'A' && vk <= 'Z') c = static_cast<char>(shift ? vk : vk + 32);
    else if (vk >= '0' && vk <= '9') c = static_cast<char>(vk);
    else if (vk == VK_SPACE) c = ' ';
    else if (vk == VK_OEM_COMMA) c = ',';
    else if (vk == VK_OEM_PERIOD) c = '.';
    else if (vk == VK_OEM_MINUS) c = shift ? '_' : '-';
    if (!c || cap < 2 || g.keys[VK_CONTROL]) return 0;
    out[0] = c, out[1] = 0;
    return 1;
}
VH_API BOOL getMouseState(VhMouse* m) { m->x = m->y = 0.5f, m->inside = TRUE, m->buttons = 0, m->wheel = g.wheel; return TRUE; }
VH_API int inputOwnerPush(HMODULE, const char*, uint32_t) { return ++g.owners; }
VH_API BOOL inputOwnerPop(int) { return g.owners-- > 0; }
VH_API void unloadHandlerRegister(HMODULE, void (*h)()) { g_unloads.push_back(h); }
VH_API void showNotification(const char* s) { g.toasts.push_back(s); }
VH_API void logLine(const char* s) { g.log.push_back(s); }
VH_API uint32_t getHookVersion() {
    char v[16] = {};
    if (!g_config.hook && GetEnvironmentVariableA("SIM_HOOK", v, sizeof v)) return std::strtoul(v, nullptr, 16);
    return g_config.hook ? g_config.hook : 0x002600;
 }
VH_API uint32_t getGameVersion() { return g_config.game; }
VH_API int getGameBuildName(char* out, int cap) { return snprintf(out, static_cast<size_t>(cap), "%s", g_config.build.c_str()); }
VH_API int getLayerName(char* out, int cap) { return snprintf(out, static_cast<size_t>(cap), "%s", g_config.layer.c_str()); }
VH_API int getHookFeature(const char* name) { return featureOf(name); }
VH_API void drawText(const char* s, float x, float y, float size, uint32_t c, int align) { drawTextFont(s, x, y, size, c, align, 0); }

static void draw(sim::Draw d) { if (g.frame.size() < 20000) g.frame.push_back(std::move(d)); }
VH_API void drawRect(float x, float y, float w, float h, uint32_t c) { draw({sim::Draw::Rect, x, y, w, h, 0, 0, 0, c, c}); }
VH_API void drawGradient(float x, float y, float w, float h, uint32_t from, uint32_t to, int across, float radius, float line) {
    if (w <= 0 || h <= 0) error("drawGradient got no size");
    draw({line > 0 ? sim::Draw::Outline : sim::Draw::Fade, x, y, w, h, radius, line, 0, from, to, across});
}
VH_API void drawBlur(float, float, float, float, float, uint32_t) {}
VH_API void clipBegin(float x, float y, float w, float h) { draw({sim::Draw::Clip, x, y, w, h}); }
VH_API void clipEnd() { draw({sim::Draw::Unclip}); }
VH_API void drawTextFont(const char* s, float x, float y, float size, uint32_t c, int align, int font) {
    sim::Draw d{sim::Draw::Text, x, y, 0, 0, 0, 0, size, c, c, 0, align, font};
    d.text = s;
    draw(std::move(d));
}
static void gdi() {
    static ULONG_PTR token = [] { ULONG_PTR t; Gdiplus::GdiplusStartupInput in; Gdiplus::GdiplusStartup(&t, &in, nullptr); return t; }();
    (void)token;
}
VH_API int createFont(const char* family, int weight, BOOL) {
    gdi();
    const std::wstring w(family, family + std::strlen(family));
    if (!Gdiplus::FontFamily(w.c_str()).IsAvailable()) return -1;
    g.fonts.push_back({w, weight});
    return 63 + static_cast<int>(g.fonts.size());
}
VH_API float getTextWidthFont(const char* s, float size, int font) {
    static std::unordered_map<std::string, float> known;
    const std::string key = std::to_string(font) + "|" + std::to_string(size) + "|" + s;
    const auto it = known.find(key);
    if (it != known.end()) return it->second;
    if (known.size() > 200000) known.clear();
    gdi();
    static Gdiplus::Bitmap bitmap(8, 8);
    static Gdiplus::Graphics graphics(&bitmap);
    const sim::Font f = font >= 64 && font < 64 + static_cast<int>(g.fonts.size()) ? g.fonts[static_cast<size_t>(font - 64)] : sim::Font{L"Segoe UI", 400};
    Gdiplus::Font fnt(f.family.c_str(), size * 1080, f.weight >= 700 ? Gdiplus::FontStyleBold : 0, Gdiplus::UnitPixel);
    Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
    fmt.SetFormatFlags(fmt.GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
    wchar_t wide[1024];
    MultiByteToWideChar(CP_UTF8, 0, s, -1, wide, 1024);
    Gdiplus::RectF box;
    graphics.MeasureString(wide, -1, &fnt, Gdiplus::PointF(0, 0), &fmt, &box);
    return known[key] = box.Width / 1920.f;
}

static BOOL spawn(const char* what, int kind, uint64_t model, Vector3 pos, float heading, Entity* out) {
    if (!onScript(what, true)) return FALSE;
    if (!sv::Vec3{pos.x, pos.y, pos.z}.finite() || std::fabs(heading) > 7) error(std::string(what) + " got a bad place or a heading in degrees");
    for (int i = 0; i < 3; i++) scriptWait(0);
    if (g.refuseSpawns || !model) return FALSE;
    *out = make(kind, model, pos, heading, true);
    return TRUE;
}
VH_API BOOL spawnObject(uint64_t m, Vector3 p, Object* o) { REFUSE_WHEN_OFF(FALSE); return spawn("spawnObject", VH_WORLD_OBJECTS, m, p, 0, o); }
VH_API BOOL spawnVehicle(uint64_t m, Vector3 p, float h, Vehicle* o) { REFUSE_WHEN_OFF(FALSE); return spawn("spawnVehicle", VH_WORLD_VEHICLES, m, p, h, o); }
VH_API BOOL spawnPed(uint64_t m, Vector3 p, float h, Ped* o) { REFUSE_WHEN_OFF(FALSE); return spawn("spawnPed", VH_WORLD_PEDS, m, p, h, o); }
VH_API BOOL scriptSpawnCount(int kind, int* n, int* limit) {
    *n = 0, *limit = kind == VH_WORLD_VEHICLES ? 98 : kind == VH_WORLD_PEDS ? 120 : 0;
    for (const auto& [k, t] : g.things) *n += t.ours && t.kind == kind;
    return TRUE;
}
VH_API BOOL entityOwnerSet(Entity e, const char*) { return get(e) != nullptr; }
VH_API int worldGetNear(int kind, const Vector3* at, float radius, Entity* out, int cap) { REFUSE_WHEN_OFF(-1);
    if (!onScript("worldGetNear")) return -1;
    std::vector<std::pair<float, Entity>> found;
    for (const auto& [k, t] : g.things)
        if (t.kind == kind)
            if (const float d = (placeOf(t).pos - v3(*at)).length(); d <= radius) found.emplace_back(d, t.handle);
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (int i = 0; i < cap && i < static_cast<int>(found.size()); i++) out[i] = found[static_cast<size_t>(i)].second;
    return static_cast<int>(found.size());
}
// Things are balls of 1 m, the ground is flat.
VH_API int raycast(const Vector3* from, const Vector3* to, int, Entity ignore, int, VhRayHit* hit) { REFUSE_WHEN_OFF(-1);
    if (!onScript("raycast")) return -1;
    const sv::Vec3 a = v3(*from), way = v3(*to) - a;
    const float len = way.length();
    if (len < 1e-4f) return 0;
    const sv::Vec3 d = way * (1 / len);
    float best = len + 1;
    if (d.z < 0 && a.z > g.ground && (g.ground - a.z) / d.z <= len) best = (g.ground - a.z) / d.z, hit->entity = {};
    for (const auto& [k, t] : g.things) {
        if (t.handle == ignore || t.handle == g.player || !t.collision) continue;
        const sv::Vec3 c = placeOf(t).pos - a;
        const float along = c.x * d.x + c.y * d.y + c.z * d.z;
        const float off = (c - d * along).length();
        const float touch = off < 1.f ? along - std::sqrt(1.f - off * off) : -1.f;
        if (touch > 0 && touch < best && touch <= len) best = touch, hit->entity = t.handle;
    }
    if (best > len) return 0;
    hit->pos = v3(a + d * best);
    return 1;
}
VH_API BOOL worldToScreen(const Vector3*, float* x, float* y) { *x = 0.7f, *y = 0.4f; return TRUE; }

VH_API int getVehicleParts(Vehicle v, uint32_t* out, int cap) { REFUSE_WHEN_OFF(-1);
    const sim::Thing* t = get(v);
    if (!t || t->kind != VH_WORLD_VEHICLES) return -1;
    for (int i = 0; i < cap && i < static_cast<int>(t->parts.size()); i++) out[i] = t->parts[static_cast<size_t>(i)];
    return static_cast<int>(t->parts.size());
}
VH_API BOOL addVehiclePart(Vehicle v, uint32_t p) { REFUSE_WHEN_OFF(FALSE);
    sim::Thing* t = get(v);
    if (!t) return FALSE;
    if (std::find(t->parts.begin(), t->parts.end(), p) == t->parts.end()) t->parts.push_back(p);
    return TRUE;
}
VH_API BOOL removeVehiclePart(Vehicle v, uint32_t p) { REFUSE_WHEN_OFF(FALSE); sim::Thing* t = get(v); return t && std::erase(t->parts, p) > 0; }
VH_API int vehicleModFits(Vehicle, uint32_t) { return -1; }
VH_API BOOL vehiclePaintNearest(Vehicle v, int slot, uint32_t rgb, uint32_t* part, uint32_t* colour, float* distance) { REFUSE_WHEN_OFF(FALSE);
    if (slot < 1 || slot > 5) error("a paint slot that isn't one");
    *part = 0xBD7415B9, *colour = rgb, *distance = 0;
    return addVehiclePart(v, *part);
}
VH_API BOOL vehiclePlateGet(Vehicle v, char* out, int cap) { REFUSE_WHEN_OFF(FALSE); const sim::Thing* t = get(v); return t && cap > 8 && strcpy_s(out, static_cast<size_t>(cap), t->plate.c_str()) == 0; }
VH_API BOOL vehiclePlateSet(Vehicle v, const char* s) { REFUSE_WHEN_OFF(FALSE);
    sim::Thing* t = get(v);
    if (!t || g.tick - t->madeAt > 60) return FALSE;
    t->plate = s;
    t->plate.resize(8, ' ');
    return TRUE;
}
VH_API BOOL vehicleHandlingSet(Vehicle v, uint32_t f, float x) { REFUSE_WHEN_OFF(FALSE); sim::Thing* t = get(v); if (!t || x <= 0) return FALSE; t->handling[f] = x; return TRUE; }
VH_API BOOL vehicleHandlingGet(Vehicle v, uint32_t f, float* x) { REFUSE_WHEN_OFF(FALSE); const sim::Thing* t = get(v); if (!t) return FALSE; const auto i = t->handling.find(f); *x = i == t->handling.end() ? 1.f : i->second; return TRUE; }
VH_API void vehicleHandlingReset(Vehicle v) { if (sim::Thing* t = get(v)) t->handling.clear(); }

VH_API BOOL giveWeapon(Ped p, uint32_t w) { REFUSE_WHEN_OFF(FALSE);
    if (!onScript("giveWeapon", true)) return FALSE;
    scriptWait(0);
    sim::Thing* t = get(p);
    if (!t) return FALSE;
    t->weapons.push_back(w);
    return TRUE;
}
VH_API int pedAmmo(Ped p, VhAmmo* out, int cap) { REFUSE_WHEN_OFF(-1);
    const sim::Thing* t = get(p);
    if (!t) return -1;
    for (int i = 0; i < cap && i < static_cast<int>(t->weapons.size()); i++) out[i] = {t->weapons[static_cast<size_t>(i)], 12, 3, 20};
    return static_cast<int>(t->weapons.size());
}
VH_API BOOL pedAmmoSet(Ped p, uint32_t, int, int) { REFUSE_WHEN_OFF(FALSE); return get(p) != nullptr; }
VH_API uint32_t outfitSave(Ped p) { REFUSE_WHEN_OFF(0); return get(p) ? static_cast<uint32_t>(p.a) : 0; }
VH_API BOOL outfitApply(Ped p, uint32_t o) { REFUSE_WHEN_OFF(FALSE);
    if (!onScript("outfitApply", true)) return FALSE;
    scriptWait(0);
    sim::Thing *t = get(p), *f = get({o, 0x55});
    if (!t || !f) return FALSE;
    t->worn = f->worn;
    return TRUE;
}
VH_API void outfitRelease(uint32_t) {}
static uint32_t itemOf(const std::array<uint8_t, 12>& k) { uint32_t i; std::memcpy(&i, k.data(), 4); return i; }
VH_API int pedWornKeys(Ped p, VhWornKey* out, int cap) { REFUSE_WHEN_OFF(-1);
    const sim::Thing* t = get(p);
    if (!t || t->kind != VH_WORLD_PEDS) return -1;
    for (int i = 0; i < cap && i < static_cast<int>(t->worn.size()); i++) {
        const auto& k = t->worn[static_cast<size_t>(i)];
        out[i] = {itemOf(k), k[0], {}, 1};
        std::memcpy(out[i].key, k.data(), 12);
    }
    return static_cast<int>(t->worn.size());
}
VH_API int pedWorn(Ped p, VhWornPiece* out, int cap) { REFUSE_WHEN_OFF(-1);
    const sim::Thing* t = get(p);
    if (!t || t->kind != VH_WORLD_PEDS) return -1;
    for (int i = 0; i < cap && i < static_cast<int>(t->worn.size()); i++) out[i] = {itemOf(t->worn[static_cast<size_t>(i)]), t->worn[static_cast<size_t>(i)][0]};
    return static_cast<int>(t->worn.size());
}
VH_API BOOL pedWornEquip(Ped p, const uint8_t* key) { REFUSE_WHEN_OFF(FALSE);
    if (!onScript("pedWornEquip", true)) return FALSE;
    scriptWait(0);
    sim::Thing* t = get(p);
    if (!t || key[11] != 0xFF) return FALSE;
    std::array<uint8_t, 12> k;
    std::memcpy(k.data(), key, 12);
    if (std::find(t->worn.begin(), t->worn.end(), k) == t->worn.end()) t->worn.push_back(k);
    return TRUE;
}
VH_API BOOL pedWornRemove(Ped p, uint32_t item) { REFUSE_WHEN_OFF(FALSE); sim::Thing* t = get(p); return t && std::erase_if(t->worn, [item](const auto& k) { return itemOf(k) == item; }) > 0; }
VH_API int pedBody(Ped p, VhBodyControl* out, int cap) { REFUSE_WHEN_OFF(-1);
    const sim::Thing* t = get(p);
    if (!t || t->kind != VH_WORLD_PEDS) return -1;
    int i = 0;
    for (const auto& [k, v] : t->body) if (i < cap) out[i++] = {k, v};
    return static_cast<int>(t->body.size());
}
VH_API BOOL pedBodySet(Ped p, uint32_t id, float v) { REFUSE_WHEN_OFF(FALSE); sim::Thing* t = get(p); if (!t || !t->body.count(id)) return FALSE; t->body[id] = v; return TRUE; }

VH_API BOOL gravitySet(HMODULE m, float v) { REFUSE_WHEN_OFF(FALSE); if (!m || v < 1.6f || v > 9.8f) return FALSE; g.gravity = v; return TRUE; }
VH_API BOOL gravityReset(HMODULE) { g.gravity = 9.8f; return TRUE; }
VH_API float gravityGet() { return g.gravity; }
VH_API BOOL timecycleSet(uint32_t m, float) { REFUSE_WHEN_OFF(FALSE); if (!onScript("timecycleSet", true)) return FALSE; scriptWait(0); g.timecycle = m; return TRUE; }
VH_API void timecycleClear() { g.timecycle = 0; }
VH_API uint32_t holdGameSaves(DWORD ms) { g.savesHeld = ms > 0; return 0; }
VH_API BOOL holdPauseSave(DWORD ms, const char*) { REFUSE_WHEN_OFF(FALSE); g.pauseSaveHeld = ms > 0; return TRUE; }
VH_API int autosaveRunning() { return 0; }

// A page as another plugin would have made it.
VH_API int menuPageList(int* ids, int cap) { if (cap > 0) ids[0] = 7; return 1; }
VH_API int menuPageInfo(int page, char* title, int cap) { if (page != 7) return -1; strcpy_s(title, static_cast<size_t>(cap), "Pretend plugin"); return 5; }
VH_API int menuItemInfo(int page, int item, VhMenuItem* out, char* label, int labelCap, char* options, int optionsCap) {
    static const struct { int kind; const char *label, *options; } items[] = {{VH_ITEM_ACTION, "Do it", ""}, {VH_ITEM_TOGGLE, "Switch", ""},
        {VH_ITEM_CHOICE, "Pick", "One\nTwo\nThree"}, {VH_ITEM_SLIDER, "Slide", ""}, {VH_ITEM_INFO, "Read me", ""}};
    if (page != 7 || item < 0 || item > 4 || out->size != sizeof(VhMenuItem)) return -1;
    out->kind = items[item].kind, out->min = 0, out->max = 10, out->step = 1;
    out->value = g.menuUsed.count(item) ? g.menuUsed[item] : 0;
    if (labelCap > 0) strncpy_s(label, static_cast<size_t>(labelCap), items[item].label, _TRUNCATE);
    if (optionsCap > 0) strncpy_s(options, static_cast<size_t>(optionsCap), items[item].options, _TRUNCATE);
    return out->kind;
}
VH_API BOOL menuItemUse(int page, int item, int value) { if (page != 7) return FALSE; g.menuUsed[item] = value; return TRUE; }

// ---- For tests\hosts\order.cpp, which finds the stand-in at run time -------------------------------------------------

VH_API void simReset() { sim::reset(); }
VH_API void simTick() { sim::tick(); }
VH_API int simLogged(const char* s) { return std::any_of(g.log.begin(), g.log.end(), [s](const std::string& l) { return l.find(s) != std::string::npos; }); }
