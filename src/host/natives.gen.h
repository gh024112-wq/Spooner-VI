// Made by scripts\gen-natives.ps1 from the ViceHook SDK's natives.h: do not edit.
//
// GTA VI NativeDB from ScriptHook VI, licensed under CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/).
// Changed: only the natives SPOONER-VI uses, called through its IGame. docs/API.md says how sure each name is.
#pragma once
#include "host/native.h"

namespace sv {

namespace _UNNAMED {
inline BOOL GET_IS_VEHICLE_ENGINE_RUNNING(Entity p0) { return native::call<BOOL>(0xD33613CFE552CF8Aull, p0); }
inline BOOL VI_CHANGE_PLAYER_PED(int p0, Entity p1, BOOL p2, BOOL p3, BOOL p4) { return native::call<BOOL>(0x0AB768C90340657Cull, p0, p1, p2, p3, p4); }
}

namespace CAM {
inline Vector3 GET_GAMEPLAY_CAM_COORD() { return native::call<Vector3>(0xF467A691A6ACDFDFull); }
inline Vector3 GET_GAMEPLAY_CAM_ROT(int p0) { return native::call<Vector3>(0xA7D6A859FDAD2D4Aull, p0); }
}

namespace CLOCK {
inline int GET_CLOCK_HOURS() { return native::call<int>(0x3D4E6E6637D30DF7ull); }
inline int GET_CLOCK_MINUTES() { return native::call<int>(0x47DC2440B1E9DDCEull); }
inline void PAUSE_CLOCK(BOOL p0, BOOL p1) { native::call<void>(0x6D40C881B2E5A6F3ull, p0, p1); }
inline void SET_CLOCK_TIME(int p0, int p1, int p2, BOOL p3) { native::call<void>(0x04D21127C5AD3A60ull, p0, p1, p2, p3); }
}

namespace ENTITY {
inline BOOL _IS_ENTITY_FROZEN(Entity p0) { return native::call<BOOL>(0xA848BFF0F7C2B682ull, p0); }
inline void APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(Entity p0, int p1, Vector3 p2, BOOL p3, BOOL p4, BOOL p5, BOOL p6) { native::call<void>(0xACCB24C8CE258313ull, p0, p1, p2, p3, p4, p5, p6); }
inline void ATTACH_ENTITY_TO_ENTITY(Entity p0, Entity p1, int p2, Vector3 p3, Vector3 p4, BOOL p5, BOOL p6, BOOL p7, BOOL p8, int p9) { native::call<void>(0x54F86920946442C7ull, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9); }
inline void DELETE_ENTITY(Any p0) { native::call<void>(0x42E65B68B32C7387ull, p0); }
inline void DETACH_ENTITY(Entity p0, BOOL p1, BOOL p2) { native::call<void>(0x4071352C9B321629ull, p0, p1, p2); }
inline BOOL DOES_ENTITY_EXIST(Entity p0) { return native::call<BOOL>(0xD1F0E9882BD42914ull, p0); }
inline void FREEZE_ENTITY_POSITION(Entity p0, BOOL p1) { native::call<void>(0x294E68AB82610485ull, p0, p1); }
inline Vector3 GET_ENTITY_COORDS(Entity p0, BOOL p1) { return native::call<Vector3>(0x6C660BB25792A0F9ull, p0, p1); }
inline Vector3 GET_ENTITY_FORWARD_VECTOR(Entity p0) { return native::call<Vector3>(0xA44F6468DBED263Full, p0); }
inline float GET_ENTITY_HEADING(Entity p0) { return native::call<float>(0x91D0AAF83DCF226Aull, p0); }
inline int GET_ENTITY_MAX_HEALTH(Entity p0, BOOL p1) { return native::call<int>(0x92E8F3C3EA28A89Full, p0, p1); }
inline Vector3 GET_ENTITY_ROTATION(Entity p0, int p1) { return native::call<Vector3>(0x3CD34B701F635079ull, p0, p1); }
inline float GET_ENTITY_SPEED(Entity p0) { return native::call<float>(0x5ACC207E04945AEFull, p0); }
inline Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Entity p0, Vector3 p1) { return native::call<Vector3>(0x4F1ED7B7E7660CD7ull, p0, p1); }
inline BOOL HAS_COLLISION_LOADED_AROUND_ENTITY(Entity p0) { return native::call<BOOL>(0xAD4630A3414E9FF6ull, p0); }
inline BOOL IS_ENTITY_A_PED(Entity p0) { return native::call<BOOL>(0xD225B15A307E896Eull, p0); }
inline BOOL IS_ENTITY_A_VEHICLE(Entity p0) { return native::call<BOOL>(0xA03313B33C26950Bull, p0); }
inline BOOL IS_ENTITY_AN_OBJECT(Entity p0) { return native::call<BOOL>(0x5C8A0210F5D85AB9ull, p0); }
inline BOOL IS_ENTITY_ATTACHED(Entity p0) { return native::call<BOOL>(0x40A63F48119529C5ull, p0); }
inline BOOL IS_ENTITY_DEAD(Entity p0) { return native::call<BOOL>(0x18AFB44582A4E077ull, p0); }
inline BOOL IS_ENTITY_VISIBLE(Entity p0) { return native::call<BOOL>(0x805BFB3500369134ull, p0); }
inline void SET_ENTITY_ALPHA(Entity p0, int p1, BOOL p2) { native::call<void>(0xE2618458F20896D4ull, p0, p1, p2); }
inline void SET_ENTITY_AS_MISSION_ENTITY(Entity p0, BOOL p1, BOOL p2) { native::call<void>(0xF7D1A79123E63D77ull, p0, p1, p2); }
inline void SET_ENTITY_CAN_BE_DAMAGED(Entity p0, BOOL p1) { native::call<void>(0x46F179E0F2F92ADDull, p0, p1); }
inline void SET_ENTITY_COLLISION(Entity p0, BOOL p1, BOOL p2, BOOL p3) { native::call<void>(0xF6BAC47309907DF6ull, p0, p1, p2, p3); }
inline void SET_ENTITY_COORDS(Entity p0, Vector3 p1, BOOL p2, BOOL p3, BOOL p4, BOOL p5, float p6) { native::call<void>(0xF9F5FD94F97BC258ull, p0, p1, p2, p3, p4, p5, p6); }
inline void SET_ENTITY_COORDS_NO_OFFSET(Entity p0, Vector3 p1, BOOL p2, BOOL p3, BOOL p4, float p5) { native::call<void>(0x53E25C7ADC65CCAEull, p0, p1, p2, p3, p4, p5); }
inline void SET_ENTITY_HAS_GRAVITY(Entity p0, BOOL p1) { native::call<void>(0x5EF7C058F31248D7ull, p0, p1); }
inline void SET_ENTITY_HEADING(Entity p0, float p1) { native::call<void>(0xBA3B9AE430D463F9ull, p0, p1); }
inline void SET_ENTITY_HEALTH(Entity p0, int p1, Entity p2, BOOL p3, BOOL p4) { native::call<void>(0x742054EA53D89812ull, p0, p1, p2, p3, p4); }
inline void SET_ENTITY_INVINCIBLE(Entity p0, BOOL p1) { native::call<void>(0x3BD903475A3C78C9ull, p0, p1); }
inline void SET_ENTITY_LOD_DIST(Entity p0, int p1) { native::call<void>(0x58378840A04BF80Full, p0, p1); }
inline void SET_ENTITY_ROTATION(Entity p0, Vector3 p1, int p2, BOOL p3) { native::call<void>(0x0121BBE16337CEB2ull, p0, p1, p2, p3); }
inline void SET_ENTITY_VELOCITY(Entity p0, Vector3 p1) { native::call<void>(0x91692E90E3664484ull, p0, p1); }
inline void SET_ENTITY_VISIBLE(Entity p0, BOOL p1) { native::call<void>(0x37B27ED0E86B4B03ull, p0, p1); }
}

