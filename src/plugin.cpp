// SpoonerVI.asi: a ViceHook plugin. ViceHook loads it from the mods folder and runs its two script fibers.
#include <exception>
#include <memory>

#include "app.h"
#include "core/text.h"

namespace {

std::unique_ptr<sv::App> g_app;
bool g_ready = false;

void onKey(DWORD vk, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL up) {
    if (g_ready) g_app->input(vk, up != FALSE, wasDown != FALSE);
}

// Beside the .asi in the mods folder: ...\mods\SpoonerVI
std::wstring dataFolder() {
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(sv::game::module, path.data(), static_cast<DWORD>(path.size())));
    return path.substr(0, path.find_last_of(L"\\/")) + L"\\SpoonerVI";
}

void menuFiber() {
    while (!sv::game::exists(sv::game::me())) WAIT(250);
    try {
        g_app = std::make_unique<sv::App>(dataFolder());
        g_app->start();
        g_ready = true;
    } catch (const std::exception& e) {
        sv::game::log(std::string("could not start: ") + e.what());
        sv::game::notify("SPOONER-VI could not start. ViceHook.log says why");
        return;
    }
    int faults = 0;
    for (;;) {
        try {
            if (sv::game::me().valid()) g_app->frame();
        } catch (const std::exception& e) {
            // One bad frame is worth a line, a run of them is not worth a full log.
            if (++faults <= 20) sv::game::log(std::string("error in a frame: ") + e.what());
        }
        WAIT(0);
    }
}

void jobFiber() {
    for (;;) {
        if (g_ready) g_app->jobs.runOne();
        WAIT(0);
    }
}

void onUnload() {
    if (!g_ready) return;
    g_ready = false;
    g_app->stop();
}

}  // namespace

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        sv::game::module = module;
        scriptRegister(module, menuFiber);
        scriptRegisterAdditionalThread(module, jobFiber);
        keyboardHandlerRegister(onKey);
        unloadHandlerRegister(module, onUnload);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
