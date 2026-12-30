// Runs the real SpoonerVI.asi in VISE's own code: its core, its plugin manager and its ViceHook bridge, built from
// VISE's sources (scripts\test-hosts.ps1). Only the game behind them is the stand-in world of tests\sim.
//   vise_host.exe <VISE folder: ViceHook.dll, plugins\SpoonerVI.asi, plugins\SpoonerVI\> [an .asi VISE must refuse]
#include <windows.h>

#include <vise/compat/vicehook_host.hpp>
#include <vise/native_registry.hpp>
#include <vise/object_spawn.hpp>
#include <vise/offline_core.hpp>
#include <vise/offline_plugin_manager.hpp>
#include <vise/ped_spawn.hpp>
#include <vise/vehicle_create.hpp>

#include <cstring>
#include <filesystem>
#include <list>
#include <string>
#include <vector>

#include "../check.h"
#include "../sim/sim.h"
#include "plugin_binary.hpp"

namespace fs = std::filesystem;
using vise::core::NativeCallContext;
using vise::offline::PluginManager;

namespace {
fs::path g_root, g_refused;
std::vector<std::string> g_log, g_texts;

struct Native { uint64_t id; };
std::list<Native> g_natives;

vise_status_t inWorld(void* user, NativeCallContext& c) noexcept {
    uint64_t r[4] = {};
    sim::callNative(static_cast<Native*>(user)->id, c.args.data(), static_cast<int>(c.arg_count), r);
    c.set_return_u64(r[0], 0), c.set_return_u64(r[1], 1);
    return VISE_OK;
}
template <int Kind> vise_status_t make(void*, NativeCallContext& c) noexcept {
    Vector3 at;
    std::memcpy(&at, &c.args[1], 16);
    float heading = 0;
    if (Kind != 2) std::memcpy(&heading, &c.args[3], 4);
    const Entity e = sim::spawn(Kind, c.args[0], at, heading);
    c.set_return_u64(e.a, 0), c.set_return_u64(e.b, 1);
    return VISE_OK;
}

void VISE_CALL rect(void*, float, float, float, float, float, float, float, float, float) noexcept {}
void VISE_CALL outline(void*, float, float, float, float, float, float, float, float, float, float) noexcept {}
void VISE_CALL line(void*, float, float, float, float, float, float, float, float, float) noexcept {}
void VISE_CALL text(void*, float, float, vise_str_view_t s, float, float, float, float, float, int32_t) noexcept { g_texts.emplace_back(s.data, s.len); }
void VISE_CALL measure(void*, vise_str_view_t s, float scale, float* w, float* h) noexcept { *w = static_cast<float>(s.len) * 8 * scale, *h = 16 * scale; }

bool has(const std::vector<std::string>& in, const std::string& what) {
    for (const std::string& s : in) if (s.find(what) != std::string::npos) return true;
    return false;
}

struct Host {
    vise::core::NativeRegistry natives;
    std::vector<uint8_t> image = std::vector<uint8_t>(4096);
    vise::offline::Core core{[](void*, vise_log_level_t, vise_str_view_t t) noexcept { g_log.emplace_back(t.data, t.len); }, nullptr, true};
    vise::compat::ViceHookHostAttachment bridge{core};

    explicit Host(uint32_t build) {
        g_log.clear();
        sim::reset();
        sim::eachNative([](uint64_t id, const char* name, void* self) {
            g_natives.push_back({id});
            (void)static_cast<Host*>(self)->natives.register_native(id, &inWorld, &g_natives.back(), name);
        }, this);
        (void)natives.register_native(vise::core::vehicle_create_native_hash, &make<1>, nullptr, vise::core::vehicle_create_native_name);
        (void)natives.register_native(vise::core::ped_spawn_native_hash, &make<0>, nullptr, vise::core::ped_spawn_native_name);
        core.set_native_registry(&natives);
        core.set_target_image(reinterpret_cast<uint64_t>(image.data()), image.size(), build, "test");
        CHECK(bridge.attach_from_path(g_root / "ViceHook.dll"));
    }
    void ticks(int n) {
        for (int i = 0; i < n; i++) core.dispatch(0.016);
        g_texts.clear();
        vise_draw_api_v1 api{};
        api.size = sizeof api, api.viewport_width = 1920, api.viewport_height = 1080;
        api.draw_rect = &rect, api.draw_rect_outline = &outline, api.draw_line = &line, api.draw_text = &text, api.measure_text = &measure;
        core.dispatch_hud(&api);
    }
    void key(int vk) { core.dispatch_key(static_cast<uint32_t>(vk), true), ticks(1), core.dispatch_key(static_cast<uint32_t>(vk), false), ticks(1); }
    void settle() { for (int i = 0; i < 40; i++) core.dispatch(0.016), Sleep(10); ticks(1); }
    void pick(const char* label) {
        key(VK_TAB);
        for (const char* p = label; *p; p++) key(*p == ' ' ? VK_SPACE : std::toupper(*p));
        key(VK_RETURN), key(VK_ESCAPE), ticks(3);
    }
};
PluginManager::Options with(Host& h) {
    const auto& c = h.bridge.control();
    PluginManager::Options o;
    o.prepare_vicehook = [] { return PluginManager::ViceHookProvider::bridge; };
    o.vicehook_on_load = c.on_load;
    o.vicehook_before_unload = c.before_unload;
    return o;
}
}  // namespace