namespace FIRE {
inline void ADD_EXPLOSION(Vector3 p0, int p1, float p2, BOOL p3, BOOL p4, float p5) { native::call<void>(0x6256DACF8290A709ull, p0, p1, p2, p3, p4, p5); }
inline void START_ENTITY_FIRE(Entity p0, float p1, int p2, int p3) { native::call<void>(0x5BB297DD3B238BE7ull, p0, p1, p2, p3); }
}

namespace HUD {
inline BOOL IS_WAYPOINT_ACTIVE() { return native::call<BOOL>(0x3954A11BDFD4E440ull); }
}

namespace MAP {
inline Vector3 _GET_WAYPOINT_COORDS() { return native::call<Vector3>(0x3C0878C4D64CF2F8ull); }
}

namespace MISC {
inline void CLEAR_AREA(Vector3 p0, float p1, Any p2) { native::call<void>(0x15882A4EC477D569ull, p0, p1, p2); }
inline void CLEAR_WEATHER_TYPE_PERSIST() { native::call<void>(0xECE1B51627A201A3ull); }
inline void FORCE_LIGHTNING_FLASH() { native::call<void>(0xAEF05F7FC9624A4Dull); }
inline void SET_RAIN(float p0) { native::call<void>(0xD97CF029E6C203FAull, p0); }
inline void SET_TIME_SCALE(float p0) { native::call<void>(0xAF7AB7A9697D509Full, p0); }
inline void SET_WEATHER_TYPE(Hash p0, BOOL p1, BOOL p2, BOOL p3, float p4, BOOL p5, BOOL p6) { native::call<void>(0x01F6A4A5A6E8B0E5ull, p0, p1, p2, p3, p4, p5, p6); }
inline void SET_WIND_SPEED(float p0) { native::call<void>(0x23FB56602FF3D27Dull, p0); }
inline void WATER_OVERRIDE_SET_STRENGTH(float p0) { native::call<void>(0x4D39395F74FBE457ull, p0); }
}

