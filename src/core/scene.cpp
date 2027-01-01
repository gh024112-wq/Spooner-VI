#include "core/scene.h"

#include <cmath>
#include <unordered_map>
#include <unordered_set>

#include "core/text.h"

namespace sv {
namespace {

constexpr float kWorldLimit = 100000.f;  // metres from the middle of the map, far past its edge

Json vec(const Vec3& v) {
    Json a = Json::array();
    a.push(v.x), a.push(v.y), a.push(v.z);
    return a;
}
bool readVec(const Json& j, const char* what, float limit, Vec3& out, std::string& error) {
    const auto& i = j.items();
    if (!j.isArray() || i.size() != 3 || !i[0].isNumber() || !i[1].isNumber() || !i[2].isNumber())
        return error = format("%s is not three numbers", what), false;
    const Vec3 v{i[0].real(), i[1].real(), i[2].real()};
    if (!v.finite() || std::fabs(v.x) > limit || std::fabs(v.y) > limit || std::fabs(v.z) > limit)
        return error = format("%s is out of range", what), false;
    out = v;
    return true;
}
bool readKey(const Json& j, const char* what, int digits, uint64_t& out, std::string& error) {
    const auto v = j.isString() ? parseHex(j.string()) : std::nullopt;
    if (!v || (digits == 8 && *v > 0xFFFFFFFFull)) return error = format("%s is not a hex key", what), false;
    out = *v;
    return true;
}
std::string readText(const Json& j, size_t max) { return cutUtf8(j.string(""), max); }

Json pairs(const std::vector<std::pair<uint32_t, float>>& v) {
    Json o = Json::object();
    for (const auto& [k, x] : v) o.set(hex(k, 8), x);
    return o;
}
bool readPairs(const Json& j, const char* what, float limit, std::vector<std::pair<uint32_t, float>>& out, std::string& error) {
    out.clear();
    if (j.isNull()) return true;
    if (!j.isObject() || j.members().size() > 256) return error = format("%s is not a list of values", what), false;
    for (const auto& [k, v] : j.members()) {
        const auto key = parseHex(k);
        if (!key || *key > 0xFFFFFFFFull || !v.isNumber() || std::fabs(v.number()) > limit)
            return error = format("%s has a wrong value", what), false;
        out.emplace_back(static_cast<uint32_t>(*key), v.real());
    }
    return true;
}
template <typename T>
bool readOptional(const Json& j, const char* what, float low, float high, std::optional<T>& out, std::string& error) {
    out.reset();
    if (j.isNull()) return true;
    const auto v = static_cast<float>(j.number());  // the limits are floats: 1.6 is less than 1.6f as a double
    if (!j.isNumber() || v < low || v > high) return error = format("%s is out of range", what), false;
    out = static_cast<T>(v);
    return true;
}

}  // namespace

const char* kindName(Kind k) { return k == Kind::Vehicle ? "vehicle" : k == Kind::Ped ? "ped" : "object"; }
std::optional<Kind> kindFrom(const std::string& s) {
    for (Kind k : {Kind::Object, Kind::Vehicle, Kind::Ped})
        if (s == kindName(k)) return k;
    return {};
}

static const char* const kBehaviourNames[kBehaviours] = {"none", "stand", "wander", "follow", "guard", "handsup"};
const char* behaviourName(Behaviour b) { return kBehaviourNames[static_cast<int>(b)]; }

Json toJson(const VehicleLook& v) {
    Json j = Json::object();
    if (v.partsKnown) {
        Json parts = Json::array();
        for (uint32_t p : v.parts) parts.push(hex(p, 8));
        j.set("parts", std::move(parts));
    }
    if (!v.plate.empty()) j.set("plate", v.plate);
    j.set("dirt", v.dirt).set("engineOn", v.engineOn).set("locked", v.locked).set("lights", v.lights);
    if (!v.handling.empty()) j.set("handling", pairs(v.handling));
    return j;
}

bool fromJson(const Json& j, VehicleLook& out, std::string& error) {
    out = {};
    if (j.isNull()) return true;
    if (!j.isObject()) return error = "vehicle is not an object", false;
    if (j.has("parts")) {
        if (!j["parts"].isArray() || j["parts"].items().size() > 256) return error = "parts is not a list", false;
        out.partsKnown = true;
        for (const Json& p : j["parts"].items()) {
            uint64_t k = 0;
            if (!readKey(p, "a part", 8, k, error)) return false;
            out.parts.push_back(static_cast<uint32_t>(k));
        }
    }
    out.plate = readText(j["plate"], 8);
    for (char& c : out.plate) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ')) return error = "plate can only have A-Z, 0-9 and spaces", false;
    }
    out.dirt = std::clamp(j["dirt"].real(), 0.f, 15.f);
    out.engineOn = j["engineOn"].boolean();
    out.locked = j["locked"].boolean();
    out.lights = j["lights"].integer() == 3 ? 3 : 0;
    return readPairs(j["handling"], "handling", 1e6f, out.handling, error);
}

