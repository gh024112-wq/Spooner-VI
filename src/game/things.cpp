#include "game/things.h"

#include <algorithm>
#include <cstring>

#include "core/hash.h"
#include "core/text.h"

namespace sv {
using namespace game;

Thing* Things::find(int id) {
    for (Thing& t : all_)
        if (id && t.d.id == id) return &t;
    return nullptr;
}
Thing* Things::find(Entity e) {
    for (Thing& t : all_)
        if (e.valid() && t.e == e) return &t;
    return nullptr;
}
std::vector<int> Things::ids(const std::function<bool(const Thing&)>& which) const {
    std::vector<int> out;
    for (const Thing& t : all_)
        if (!which || which(t)) out.push_back(t.d.id);
    return out;
}
int Things::count(Kind k) const {
    return static_cast<int>(std::count_if(all_.begin(), all_.end(), [k](const Thing& t) { return t.d.kind == k; }));
}
std::vector<std::string> Things::groups() const {
    std::vector<std::string> out;
    for (const Thing& t : all_)
        if (!t.d.group.empty() && std::find(out.begin(), out.end(), t.d.group) == out.end()) out.push_back(t.d.group);
    std::sort(out.begin(), out.end());
    return out;
}

int Things::add(Placed d, Entity e, bool adopted) {
    d.id = nextId_++;
    host().entityOwnerSet(e, "SPOONER-VI");
    all_.push_back({std::move(d), e, adopted});
    return all_.back().d.id;
}

int Things::spawn(Placed d, std::string& error) {
    if (all_.size() >= kMaxThings) return error = "too many things placed", 0;
    const Cap need = d.kind == Kind::Ped ? Cap::SpawnPeds : d.kind == Kind::Vehicle ? Cap::SpawnVehicles : Cap::SpawnObjects;
    if (const std::string no = compat().why(need); !no.empty()) return error = no, 0;
    int have = 0, limit = 0;
    const int kind = d.kind == Kind::Ped ? NearPeds : d.kind == Kind::Vehicle ? NearVehicles : NearObjects;
    if (host().scriptSpawnCount(kind, &have, &limit) && limit > 0 && have >= limit)
        return error = format("the game's limit of %d %ss from mods is reached", limit, kindName(d.kind)), 0;

    Entity e;
    BOOL ok = FALSE;
    switch (d.kind) {
    case Kind::Object: ok = host().spawnObject(d.model, out(d.pos), &e); break;
    case Kind::Vehicle: ok = host().spawnVehicle(d.model, out(d.pos), toRad(d.rot.z), &e); break;
    case Kind::Ped: ok = host().spawnPed(d.model, out(d.pos), toRad(d.rot.z), &e); break;
    }
    if (!ok || !exists(e)) return error = format("the game refused %s (the log says why)", d.name.c_str()), 0;
    keep(e);
    // The plate can only be given within about a second of the spawn.
    if (d.kind == Kind::Vehicle && !d.vehicle.plate.empty()) host().vehiclePlateSet(e, d.vehicle.plate.c_str());
    const int id = add(std::move(d), e, false);
    Thing* t = find(id);
    setPosition(e, t->d.pos);
    setRotation(e, t->d.rot);
    applyFlags(*t);
    if (t->d.kind == Kind::Vehicle) applyVehicle(e, t->d.vehicle);
    if (t->d.kind == Kind::Ped) {
        const PedLook look = t->d.ped;  // a copy: the list can change while these wait
        if (look.outfit.model) applyOutfit(e, look.outfit);
        if (look.weapon && !host().giveWeapon(e, look.weapon)) log("could not give " + look.weaponName);
        std::string why;
        if (exists(e) && !applyActivity(e, look, why)) log(why);
    }
    return find(id) ? id : (error = "it went away while it was being made", 0);
}

int Things::spawnAll(const std::vector<Placed>& things, const std::function<bool(int, int)>& progress, std::string& firstError,
                     std::vector<int>* made) {
    std::unordered_map<int, int> now;  // the id in THINGS -> the id here
    int done = 0, came = 0;
    for (size_t i : spawnOrder(things)) {
        if (!progress(done++, static_cast<int>(things.size()))) break;
        Placed d = things[i];
        const int was = d.id, parent = d.attachedTo;
        d.attachedTo = 0;
        std::string error;
        const int id = spawn(std::move(d), error);
        if (!id) {
            log(error);
            if (firstError.empty()) firstError = error;
            continue;
        }
        came++;
        now[was] = id;
        if (made) made->push_back(id);
        if (parent) {
            const auto p = now.find(parent);
            if (p == now.end()) error = "what it was attached to did not spawn";
            else attach(id, p->second, error);
            if (!error.empty()) {
                log(error);
                if (firstError.empty()) firstError = error;
            }
        }
        host().wait(0);
    }
    return came;
}

int Things::adopt(Entity e) {
    if (!exists(e) || e == me()) return 0;
    if (Thing* t = find(e)) return t->d.id;
    Placed d;
    if (ENTITY::IS_ENTITY_A_VEHICLE(e)) d.kind = Kind::Vehicle;
    else if (ENTITY::IS_ENTITY_A_PED(e)) d.kind = Kind::Ped;
    else if (ENTITY::IS_ENTITY_AN_OBJECT(e)) d.kind = Kind::Object;
    else return 0;
    d.model = modelOf(e);
    if (!d.model) return 0;
    d.name = namer_ ? namer_(d.kind, d.model) : hex(d.model, 16);
    d.pos = position(e), d.rot = rotation(e);
    d.frozen = ENTITY::_IS_ENTITY_FROZEN(e) != FALSE;
    d.visible = ENTITY::IS_ENTITY_VISIBLE(e) != FALSE;
    if (d.kind == Kind::Ped) d.ped.behaviour = Behaviour::None;
    keep(e);
    return add(std::move(d), e, true);
}

void Things::applyFlags(Thing& t) {
    const Placed& d = t.d;
    ENTITY::SET_ENTITY_COLLISION(t.e, d.collision, d.collision, FALSE);
    ENTITY::SET_ENTITY_VISIBLE(t.e, d.visible);
    ENTITY::SET_ENTITY_INVINCIBLE(t.e, d.invincible);
    ENTITY::SET_ENTITY_CAN_BE_DAMAGED(t.e, !d.invincible);
    ENTITY::SET_ENTITY_HAS_GRAVITY(t.e, d.gravity);
    ENTITY::SET_ENTITY_ALPHA(t.e, d.alpha, FALSE);
    if (d.lod) ENTITY::SET_ENTITY_LOD_DIST(t.e, d.lod);
    ENTITY::FREEZE_ENTITY_POSITION(t.e, d.frozen && !d.attachedTo);
}

void Things::move(Thing& t, const Vec3& pos, const Vec3& rot) {
    t.d.pos = pos;
    t.d.rot = {wrapDeg(rot.x), wrapDeg(rot.y), wrapDeg(rot.z)};
    setPosition(t.e, t.d.pos);
    setRotation(t.e, t.d.rot);
}

void Things::read(Thing& t) {
    if (!exists(t.e)) return;
    t.d.pos = position(t.e);
    t.d.rot = rotation(t.e);
}
void Things::readLook(Thing& t) {
    if (!exists(t.e)) return;
    if (t.d.kind == Kind::Vehicle) {
        const auto handling = t.d.vehicle.handling;
        const bool locked = t.d.vehicle.locked, engine = t.d.vehicle.engineOn;
        const int lights = t.d.vehicle.lights;
        t.d.vehicle = readVehicle(t.e);
        t.d.vehicle.handling = handling, t.d.vehicle.locked = locked, t.d.vehicle.engineOn = engine, t.d.vehicle.lights = lights;
    }
    if (t.d.kind == Kind::Ped) t.d.ped.outfit = readOutfit(t.e, t.d.name);
}

// ---- Attaching -----------------------------------------------------------------------------------------------------

void Things::attachNow(Thing& c, Thing& p, bool degrees) {
    ENTITY::FREEZE_ENTITY_POSITION(c.e, FALSE);
    ENTITY::ATTACH_ENTITY_TO_ENTITY(c.e, p.e, c.d.bone, out(c.d.offset), out(degrees ? c.d.offsetRot : toRad(c.d.offsetRot)), FALSE, FALSE,
                                    c.d.collision, p.d.kind == Kind::Ped, 2);
}

bool Things::attach(int child, int parent, std::string& error) {
    Thing *c = find(child), *p = find(parent);
    if (!c || !p || c == p) return error = "nothing to attach to", false;
    for (Thing* up = p; up; up = find(up->d.attachedTo))
        if (up == c) return error = "that would attach it to itself", false;
    c->d.attachedTo = parent;
    attachNow(*c, *p, attachDegrees_);
    // The unit of this native's angles isn't documented. The others take radians, so that is tried first; a thing that
    // then sits at the wrong angle is attached again in degrees, and what is nearer is kept from then on.
    auto error1 = [&]() -> float {
        host().wait(0), host().wait(0);
        c = find(child), p = find(parent);
        if (!c || !p || !exists(c->e) || !exists(p->e)) return -1.f;
        const Transform want = toWorld({position(p->e), toRad(rotation(p->e))}, {c->d.offset, toRad(c->d.offsetRot)});
        return angleBetween(want.rot, toRad(rotation(c->e)));
    };
    const float first = error1();
    if (first > toRad(8.f) && c->d.bone == 0 && angleBetween({}, toRad(c->d.offsetRot)) > toRad(15.f)) {
        attachNow(*c, *p, !attachDegrees_);
        const float second = error1();
        if (second >= 0 && second < first) {
            attachDegrees_ = !attachDegrees_;
            log(format("ATTACH_ENTITY_TO_ENTITY takes %s here", attachDegrees_ ? "degrees" : "radians"));
        } else if (c && p) attachNow(*c, *p, attachDegrees_);
    }
    if (!c || !p || !ENTITY::IS_ENTITY_ATTACHED(c->e)) {
        if (c) c->d.attachedTo = 0;
        if (c && exists(c->e)) applyFlags(*c);  // frozen again when it was
        return error = "the game did not attach it", false;
    }
    return true;
}

void Things::moveAttached(Thing& t) {
    if (Thing* p = find(t.d.attachedTo)) attachNow(t, *p, attachDegrees_);
}

void Things::detach(Thing& t) {
    if (!t.d.attachedTo) return;
    t.d.attachedTo = 0;
    ENTITY::DETACH_ENTITY(t.e, TRUE, TRUE);
    read(t);
    applyFlags(t);
}

// ---- Removing ------------------------------------------------------------------------------------------------------

void Things::letGo(int id) {
    Thing* t = find(id);
    if (!t) return;
    host().entityOwnerSet(t->e, nullptr);
    all_.erase(all_.begin() + (t - all_.data()));
    if (selected == id) selected = 0;
}

void Things::remove(int id) {
    Thing* t = find(id);
    if (!t) return;
    for (Thing& o : all_)
        if (o.d.attachedTo == id) detach(o);
    if (t->d.attachedTo) detach(*t);
    const Entity e = t->e;
    const bool adopted = t->adopted;
    letGo(id);
    if (adopted) {
        if (exists(e)) ENTITY::FREEZE_ENTITY_POSITION(e, FALSE), ENTITY::SET_ENTITY_COLLISION(e, TRUE, TRUE, FALSE);
        return;
    }
    if (exists(e) && myVehicle() == e) TASK::CLEAR_PED_TASKS_IMMEDIATELY(me(), FALSE, FALSE), teleport(me(), position(e) + Vec3{0, 0, 1});
    game::remove(e);
}

void Things::removeAll(const std::function<bool(const Thing&)>& which) {
    for (int id : ids(which)) remove(id);
}

void Things::sweep() {
    for (size_t i = all_.size(); i-- > 0;)
        if (!exists(all_[i].e)) {
            const int id = all_[i].d.id;
            for (Thing& o : all_)
                if (o.d.attachedTo == id) o.d.attachedTo = 0;
            if (selected == id) selected = 0;
            all_.erase(all_.begin() + static_cast<ptrdiff_t>(i));
        }
}

// ---- Vehicles ------------------------------------------------------------------------------------------------------

VehicleLook readVehicle(Vehicle v) {
    VehicleLook l;
    uint32_t parts[256];
    const int n = host().getVehicleParts(v, parts, 256);
    if (n >= 0) l.partsKnown = true, l.parts.assign(parts, parts + std::min(n, 256));
    char plate[16] = {};
    if (host().vehiclePlateGet(v, plate, sizeof plate)) l.plate = plate;
    // Only what a plate can be given again: the game's own hold nothing else, but a mod's might.
    if (l.plate.size() > 8 || l.plate.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ") != std::string::npos) l.plate.clear();
    l.dirt = std::clamp(VEHICLE::GET_VEHICLE_DIRT_LEVEL(v), 0.f, 15.f);
    return l;
}

void applyVehicle(Vehicle v, const VehicleLook& l) {
    if (l.partsKnown) {
        const VehicleLook has = readVehicle(v);
        auto in = [](const std::vector<uint32_t>& list, uint32_t p) { return std::find(list.begin(), list.end(), p) != list.end(); };
        // First what is missing, as a part takes its slot's old one off; then what is still left over.
        for (uint32_t p : l.parts)
            if (!in(has.parts, p)) host().addVehiclePart(v, p);
        for (uint32_t p : readVehicle(v).parts)
            if (!in(l.parts, p)) host().removeVehiclePart(v, p);
    }
    VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, l.dirt);
    if (l.engineOn) VEHICLE::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
    if (l.locked) VEHICLE::SET_VEHICLE_DOORS_LOCKED(v, 2);
    if (l.lights) VEHICLE::SET_VEHICLE_LIGHTS(v, l.lights);
    for (const auto& [field, value] : l.handling) host().vehicleHandlingSet(v, field, value);
}

// ---- Peds ----------------------------------------------------------------------------------------------------------

Outfit readOutfit(Ped p, const std::string& modelName) {
    Outfit o;
    WornPieceKey worn[96];
    const int n = host().pedWornKeys(p, worn, 96);
    if (n < 0) return o;
    o.model = modelOf(p);
    o.modelName = modelName;
    for (int i = 0; i < std::min(n, 96); i++) {
        if (!worn[i].hasKey) continue;
        WornKey k;
        std::memcpy(k.data(), worn[i].key, 12);
        o.pieces.push_back(k);
    }
    BodyControl body[256];
    const int b = host().pedBody(p, body, 256);
    for (int i = 0; i < std::min(b, 256); i++) o.body.emplace_back(body[i].id, body[i].value);
    return o;
}

int applyOutfit(Ped p, const Outfit& outfit) {
    WornPieceKey worn[96];
    int n = host().pedWornKeys(p, worn, 96);
    if (n < 0) return -1;
    auto itemOf = [](const WornKey& k) { uint32_t i; std::memcpy(&i, k.data(), 4); return i; };
    int refused = 0;
    for (const WornKey& k : outfit.pieces)
        if (!host().pedWornEquip(p, k.data())) refused++;
    // What it wore before and the outfit doesn't have comes off last, so the ped is never bare while pieces load.
    n = host().pedWornKeys(p, worn, 96);
    for (int i = 0; i < std::min(n, 96); i++) {
        const bool wanted = std::any_of(outfit.pieces.begin(), outfit.pieces.end(), [&](const WornKey& k) { return itemOf(k) == worn[i].item; });
        // Pieces without a key can't be saved, so an outfit can't say they should go: they stay.
        if (!wanted && worn[i].hasKey) host().pedWornRemove(p, worn[i].item);
    }
    for (const auto& [id, value] : outfit.body) host().pedBodySet(p, id, value);
    return refused;
}

void applyBehaviour(Ped p, Behaviour b) {
    TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, b != Behaviour::None);
    switch (b) {
    case Behaviour::None: break;
    case Behaviour::Stand: TASK::TASK_STAND_STILL(p, -1); break;
    case Behaviour::Wander: TASK::TASK_WANDER_STANDARD(p, 10.f, 10); break;
    case Behaviour::Follow:
    case Behaviour::Guard: TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(p, me(), out({1.5f, -1.5f, 0}), 2.f, -1, 2.f, TRUE, FALSE, FALSE, FALSE, FALSE); break;
    case Behaviour::HandsUp: TASK::TASK_HANDS_UP(p, -1, Entity{}, 0, 0); break;
    }
    PED::SET_PED_KEEP_TASK(p, TRUE);
}

