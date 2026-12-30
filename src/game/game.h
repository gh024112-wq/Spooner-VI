// The game as SPOONER-VI sees it: short names for the few natives and ViceHook calls everything uses.
// Everything here runs on a script fiber (the menu's, or the job runner's).
#pragma once
#include <windows.h>

#pragma warning(push, 0)
#include "natives.h"
#pragma warning(pop)

#include <optional>
#include <string>

#include "core/math.h"

namespace sv {

inline ::Vector3 out(const Vec3& v) { return {v.x, v.y, v.z}; }
inline Vec3 in(const ::Vector3& v) { return {v.x, v.y, v.z}; }

namespace game {

extern HMODULE module;  // SpoonerVI.asi's

Ped me();
Vehicle myVehicle();   // the one the player sits in, or none
Entity mover();        // that vehicle, or the player on foot
bool exists(Entity e);

Vec3 position(Entity e);
Vec3 rotation(Entity e);  // degrees
void setPosition(Entity e, const Vec3& at);   // exactly there, as position() reads it
void setRotation(Entity e, const Vec3& deg);
float heading(Entity e);  // degrees
void setHeading(Entity e, float deg);
Vec3 ahead(Entity e, float forward, float up = 0, float right = 0);
// Puts a ped or vehicle at AT, as a teleport does: feet or wheels there.
void teleport(Entity e, const Vec3& at);
uint64_t modelOf(Entity e);

struct Camera { Vec3 pos, rot; };  // rot in radians
Camera camera();
// What the camera points at within REACH metres. IGNORE is left out.
struct Aim { bool hit = false; Vec3 at; Entity entity; };
Aim aim(float reach, Entity ignore);
// The ground under AT, looking down from a little above it.
std::optional<float> groundUnder(const Vec3& at, Entity ignore, float reach = 60.f);

void keep(Entity e);    // the game doesn't clean it away
void remove(Entity e);
void repair(Vehicle v);
void heal(Ped p);
Vehicle nearestVehicle(float radius, Entity except = {});
Ped nearestPed(float radius);

void notify(const std::string& text);
void log(const std::string& text);

}  // namespace game
}  // namespace sv