Json toJson(const Outfit& o) {
    Json j = Json::object();
    j.set("model", hex(o.model, 16)).set("modelName", o.modelName);
    Json pieces = Json::array();
    for (const WornKey& k : o.pieces) {
        std::string s;
        for (uint8_t b : k) s += format("%02X", b);
        pieces.push(std::move(s));
    }
    j.set("pieces", std::move(pieces));
    if (!o.body.empty()) j.set("body", pairs(o.body));
    return j;
}

bool fromJson(const Json& j, Outfit& out, std::string& error) {
    out = {};
    if (j.isNull()) return true;
    if (!j.isObject()) return error = "outfit is not an object", false;
    if (!readKey(j["model"], "the outfit's model", 16, out.model, error)) return false;
    out.modelName = readText(j["modelName"], 128);
    if (!j["pieces"].isArray() || j["pieces"].items().size() > 128) return error = "pieces is not a list", false;
    for (const Json& p : j["pieces"].items()) {
        const std::string& s = p.string();
        WornKey k{};
        bool ok = s.size() == 24;
        for (size_t i = 0; ok && i < 12; i++) {
            const auto b = parseHex(s.substr(i * 2, 2));
            ok = b.has_value();
            if (ok) k[i] = static_cast<uint8_t>(*b);
        }
        // ViceHook's own rule for a key: it ends in 0xFF.
        if (!ok || k[11] != 0xFF) return error = "a clothing piece has a wrong key", false;
        out.pieces.push_back(k);
    }
    return readPairs(j["body"], "body", 10.f, out.body, error);
}

Json toJson(const Placed& p) {
    Json j = Json::object();
    j.set("id", p.id).set("kind", kindName(p.kind)).set("name", p.name).set("model", hex(p.model, 16));
    if (!p.label.empty()) j.set("label", p.label);
    if (!p.group.empty()) j.set("group", p.group);
    j.set("position", vec(p.pos)).set("rotation", vec(p.rot));
    j.set("frozen", p.frozen).set("collision", p.collision).set("visible", p.visible);
    j.set("invincible", p.invincible).set("gravity", p.gravity).set("alpha", p.alpha);
    if (p.lod) j.set("lod", p.lod);
    if (p.attachedTo) {
        Json a = Json::object();
        a.set("to", p.attachedTo).set("bone", p.bone).set("offset", vec(p.offset)).set("rotation", vec(p.offsetRot));
        j.set("attached", std::move(a));
    }
    if (p.kind == Kind::Vehicle) j.set("vehicle", toJson(p.vehicle));
    if (p.kind == Kind::Ped) {
        Json d = Json::object();
        d.set("behaviour", behaviourName(p.ped.behaviour));
        if (p.ped.outfit.model) d.set("outfit", toJson(p.ped.outfit));
        if (p.ped.scenario) d.set("scenario", hex(p.ped.scenario, 8)).set("scenarioName", p.ped.scenarioName);
        if (!p.ped.animDict.empty())
            d.set("animDict", p.ped.animDict).set("animClip", p.ped.animClip).set("animLoop", p.ped.animLoop);
        if (p.ped.weapon) d.set("weapon", hex(p.ped.weapon, 8)).set("weaponName", p.ped.weaponName);
        j.set("ped", std::move(d));
    }
    return j;
}