namespace OBJECT {
inline BOOL PLACE_OBJECT_ON_GROUND_PROPERLY(Entity p0, BOOL p1, BOOL p2) { return native::call<BOOL>(0x11DF055CA757AF15ull, p0, p1, p2); }
}

namespace PED {
inline void _RESTORE_PED_STAMINA(Entity p0, float p1) { native::call<void>(0x76405DE098A97F2Full, p0, p1); }
inline Entity GET_VEHICLE_PED_IS_USING(Entity p0, BOOL p1) { return native::call<Entity>(0xE5D157829F6B52FEull, p0, p1); }
inline BOOL IS_PED_IN_ANY_VEHICLE(Entity p0, BOOL p1, BOOL p2, BOOL p3) { return native::call<BOOL>(0xE2DA35F466854298ull, p0, p1, p2, p3); }
inline BOOL IS_PED_JUMPING(Entity p0) { return native::call<BOOL>(0xFF5F4068312543A6ull, p0); }
inline BOOL IS_PED_SHOOTING(Entity p0) { return native::call<BOOL>(0x32F80E5ECB9E97D7ull, p0); }
inline void SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(Entity p0, BOOL p1) { native::call<void>(0x9268240B607556B2ull, p0, p1); }
inline void SET_CREATE_RANDOM_COPS(BOOL p0) { native::call<void>(0xFDB2AC92EFD1974Dull, p0); }
inline void SET_PED_CAN_RAGDOLL(Entity p0, BOOL p1) { native::call<void>(0xA95AB1D54ED7C88Full, p0, p1); }
inline void SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(float p0) { native::call<void>(0x20E10293D13ADD21ull, p0); }
inline void SET_PED_INTO_VEHICLE(Entity p0, Entity p1, int p2) { native::call<void>(0x61E3F9C208A4F29Dull, p0, p1, p2); }
inline void SET_PED_KEEP_TASK(Entity p0, BOOL p1) { native::call<void>(0xF043FD1068E2C789ull, p0, p1); }
inline void SET_PED_MOVE_RATE_OVERRIDE(Entity p0, float p1) { native::call<void>(0x5AF5C62EF7A407F0ull, p0, p1); }
inline void SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(float p0) { native::call<void>(0x5E3FC76785AA9EBCull, p0); }
inline void VI_CLEAR_PED_MOVE_RATE_OVERRIDE(Entity p0) { native::call<void>(0xA61F8F084BE6748Aull, p0); }
inline float VI_GET_PED_VITAL_MAX(Entity p0, int p1) { return native::call<float>(0x9B2B5774602469A3ull, p0, p1); }
inline void VI_SET_PED_VITAL(Entity p0, float p1, int p2) { native::call<void>(0xC3357AF4A6E5DEC9ull, p0, p1, p2); }
}

