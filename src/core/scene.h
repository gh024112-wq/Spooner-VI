// What a placed thing is, and a scene of them: the one format every save of SPOONER-VI uses (docs/SCENE-FORMAT.md).
// Angles are degrees here and in the files; the game layer turns them into the game's radians.
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/json.h"
#include "core/math.h"

namespace sv {

enum class Kind { Object, Vehicle, Ped };
const char* kindName(Kind k);                       // "object", "vehicle", "ped"
std::optional<Kind> kindFrom(const std::string& s);

struct VehicleLook {
    std::vector<uint32_t> parts;    // every part it has, as the game's part ids: paint, rims, tint, body, performance
    bool partsKnown = false;        // the parts were read from a real vehicle, so the ones not listed come off
    std::string plate;              // up to 8 characters, empty = the game's own
    float dirt = 0;                 // 0..15
    bool engineOn = false;
    bool locked = false;
    int lights = 0;                 // 0 normal, 3 always on
    std::vector<std::pair<uint32_t, float>> handling;  // changed handling fields only
    bool operator==(const VehicleLook&) const = default;
};

using WornKey = std::array<uint8_t, 12>;
struct Outfit {
    uint64_t model = 0;             // the ped model it was saved on: the keys fit that body
    std::string modelName;
    std::vector<WornKey> pieces;
    std::vector<std::pair<uint32_t, float>> body;  // body controls
    bool operator==(const Outfit&) const = default;
};

enum class Behaviour { None, Stand, Wander, Follow, Guard, HandsUp };
inline constexpr int kBehaviours = 6;
const char* behaviourName(Behaviour b);

struct PedLook {
    Outfit outfit;
    Behaviour behaviour = Behaviour::Stand;
    uint32_t scenario = 0;          // plays this scenario when not 0
    std::string scenarioName;
    std::string animDict, animClip; // or this clip
    bool animLoop = true;
    uint32_t weapon = 0;
    std::string weaponName;
    bool operator==(const PedLook&) const = default;
};

struct Placed {
    int id = 0;                     // unique in its scene; attachments name it
    Kind kind = Kind::Object;
    std::string name;               // the model's name, or its key in hex when the name isn't known
    std::string label;              // the player's own name for it
    uint64_t model = 0;
    Vec3 pos, rot;                  // world
    std::string group;
    bool frozen = true, collision = true, visible = true, invincible = false, gravity = true;
    int alpha = 255;
    int lod = 0;                    // draw distance in metres, 0 = the game's own
    int attachedTo = 0;             // the id of another thing in the scene, 0 = none
    int bone = 0;
    Vec3 offset, offsetRot;         // where it sits on it
    VehicleLook vehicle;
    PedLook ped;
    bool operator==(const Placed&) const = default;

    std::string title() const { return label.empty() ? name : label; }
};

// The world as a scene or a world preset keeps it. A part not set is left alone.
struct WorldState {
    std::optional<std::string> weather;
    std::optional<int> hour, minute;
    std::optional<bool> clockPaused;
    std::optional<float> gravity, timeScale, traffic, peds, rain, wind, waves;
    std::optional<std::string> timecycle;
    std::optional<float> timecycleStrength;
    bool operator==(const WorldState&) const = default;
    bool empty() const { return *this == WorldState{}; }
};

struct Scene {
    std::string name;
    Vec3 origin;                    // the middle of it on the ground: what "load it here" moves to the player
    float heading = 0;              // the way the player faced when it was saved, degrees
    std::vector<Placed> things;
    std::optional<WorldState> world;
};

inline constexpr int kSceneVersion = 1;
inline constexpr size_t kMaxThings = 2000;

Json toJson(const Placed& p);
Json toJson(const WorldState& w);
Json toJson(const Outfit& o);
Json toJson(const VehicleLook& v);
Json toJson(const Scene& s);

// Each reader checks what it reads: FALSE with ERROR for anything that would not be safe to hand to the game.
bool fromJson(const Json& j, Placed& out, std::string& error);
bool fromJson(const Json& j, WorldState& out, std::string& error);
bool fromJson(const Json& j, Outfit& out, std::string& error);
bool fromJson(const Json& j, VehicleLook& out, std::string& error);
bool fromJson(const Json& j, Scene& out, std::string& error);

// Moves the whole scene so its origin is at TO and it is turned to HEADING (degrees).
void moveScene(Scene& s, const Vec3& to, float heading);
// The middle of THINGS at the height of the lowest one.
Vec3 middleOf(const std::vector<Placed>& things);
// The order to spawn in: a thing always comes after what it is attached to. Empty when attachments go in a circle.
std::vector<size_t> spawnOrder(const std::vector<Placed>& things);

}  // namespace sv
