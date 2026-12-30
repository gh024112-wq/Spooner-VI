// Everything SPOONER-VI has placed in the world. The spooner, the vehicle and ped pages and the scene builder all work
// on this one list, so a car spawned from VEHICLE can be moved with the spooner and saved in a scene.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/scene.h"
#include "game/game.h"

namespace sv {

struct Thing {
    Placed d;            // what it should be; pos and rot are read from the game by read()
    Entity e;
    bool adopted = false;  // the game's own, taken over: let go at the end, not deleted
};

class Things {
public:
    std::vector<Thing>& all() { return all_; }
    Thing* find(int id);
    Thing* find(Entity e);
    std::vector<int> ids(const std::function<bool(const Thing&)>& which = {}) const;
    int count(Kind k) const;
    std::vector<std::string> groups() const;

    int selected = 0;  // the id the edit pages work on, 0 = none
    Thing* current() { return find(selected); }

    // Makes D in the world and adds it: a job (it waits). 0, with ERROR, when the game refused.
    int spawn(Placed d, std::string& error);
    // Spawns all of THINGS in order, attaches what is attached, and gives how many came. A job.
    int spawnAll(const std::vector<Placed>& things, const std::function<bool(int done, int of)>& progress, std::string& firstError,
                 std::vector<int>* made = nullptr);
    // Takes a thing of the game's into the list. 0 when it can't be.
    int adopt(Entity e);
    void setNamer(std::function<std::string(Kind, uint64_t)> f) { namer_ = std::move(f); }

    void applyFlags(Thing& t);           // frozen, collision, visible, alpha...
    void move(Thing& t, const Vec3& pos, const Vec3& rot);
    void read(Thing& t);                 // where it is now
    void readLook(Thing& t);             // parts, dirt, clothes
    Placed snapshot(Thing& t) { read(t); readLook(t); return t.d; }

    // Attaching. attach() is a job: it checks how the game takes the angles. moveAttached() just sets the place again.
    bool attach(int child, int parent, std::string& error);
    void moveAttached(Thing& t);
    void detach(Thing& t);

    void remove(int id);                 // deletes it (lets it go when adopted), with nothing left attached to it
    void letGo(int id);                  // leaves it in the world and forgets it
    void removeAll(const std::function<bool(const Thing&)>& which = {});
    void sweep();                        // forgets what the game has taken away

private:
    int add(Placed d, Entity e, bool adopted);
    void attachNow(Thing& child, Thing& parent, bool degrees);
    std::vector<Thing> all_;
    std::function<std::string(Kind, uint64_t)> namer_;
    int nextId_ = 1;
    bool attachDegrees_ = false;
};

// ---- What a vehicle or ped looks like ------------------------------------------------------------------------------
VehicleLook readVehicle(Vehicle v);
void applyVehicle(Vehicle v, const VehicleLook& look);         // no waiting; the plate only right after a spawn
Outfit readOutfit(Ped p, const std::string& modelName);
// Puts OUTFIT on P: a job. Gives how many pieces the game refused, -1 when it can't tell what P wears.
int applyOutfit(Ped p, const Outfit& outfit);
// Starts what a ped should be doing: its scenario, its clip or its behaviour. Loads the clip first, so a job.
bool applyActivity(Ped p, const PedLook& look, std::string& error);
void applyBehaviour(Ped p, Behaviour b);
bool playClip(Ped p, const std::string& dict, const std::string& clip, bool loop, std::string& error);  // a job
void playScenario(Ped p, uint32_t scenario);

}  // namespace sv
