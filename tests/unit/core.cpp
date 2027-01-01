#include <windows.h>

#include <set>

#include "check.h"
#include "core/catalog.h"
#include "core/hash.h"
#include "core/json.h"
#include "core/keys.h"
#include "core/scene.h"
#include "core/settings.h"
#include "core/store.h"
#include "core/text.h"

using namespace sv;
extern std::wstring g_data, g_temp;

TEST("hash: the keys the SDK's own lists give") {
    CHECK(modelKey("player_story000_00") == 0x6B13B6B43F959856ull);
    CHECK(modelKey("banshee") == 0x4892BE1F9E76DE37ull);
    CHECK(modelKey("BANSHEE") == modelKey("banshee"));
    CHECK(joaat("WEAPONSPEC_PISTOL_SERVICE_DEFAULT") == 0x63701876u);
    CHECK(joaat("adder") == 0xB779A091u);  // known from GTA V: the same function
}

TEST("maths: angles, frames and looking") {
    CHECK_NEAR(wrapDeg(190), -170, 1e-3);
    CHECK_NEAR(wrapDeg(-180), 180, 1e-3);
    CHECK_NEAR(wrapDeg(720), 0, 1e-3);
    for (const Vec3 r : {Vec3{10, 20, 30}, Vec3{-75, 160, -120}, Vec3{0, 0, 179}, Vec3{89, 5, 5}, Vec3{5, -90, 45}}) {
        CHECK_NEAR(angleBetween(toRad(r), Mat3::fromEuler(toRad(r)).toEuler()), 0, 2e-3);
        const Transform p{{10, -5, 3}, toRad(Vec3{30, -40, 110})}, w{{12, 7, -2}, toRad(r)};
        const Transform back = toWorld(p, toLocal(p, w));
        CHECK_NEAR((back.pos - w.pos).length(), 0, 1e-4);
        CHECK_NEAR(angleBetween(back.rot, w.rot), 0, 3e-3);
    }
    const Vec3 up = Mat3::fromEuler({kPi / 2, 0, 1.f}).toEuler();  // straight up: no way to tell yaw from roll
    CHECK_NEAR(angleBetween(up, {kPi / 2, 0, 1.f}), 0, 2e-3);
    CHECK_NEAR(lookDirection({0, 0, 0}).y, 1, 1e-5);
    CHECK_NEAR(lookDirection({0, 0, kPi / 2}).x, -1, 1e-5);
    CHECK_NEAR(lookDirection({-kPi / 2, 0, 0}).z, -1, 1e-5);
    // The camera's look and a thing's front are the same way for the same angles.
    const Vec3 rot{0.3f, 0, 0.8f};
    CHECK_NEAR((lookDirection(rot) - Mat3::fromEuler(rot) * Vec3{0, 1, 0}).length(), 0, 1e-5);
}

TEST("json: reads, writes and refuses") {
    Json j;
    std::string e;
    CHECK(Json::parse(R"({"a":[1,2.5,-3e2],"b":{"c":"x\"\u00e9\ud83d\ude00\n"},"d":null,"t":true})", j, e));
    CHECK(j["a"].items().size() == 3 && j["a"].items()[2].number() == -300);
    CHECK(j["b"]["c"].string() == "x\"\xC3\xA9\xF0\x9F\x98\x80\n");
    CHECK(j["missing"]["deeper"].isNull());
    Json again;
    CHECK(Json::parse(j.dump(), again, e) && again.dump() == j.dump());
    CHECK(Json::parse(j.dump(false), again, e) && again.dump() == j.dump());
    for (const char* bad : {"", "{", "[1,]", "{\"a\"}", "{\"a\":1,}", "nul", "\"\\x\"", "\"\\ud800\"", "[1] 2", "1e999", "\"a\nb\"", "{a:1}", "+1", "NaN"})
        CHECK_MSG(!Json::parse(bad, j, e) && !e.empty(), bad);
    CHECK(!Json::parse(std::string(100000, '['), j, e));  // no stack overflow
    CHECK(!Json::parse("{\n\n  \"a\": x}", j, e) && e.find("line 3") != std::string::npos);
    CHECK(Json(0.1f).dump(false) == "0.1");  // floats stay short
    CHECK(Json(1e300).integer(7) == 7);
}

