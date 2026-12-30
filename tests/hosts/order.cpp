// The ways runtimes load a mods folder, each done as its source does it, with a stand-in ViceHook.dll:
//   order.exe names <mods>          every file by name with LoadLibraryW (Tequila, larp-more-better, VIctory): the .asi comes first
//   order.exe host <mods>           ViceHook.dll first, then the .asi files (VIctory Suspect, LARP_PLUGIN_HOST)
//   order.exe keystone <boot> <dll> Keystone's own loader, built from its source, reading boot.txt
//   order.exe real <folder>         the released ViceHook.dll itself, with no game in the process
#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#include "../check.h"

namespace fs = std::filesystem;
static std::wstring g_how;
static fs::path g_dir, g_dll;

// The stand-in is found at run time: linking to it would load it before the test does.
template <typename F> static F host(const char* name) { return reinterpret_cast<F>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), name)); }
static bool ready() {
    host<void (*)()>("simReset")();
    for (int i = 0; i < 300; i++) host<void (*)()>("simTick")();
    return host<int (*)(const char*)>("simLogged")("ready:") != 0;
}
static std::vector<fs::path> files() {
    std::vector<fs::path> f;
    for (const auto& e : fs::directory_iterator(g_dir))
        if (const auto x = e.path().extension(); x == L".dll" || x == L".asi") f.push_back(e.path());
    std::sort(f.begin(), f.end());
    return f;
}

TEST("order") {
    if (g_how == L"names") {
        const auto f = files();
        CHECK(f.size() == 2 && f[0].filename() == L"SpoonerVI.asi");
        // No host yet: Windows refuses the plugin before any of its code runs, and the runtime goes on.
        CHECK(!LoadLibraryW(f[0].c_str()) && GetLastError() == ERROR_MOD_NOT_FOUND);
        CHECK(!GetModuleHandleW(L"SpoonerVI.asi"));
        CHECK(LoadLibraryW(f[1].c_str()));
        CHECK(LoadLibraryW(f[0].c_str()));  // the host loads the folder's plugins itself
        CHECK(ready());
    } else if (g_how == L"host") {
        CHECK(LoadLibraryW((g_dir / "ViceHook.dll").c_str()));
        CHECK(LoadLibraryW((g_dir / "SpoonerVI.asi").c_str()));
        CHECK(ready());
    } else if (g_how == L"real") {
        CHECK(LoadLibraryW((g_dir / "ViceHook.dll").c_str()));
        CHECK(LoadLibraryW((g_dir / "SpoonerVI.asi").c_str()));
        const auto version = host<uint32_t (*)()>("getHookVersion")();
        std::printf("    ViceHook %u.%u.%u, build of the game: %08X\n", version >> 16, version >> 8 & 255, version & 255, host<uint32_t (*)()>("getGameVersion")());
        CHECK(version == 0x002600);
        Sleep(2000);
        CHECK(GetModuleHandleW(L"SpoonerVI.asi"));  // still there, and the process too
        std::printf("%s  the released ViceHook.dll takes the plugin\n", g_failed ? "FAIL" : "PASS");
        TerminateProcess(GetCurrentProcess(), g_failed ? 1 : 0);  // its threads look for a game that is not here
    } else {
        SetEnvironmentVariableW(L"KEYSTONE_BOOT", g_dir.c_str());
        CHECK(LoadLibraryW(g_dll.c_str()));
        std::ifstream in(g_dir.parent_path() / "results.txt");
        std::stringstream ss;
        ss << in.rdbuf();
        std::printf("    %s", ss.str().c_str());
        CHECK(ss.str().find("early.spooner-vi\tbroken\ta file it needs is missing") != std::string::npos);
        CHECK(ss.str().find("test.vicehook\tok") != std::string::npos && ss.str().find("late.spooner-vi\tok") != std::string::npos);
        CHECK(ready());
        CHECK(!fs::exists(g_dir.parent_path() / "faults.txt"));  // its fault watch saw nothing
    }
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) return 2;
    g_how = argv[1], g_dir = argv[2];
    if (argc > 3) g_dll = argv[3];
    setvbuf(stdout, nullptr, _IONBF, 0);
    return runTests();
}