void playScenario(Ped p, uint32_t scenario) {
    TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
    TASK::TASK_START_SCENARIO_IN_PLACE_HASH(p, scenario, -1, TRUE, 0, ENTITY::GET_ENTITY_HEADING(p), FALSE);
}

bool playClip(Ped p, const std::string& dict, const std::string& clip, bool loop, std::string& error) {
    const int d = static_cast<int>(joaat(dict)), c = static_cast<int>(joaat(clip));
    STREAMING::REQUEST_ANIM_DICT(d);
    for (int i = 0; i < 30 && !STREAMING::HAS_ANIM_DICT_LOADED(d); i++) host().wait(100);
    if (!STREAMING::HAS_ANIM_DICT_LOADED(d)) return error = "the game did not load that animation", false;
    if (!exists(p)) return error = "the ped is gone", false;
    // The settings the game's own scripts hand this native, worked out by ViceHook's author: an 8-byte header, then the
    // dictionary, the clip, the rates, the blend times, the length (-1 = whole) and three words of flags.
    alignas(16) uint8_t block[0x100] = {};
    auto put = [&](size_t at, auto v) { std::memcpy(block + at, &v, sizeof v); };
    put(0x08, d), put(0x0C, c);
    put(0x14, 1.f), put(0x18, 1.f);
    put(0x20, 0.125f), put(0x24, 0.125f);
    put(0x28, int32_t{-1});
    put(0x38, uint64_t{loop ? 1u : 0u}), put(0x40, uint64_t{1}), put(0x48, uint64_t{0x8000});
    put(0x50, -1.f);
    TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
    TASK::PLAY_ENTITY_SCRIPTED_ANIM(p, reinterpret_cast<Any>(block));
    return true;
}

bool applyActivity(Ped p, const PedLook& l, std::string& error) {
    if (l.scenario || !l.animDict.empty()) PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, TRUE);
    if (l.scenario) return playScenario(p, l.scenario), true;
    if (!l.animDict.empty()) return playClip(p, l.animDict, l.animClip, l.animLoop, error);
    return applyBehaviour(p, l.behaviour), true;
}

}  // namespace sv