TEST("text: search finds what a player types") {
    CHECK(matchScore("prop_chair_01a", "chair") > 0);
    CHECK(matchScore("prop_chair_01a", "chair 01") > 0);
    CHECK(matchScore("prop_chair_01a", "table") == 0);
    CHECK(matchScore("Repair", "repair") > matchScore("Repair the vehicles near me", "repair"));
    CHECK(matchScore("chair", "chair") > matchScore("armchair", "chair"));
    CHECK(matchScore("anything", "  ") == 0);
    CHECK(prettyName("prop_chair_01a") == "Prop chair 01a");
    std::string s = "a\xC3\xA9";
    popUtf8(s);
    CHECK(s == "a");
    CHECK(cutUtf8("a\xC3\xA9", 2) == "a");
    CHECK(parseFloats("1, -2.5 3", 3).value()[1] == -2.5f);
    CHECK(!parseFloats("1, 2", 3) && !parseFloats("1, 2, nan", 3) && !parseFloats("1, 2, x", 3));
    CHECK(parseHex("0xfF").value() == 255 && !parseHex("0x") && !parseHex("12345678123456789") && !parseHex("xyz"));
}

TEST("names: no save can leave its folder") {
    CHECK(safeFileName("..\\..\\windows") == "-..-windows");
    CHECK(safeFileName("../x").find('/') == std::string::npos);
    CHECK(safeFileName("C:\\x") == "C--x");
    CHECK(safeFileName("CON") == "_CON" && safeFileName("nul.txt") == "_nul.txt" && safeFileName("com1") == "_com1");
    CHECK(safeFileName("...").empty() && safeFileName("  ").empty() && safeFileName("///").empty());
    CHECK(safeFileName("My scene.") == "My scene");
    CHECK(safeFileName(std::string(500, 'a')).size() == 80);
    CHECK(safeFileName("caf\xC3\xA9") == "caf\xC3\xA9");
}

TEST("store: saves, renames, deletes into a folder, never half a file") {
    const Store s(g_temp + L"\\store");
    std::string e;
    const Json j = Json::object().set("x", 1);
    CHECK(s.save("One", j, e) && s.save("caf\xC3\xA9", j, e));
    CHECK(s.list().size() == 2 && s.has("one") && !s.has("Two"));
    CHECK(s.freeName("One") == "One 2" && s.freeName("") == "Untitled");
    CHECK(!s.rename("One", "caf\xC3\xA9", e) && e == "that name is taken");
    CHECK(s.rename("One", "ONE", e) && s.rename("ONE", "Two", e) && s.has("Two") && !s.has("One"));
    CHECK(s.remove("Two", e) && !s.has("Two"));
    CHECK(s.save("Two", j, e) && s.remove("Two", e));  // a second one of the name doesn't replace the first
    CHECK(Store(s.folder() + L"\\deleted").list().size() == 2);
    Json back;
    CHECK(!s.load("nothing", back, e) && e.find("isn't there") != std::string::npos);
    CHECK(!s.save("..", j, e) && !s.load("", back, e));
    // A leftover from a crash is not a save.
    CHECK(writeFile(s.folder() + L"\\x.json.new", "{", e) && s.list().size() == 1);
}

TEST("store: a long name that is taken gets a number too") {
    const Store s(g_temp + L"\\long");
    std::string e, accents;
    const Json j = Json::object().set("x", 1);
    for (int i = 0; i < 60; i++) accents += "\xE1\xBA\xA3";  // three bytes each
    for (const std::string& name : {std::string(200, 'a'), std::string(79, 'b'), std::string(77, 'c') + " d", accents}) {
        std::set<std::string> given;
        for (int i = 0; i < 12; i++) {  // past 9, where the number gets longer
            const std::string n = s.freeName(name);
            CHECK_MSG(n.size() <= 80 && safeFileName(n) == n && !s.has(n) && given.insert(n).second, n);
            CHECK(s.save(n, j, e));
        }
    }
    CHECK(s.list().size() == 48);
}

TEST("store: a file from someone else is found by the name it has") {
    const Store s(g_temp + L"\\foreign");
    std::string e;
    const std::string name(120, 'x');
    CHECK(makeFolder(s.folder()) && writeFile(s.folder() + L"\\" + widen(name) + L".json", "{\"x\":5}", e));
    CHECK(s.list().size() == 1 && s.list()[0] == name && s.has(name));
    Json back;
    CHECK_MSG(s.load(name, back, e) && back["x"].integer() == 5, e);
    CHECK_MSG(s.rename(name, "Short", e) && s.has("Short") && !s.has(name), e);
}

static Placed thing(int id, Kind k, Vec3 pos) {
    Placed p;
    p.id = id, p.kind = k, p.name = "banshee", p.model = modelKey("banshee"), p.pos = pos;
    return p;
}

