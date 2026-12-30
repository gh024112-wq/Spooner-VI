#include "game/skin.h"

namespace sv {
using namespace game;

bool Skin::switchTo(Ped p) { return _UNNAMED::VI_CHANGE_PLAYER_PED(PLAYER::GET_PLAYER_INDEX(), p, FALSE, TRUE, FALSE) != FALSE; }

void Skin::park(Ped p, bool on) {
    ENTITY::SET_ENTITY_VISIBLE(p, !on);
    ENTITY::SET_ENTITY_COLLISION(p, !on, !on, FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(p, on);
    ENTITY::SET_ENTITY_INVINCIBLE(p, on);
}

bool Skin::wear(uint64_t model, const std::string& name, std::string& error) {
    if (myVehicle().valid()) return error = "get out of the vehicle first", false;
    if (ENTITY::IS_ENTITY_DEAD(me())) return error = "not while you are dead", false;
    if (host().autosaveRunning() == 1) return error = "the game is saving, try again in a moment", false;
    // No save may see the other ped, so without the hold there is no change.
    if (host().holdGameSaves(60000) == 0xFFFFFFFFu || !host().holdPauseSave(60000, "Not saved: change back to your character first")) {
        host().holdGameSaves(0), host().holdPauseSave(0, nullptr);
        return error = "the game's saves can't be held here, so changing model isn't safe", false;
    }
    const Ped before = me();
    const Vec3 at = position(before);
    const float face = heading(before);
    Ped fresh;
    if (!host().spawnPed(model, out(at), toRad(face), &fresh)) {
        if (!changed()) done();
        return error = "the game refused " + name, false;
    }
    keep(fresh);
    setPosition(fresh, at);
    const Ped own = changed() ? own_ : before;
    if (me() != before || !switchTo(fresh)) {
        game::remove(fresh);
        if (!changed()) done();
        return error = "the game would not switch you", false;
    }
    if (worn_.valid()) game::remove(worn_);
    else park(own, true);
    own_ = own, worn_ = fresh, name_ = name;
    host().wait(0);
    return true;
}

bool Skin::restore() {
    if (!changed()) return true;
    if (exists(own_)) {
        if (myVehicle().valid()) TASK::CLEAR_PED_TASKS_IMMEDIATELY(me(), FALSE, FALSE);
        const Vec3 at = position(me());
        const float face = heading(me());
        park(own_, false);
        setPosition(own_, at);
        setHeading(own_, face);
        if (me() != own_ && !switchTo(own_)) return park(own_, true), false;
        if (exists(worn_)) game::remove(worn_);
    }
    done();
    return true;
}

void Skin::done() {
    own_ = worn_ = {};
    name_.clear();
    host().holdGameSaves(0);
    host().holdPauseSave(0, nullptr);
}

void Skin::tick() {
    if (!changed()) return;
    host().holdGameSaves(5000);
    host().holdPauseSave(5000, "Not saved: change back to your character first");
    const Ped now = me();
    if (now == own_ || !exists(own_)) {  // the story took over, or a save was loaded
        if (exists(own_)) park(own_, false);
        if (exists(worn_) && worn_ != now) game::remove(worn_);
        return done();
    }
    if (ENTITY::IS_ENTITY_DEAD(now)) restore();
}

}  // namespace sv