bool fromJson(const Json& j, Placed& out, std::string& error) {
    out = {};
    if (!j.isObject()) return error = "a thing is not an object", false;
    out.id = j["id"].integer();
    if (out.id <= 0) return error = "a thing has no id", false;
    const auto kind = kindFrom(j["kind"].string());
    if (!kind) return error = "kind is not object, vehicle or ped", false;
    out.kind = *kind;
    if (!readKey(j["model"], "model", 16, out.model, error)) return false;
    if (!out.model) return error = "model is 0", false;
    out.name = readText(j["name"], 128);
    if (out.name.empty()) out.name = hex(out.model, 16);
    out.label = readText(j["label"], 64);
    out.group = readText(j["group"], 64);
    if (!readVec(j["position"], "position", kWorldLimit, out.pos, error)) return false;
    if (!readVec(j["rotation"], "rotation", 3600.f, out.rot, error)) return false;
    out.frozen = j["frozen"].boolean(true);
    out.collision = j["collision"].boolean(true);
    out.visible = j["visible"].boolean(true);
    out.invincible = j["invincible"].boolean(false);
    out.gravity = j["gravity"].boolean(true);
    out.alpha = std::clamp(j["alpha"].integer(255), 0, 255);
    out.lod = std::clamp(j["lod"].integer(0), 0, 10000);
    if (const Json& a = j["attached"]; a.isObject()) {
        out.attachedTo = a["to"].integer();
        out.bone = a["bone"].integer();
        if (out.attachedTo <= 0 || out.attachedTo == out.id) return error = "a thing is attached to nothing or itself", false;
        if (!readVec(a["offset"], "offset", 1000.f, out.offset, error)) return false;
        if (!readVec(a["rotation"], "the attached rotation", 3600.f, out.offsetRot, error)) return false;
    }
    if (out.kind == Kind::Vehicle && !fromJson(j["vehicle"], out.vehicle, error)) return false;
    if (out.kind == Kind::Ped) {
        const Json& d = j["ped"];
        for (int b = 0; b < kBehaviours; b++)
            if (d["behaviour"].string() == kBehaviourNames[b]) out.ped.behaviour = static_cast<Behaviour>(b);
        if (!fromJson(d["outfit"], out.ped.outfit, error)) return false;
        uint64_t k = 0;
        if (d.has("scenario")) {
            if (!readKey(d["scenario"], "scenario", 8, k, error)) return false;
            out.ped.scenario = static_cast<uint32_t>(k);
            out.ped.scenarioName = readText(d["scenarioName"], 128);
        }
        if (d.has("weapon")) {
            if (!readKey(d["weapon"], "weapon", 8, k, error)) return false;
            out.ped.weapon = static_cast<uint32_t>(k);
            out.ped.weaponName = readText(d["weaponName"], 128);
        }
        out.ped.animDict = readText(d["animDict"], 256);
        out.ped.animClip = readText(d["animClip"], 256);
        out.ped.animLoop = d["animLoop"].boolean(true);
        if (out.ped.animDict.empty() != out.ped.animClip.empty()) return error = "an animation needs animDict and animClip", false;
    }
    return true;
}

Json toJson(const WorldState& w) {
    Json j = Json::object();
    if (w.weather) j.set("weather", *w.weather);
    if (w.hour) j.set("hour", *w.hour);
    if (w.minute) j.set("minute", *w.minute);
    if (w.clockPaused) j.set("clockPaused", *w.clockPaused);
    if (w.gravity) j.set("gravity", *w.gravity);
    if (w.timeScale) j.set("timeScale", *w.timeScale);
    if (w.traffic) j.set("traffic", *w.traffic);
    if (w.peds) j.set("pedestrians", *w.peds);
    if (w.rain) j.set("rain", *w.rain);
    if (w.wind) j.set("wind", *w.wind);
    if (w.waves) j.set("waves", *w.waves);
    if (w.timecycle) j.set("timecycle", *w.timecycle);
    if (w.timecycleStrength) j.set("timecycleStrength", *w.timecycleStrength);
    return j;
}

bool fromJson(const Json& j, WorldState& out, std::string& error) {
    out = {};
    if (!j.isObject()) return error = "world is not an object", false;
    if (j["weather"].isString()) out.weather = readText(j["weather"], 64);
    if (j["timecycle"].isString()) out.timecycle = readText(j["timecycle"], 128);
    if (j.has("clockPaused")) out.clockPaused = j["clockPaused"].boolean();
    return readOptional(j["hour"], "hour", 0, 23, out.hour, error) && readOptional(j["minute"], "minute", 0, 59, out.minute, error) &&
           readOptional(j["gravity"], "gravity", 1.6f, 9.81f, out.gravity, error) &&
           readOptional(j["timeScale"], "timeScale", 0.05f, 1, out.timeScale, error) &&
           readOptional(j["traffic"], "traffic", 0, 10, out.traffic, error) &&
           readOptional(j["pedestrians"], "pedestrians", 0, 10, out.peds, error) &&
           readOptional(j["rain"], "rain", 0, 1, out.rain, error) && readOptional(j["wind"], "wind", 0, 100, out.wind, error) &&
           readOptional(j["waves"], "waves", 0, 10, out.waves, error) &&
           readOptional(j["timecycleStrength"], "timecycleStrength", 0, 4, out.timecycleStrength, error);
}