TEST("scene: everything comes back from the file") {
    Scene s;
    s.name = "Test \"scene\"";
    s.origin = {1, 2, 3}, s.heading = 45;
    Placed car = thing(3, Kind::Vehicle, {10.123f, -20.5f, 3});
    car.rot = {1, 2, -170}, car.group = "Cars", car.label = "Mine", car.frozen = false, car.alpha = 200, car.lod = 500;
    car.vehicle.partsKnown = true, car.vehicle.parts = {0x1E999670, 0xBD7415B9}, car.vehicle.plate = "AB   123";
    car.vehicle.dirt = 3.5f, car.vehicle.locked = true, car.vehicle.lights = 3, car.vehicle.handling = {{0x4BC594CB, 1800.f}};
    Placed ped = thing(4, Kind::Ped, {11, -20, 3});
    ped.ped.outfit.model = ped.model, ped.ped.outfit.modelName = "x";
    ped.ped.outfit.pieces = {WornKey{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0xFF}};
    ped.ped.outfit.body = {{0x12345678, -1.5f}};
    ped.ped.behaviour = Behaviour::Guard, ped.ped.animDict = "a@b", ped.ped.animClip = "c", ped.ped.animLoop = false;
    ped.ped.weapon = 0x63701876, ped.ped.weaponName = "Pistol", ped.invincible = true;
    Placed box = thing(5, Kind::Object, {12, -20, 4});
    box.attachedTo = 3, box.bone = 2, box.offset = {0, 0, 1}, box.offsetRot = {0, 90, 0}, box.collision = false, box.gravity = false, box.visible = false;
    s.things = {box, car, ped};
    s.world = WorldState{};
    s.world->weather = "FOG", s.world->hour = 22, s.world->gravity = 1.6f, s.world->timecycle = "x";
    Json j;
    std::string e;
    CHECK(Json::parse(toJson(s).dump(), j, e));
    Scene b;
    CHECK_MSG(fromJson(j, b, e), e);
    CHECK(b.name == s.name && b.origin == s.origin && b.heading == s.heading && b.world == s.world);
    CHECK(b.things.size() == 3 && b.things[0] == box && b.things[1] == car && b.things[2] == ped);
    CHECK(spawnOrder(b.things) == (std::vector<size_t>{1, 2, 0}));  // the car before what sits on it
}

TEST("scene: bad files are refused with a reason") {
    Scene good;
    good.things = {thing(1, Kind::Vehicle, {1, 2, 3}), thing(2, Kind::Object, {1, 2, 3})};
    const std::string text = toJson(good).dump(false);
    auto refuses = [&](const std::string& from, const std::string& to, const char* why) {
        std::string t = text, e;
        const size_t at = t.find(from);
        if (!CHECK_MSG(at != std::string::npos, from)) return;
        t.replace(at, from.size(), to);
        Json j;
        Scene s;
        const bool parsed = Json::parse(t, j, e);
        CHECK_MSG(!(parsed && fromJson(j, s, e)) && e.find(why) != std::string::npos, to + " gave: " + e);
    };
    refuses("spooner-vi-scene", "menyoo", "not a SPOONER-VI scene");
    refuses("\"version\":1", "\"version\":99", "newer SPOONER-VI");
    refuses("\"id\":2", "\"id\":1", "used twice");
    refuses("\"position\":[1,2,3]", "\"position\":[1,2]", "three numbers");
    refuses("\"position\":[1,2,3]", "\"position\":[1,2,1e30]", "out of range");
    refuses("\"heading\":0", "\"heading\":1e300", "out of range");
    refuses("\"kind\":\"vehicle\"", "\"kind\":\"boat\"", "kind");
    refuses("\"model\":\"0x4892BE1F9E76DE37\"", "\"model\":\"0x0\"", "model is 0");
    refuses("\"model\":\"0x4892BE1F9E76DE37\"", "\"model\":5", "hex key");
    refuses("\"alpha\":255", "\"alpha\":255,\"attached\":{\"to\":9,\"offset\":[0,0,0],\"rotation\":[0,0,0]}", "isn't in the scene");
    refuses("\"alpha\":255", "\"alpha\":255,\"attached\":{\"to\":1,\"offset\":[0,0,0],\"rotation\":[0,0,0]}", "itself");
    refuses("\"dirt\":0", "\"plate\":\"<b>\",\"dirt\":0", "plate");
    Scene ring;
    ring.things = {thing(1, Kind::Object, {}), thing(2, Kind::Object, {})};
    ring.things[0].attachedTo = 2, ring.things[1].attachedTo = 1;
    Json j;
    std::string e;
    Scene s;
    CHECK(Json::parse(toJson(ring).dump(), j, e) && !fromJson(j, s, e) && e.find("circle") != std::string::npos);
}

