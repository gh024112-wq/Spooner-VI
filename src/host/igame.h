// Everything the core may ask of the game and of what runs it. The core (src/core, src/ui, src/game, src/modules,
// src/app.*) calls nothing else: no SDK, no runtime, no loader. An adapter implements this for one kind of host and is
// the only code that knows how it was loaded (docs/ARCHITECTURE.md).
//
// The calls have ViceHook's names and meanings, because that is the one plugin interface every supported runtime ends up
// with (docs/COMPATIBILITY.md). A call the host does not have does nothing and returns what a refusal returns: FALSE,
// -1 or 0. It never faults. feature() tells the two apart.
#pragma once
#include <string>

#include "host/types.h"

namespace sv {

// What the adapter can tell about where it runs. Empty or 0 = it can't tell.
struct HostInfo {
    std::string name;         // "ViceHook", "VISE (ViceHook bridge)"
    uint32_t version = 0;     // 0xMMmmpp
    std::string program;      // the process: "vodka.exe"
    std::string layer;        // what the host calls the runtime
    uint32_t build = 0;       // the game's PE timestamp
    std::string buildName;    // the host's name for it
};

enum Feature { FeatureMissing = -2, FeatureUnknown = -1, FeatureNotHere = 0, FeatureWorks = 1 };

class IGame {
public:
    virtual ~IGame() = default;

    // ---- What there is
    virtual HostInfo info() = 0;
    // A call below by name. Missing: this host has no such call. NotHere: it has, but not for this game build.
    // Unknown: it has the call and does not say whether it works.
    virtual Feature feature(const char* call) = 0;
    virtual BOOL nativeExists(uint64_t id) = 0;

    // ---- Script natives, by id. ARGS are cells; the result is up to two.
    virtual void native(uint64_t id, const uint64_t* args, int n, uint64_t result[2]) = 0;
    virtual void wait(DWORD ms) = 0;  // the script fiber's

    // ---- Keyboard, mouse, messages
    virtual BOOL keyIsDown(int vk) = 0;
    virtual int keyToText(DWORD vk, char* out, int cap) = 0;
    virtual BOOL getMouseState(Mouse* out) = 0;
    virtual void blockGameInput(uint32_t what) = 0;
    virtual void blockGameKey(int vk) = 0;
    virtual int inputOwnerPush(const char* name, uint32_t block) = 0;
    virtual BOOL inputOwnerPop(int id) = 0;
    virtual void showNotification(const char* utf8) = 0;
    virtual void logLine(const char* utf8) = 0;

    // ---- Drawing, in fractions of the window
    virtual void drawRect(float x, float y, float w, float h, uint32_t rgba) = 0;
    virtual void drawGradient(float x, float y, float w, float h, uint32_t from, uint32_t to, int across, float radius, float line) = 0;
    virtual void drawBlur(float x, float y, float w, float h, float strength, uint32_t tint) = 0;
    virtual void clipBegin(float x, float y, float w, float h) = 0;
    virtual void clipEnd() = 0;
    virtual void drawText(const char* utf8, float x, float y, float size, uint32_t rgba, int align) = 0;
    virtual void drawTextFont(const char* utf8, float x, float y, float size, uint32_t rgba, int align, int font) = 0;
    virtual int createFont(const char* family, int weight, BOOL italic) = 0;
    virtual float getTextWidthFont(const char* utf8, float size, int font) = 0;

    // ---- Making and finding things
    virtual BOOL spawnObject(uint64_t model, Vector3 at, Object* out) = 0;
    virtual BOOL spawnVehicle(uint64_t model, Vector3 at, float heading, Vehicle* out) = 0;
    virtual BOOL spawnPed(uint64_t model, Vector3 at, float heading, Ped* out) = 0;
    virtual BOOL scriptSpawnCount(int kind, int* count, int* limit) = 0;
    virtual BOOL entityOwnerSet(Entity e, const char* owner) = 0;
    virtual int worldGetNear(int kind, const Vector3* at, float radius, Entity* out, int cap) = 0;
    virtual int raycast(const Vector3* from, const Vector3* to, int flags, Entity ignore, int options, RayHit* hit) = 0;
    virtual BOOL worldToScreen(const Vector3* at, float* x, float* y) = 0;

    // ---- Vehicles
    virtual int getVehicleParts(Vehicle v, uint32_t* out, int cap) = 0;
    virtual BOOL addVehiclePart(Vehicle v, uint32_t part) = 0;
    virtual BOOL removeVehiclePart(Vehicle v, uint32_t part) = 0;
    virtual int vehicleModFits(Vehicle v, uint32_t part) = 0;
    virtual BOOL vehiclePaintNearest(Vehicle v, int slot, uint32_t rgb, uint32_t* part, uint32_t* colour, float* distance) = 0;
    virtual BOOL vehiclePlateGet(Vehicle v, char* out, int cap) = 0;
    virtual BOOL vehiclePlateSet(Vehicle v, const char* text) = 0;
    virtual BOOL vehicleHandlingGet(Vehicle v, uint32_t field, float* out) = 0;
    virtual BOOL vehicleHandlingSet(Vehicle v, uint32_t field, float value) = 0;
    virtual void vehicleHandlingReset(Vehicle v) = 0;

    // ---- Peds
    virtual BOOL giveWeapon(Ped p, uint32_t weapon) = 0;
    virtual int pedAmmo(Ped p, Ammo* out, int cap) = 0;
    virtual BOOL pedAmmoSet(Ped p, uint32_t weapon, int rounds, int total) = 0;
    virtual uint32_t outfitSave(Ped p) = 0;
    virtual BOOL outfitApply(Ped p, uint32_t outfit) = 0;
    virtual void outfitRelease(uint32_t outfit) = 0;
    virtual int pedWorn(Ped p, WornPiece* out, int cap) = 0;
    virtual int pedWornKeys(Ped p, WornPieceKey* out, int cap) = 0;
    virtual BOOL pedWornEquip(Ped p, const uint8_t* key) = 0;
    virtual BOOL pedWornRemove(Ped p, uint32_t item) = 0;
    virtual int pedBody(Ped p, BodyControl* out, int cap) = 0;
    virtual BOOL pedBodySet(Ped p, uint32_t id, float value) = 0;

    // ---- World and saves
    virtual BOOL gravitySet(float strength) = 0;
    virtual BOOL gravityReset() = 0;
    virtual float gravityGet() = 0;
    virtual BOOL timecycleSet(uint32_t modifier, float strength) = 0;
    virtual void timecycleClear() = 0;
    virtual uint32_t holdGameSaves(DWORD ms) = 0;
    virtual BOOL holdPauseSave(DWORD ms, const char* why) = 0;
    virtual int autosaveRunning() = 0;

    // ---- Menu pages of other plugins
    virtual int menuPageList(int* ids, int cap) = 0;
    virtual int menuPageInfo(int page, char* title, int cap) = 0;
    virtual int menuItemInfo(int page, int item, PluginItem* out, char* label, int labelCap, char* options, int optionsCap) = 0;
    virtual BOOL menuItemUse(int page, int item, int value) = 0;
};

// The one in use. The adapter sets it before anything of the core runs.
IGame& host();
void setHost(IGame* game);

}  // namespace sv