TEST("vise: its bridge has every call the stand-in for it has, and not the three we leave out") {
    const fs::path dll = g_root / "ViceHook.dll", asi = g_root / "plugins" / "SpoonerVI.asi";
    CHECK(vise::offline::detail::inspect_vicehook_binary(dll) == vise::offline::detail::ViceHookBinary::vise_bridge);
    CHECK(vise::offline::detail::imports_vicehook(asi, asi));  // how VISE knows a ViceHook plugin
    const HMODULE m = LoadLibraryExW(dll.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (!CHECK(m)) return;
#define CALL(name, have) CHECK_MSG((GetProcAddress(m, name) != nullptr) == have, name);
#include "vise_calls.inc"
    FreeLibrary(m);
}

TEST("vise: the plugin loads, opens, works, reloads and goes") {
    Host h(1794606036u);
    {
        PluginManager manager(h.core, with(h));
        const auto report = manager.load_directory(g_root / "plugins");
        for (const auto& f : report.failures) std::printf("    %s\n", f.message.c_str());
        if (!CHECK(report.failures.empty() && report.plain.size() == 1)) return;
        h.ticks(30);
        CHECK(has(g_log, "VISE's ViceHook bridge 0.34.0") && has(g_log, "ready:"));
        CHECK(has(g_log, "Gravity: VISE's ViceHook bridge 0.34.0 does not have this"));
        CHECK(!has(g_log, "problem:"));
        for (const std::string& s : g_log) if (s.find("SPOONER-VI") != std::string::npos) std::printf("    log: %s\n", s.c_str());

        h.key(VK_F3), h.settle();
        CHECK(has(g_texts, "Vehicle") && has(g_texts, "Object Spooner"));
        sim::state().things[sim::state().player.a].health = 40;
        h.pick("heal and restore vitals");
        CHECK(sim::state().things[sim::state().player.a].health == 200);
        h.pick("invincible"), h.ticks(5);
        CHECK(sim::state().things[sim::state().player.a].invincible);
        h.pick("banshee"), h.ticks(30);
        int cars = 0;
        for (const auto& [k, t] : sim::state().things) cars += t.kind == 1;
        std::printf("    vehicles spawned through the bridge: %d\n", cars);
        CHECK(cars == 1);

        // VISE's "reload plugins", as its core does it: with natives open, so the plugin can put the game back.
        g_log.clear();
        h.core.run_in_script_tick([&] { manager.reload_vicehook(); });
        CHECK(!sim::state().things[sim::state().player.a].invincible);
        for (const auto& [k, t] : sim::state().things) CHECK(t.kind != 1);
        h.ticks(30);
        CHECK(has(g_log, "ready:") && !has(g_log, "problem:"));

        // The game closes: VISE takes the natives away first, then unloads. Nothing to put back, and nothing may break.
        h.core.set_native_registry(nullptr);
        manager.unload_all();
        CHECK(!GetModuleHandleW(L"SpoonerVI.asi"));
        CHECK(!has(g_log, "faulted"));
    }
    for (const std::string& e : sim::state().errors) CHECK_MSG(false, "wrong use of the game: " + e);
}

TEST("vise: an unknown build of the game is held back") {
    Host h(1800000000u);
    PluginManager manager(h.core, with(h));
    CHECK(manager.load_directory(g_root / "plugins").failures.empty());
    h.ticks(30);
    CHECK(has(g_log, "not one SPOONER-VI knows") && !has(g_log, "ready:"));
    h.key(VK_F3), h.settle();
    CHECK(has(g_texts, "Unknown game build") && !has(g_texts, "Object Spooner"));
    manager.unload_all();
}

TEST("refused: VISE will not load a plugin that imports what its bridge lacks") {
    if (g_refused.empty()) return void(std::printf("    no such plugin given\n"));
    Host h(1794606036u);
    PluginManager manager(h.core, with(h));
    const auto result = manager.load_plugin(g_refused);
    std::printf("    %s (status %d, Windows error %d)\n", result.message.c_str(), static_cast<int>(result.status), static_cast<int>(result.os_error));
    CHECK(result.status != VISE_OK);
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) return 2;
    g_root = argv[1];
    if (argc > 2) g_refused = argv[2];
    setvbuf(stdout, nullptr, _IONBF, 0);
    return runTests();
}
