// The game's value types and the host's structures, as the core uses them. They are laid out as script natives and
// ViceHook-style hosts expect; an adapter checks that against its own SDK (src/host/vicehook/adapter.cpp does).
#pragma once
#include <windows.h>

#include <cstdint>

namespace sv {

using Any = uint64_t;   // one raw cell
using Hash = uint32_t;

// A ped, vehicle or object. All zero is none.
struct Entity {
    uint64_t a = 0, b = 0;
    bool valid() const { return a != 0 || b != 0; }
    bool operator==(const Entity&) const = default;
};
using Ped = Entity;
using Vehicle = Entity;
using Object = Entity;

// A place as natives pass it: x and y in one cell, z in the next. The core's own maths uses Vec3 (core/math.h).
struct Vector3 { float x = 0, y = 0, z = 0, w = 0; };

struct Mouse { uint32_t size = sizeof(Mouse); float x = 0, y = 0; BOOL inside = FALSE; uint32_t buttons = 0; int32_t wheel = 0; };
struct RayHit { Vector3 pos, normal; Entity entity; };
struct WornPiece { uint32_t item, category; };
struct WornPieceKey { uint32_t item, category; uint8_t key[12]; uint32_t hasKey; };
struct BodyControl { uint32_t id; float value; };
struct Ammo { uint32_t weapon; int32_t magazineSize, rounds, total; };
struct PluginItem {
    uint32_t size = sizeof(PluginItem);
    int kind = 0;
    const char* label = nullptr;
    const char* options = nullptr;
    int value = 0, min = 0, max = 0, step = 0, link = 0;
    void* callback = nullptr;
    void* context = nullptr;
};

enum Near { NearPeds = 0, NearVehicles = 1, NearObjects = 2 };
enum Block : uint32_t { BlockKeyboard = 1, BlockMouse = 4 };
enum Ray { RayAll = -1, RayThroughGlass = 7 };
enum PluginItemKind { ItemAction, ItemToggle, ItemChoice, ItemSlider, ItemLink, ItemInfo };
enum Handling : uint32_t {
    HandlingMass = 0x4BC594CB, HandlingSpeedCap = 0x03F0E258, HandlingTurnCap = 0xA53EB712, HandlingUpshift = 0x138D6563,
    HandlingGrip = 0x6FAD1258, HandlingBrakeForce = 0x16AA4AD2, HandlingTractionBias = 0x5AE5DD39,
    HandlingWheelspin = 0x320358FF, HandlingSteeringLock = 0x4E509B0D, HandlingHandbrake = 0x69876089, HandlingBrakeBias = 0xDE308644,
};

}  // namespace sv
