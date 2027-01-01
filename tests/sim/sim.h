// A stand-in ViceHook.dll with a small world behind it, so the real SpoonerVI.asi can be loaded and used with no game.
// It is a test tool: it knows what SPOONER-VI calls and checks how it calls it. It proves nothing about the game.
#pragma once
#include <windows.h>

#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "types.h"

#ifdef VICEHOOK_BUILDING
#define SIM_API __declspec(dllexport)
#else
#define SIM_API __declspec(dllimport)
#endif

namespace sim {

struct Draw {
    enum Op { Rect, Fade, Outline, Text, Clip, Unclip } op;
    float x = 0, y = 0, w = 0, h = 0, radius = 0, line = 0, size = 0;
    uint32_t from = 0, to = 0;
    int across = 0, align = 0, font = 0;
    std::string text;
};
struct Font { std::wstring family; int weight; };

struct Thing {
    Entity handle;
    int kind = 0;  // VH_WORLD_PEDS, _VEHICLES, _OBJECTS
    uint64_t model = 0;
    Vector3 pos, rot;  // radians
    bool ours = false;  // made by the plugin
    bool frozen = false, visible = true, collision = true, invincible = false, gravity = true, canBurn = true;
    int alpha = 255, health = 200;
    Entity on;  // attached to
    Vector3 off, offRot;
    int bone = 0;
    std::vector<uint32_t> parts;
    std::map<uint32_t, float> handling;
    std::string plate = "GAM  E00";
    unsigned madeAt = 0;
    float dirt = 0;
    int locks = 1, lights = 0;
    bool engine = false;
    std::vector<std::array<uint8_t, 12>> worn;
    std::map<uint32_t, float> body;
    std::vector<uint32_t> weapons;
    std::string task;
    Entity car;
    int seat = -1;
};

struct State {
    std::map<uint64_t, Thing> things;  // by handle.a
    Entity player;
    std::vector<std::string> log, toasts, errors;
    std::map<std::string, int> calls;       // natives called, by name
    std::vector<Draw> frame;                // what the last tick drew
    std::vector<Font> fonts;
    bool keys[256] = {};
    unsigned tick = 0;
    Vector3 camera;                         // the camera's rotation
    float ground = 0;
    bool attachInDegrees = false, refuseSpawns = false, refuseAttach = false, waypoint = false, jumping = false, shooting = false;
    Vector3 waypointAt;
    Entity aimed;
    int hour = 12, minute = 0, wanted = 0, maxWanted = 5;
    bool clockStopped = false;
    uint32_t weather = 0, timecycle = 0;
    float gravity = 9.8f, timeScale = 1.f;
    bool savesHeld = false, pauseSaveHeld = false;
    int blockedKeyboard = 0, owners = 0, wheel = 0;
    std::map<int, int> menuUsed;            // items of the pretend plugin page used, with their value
};

// What this host says of itself and lacks. HOOK 0 is 0.38.0, or the version in the environment's SIM_HOOK. Which calls it exports is chosen when it is linked (scripts\test.ps1).
struct Config {
    uint32_t hook = 0, game = 1794606036;
    std::string build = "simulator", layer = "simulator";
    std::map<std::string, int> feature;     // getHookFeature's answers; "" is the one for all others, else 1. 0 also refuses
    std::set<std::string> noNatives;        // natives this game does not have
};
SIM_API Config& config();                   // reset() leaves it as it is
SIM_API State& state();
SIM_API bool load(const wchar_t* asi);      // loads the plugin as ViceHook would
SIM_API void tick();                        // one frame: every script runs until it waits
SIM_API void key(int vk, bool down);        // as the keyboard handler gets it
SIM_API void unload();                      // a plugin reload: unload handlers, then the DLL goes
SIM_API void reset();                       // a new world with only the player in it
SIM_API Entity add(int kind, uint64_t model, Vector3 pos);  // something of the game's own

// For tests in which another host runs the plugin and only the world is this one (tests\hosts).
SIM_API void eachNative(void (*f)(uint64_t id, const char* name, void* user), void* user);
SIM_API void callNative(uint64_t id, const uint64_t* args, int n, uint64_t result[4]);
SIM_API Entity spawn(int kind, uint64_t model, Vector3 pos, float heading);

}  // namespace sim
