#include "game/game.h"

#include "core/text.h"

namespace sv::game {

HMODULE module;

Ped me() { return PLAYER::PLAYER_PED_ID(); }
Vehicle myVehicle() {
    const Ped p = me();
    if (!p.valid() || !PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) return {};
    return PED::GET_VEHICLE_PED_IS_USING(p, FALSE);
}
Entity mover() {
    const Vehicle v = myVehicle();
    return v.valid() ? v : me();
}
bool exists(Entity e) { return e.valid() && ENTITY::DOES_ENTITY_EXIST(e); }

Vec3 position(Entity e) { return in(ENTITY::GET_ENTITY_COORDS(e, FALSE)); }
Vec3 rotation(Entity e) { return toDeg(in(ENTITY::GET_ENTITY_ROTATION(e, 2))); }
void setPosition(Entity e, const Vec3& at) { ENTITY::SET_ENTITY_COORDS_NO_OFFSET(e, out(at), FALSE, FALSE, FALSE, 0.f); }
void setRotation(Entity e, const Vec3& deg) { ENTITY::SET_ENTITY_ROTATION(e, out(toRad(deg)), 2, TRUE); }
float heading(Entity e) { return wrapDeg(toDeg(ENTITY::GET_ENTITY_HEADING(e))); }
void setHeading(Entity e, float deg) { ENTITY::SET_ENTITY_HEADING(e, toRad(deg)); }
Vec3 ahead(Entity e, float forward, float up, float right) {
    return in(ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(e, out({right, forward, up})));
}
void teleport(Entity e, const Vec3& at) { ENTITY::SET_ENTITY_COORDS(e, out(at), FALSE, FALSE, FALSE, FALSE, -1.f); }

// natives.h gives GET_ENTITY_MODEL a 32-bit result, but it is the 64-bit model key the spawn calls take.
uint64_t modelOf(Entity e) { return vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, e); }

Camera camera() { return {in(CAM::GET_GAMEPLAY_CAM_COORD()), in(CAM::GET_GAMEPLAY_CAM_ROT(2))}; }

Aim aim(float reach, Entity ignore) {
    const Camera c = camera();
    const ::Vector3 from = out(c.pos), to = out(c.pos + lookDirection(c.rot) * reach);
    VhRayHit hit{};
    if (::raycast(&from, &to, VH_RAY_ALL, ignore, VH_RAY_THROUGH_GLASS, &hit) != 1) return {false, in(to), {}};
    return {true, in(hit.pos), hit.entity};
}

std::optional<float> groundUnder(const Vec3& at, Entity ignore, float reach) {
    const ::Vector3 from = out({at.x, at.y, at.z + 1.f}), to = out({at.x, at.y, at.z - reach});
    VhRayHit hit{};
    if (::raycast(&from, &to, VH_RAY_ALL, ignore, VH_RAY_THROUGH_GLASS, &hit) != 1) return {};
    return hit.pos.z;
}

void keep(Entity e) { ENTITY::SET_ENTITY_AS_MISSION_ENTITY(e, TRUE, TRUE); }

void remove(Entity e) {
    if (!exists(e) || e == me()) return;
    alignas(16) Entity gone = e;
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(gone, TRUE, TRUE);
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&gone));
}

void repair(Vehicle v) {
    VEHICLE::SET_VEHICLE_FIXED(v);
    VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v, 1000.f);
    VEHICLE::SET_VEHICLE_BODY_HEALTH(v, 1000.f);
    VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(v, 1000.f);
}

void heal(Ped p) {
    ENTITY::SET_ENTITY_HEALTH(p, ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE), Entity{}, FALSE, FALSE);
    for (int i = 0; i < 6; i++)  // the ped's six vitals
        if (const float most = PED::VI_GET_PED_VITAL_MAX(p, i); most > 0) PED::VI_SET_PED_VITAL(p, most, i);
}

static Entity nearest(int kind, float radius, Entity except) {
    const ::Vector3 at = out(position(me()));
    Entity found[4];
    const int n = ::worldGetNear(kind, &at, radius, found, 4);
    for (int i = 0; i < n && i < 4; i++)
        if (found[i] != except) return found[i];
    return {};
}
Vehicle nearestVehicle(float radius, Entity except) { return nearest(VH_WORLD_VEHICLES, radius, except); }
Ped nearestPed(float radius) { return nearest(VH_WORLD_PEDS, radius, me()); }

void notify(const std::string& text) { ::showNotification(text.c_str()); }
void log(const std::string& text) { ::logLine(("[SPOONER-VI] " + text).c_str()); }

}  // namespace sv::game