namespace PLAYER {
inline void _SET_DISABLE_PLAYER_WANTED_LEVEL(Entity p0, BOOL p1) { native::call<void>(0xC6E004E4798B2EC7ull, p0, p1); }
inline void CLEAR_PLAYER_WANTED_LEVEL(Entity p0) { native::call<void>(0x6D738559B1B46693ull, p0); }
inline BOOL GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(int p0, Any p1) { return native::call<BOOL>(0xF47CF152597E83EEull, p0, p1); }
inline int GET_MAX_WANTED_LEVEL() { return native::call<int>(0x1D4867B52FB3052Eull); }
inline int GET_PLAYER_INDEX() { return native::call<int>(0x26A8372BB81C7A4Full); }
inline int GET_PLAYER_WANTED_LEVEL(Entity p0) { return native::call<int>(0xF6740262543ACD06ull, p0); }
inline Entity PLAYER_PED_ID() { return native::call<Entity>(0x6471F11FF69D8A77ull); }
inline void SET_EVERYONE_IGNORE_PLAYER(Entity p0, BOOL p1) { native::call<void>(0x76DA47ADCB9CF589ull, p0, p1); }
inline void SET_MAX_WANTED_LEVEL(int p0) { native::call<void>(0x11DC91E6D75B42D3ull, p0); }
inline void SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(int p0, float p1) { native::call<void>(0x14308F2177663DBBull, p0, p1); }
inline void SET_POLICE_IGNORE_PLAYER(Entity p0, BOOL p1) { native::call<void>(0x3CDC5451252F7504ull, p0, p1); }
inline void VI_RAISE_PLAYER_WANTED_LEVEL(Entity p0, int p1) { native::call<void>(0x88C97E5E37D82C5Full, p0, p1); }
}

namespace STREAMING {
inline BOOL HAS_ANIM_DICT_LOADED(int p0) { return native::call<BOOL>(0xFF64BF35D8009017ull, p0); }
inline void REQUEST_ANIM_DICT(int p0) { native::call<void>(0xCDE06B4B579D5D52ull, p0); }
inline void REQUEST_COLLISION_AT_COORD(Vector3 p0) { native::call<void>(0x9D5FCC36F5C8DF0Eull, p0); }
}

namespace TASK {
inline void CLEAR_PED_TASKS(Entity p0, BOOL p1, BOOL p2) { native::call<void>(0xE9500D321E10C3EDull, p0, p1, p2); }
inline void CLEAR_PED_TASKS_IMMEDIATELY(Entity p0, BOOL p1, BOOL p2) { native::call<void>(0x834CDF67555CB075ull, p0, p1, p2); }
inline void PLAY_ENTITY_SCRIPTED_ANIM(Entity p0, Any p1) { native::call<void>(0xB818030E885E113Aull, p0, p1); }
inline void STOP_ANIM_TASK(Entity p0, int p1, int p2, float p3) { native::call<void>(0x2BF15FF56800C95Eull, p0, p1, p2, p3); }
inline void TASK_COMBAT_PED(Entity p0, Entity p1, Hash p2, int p3, int p4, int p5) { native::call<void>(0xF8453B7B0E991B7Bull, p0, p1, p2, p3, p4, p5); }
inline void TASK_FOLLOW_TO_OFFSET_OF_ENTITY(Entity p0, Entity p1, Vector3 p2, float p3, int p4, float p5, BOOL p6, BOOL p7, BOOL p8, BOOL p9, BOOL p10) { native::call<void>(0xCA847381CFB51BD1ull, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10); }
inline void TASK_HANDS_UP(Entity p0, int p1, Entity p2, int p3, int p4) { native::call<void>(0x865806EF0D154CE6ull, p0, p1, p2, p3, p4); }
inline void TASK_STAND_STILL(Entity p0, int p1) { native::call<void>(0x126CE6A66E641EC1ull, p0, p1); }
inline void TASK_START_SCENARIO_IN_PLACE_HASH(Entity p0, Hash p1, int p2, BOOL p3, Hash p4, float p5, BOOL p6) { native::call<void>(0xEDD6EAB0ADB4ABC9ull, p0, p1, p2, p3, p4, p5, p6); }
inline void TASK_VEHICLE_DRIVE_TO_COORD(Entity p0, Entity p1, Vector3 p2, float p3, int p4, Hash p5, int p6, float p7, float p8) { native::call<void>(0x9A6288581D5D55D0ull, p0, p1, p2, p3, p4, p5, p6, p7, p8); }
inline void TASK_VEHICLE_DRIVE_WANDER(Entity p0, Entity p1, float p2, Hash p3, BOOL p4) { native::call<void>(0x62CC82FFB7FEBD6Aull, p0, p1, p2, p3, p4); }
inline void TASK_WANDER_STANDARD(Entity p0, float p1, int p2) { native::call<void>(0xD8B095E444631F88ull, p0, p1, p2); }
}