TEST("scene: moving it keeps its shape") {
    Scene s;
    s.things = {thing(1, Kind::Object, {100, 100, 10}), thing(2, Kind::Object, {104, 100, 12})};
    s.things[1].rot = {0, 0, 30};
    s.origin = middleOf(s.things);
    CHECK(s.origin == (Vec3{102, 100, 10}));
    moveScene(s, {0, 0, 0}, 90);
    CHECK_NEAR((s.things[1].pos - s.things[0].pos).length(), std::sqrt(20.f), 1e-3);
    CHECK_NEAR(s.things[1].pos.x, 0, 1e-3);
    CHECK_NEAR(s.things[1].pos.y, 2, 1e-3);
    CHECK_NEAR(s.things[1].pos.z, 2, 1e-3);
    CHECK_NEAR(s.things[1].rot.z, 120, 1e-2);
    moveScene(s, {102, 100, 10}, 0);
    CHECK_NEAR((s.things[0].pos - Vec3{100, 100, 10}).length(), 0, 1e-3);
}

TEST("keys: names and chords read back") {
    for (int vk = 1; vk < 255; vk++) CHECK(keyFrom(keyName(vk)) == vk);
    for (const char* t : {"F3", "Ctrl+Shift+F12", "Alt+Numpad Plus", "Ctrl+=", "Home"}) {
        const auto c = Chord::parse(t);
        CHECK_MSG(c && c->text() == t, t);
    }
    CHECK(!Chord::parse("Ctrl+") && !Chord::parse("banana") && !Chord::parse("") && !Chord::parse("None"));
}

TEST("settings: come back, and a damaged file keeps the defaults") {
    Settings a;
    a.keys[KeyOpen] = *Chord::parse("Ctrl+M"), a.hotkeys["vehicle.repair"] = *Chord::parse("F11"), a.star("vehicle.spawn:banshee");
    a.accent = 3, a.scale = 1.2f, a.rightSide = true;
    Settings b;
    b.read(a.toJson());
    CHECK(b.toJson().dump() == a.toJson().dump());
    Json j;
    std::string e;
    CHECK(Json::parse(R"({"keys":{"open":"","up":5},"scale":900,"accent":-4,"hotkeys":{"x":"nokey"},"favourites":[1,"a","a"]})", j, e));
    Settings c;
    c.read(j);
    CHECK(c.keys[KeyOpen].vk == VK_F3 && c.keys[KeyUp].vk == VK_UP && c.scale == 1.6f && c.accent == 0 && c.hotkeys.empty() && c.favourites.size() == 1);
    // VODKA's own keys, ViceMenu's and ViceHook's are not used by default.
    for (const Chord& k : Settings().keys)
        CHECK(!(k.vk >= VK_F4 && k.vk <= VK_F10) && k.vk != VK_INSERT && k.vk != VK_OEM_3);
}

TEST("catalogs: the shipped lists load, whole and without doubles") {
    const struct { const wchar_t* file; size_t least; bool keys; } lists[] = {{L"vehicles", 300, false}, {L"peds", 2500, false}, {L"props", 26000, false},
        {L"looks", 500, true}, {L"weapons", 60, true}, {L"scenarios", 1200, true}, {L"animations", 6900, false}, {L"weather", 100, false},
        {L"timecycles", 1000, false}, {L"places", 50, false}};
    for (const auto& l : lists) {
        Catalog c;
        std::string e;
        CHECK_MSG(c.load(g_data + L"\\" + l.file + L".tsv", e), narrow(l.file) + ": " + e);
        CHECK_MSG(c.entries().size() >= l.least, narrow(l.file) + format(" has %zu", c.entries().size()));
        size_t sum = 0;
        for (const Group& g : c.groups()) sum += g.count, CHECK_MSG(g.count > 0, std::string(g.title));
        CHECK(sum == c.entries().size());
        for (const Entry& en : c.entries())
            if (l.keys && !parseHex(en.extra.substr(0, en.extra.find('\t')))) CHECK_MSG(false, std::string(en.name));
    }
    Catalog v;
    std::string e;
    CHECK(v.load(g_data + L"\\vehicles.tsv", e) && v.find("banshee") && !v.search("banshee", 5).empty() && v.search("banshee", 5)[0]->name == "banshee");
    Catalog bad;
    CHECK(!bad.parse("name before a group\n", e) && !bad.parse("@\n", e) && bad.parse("# c\n@A/B\nx\ty\tz\n", e) && bad.entries()[0].extra == "y\tz");
    CHECK(!bad.load(L"Z:\\nothing.tsv", e));
}

TEST("docs: the example scene in SCENE-FORMAT.md is a good one") {
    std::string text, e;
    CHECK_MSG(readFile(g_data + L"\\..\\..\\docs\\SCENE-FORMAT.md", text, e), e);
    const size_t from = text.find("```json"), to = text.find("```", from + 7);
    Json j;
    Scene s;
    CHECK_MSG(to != std::string::npos && Json::parse(text.substr(from + 7, to - from - 7), j, e) && fromJson(j, s, e), e);
    CHECK(s.things.size() == 2 && s.things[1].attachedTo == 1);
}
