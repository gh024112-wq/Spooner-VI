#include "modules/pages.h"

#include <algorithm>
#include <memory>
#include <set>

#include "core/hash.h"
#include "core/text.h"

namespace sv {
using namespace game;

std::function<std::string()> needVehicle() {
    return [] { return myVehicle().valid() ? std::string() : std::string("Get in a vehicle first"); };
}
std::function<std::string()> needOnFoot() {
    return [] { return myVehicle().valid() ? std::string("Get out of the vehicle first") : std::string(); };
}
std::function<std::string()> needThing(App& app) {
    return [&app] { return app.things.current() ? std::string() : std::string("Nothing is selected"); };
}

std::function<std::string()> needs(Cap c, std::function<std::string()> more) {
    return [c, more = std::move(more)] {
        std::string no = compat().why(c);
        return no.empty() && more ? more() : no;
    };
}

std::string leftOut(const std::vector<Placed>& things) {
    std::string s;
    auto check = [&](Cap c, const char* what, auto uses) {
        if (std::any_of(things.begin(), things.end(), uses) && !compat().why(c).empty()) s += (s.empty() ? "" : ", ") + std::string(what);
    };
    check(Cap::Parts, "vehicle parts", [](const Placed& d) { return !d.vehicle.parts.empty(); });
    check(Cap::Plates, "number plates", [](const Placed& d) { return !d.vehicle.plate.empty(); });
    check(Cap::Handling, "handling", [](const Placed& d) { return !d.vehicle.handling.empty(); });
    check(Cap::WearClothes, "clothes", [](const Placed& d) { return !d.ped.outfit.pieces.empty(); });
    check(Cap::BodyShape, "body shape", [](const Placed& d) { return !d.ped.outfit.body.empty(); });
    check(Cap::Weapons, "weapons", [](const Placed& d) { return d.ped.weapon != 0; });
    return s;
}

// ---- Vehicles ------------------------------------------------------------------------------------------------------

namespace {

// Why C can't be used, or OTHERWISE when that isn't the reason.
std::string why(Cap c, const char* otherwise) {
    const std::string no = compat().why(c);
    return no.empty() ? otherwise : no;
}

struct Field { uint32_t key; const char* name; const char* id; float step; const char* help; };
const Field kFields[] = {
    {HandlingMass, "Mass (kg)", "mass", 50.f, "Heavier pulls away slower and is pushed less"},
    {HandlingSpeedCap, "Top speed cap (m/s)", "cap", 5.f, "The car never goes faster than this"},
    {HandlingGrip, "Tyre grip", "grip", 0.05f, "Lower slides more"},
    {HandlingBrakeForce, "Brake force", "brake", 0.05f, ""},
    {HandlingHandbrake, "Handbrake force", "handbrake", 0.05f, ""},
    {HandlingBrakeBias, "Brake bias, front to back", "brakebias", 0.02f, "0 to 1"},
    {HandlingTractionBias, "Traction bias, front to back", "tractionbias", 0.02f, "0 to 1"},
    {HandlingWheelspin, "Wheelspin pulling away", "wheelspin", 0.05f, ""},
    {HandlingSteeringLock, "Steering lock (radians)", "steer", 0.05f, "How far the front wheels turn"},
    {HandlingTurnCap, "Turn cap (radians a second)", "turn", 0.25f, "How fast the car can turn round"},
    {HandlingUpshift, "Upshift point", "upshift", 0.05f, "Lower shifts up sooner and gains speed slower"},
};

// Handling can't be told from the model's own once it is read back, so what was changed is remembered by the thing.
void noteHandling(App& app, Vehicle v, uint32_t field, float value) {
    Thing* t = app.things.find(v);
    if (!t) return;
    for (auto& [f, x] : t->d.vehicle.handling)
        if (f == field) return void(x = value);
    t->d.vehicle.handling.emplace_back(field, value);
}

std::string partName(App& app, uint32_t part) {
    for (const Entry& e : app.looks.entries())
        if (parseHex(e.extra).value_or(0) == part) return std::string(app.looks.groups()[static_cast<size_t>(e.group)].title) + ": " + std::string(e.name);
    return hex(part, 8);
}

}  // namespace

void addCustomize(App& app, Page& page, const std::string& id, std::function<Vehicle()> which) {
    auto oid = [id](const std::string& s) { return id.empty() ? std::string() : id + "." + s; };
    auto need = [which] { return exists(which()) ? std::string() : std::string("There is no vehicle to change"); };
    auto put = [&app, which](uint32_t part, const std::string& name) {
        const Vehicle v = which();
        if (!exists(v)) return;
        if (host().vehicleModFits(v, part) == 0) app.notify(name + " is made for other models: it may not show");
        if (!host().addVehiclePart(v, part)) app.notify("The game did not take " + name);
    };
    auto paint = Page::make("Paint");
    static int slot = 0;
    static const std::vector<std::string> slots = {"Paint 1", "Paint 2", "Paint 3", "Paint 4", "Paint 5"};
    paint->choice(oid("paintslot"), "Paint slot", slots, &slot).tip("Which of the car's five paints the colour below goes to. What each covers depends on the model");
    paint->input(oid("paintrgb"), "Nearest to a colour (RRGGBB)", nullptr, [&app, which](const std::string& t) {
        std::string s = trim(t);
        if (!s.empty() && s[0] == '#') s.erase(0, 1);
        const auto rgb = s.size() == 6 ? parseHex(s) : std::nullopt;
        if (!rgb) return app.notify("Type six hex digits, like FF4F9A");
        uint32_t part = 0, colour = 0;
        float distance = 0;
        if (!host().vehiclePaintNearest(which(), slot + 1, static_cast<uint32_t>(*rgb), &part, &colour, &distance)) return app.notify("The game has no paint for that slot here");
        app.notify(format("%s: #%06X, the nearest the game has", slots[static_cast<size_t>(slot)].c_str(), colour));
    }).tip("The game has a fixed palette: this picks the nearest colour in it. Your own RGB colours aren't possible").unless(needs(Cap::Paint, need));
    page.link("Paint", paint);

    const auto& groups = app.looks.groups();
    for (size_t g = 0; g < groups.size(); g++) {
        const std::string title(groups[g].title);
        auto p = Page::live(title, [&app, g, put, need](Page& pg) {
            pg.items.clear();
            const Group& gr = app.looks.groups()[g];
            for (size_t i = gr.first; i < gr.first + gr.count; i++) {
                const Entry& e = app.looks.entries()[i];
                const auto part = static_cast<uint32_t>(parseHex(e.extra).value_or(0));
                pg.action("", std::string(e.name), [put, part, n = std::string(e.name)] { put(part, n); }).unless(needs(Cap::Parts, need));
            }
        });
        (title.rfind("Paint", 0) == 0 ? *paint : page).link(title, p);
    }
    page.link("Parts it has", Page::live("Parts it has", [&app, which](Page& p) {
        p.items.clear();
        const Vehicle v = which();
        const VehicleLook l = exists(v) ? readVehicle(v) : VehicleLook{};
        if (!l.partsKnown) p.empty = why(Cap::Parts, "Its parts can't be read");
        for (uint32_t part : l.parts)
            p.action("", partName(app, part), [&app, which, part] {
                if (!host().removeVehiclePart(which(), part)) app.notify("The game did not take it off");
                app.menu.refresh();
            }).tip("Select takes it off. " + hex(part, 8));
    })).tip("Every part on it now: paint, wheels, tint, body and performance");
    page.input(oid("addpart"), "Add a part by its key", nullptr, [&app, put](const std::string& t) {
        const auto k = parseHex(trim(t));
        if (!k || *k > 0xFFFFFFFFull) return app.notify("Type a part's key in hex, like 0x1E999670");
        put(static_cast<uint32_t>(*k), hex(*k, 8));
    }).unless(needs(Cap::Parts, need));

    auto handling = Page::make("Handling");
    for (const Field& f : kFields) {
        handling->number(oid("handling." + std::string(f.id)), f.name, [f] { return f.step; },
            [which, f] { float x = 0; const Vehicle v = which(); if (exists(v)) host().vehicleHandlingGet(v, f.key, &x); return x; },
            [&app, which, f](float x) {
                const Vehicle v = which();
                if (!host().vehicleHandlingSet(v, f.key, x)) return app.notify("The game does not take that value");
                noteHandling(app, v, f.key, x);
            }).tip(f.help).unless(needs(Cap::Handling, need));
    }
    handling->action(oid("handling.reset"), "Back to the model's own handling", [&app, which] {
        const Vehicle v = which();
        if (!exists(v)) return;
        host().vehicleHandlingReset(v);
        if (Thing* t = app.things.find(v)) t->d.vehicle.handling.clear();
        app.notify("Handling reset");
    }).unless(needs(Cap::Handling, need));
    page.link("Handling", handling).tip("This vehicle only, not its model");
}

// ---- Peds ----------------------------------------------------------------------------------------------------------

void addAppearance(App& app, Page& page, const std::string& id, std::function<Ped()> which) {
    auto need = [which] { return exists(which()) ? std::string() : std::string("There is no ped to change"); };
    page.link("Clothes it wears", Page::live("Clothes it wears", [&app, which](Page& p) {
        p.items.clear();
        WornPiece worn[96];
        const Ped ped = which();
        const int n = exists(ped) ? host().pedWorn(ped, worn, 96) : -1;
        if (n < 0) p.empty = why(Cap::ReadClothes, "Its clothes can't be read");
        for (int i = 0; i < std::min(n, 96); i++) {
            const WornPiece w = worn[i];
            p.action("", "Piece " + hex(w.item, 8), [&app, which, w] {
                if (!host().pedWornRemove(which(), w.item)) app.notify("The game did not take it off");
                app.menu.refresh();
            }).tip("Select takes it off").note([w] { return "slot " + hex(w.category, 8); });
        }
    })).tip("Take pieces off one by one. To put clothes on, wear a saved outfit or copy another ped's");
    page.link("Body shape", Page::live("Body shape", [&app, which](Page& p) {
        p.items.clear();
        const Ped ped = which();
        BodyControl body[256];
        const int n = exists(ped) ? host().pedBody(ped, body, 256) : -1;
        p.empty = why(Cap::ReadBody, "This ped has no body controls");
        // Values the menu shows are kept here: reading 100 controls each frame for one row would be waste.
        auto values = std::make_shared<std::vector<BodyControl>>(body, body + std::clamp(n, 0, 256));
        for (size_t i = 0; i < values->size(); i++)
            p.number("", "Control " + hex((*values)[i].id, 8), [] { return 0.05f; }, [values, i] { return (*values)[i].value; },
                     [&app, which, values, i](float x) {
                         if (host().pedBodySet(which(), (*values)[i].id, x)) (*values)[i].value = x;
                         else app.notify("The game did not keep that value");
                     }).tip("The game names these controls by number only. Its own animations can put one back");
    }));
    page.action(id.empty() ? "" : id + ".copynear", "Copy the nearest ped's outfit", [&app, which] {
        const Ped from = nearestPed(15.f), to = which();
        if (!from.valid() || from == to) return app.notify("No other ped within 15 m");
        app.jobs.add("Changing clothes", [&app, from, to] {
            const uint32_t outfit = host().outfitSave(from);
            if (!outfit || !host().outfitApply(to, outfit)) app.notify("The game did not put it on");
            if (outfit) host().outfitRelease(outfit);
        });
    }).unless(needs(Cap::Outfits, need));
}

// ---- Saves ---------------------------------------------------------------------------------------------------------

PageRef savesPage(App& app, const std::string& title, Store& store, std::function<void(Page&, const std::string&)> build) {
    auto p = Page::live(title, [&app, &store, build](Page& page) {
        page.items.clear();
        for (const std::string& name : store.list())
            page.link(name, [&app, &store, build, name] {
                auto one = Page::make(name);
                build(*one, name);
                one->input("", "Rename", [name] { return name; }, [&app, &store, name](const std::string& to) {
                    std::string error;
                    if (!store.rename(name, to, error)) return app.notify("Not renamed: " + error);
                    app.menu.back();
                });
                one->action("", "Delete", [&app, &store, name] {
                    app.sure("Delete \"" + name + "\"?", "Yes, delete it", [&app, &store, name] {
                        std::string error;
                        if (!store.remove(name, error)) return app.notify("Not deleted: " + error);
                        app.notify("Deleted " + name);
                        app.menu.back();
                    });
                }).tip("The file goes to the folder \"deleted\" beside the saves");
                return one;
            });
    });
    p->empty = "Nothing saved yet";
    return p;
}

// ---- Spawning ------------------------------------------------------------------------------------------------------

Placed newThing(App& app, Kind kind, const std::string& name, uint64_t model, float distance) {
    Placed d;
    d.kind = kind, d.name = name, d.model = model;
    d.pos = app.spawnPoint(distance);
    d.rot.z = heading(mover());
    return d;
}

void spawnThings(App& app, std::vector<Placed> things, const std::string& what, std::function<void(const std::vector<int>&)> done) {
    app.jobs.add("Spawning " + what, [&app, things = std::move(things), what, done = std::move(done)] {
        std::vector<int> made;
        std::string error;
        const int of = static_cast<int>(things.size());
        const int came = app.things.spawnAll(things, [&](int n, int all) {
            if (all > 1) app.jobs.say(format("%s: %d / %d", what.c_str(), n + 1, all));
            return !app.jobs.stopping();
        }, error, &made);
        if (came < of) app.notify(of == 1 ? "Not spawned: " + error : format("%s: %d of %d spawned. ", what.c_str(), came, of) + error);
        else if (const std::string no = leftOut(things); !no.empty()) app.notify("Left out, not possible here: " + no);
        if (done && came) done(made);
        app.menu.refresh();
    });
}

void duplicate(App& app, const std::vector<int>& ids, const Vec3& offset) {
    std::vector<Placed> copies;
    std::set<int> in(ids.begin(), ids.end());
    for (int id : ids)
        if (Thing* t = app.things.find(id)) {
            Placed d = app.things.snapshot(*t);
            // One attached to something that isn't copied stays on the original.
            if (!in.count(d.attachedTo)) d.pos = d.pos + offset;
            copies.push_back(std::move(d));
        }
    if (copies.empty()) return;
    // Attached to what isn't in the list: spawned free, then attached to the same parent.
    std::vector<std::pair<int, Placed>> outside;
    for (Placed& d : copies)
        if (d.attachedTo && !in.count(d.attachedTo)) {
            outside.emplace_back(d.attachedTo, d);
            d.attachedTo = 0;
        }
    spawnThings(app, copies, copies.size() == 1 ? "a copy" : "copies", [&app, outside, copies](const std::vector<int>& made) {
        const std::vector<size_t> order = spawnOrder(copies);  // MADE is in this order, not in that of COPIES
        if (made.size() == copies.size() && !outside.empty())
            for (size_t i = 0; i < made.size(); i++)
                for (const auto& [parent, d] : outside)
                    if (d.id == copies[order[i]].id)
                        if (Thing* t = app.things.find(made[i])) {
                            t->d.offset = d.offset + Vec3{0.25f, 0, 0}, t->d.offsetRot = d.offsetRot, t->d.bone = d.bone;
                            std::string error;
                            if (!app.things.attach(made[i], parent, error)) app.notify("Copied, but not attached: " + error);
                        }
        if (made.size() == 1) app.things.selected = made[0];
    });
}

// ---- One placed thing ----------------------------------------------------------------------------------------------

PageRef App::thingsPage(const std::string& title, std::function<bool(const Thing&)> which) {
    auto p = Page::live(title, [this, which](Page& page) {
        page.items.clear();
        const Vec3 at = position(me());
        std::vector<std::pair<float, int>> byDistance;
        for (Thing& t : things.all())
            if (!which || which(t)) byDistance.emplace_back((position(t.e) - at).length(), t.d.id);
        std::sort(byDistance.begin(), byDistance.end());
        for (const auto& [metres, id] : byDistance) {
            const Thing* t = things.find(id);
            page.link(prettyName(t->d.title()), [this, id = id] { return thingPage(id); })
                .tip(std::string(kindName(t->d.kind)) + (t->d.group.empty() ? "" : ", group " + t->d.group) + (t->adopted ? ", the game's own" : ""))
                .note([d = metres, sel = id == things.selected] { return format("%s%.0f m", sel ? "\xE2\x97\x8F  " : "", d); });
        }
    });
    p->empty = "Nothing placed yet";
    return p;
}

PageRef App::thingPage(int id) {
    if (!things.find(id)) return nullptr;
    things.selected = id;
    auto p = Page::live("", [this, id](Page& page) {
        page.items.clear();
        Thing* now = things.find(id);
        if (!now) return void(page.info("It is gone"));
        auto with = [this, id](auto f) { return [this, id, f] { if (Thing* t = things.find(id)) f(*t); }; };
        page.title = prettyName(now->d.title());
        const bool attached = now->d.attachedTo != 0;

        // Place: a thing that is attached moves on what it is attached to.
        page.choice("", "Move step", [] { std::vector<std::string> s; for (float f : kMoveSteps) s.push_back(format("%g m", f)); return s; }(), &moveStep);
        page.choice("", "Turn step", [] { std::vector<std::string> s; for (float f : kTurnSteps) s.push_back(format("%g\xC2\xB0", f)); return s; }(), &turnStep);
        if (!attached) page.choice("", "Move along", {"The world's axes", "Its own axes"}, &axes, [this](int) { menu.refresh(); });
        const bool own = !attached && axes == 1;
        const char* const world[] = {"X (east)", "Y (north)", "Z (up)"};
        const char* const itself[] = {"Its right", "Its front", "Its top"};
        for (int a = 0; a < 3; a++) {
            auto part = [a](Vec3& v) -> float& { return a == 0 ? v.x : a == 1 ? v.y : v.z; };
            Item& i = page.number("", attached ? itself[a] : own ? itself[a] : world[a], [this] { return kMoveSteps[moveStep]; },
                [this, id, part, attached, own] {
                    Thing* t = things.find(id);
                    if (!t || own) return 0.f;
                    if (attached) return part(t->d.offset);
                    Vec3 v = position(t->e);
                    return part(v);
                },
                [this, id, part, attached, own](float x) {
                    Thing* t = things.find(id);
                    if (!t || std::fabs(x) > 100000.f) return;
                    if (attached) return part(t->d.offset) = x, things.moveAttached(*t);
                    things.read(*t);
                    Vec3 pos = t->d.pos;
                    if (own) { Vec3 by; part(by) = x; pos = pos + Mat3::fromEuler(toRad(t->d.rot)) * by; }
                    else part(pos) = x;
                    things.move(*t, pos, t->d.rot);
                });
            i.tip("Left and Right move it one step. Select types a number");
            if (own) i.show = [](float) { return std::string("move"); };
        }
        const char* const turns[] = {"Pitch", "Roll", "Yaw"};
        for (int a = 0; a < 3; a++) {
            auto part = [a](Vec3& v) -> float& { return a == 0 ? v.x : a == 1 ? v.y : v.z; };
            page.number("", turns[a], [this] { return kTurnSteps[turnStep]; },
                [this, id, part] { Thing* t = things.find(id); return t ? part(t->d.attachedTo ? t->d.offsetRot : t->d.rot) : 0.f; },
                [this, id, part](float x) {
                    Thing* t = things.find(id);
                    if (!t) return;
                    if (t->d.attachedTo) return part(t->d.offsetRot) = wrapDeg(x), things.moveAttached(*t);
                    // Turned from the angles it was given: read back, the game may name the same turn another way.
                    things.move(*t, position(t->e), [&] { Vec3 r = t->d.rot; part(r) = x; return r; }());
                }, [](float v) { return format("%.1f\xC2\xB0", v); });
        }
        if (!attached) {
            page.action("", "Hold it in build mode", [this, id] { grab(id); }).tip("Carry it with the camera. OBJECT SPOONER lists the keys");
            page.action("", "Put it on the ground", with([this](Thing& t) {
                things.read(t);
                BOOL ok = FALSE;
                if (t.d.kind == Kind::Vehicle) ok = VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(t.e, TRUE, 0, FALSE);
                else if (t.d.kind == Kind::Object) ok = OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY(t.e, TRUE, FALSE);
                else if (const auto z = groundUnder(t.d.pos, t.e)) teleport(t.e, {t.d.pos.x, t.d.pos.y, *z}), ok = TRUE;
                if (!ok) return notify("No ground found under it");
                things.read(t);
            }));
            page.action("", "Bring it here", with([this](Thing& t) { things.move(t, spawnPoint(4.f), {0, 0, heading(mover())}); }));
        }
        page.action("", "Go to it", with([](Thing& t) { teleport(mover(), position(t.e) + Vec3{0, 0, 1.5f}); }));
        page.action("", "Duplicate", [this, id] { duplicate(*this, {id}, {1.f, 0, 0}); });

        // Attach
        if (attached) {
            const Thing* on = things.find(now->d.attachedTo);
            page.action("", "Detach", with([this](Thing& t) { things.detach(t); menu.refresh(); })).tip(on ? "It is on " + prettyName(on->d.title()) : "");
            page.number("", "Bone index", [] { return 1.f; }, [this, id] { Thing* t = things.find(id); return t ? static_cast<float>(t->d.bone) : 0; },
                        [this, id](float x) { if (Thing* t = things.find(id)) t->d.bone = std::clamp(static_cast<int>(x), 0, 1000), things.moveAttached(*t); },
                        [](float v) { return format("%.0f", v); }).tip("0 is its middle. The game gives no names for the others");
        }
        page.link(attached ? "Attach it to something else" : "Attach it to", [this, id] {
            return Page::live("Attach to", [this, id](Page& list) {
                list.items.clear();
                auto add = [&](const std::string& label, std::function<int()> parent) {
                    list.action("", label, [this, id, parent] {
                        const int to = parent();
                        Thing *t = things.find(id), *on = things.find(to);
                        if (!t || !on) return notify("It can't be attached to that");
                        things.detach(*t), things.read(*t);
                        const Transform local = toLocal({position(on->e), toRad(rotation(on->e))}, {t->d.pos, toRad(t->d.rot)});
                        t->d.offset = local.pos, t->d.offsetRot = toDeg(local.rot), t->d.bone = 0;
                        jobs.add("Attaching", [this, id, to] {
                            std::string error;
                            notify(things.attach(id, to, error) ? "Attached. Its place now moves it on what it is attached to" : "Not attached: " + error);
                            menu.refresh();
                        });
                        menu.back();
                    }).tip("It stays where it is now, and moves along");
                };
                if (myVehicle().valid()) add("My vehicle", [this] { return things.adopt(myVehicle()); });
                for (const Thing& o : things.all())
                    if (o.d.id != id) add(prettyName(o.d.title()), [other = o.d.id] { return other; });
                list.empty = "Place something else first";
            });
        });

        // How it is
        auto flag = [&](const char* label, bool Placed::*f, const char* help) {
            page.toggle("", label, [this, id, f] { Thing* t = things.find(id); return t && t->d.*f; },
                        [this, id, f](bool on) { if (Thing* t = things.find(id)) t->d.*f = on, things.applyFlags(*t); }).tip(help);
        };
        flag("Frozen in place", &Placed::frozen, "Nothing moves it but you");
        flag("Solid", &Placed::collision, "Off, things go through it");
        flag("Visible", &Placed::visible, "");
        flag("Can't be damaged", &Placed::invincible, "");
        flag("Gravity", &Placed::gravity, "Works when it isn't frozen");
        page.slider("", "Opacity", 0, 255, 15, [this, id] { Thing* t = things.find(id); return t ? static_cast<float>(t->d.alpha) : 0; },
                    [this, id](float v) { if (Thing* t = things.find(id)) t->d.alpha = static_cast<int>(v), things.applyFlags(*t); },
                    [](float v) { return format("%.0f%%", v / 2.55f); });
        page.slider("", "Draw distance", 0, 2000, 50, [this, id] { Thing* t = things.find(id); return t ? static_cast<float>(t->d.lod) : 0; },
                    [this, id](float v) { if (Thing* t = things.find(id)) t->d.lod = static_cast<int>(v), things.applyFlags(*t); },
                    [](float v) { return v < 1 ? std::string("the game's") : format("%.0f m", v); });

        // What it is
        auto entity = [this, id] { Thing* t = things.find(id); return t ? t->e : Entity{}; };
        if (now->d.kind == Kind::Vehicle) {
            page.link("Customize", [this, entity] { auto c = Page::make("Customize"); addCustomize(*this, *c, "", entity); return c; });
            page.action("", "Get in", with([this](Thing& t) {
                if (!VEHICLE::IS_VEHICLE_SEAT_FREE(t.e, -1)) return notify("Someone is in the driver's seat");
                t.d.frozen = false, things.applyFlags(t);
                PED::SET_PED_INTO_VEHICLE(me(), t.e, -1);
            }));
            page.action("", "Repair and clean", with([](Thing& t) { repair(t.e), VEHICLE::SET_VEHICLE_DIRT_LEVEL(t.e, 0.f); }));
            page.toggle("", "Engine on", [this, id] { Thing* t = things.find(id); return t && t->d.vehicle.engineOn; }, [this, id](bool on) {
                if (Thing* t = things.find(id)) t->d.vehicle.engineOn = on, VEHICLE::SET_VEHICLE_ENGINE_ON(t->e, on, TRUE, FALSE);
            });
            page.toggle("", "Lights always on", [this, id] { Thing* t = things.find(id); return t && t->d.vehicle.lights == 3; }, [this, id](bool on) {
                if (Thing* t = things.find(id)) t->d.vehicle.lights = on ? 3 : 0, VEHICLE::SET_VEHICLE_LIGHTS(t->e, t->d.vehicle.lights);
            });
            page.toggle("", "Doors locked", [this, id] { Thing* t = things.find(id); return t && t->d.vehicle.locked; }, [this, id](bool on) {
                if (Thing* t = things.find(id)) t->d.vehicle.locked = on, VEHICLE::SET_VEHICLE_DOORS_LOCKED(t->e, on ? 2 : 1);
            });
        }
        if (now->d.kind == Kind::Ped) {
            static const std::vector<std::string> kDoes = {"What it likes", "Stand still", "Walk around", "Follow me", "Guard me", "Hands up"};
            page.choice("", "Behaviour", kDoes, [this, id] { Thing* t = things.find(id); return t ? static_cast<int>(t->d.ped.behaviour) : 0; }, [this, id](int b) {
                Thing* t = things.find(id);
                if (!t) return;
                t->d.ped.behaviour = static_cast<Behaviour>(b);
                t->d.ped.scenario = 0, t->d.ped.scenarioName.clear(), t->d.ped.animDict.clear(), t->d.ped.animClip.clear();
                if (b == 2 || b == 3 || b == 4) t->d.frozen = false, things.applyFlags(*t);  // these have to walk
                applyBehaviour(t->e, t->d.ped.behaviour);
            }).tip("Guard me: follows you and attacks who you shoot at. SCENARIOS and ANIMATIONS give it other things to do");
            page.link("Appearance", [this, entity] { auto c = Page::make("Appearance"); addAppearance(*this, *c, "", entity); return c; });
            page.link("Weapon", list("Give a weapon", weapons, "ped.weapon", [this, id](const Entry& e) {
                const auto key = static_cast<uint32_t>(keyOf(e));
                jobs.add("Giving a weapon", [this, id, key, name = std::string(e.name)] {
                    Thing* t = things.find(id);
                    if (!t || !host().giveWeapon(t->e, key)) return notify("The game refused it");
                    if ((t = things.find(id))) t->d.ped.weapon = key, t->d.ped.weaponName = name, WEAPON::SET_CURRENT_PED_WEAPON(t->e, key, TRUE, 0, FALSE, FALSE, 0);
                });
            }, "", Cap::Weapons)).note([this, id] { Thing* t = things.find(id); return t ? t->d.ped.weaponName : ""; });
            page.action("", "Heal", with([](Thing& t) { heal(t.e); }));
            page.action("", "Kill", with([](Thing& t) {
                ENTITY::SET_ENTITY_INVINCIBLE(t.e, FALSE), ENTITY::SET_ENTITY_CAN_BE_DAMAGED(t.e, TRUE);
                ENTITY::SET_ENTITY_HEALTH(t.e, 0, Entity{}, FALSE, FALSE);
            }));
            page.action("", "Put it in my vehicle", with([this](Thing& t) {
                const Vehicle v = myVehicle();
                t.d.frozen = false, things.applyFlags(t);
                for (int seat = 0; seat < 8; seat++)
                    if (VEHICLE::IS_VEHICLE_SEAT_FREE(v, seat)) return PED::SET_PED_INTO_VEHICLE(t.e, v, seat);
                notify("No free seat");
            })).unless(needVehicle());
        }

        // Its name, its group, its end
        page.input("", "Name", [this, id] { Thing* t = things.find(id); return t ? t->d.label : ""; }, [this, id](const std::string& s) {
            if (Thing* t = things.find(id)) t->d.label = cutUtf8(trim(s), 64);
        }).tip("Your own name for it. Its model is " + now->d.name);
        page.input("", "Group", [this, id] { Thing* t = things.find(id); return t ? t->d.group : ""; }, [this, id](const std::string& s) {
            if (Thing* t = things.find(id)) t->d.group = cutUtf8(trim(s), 64);
        }).tip("Things with the same group name move together: OBJECT SPOONER > Groups");
        page.input("", "Save it as", [this, id] { Thing* t = things.find(id); return t ? prettyName(t->d.title()) : ""; }, [this, id](const std::string& s) {
            Thing* t = things.find(id);
            if (!t) return;
            const Placed d = things.snapshot(*t);
            if (d.kind == Kind::Ped && (!d.ped.outfit.model || d.ped.outfit.pieces.empty())) return notify("Its clothes can't be read");
            Store& store = d.kind == Kind::Vehicle ? savedVehicles : d.kind == Kind::Ped ? savedOutfits : savedObjects;
            std::string error;
            Json j;
            if (d.kind == Kind::Vehicle) j = Json::object().set("format", "spooner-vi-vehicle").set("version", 1).set("model", hex(d.model, 16)).set("name", d.name).set("vehicle", toJson(d.vehicle));
            else if (d.kind == Kind::Ped) j = Json::object().set("format", "spooner-vi-outfit").set("version", 1).set("outfit", toJson(d.ped.outfit));
            else {
                Scene sc;
                sc.name = s;
                sc.things = {d};
                sc.things[0].attachedTo = 0;
                sc.origin = d.pos;
                j = toJson(sc);
            }
            const std::string name = store.freeName(s);
            notify(store.save(name, j, error) ? "Saved as " + name : "Not saved: " + error);
        }).tip(now->d.kind == Kind::Vehicle ? "Into SAVED VEHICLES" : now->d.kind == Kind::Ped ? "Its clothes, into SAVED OUTFITS" : "Into SAVED OBJECTS");
        page.action("", "Forget it", [this, id] { things.letGo(id), menu.back(); }).tip("Leaves it in the world, out of these lists");
        page.action("", now->adopted ? "Let it go" : "Delete", [this, id] {
            things.remove(id);
            menu.back();
        });
    });
    return p;
}

}  // namespace sv