namespace VEHICLE {
inline float GET_VEHICLE_DIRT_LEVEL(Entity p0) { return native::call<float>(0x08DEC77710F86AAAull, p0); }
inline int GET_VEHICLE_DOOR_LOCK_STATUS(Entity p0) { return native::call<int>(0xB0DB962C379802EBull, p0); }
inline BOOL IS_VEHICLE_SEAT_FREE(Entity p0, int p1) { return native::call<BOOL>(0x355B131B1FAD3E4Eull, p0, p1); }
inline void SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float p0) { native::call<void>(0xC729E2B501205689ull, p0); }
inline void SET_RANDOM_BOATS(BOOL p0) { native::call<void>(0xB1C924780BB2BB92ull, p0); }
inline void SET_RANDOM_TRAINS(BOOL p0) { native::call<void>(0x817D5675EEA93911ull, p0); }
inline void SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float p0) { native::call<void>(0x6F1E15F3E06E2BBBull, p0); }
inline void SET_VEHICLE_BODY_HEALTH(Entity p0, float p1) { native::call<void>(0x0D73985FAA33551Bull, p0, p1); }
inline void SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(Entity p0, BOOL p1) { native::call<void>(0x17EEABE3B407ECE5ull, p0, p1); }
inline void SET_VEHICLE_CHEAT_POWER_INCREASE(Entity p0, float p1) { native::call<void>(0xAD41E5E73182066Bull, p0, p1); }
inline void SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float p0) { native::call<void>(0x03D84ECC9F9C8B14ull, p0); }
inline void SET_VEHICLE_DIRT_LEVEL(Entity p0, float p1) { native::call<void>(0x116EA2F58A73CB9Full, p0, p1); }
inline void SET_VEHICLE_DOOR_OPEN(Entity p0, int p1, BOOL p2, BOOL p3) { native::call<void>(0x5B98DBEDAAF31C6Dull, p0, p1, p2, p3); }
inline void SET_VEHICLE_DOORS_LOCKED(Entity p0, int p1) { native::call<void>(0xF8A2AA2669087595ull, p0, p1); }
inline void SET_VEHICLE_DOORS_SHUT(Entity p0, BOOL p1) { native::call<void>(0xA4EE0DA55B00329Bull, p0, p1); }
inline void SET_VEHICLE_ENGINE_HEALTH(Entity p0, float p1) { native::call<void>(0x74B9AB107423A466ull, p0, p1); }
inline void SET_VEHICLE_ENGINE_ON(Entity p0, BOOL p1, BOOL p2, BOOL p3) { native::call<void>(0x3465D18749B305EBull, p0, p1, p2, p3); }
inline void SET_VEHICLE_FIXED(Entity p0) { native::call<void>(0x562E51A9867EED7Dull, p0); }
inline void SET_VEHICLE_FORWARD_SPEED(Entity p0, float p1, BOOL p2) { native::call<void>(0x60ED09180606D50Bull, p0, p1, p2); }
inline void SET_VEHICLE_GRAVITY(Entity p0, BOOL p1) { native::call<void>(0x588ADBCC60B33179ull, p0, p1); }
inline void SET_VEHICLE_HAS_MUTED_SIRENS(Entity p0, BOOL p1) { native::call<void>(0xA8F21F3C1960BF50ull, p0, p1); }
inline void SET_VEHICLE_LIGHTS(Entity p0, int p1) { native::call<void>(0x6AD351829D60F5F1ull, p0, p1); }
inline BOOL SET_VEHICLE_ON_GROUND_PROPERLY(Entity p0, BOOL p1, int p2, BOOL p3) { return native::call<BOOL>(0xFE1F80AD8D9CCCDAull, p0, p1, p2, p3); }
inline void SET_VEHICLE_PETROL_TANK_HEALTH(Entity p0, float p1) { native::call<void>(0x1C4136B3954D6E71ull, p0, p1); }
inline void SET_VEHICLE_SIREN(Entity p0, BOOL p1) { native::call<void>(0x1B9107B9A2DDFF65ull, p0, p1); }
inline void SET_VEHICLE_TYRES_CAN_BURST(Entity p0, BOOL p1) { native::call<void>(0xCAEF901A142F5B16ull, p0, p1); }
}

namespace WEAPON {
inline void SET_CURRENT_PED_WEAPON(Entity p0, Hash p1, BOOL p2, int p3, BOOL p4, BOOL p5, int p6) { native::call<void>(0xAB6883F352096D4Dull, p0, p1, p2, p3, p4, p5, p6); }
inline void SET_PED_INFINITE_AMMO_CLIP(Entity p0, BOOL p1) { native::call<void>(0x494358BE0455E1F9ull, p0, p1); }
}