Json toJson(const Scene& s) {
    Json j = Json::object();
    j.set("format", "spooner-vi-scene").set("version", kSceneVersion).set("name", s.name);
    j.set("origin", vec(s.origin)).set("heading", s.heading);
    if (s.world && !s.world->empty()) j.set("world", toJson(*s.world));
    Json things = Json::array();
    for (const Placed& p : s.things) things.push(toJson(p));
    j.set("things", std::move(things));
    return j;
}

bool fromJson(const Json& j, Scene& out, std::string& error) {
    out = {};
    if (j["format"].string() != "spooner-vi-scene") return error = "this is not a SPOONER-VI scene", false;
    const int version = j["version"].integer();
    if (version < 1) return error = "the scene has no version", false;
    if (version > kSceneVersion) return error = format("made by a newer SPOONER-VI (scene version %d)", version), false;
    out.name = readText(j["name"], 80);
    if (!readVec(j["origin"], "origin", kWorldLimit, out.origin, error)) return false;
    const float heading = j["heading"].real();
    if (!std::isfinite(heading)) return error = "heading is out of range", false;
    out.heading = wrapDeg(heading);
    if (!j["things"].isArray()) return error = "things is not a list", false;
    if (j["things"].items().size() > kMaxThings) return error = format("more than %zu things", kMaxThings), false;
    if (j.has("world")) {
        WorldState w;
        if (!fromJson(j["world"], w, error)) return false;
        out.world = w;
    }
    std::unordered_set<int> ids;
    size_t n = 0;
    for (const Json& t : j["things"].items()) {
        n++;
        Placed p;
        if (!fromJson(t, p, error)) return error = format("thing %zu: ", n) + error, false;
        if (!ids.insert(p.id).second) return error = format("thing %zu: id %d is used twice", n, p.id), false;
        out.things.push_back(std::move(p));
    }
    for (const Placed& p : out.things)
        if (p.attachedTo && !ids.count(p.attachedTo)) return error = format("%s is attached to a thing that isn't in the scene", p.name.c_str()), false;
    if (!out.things.empty() && spawnOrder(out.things).empty()) return error = "attachments go in a circle", false;
    return true;
}

void moveScene(Scene& s, const Vec3& to, float heading) {
    const Transform from{s.origin, {0, 0, toRad(s.heading)}}, there{to, {0, 0, toRad(heading)}};
    for (Placed& p : s.things) {
        const Transform moved = toWorld(there, toLocal(from, {p.pos, toRad(p.rot)}));
        p.pos = moved.pos;
        p.rot = toDeg(moved.rot);
    }
    s.origin = to;
    s.heading = wrapDeg(heading);
}

Vec3 middleOf(const std::vector<Placed>& things) {
    if (things.empty()) return {};
    Vec3 low = things[0].pos, high = low;
    for (const Placed& p : things) {
        low = {std::min(low.x, p.pos.x), std::min(low.y, p.pos.y), std::min(low.z, p.pos.z)};
        high = {std::max(high.x, p.pos.x), std::max(high.y, p.pos.y), std::max(high.z, p.pos.z)};
    }
    return {(low.x + high.x) / 2, (low.y + high.y) / 2, low.z};
}

std::vector<size_t> spawnOrder(const std::vector<Placed>& things) {
    std::vector<size_t> order;
    std::unordered_set<int> done;
    std::vector<bool> used(things.size());
    while (order.size() < things.size()) {
        const size_t before = order.size();
        for (size_t i = 0; i < things.size(); i++) {
            if (used[i] || (things[i].attachedTo && !done.count(things[i].attachedTo))) continue;
            used[i] = true;
            done.insert(things[i].id);
            order.push_back(i);
        }
        if (order.size() == before) return {};
    }
    return order;
}

}  // namespace sv
