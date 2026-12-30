#include "plugin.h"

#include <exception>
#include <functional>
#include <memory>

#include "app.h"
#include "core/text.h"
#include "host/compat.h"

namespace sv::plugin {
namespace {

std::unique_ptr<App> g_app;
bool g_ready = false;
HMODULE g_self = nullptr;
HANDLE g_only = nullptr;

// Beside the plugin: ...\mods\SpoonerVI
std::wstring dataFolder() {
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(g_self, path.data(), static_cast<DWORD>(path.size())));
    return path.substr(0, path.find_last_of(L"\\/")) + L"\\SpoonerVI";
}

// A runtime and a host can each load a copy from a folder of their own. One works, the others wait for it to go.
bool onlyOne() {
    if (g_only) return true;
    g_only = CreateEventW(nullptr, TRUE, FALSE, (L"Local\\SpoonerVI-" + std::to_wstring(GetCurrentProcessId())).c_str());
    if (g_only && GetLastError() != ERROR_ALREADY_EXISTS) return true;
    if (g_only) CloseHandle(g_only), g_only = nullptr;
    return false;
}

void waitFor(const std::function<bool()>& ready, const char* sayAfterAMinute) {
    for (int quarters = 0; !ready(); quarters++) {
        if (quarters == 240) game::log(sayAfterAMinute);
        host().wait(250);
    }
}

}  // namespace

void attach(HMODULE self) { g_self = self; }
void detach() {
    if (g_only) CloseHandle(g_only), g_only = nullptr;
}

void key(DWORD vk, bool up, bool wasDown) {
    if (g_ready) g_app->input(vk, up, wasDown);
}

void menuFiber() {
    if (!onlyOne()) game::log("another copy of SPOONER-VI is running in this game: this one waits");
    while (!onlyOne()) host().wait(250);
    waitFor([] { return host().nativeExists(0x6471F11FF69D8A77ull) && game::exists(game::me()); },
            "still waiting for the player: the story is not loaded, or this game has no PLAYER_PED_ID native");
    try {
        g_app = std::make_unique<App>(dataFolder());
        g_app->start();
        g_ready = true;
    } catch (const std::exception& e) {
        game::log(std::string("could not start: ") + e.what());
        game::notify("SPOONER-VI could not start. The log says why");
        return;
    }
    int faults = 0;
    for (;;) {
        try {
            if (game::me().valid()) g_app->frame();
        } catch (const std::exception& e) {
            // One bad frame is worth a line, a run of them is not worth a full log.
            if (++faults <= 20) game::log(std::string("error in a frame: ") + e.what());
        }
        host().wait(0);
    }
}

void jobFiber() {
    for (;;) {
        if (g_ready) g_app->jobs.runOne();
        host().wait(0);
    }
}

void unload() {
    if (!g_ready) return;
    g_ready = false;
    g_app->stop();
}

}  // namespace sv::plugin