// Looked up in the game when SPOONER-VI starts.
inline constexpr native::Name kNativesUsed[] = {
    {0xD33613CFE552CF8Aull, "_UNNAMED::GET_IS_VEHICLE_ENGINE_RUNNING"},
    {0x0AB768C90340657Cull, "_UNNAMED::VI_CHANGE_PLAYER_PED"},
    {0xF467A691A6ACDFDFull, "CAM::GET_GAMEPLAY_CAM_COORD"},
    {0xA7D6A859FDAD2D4Aull, "CAM::GET_GAMEPLAY_CAM_ROT"},
    {0x3D4E6E6637D30DF7ull, "CLOCK::GET_CLOCK_HOURS"},
    {0x47DC2440B1E9DDCEull, "CLOCK::GET_CLOCK_MINUTES"},
    {0x6D40C881B2E5A6F3ull, "CLOCK::PAUSE_CLOCK"},
    {0x04D21127C5AD3A60ull, "CLOCK::SET_CLOCK_TIME"},
    {0xA848BFF0F7C2B682ull, "ENTITY::_IS_ENTITY_FROZEN"},
    {0xACCB24C8CE258313ull, "ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS"},
    {0x54F86920946442C7ull, "ENTITY::ATTACH_ENTITY_TO_ENTITY"},
    {0x42E65B68B32C7387ull, "ENTITY::DELETE_ENTITY"},
    {0x4071352C9B321629ull, "ENTITY::DETACH_ENTITY"},
    {0xD1F0E9882BD42914ull, "ENTITY::DOES_ENTITY_EXIST"},
    {0x294E68AB82610485ull, "ENTITY::FREEZE_ENTITY_POSITION"},
    {0x6C660BB25792A0F9ull, "ENTITY::GET_ENTITY_COORDS"},
    {0xA44F6468DBED263Full, "ENTITY::GET_ENTITY_FORWARD_VECTOR"},
    {0x91D0AAF83DCF226Aull, "ENTITY::GET_ENTITY_HEADING"},
    {0x92E8F3C3EA28A89Full, "ENTITY::GET_ENTITY_MAX_HEALTH"},
    {0x6DEF2C9A2589560Cull, "ENTITY::GET_ENTITY_MODEL"},
    {0x3CD34B701F635079ull, "ENTITY::GET_ENTITY_ROTATION"},
    {0x5ACC207E04945AEFull, "ENTITY::GET_ENTITY_SPEED"},
    {0x4F1ED7B7E7660CD7ull, "ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS"},
    {0xAD4630A3414E9FF6ull, "ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY"},
    {0xD225B15A307E896Eull, "ENTITY::IS_ENTITY_A_PED"},
    {0xA03313B33C26950Bull, "ENTITY::IS_ENTITY_A_VEHICLE"},
    {0x5C8A0210F5D85AB9ull, "ENTITY::IS_ENTITY_AN_OBJECT"},
    {0x40A63F48119529C5ull, "ENTITY::IS_ENTITY_ATTACHED"},
    {0x18AFB44582A4E077ull, "ENTITY::IS_ENTITY_DEAD"},
    {0x805BFB3500369134ull, "ENTITY::IS_ENTITY_VISIBLE"},
    {0xE2618458F20896D4ull, "ENTITY::SET_ENTITY_ALPHA"},
    {0xF7D1A79123E63D77ull, "ENTITY::SET_ENTITY_AS_MISSION_ENTITY"},
    {0x46F179E0F2F92ADDull, "ENTITY::SET_ENTITY_CAN_BE_DAMAGED"},
    {0xF6BAC47309907DF6ull, "ENTITY::SET_ENTITY_COLLISION"},
    {0xF9F5FD94F97BC258ull, "ENTITY::SET_ENTITY_COORDS"},
    {0x53E25C7ADC65CCAEull, "ENTITY::SET_ENTITY_COORDS_NO_OFFSET"},
    {0x5EF7C058F31248D7ull, "ENTITY::SET_ENTITY_HAS_GRAVITY"},
    {0xBA3B9AE430D463F9ull, "ENTITY::SET_ENTITY_HEADING"},
    {0x742054EA53D89812ull, "ENTITY::SET_ENTITY_HEALTH"},
    {0x3BD903475A3C78C9ull, "ENTITY::SET_ENTITY_INVINCIBLE"},
    {0x58378840A04BF80Full, "ENTITY::SET_ENTITY_LOD_DIST"},
    {0x0121BBE16337CEB2ull, "ENTITY::SET_ENTITY_ROTATION"},
    {0x91692E90E3664484ull, "ENTITY::SET_ENTITY_VELOCITY"},
    {0x37B27ED0E86B4B03ull, "ENTITY::SET_ENTITY_VISIBLE"},
    {0x6256DACF8290A709ull, "FIRE::ADD_EXPLOSION"},
    {0x5BB297DD3B238BE7ull, "FIRE::START_ENTITY_FIRE"},
    {0x3954A11BDFD4E440ull, "HUD::IS_WAYPOINT_ACTIVE"},
    {0x3C0878C4D64CF2F8ull, "MAP::_GET_WAYPOINT_COORDS"},
    {0x15882A4EC477D569ull, "MISC::CLEAR_AREA"},
    {0xECE1B51627A201A3ull, "MISC::CLEAR_WEATHER_TYPE_PERSIST"},
    {0xAEF05F7FC9624A4Dull, "MISC::FORCE_LIGHTNING_FLASH"},
    {0xD97CF029E6C203FAull, "MISC::SET_RAIN"},
    {0xAF7AB7A9697D509Full, "MISC::SET_TIME_SCALE"},
    {0x01F6A4A5A6E8B0E5ull, "MISC::SET_WEATHER_TYPE"},
    {0x23FB56602FF3D27Dull, "MISC::SET_WIND_SPEED"},
    {0x4D39395F74FBE457ull, "MISC::WATER_OVERRIDE_SET_STRENGTH"},
    {0x11DF055CA757AF15ull, "OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY"},
    {0x76405DE098A97F2Full, "PED::_RESTORE_PED_STAMINA"},
    {0xE5D157829F6B52FEull, "PED::GET_VEHICLE_PED_IS_USING"},
    {0xE2DA35F466854298ull, "PED::IS_PED_IN_ANY_VEHICLE"},
    {0xFF5F4068312543A6ull, "PED::IS_PED_JUMPING"},
    {0x32F80E5ECB9E97D7ull, "PED::IS_PED_SHOOTING"},
    {0x9268240B607556B2ull, "PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS"},
    {0xFDB2AC92EFD1974Dull, "PED::SET_CREATE_RANDOM_COPS"},
    {0xA95AB1D54ED7C88Full, "PED::SET_PED_CAN_RAGDOLL"},
    {0x20E10293D13ADD21ull, "PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME"},
    {0x61E3F9C208A4F29Dull, "PED::SET_PED_INTO_VEHICLE"},
    {0xF043FD1068E2C789ull, "PED::SET_PED_KEEP_TASK"},
    {0x5AF5C62EF7A407F0ull, "PED::SET_PED_MOVE_RATE_OVERRIDE"},
    {0x5E3FC76785AA9EBCull, "PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME"},
    {0xA61F8F084BE6748Aull, "PED::VI_CLEAR_PED_MOVE_RATE_OVERRIDE"},
    {0x9B2B5774602469A3ull, "PED::VI_GET_PED_VITAL_MAX"},
    {0xC3357AF4A6E5DEC9ull, "PED::VI_SET_PED_VITAL"},
    {0xC6E004E4798B2EC7ull, "PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL"},
    {0x6D738559B1B46693ull, "PLAYER::CLEAR_PLAYER_WANTED_LEVEL"},
    {0xF47CF152597E83EEull, "PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT"},
    {0x1D4867B52FB3052Eull, "PLAYER::GET_MAX_WANTED_LEVEL"},
    {0x26A8372BB81C7A4Full, "PLAYER::GET_PLAYER_INDEX"},
    {0xF6740262543ACD06ull, "PLAYER::GET_PLAYER_WANTED_LEVEL"},
    {0x6471F11FF69D8A77ull, "PLAYER::PLAYER_PED_ID"},
    {0x76DA47ADCB9CF589ull, "PLAYER::SET_EVERYONE_IGNORE_PLAYER"},
    {0x11DC91E6D75B42D3ull, "PLAYER::SET_MAX_WANTED_LEVEL"},
    {0x14308F2177663DBBull, "PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER"},
    {0x3CDC5451252F7504ull, "PLAYER::SET_POLICE_IGNORE_PLAYER"},
    {0x88C97E5E37D82C5Full, "PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL"},
    {0xFF64BF35D8009017ull, "STREAMING::HAS_ANIM_DICT_LOADED"},
    {0xCDE06B4B579D5D52ull, "STREAMING::REQUEST_ANIM_DICT"},
    {0x9D5FCC36F5C8DF0Eull, "STREAMING::REQUEST_COLLISION_AT_COORD"},
    {0xE9500D321E10C3EDull, "TASK::CLEAR_PED_TASKS"},
    {0x834CDF67555CB075ull, "TASK::CLEAR_PED_TASKS_IMMEDIATELY"},
    {0xB818030E885E113Aull, "TASK::PLAY_ENTITY_SCRIPTED_ANIM"},
    {0x2BF15FF56800C95Eull, "TASK::STOP_ANIM_TASK"},
    {0xF8453B7B0E991B7Bull, "TASK::TASK_COMBAT_PED"},
    {0xCA847381CFB51BD1ull, "TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY"},
    {0x865806EF0D154CE6ull, "TASK::TASK_HANDS_UP"},
    {0x126CE6A66E641EC1ull, "TASK::TASK_STAND_STILL"},
    {0xEDD6EAB0ADB4ABC9ull, "TASK::TASK_START_SCENARIO_IN_PLACE_HASH"},
    {0x9A6288581D5D55D0ull, "TASK::TASK_VEHICLE_DRIVE_TO_COORD"},
    {0x62CC82FFB7FEBD6Aull, "TASK::TASK_VEHICLE_DRIVE_WANDER"},
    {0xD8B095E444631F88ull, "TASK::TASK_WANDER_STANDARD"},
    {0x08DEC77710F86AAAull, "VEHICLE::GET_VEHICLE_DIRT_LEVEL"},
    {0xB0DB962C379802EBull, "VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS"},
    {0x355B131B1FAD3E4Eull, "VEHICLE::IS_VEHICLE_SEAT_FREE"},
    {0xC729E2B501205689ull, "VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME"},
    {0xB1C924780BB2BB92ull, "VEHICLE::SET_RANDOM_BOATS"},
    {0x817D5675EEA93911ull, "VEHICLE::SET_RANDOM_TRAINS"},
    {0x6F1E15F3E06E2BBBull, "VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME"},
    {0x0D73985FAA33551Bull, "VEHICLE::SET_VEHICLE_BODY_HEALTH"},
    {0x17EEABE3B407ECE5ull, "VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED"},
    {0xAD41E5E73182066Bull, "VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE"},
    {0x03D84ECC9F9C8B14ull, "VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME"},
    {0x116EA2F58A73CB9Full, "VEHICLE::SET_VEHICLE_DIRT_LEVEL"},
    {0x5B98DBEDAAF31C6Dull, "VEHICLE::SET_VEHICLE_DOOR_OPEN"},
    {0xF8A2AA2669087595ull, "VEHICLE::SET_VEHICLE_DOORS_LOCKED"},
    {0xA4EE0DA55B00329Bull, "VEHICLE::SET_VEHICLE_DOORS_SHUT"},
    {0x74B9AB107423A466ull, "VEHICLE::SET_VEHICLE_ENGINE_HEALTH"},
    {0x3465D18749B305EBull, "VEHICLE::SET_VEHICLE_ENGINE_ON"},
    {0x562E51A9867EED7Dull, "VEHICLE::SET_VEHICLE_FIXED"},
    {0x60ED09180606D50Bull, "VEHICLE::SET_VEHICLE_FORWARD_SPEED"},
    {0x588ADBCC60B33179ull, "VEHICLE::SET_VEHICLE_GRAVITY"},
    {0xA8F21F3C1960BF50ull, "VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS"},
    {0x6AD351829D60F5F1ull, "VEHICLE::SET_VEHICLE_LIGHTS"},
    {0xFE1F80AD8D9CCCDAull, "VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY"},
    {0x1C4136B3954D6E71ull, "VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH"},
    {0x1B9107B9A2DDFF65ull, "VEHICLE::SET_VEHICLE_SIREN"},
    {0xCAEF901A142F5B16ull, "VEHICLE::SET_VEHICLE_TYRES_CAN_BURST"},
    {0xAB6883F352096D4Dull, "WEAPON::SET_CURRENT_PED_WEAPON"},
    {0x494358BE0455E1F9ull, "WEAPON::SET_PED_INFINITE_AMMO_CLIP"},
};

}  // namespace sv
