// SAVED VEHICLES, SAVED OUTFITS and SAVED OBJECTS.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;
namespace {

bool loadVehicle(App& app, const std::string& name, Placed& d) {
    Json j;
    std::string error;
    if (!app.savedVehicles.load(name, j, error)) return app.notify("Not loaded: " + error), false;
    const auto model = parseHex(j["model"].string());
    if (j["format"].string() != "spooner-vi-vehicle" || !model || !*model) return app.notify("That file is not a saved vehicle"), false;
    d = newThing(app, Kind::Vehicle, cutUtf8(j["name"].string(""), 128), *model, 6.f);
    if (!fromJson(j["vehicle"], d.vehicle, error)) return app.notify("Not loaded: " + error), false;
    d.frozen = false;
    d.label = cutUtf8(name, 64);
    return true;
}

bool loadOutfit(App& app, const std::string& name, Outfit& o) {
    Json j;
    std::string error;
    if (!app.savedOutfits.load(name, j, error)) return app.notify("Not loaded: " + error), false;
    if (j["format"].string() != "spooner-vi-outfit") return app.notify("That file is not a saved outfit"), false;
    if (!fromJson(j["outfit"], o, error)) return app.notify("Not loaded: " + error), false;
    if (!o.model) return app.notify("That outfit is empty"), false;
    return true;
}

}  // namespace

class SavedVehicles : public Module {
    const char* title() const override { return "Saved Vehicles"; }
    const char* help() const override { return "Vehicles you saved, with their paint, parts and handling"; }

    void build(App& app, Page& page) override {
        page.link("My vehicles", savesPage(app, "My vehicles", app.savedVehicles, [&app](Page& p, const std::string& name) {
            auto spawn = [&app, name](bool enter) {
                Placed d;
                if (!loadVehicle(app, name, d)) return;
                spawnThings(app, {d}, name, [&app, enter](const std::vector<int>& made) {
                    app.things.selected = made[0];
                    Thing* t = app.things.find(made[0]);
                    if (!t) return;
                    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(t->e, TRUE, 0, FALSE);
                    if (enter) PED::SET_PED_INTO_VEHICLE(me(), t->e, -1);
                });
            };
            p.action("", "Spawn it and get in", [spawn] { spawn(true); });
            p.action("", "Spawn it", [spawn] { spawn(false); });
            p.action("", "Put its look on the one I'm in", [&app, name] {
                Placed d;
                if (!loadVehicle(app, name, d)) return;
                const Vehicle v = myVehicle();
                if (modelOf(v) != d.model) app.notify("Another model: parts made for " + prettyName(d.name) + " may not show");
                applyVehicle(v, d.vehicle);
            }).unless(needVehicle());
            p.action("", "Save the one I'm in over it", [&app, name] {
                app.sure("Save over \"" + name + "\"?", "Yes, save over it", [&app, name] {
                    Thing* t = app.things.find(app.things.adopt(myVehicle()));
                    if (!t) return app.notify("This vehicle can't be read");
                    const Placed d = app.things.snapshot(*t);
                    Json j = Json::object();
                    j.set("format", "spooner-vi-vehicle").set("version", 1).set("model", hex(d.model, 16)).set("name", d.name).set("vehicle", toJson(d.vehicle));
                    std::string error;
                    app.notify(app.savedVehicles.save(name, j, error) ? "Saved" : "Not saved: " + error);
                });
            }).unless(needVehicle());
        })).note([&app] { return count(app.savedVehicles); });
        page.action("savedvehicles.save", "Save the one I'm in", [&app] { app.menu.runById("vehicle.save"); }).unless(needVehicle());
    }

public:
    // The list is read from disk at most twice a second: this is asked for every frame.
    static std::string count(const Store& s) {
        static std::unordered_map<const Store*, std::pair<double, std::string>> known;
        auto& [when, text] = known[&s];
        if (text.empty() || seconds() - when > 0.5) when = seconds(), text = format("%zu", s.list().size());
        return text;
    }
};

class SavedOutfits : public Module {
    const char* title() const override { return "Saved Outfits"; }
    const char* help() const override { return "Clothes and body shapes you saved"; }

    void build(App& app, Page& page) override {
        app.addWho(page, "outfit.who");
        page.input("outfit.save", "Save the outfit as", nullptr, [&app](const std::string& s) {
            const auto who = app.targets();
            if (who.empty()) return;
            const Outfit o = readOutfit(who[0], app.modelName(Kind::Ped, modelOf(who[0])));
            if (!o.model || o.pieces.empty()) return app.notify("Its clothes can't be read");
            const std::string name = app.savedOutfits.freeName(s);
            Json j = Json::object();
            j.set("format", "spooner-vi-outfit").set("version", 1).set("outfit", toJson(o));
            std::string error;
            app.notify(app.savedOutfits.save(name, j, error) ? format("Saved as %s (%zu pieces)", name.c_str(), o.pieces.size()) : "Not saved: " + error);
        }).tip("Yours, or the selected ped's").unless(needs(Cap::ReadClothes));
        page.link("My outfits", savesPage(app, "My outfits", app.savedOutfits, [&app](Page& p, const std::string& name) {
            p.action("", "Wear it", [&app, name] {
                Outfit o;
                if (!loadOutfit(app, name, o)) return;
                for (const Entity e : app.targets())
                    app.jobs.add("Changing clothes", [&app, e, o, name] {
                        if (!exists(e)) return;
                        const bool other = modelOf(e) != o.model;
                        const int refused = applyOutfit(e, o);
                        app.notify(refused < 0 ? "Its clothes can't be changed"
                                   : refused   ? format("%s: %d of %zu pieces did not go on%s", name.c_str(), refused, o.pieces.size(), other ? " (it was saved on another body)" : "")
                                               : "Wearing " + name);
                    });
            }).tip("On whoever \"Who\" says").unless(needs(Cap::WearClothes));
        })).note([&app] { return SavedVehicles::count(app.savedOutfits); });
    }
};

class SavedObjects : public Module {
    const char* title() const override { return "Saved Objects"; }
    const char* help() const override { return "Objects, groups and placements you saved"; }

    static void place(App& app, const std::string& name, bool here) {
        Json j;
        Scene s;
        std::string error;
        if (!app.savedObjects.load(name, j, error) || !fromJson(j, s, error)) return app.notify("Not loaded: " + error);
        if (here) moveScene(s, app.spawnPoint(5.f), wrapDeg(s.heading + heading(mover())));
        spawnThings(app, s.things, name, [&app](const std::vector<int>& made) { app.things.selected = made[0]; });
    }

    void build(App& app, Page& page) override {
        page.link("My objects", savesPage(app, "My objects", app.savedObjects, [&app](Page& p, const std::string& name) {
            p.action("", "Place it in front of me", [&app, name] { place(app, name, true); });
            p.action("", "Place it where it was saved", [&app, name] { place(app, name, false); });
        })).note([&app] { return SavedVehicles::count(app.savedObjects); });
        auto save = [&app](const std::string& s, bool all) {
            Scene sc;
            if (all) {
                for (Thing& t : app.things.all())
                    if (t.d.kind == Kind::Object) sc.things.push_back(app.things.snapshot(t));
                std::vector<int> ids;
                for (const Placed& d : sc.things) ids.push_back(d.id);
                for (Placed& d : sc.things)
                    if (std::find(ids.begin(), ids.end(), d.attachedTo) == ids.end()) d.attachedTo = 0;
            } else if (Thing* t = app.things.current()) {
                sc.things = {app.things.snapshot(*t)};
                sc.things[0].attachedTo = 0;
            }
            if (sc.things.empty()) return app.notify("There is nothing to save");
            const std::string name = app.savedObjects.freeName(s);
            sc.name = name, sc.origin = middleOf(sc.things);
            std::string error;
            app.notify(app.savedObjects.save(name, toJson(sc), error) ? format("Saved as %s (%zu)", name.c_str(), sc.things.size()) : "Not saved: " + error);
        };
        page.input("savedobjects.one", "Save the selected as", [&app] { const Thing* t = app.things.current(); return t ? prettyName(t->d.title()) : ""; },
                   [save](const std::string& s) { save(s, false); }).unless(needThing(app));
        page.input("savedobjects.all", "Save every placed object as", nullptr, [save](const std::string& s) { save(s, true); })
            .tip("Where they all are now. Groups can be saved in OBJECT SPOONER > Groups");
    }
};

std::unique_ptr<Module> makeSavedVehicles() { return std::make_unique<SavedVehicles>(); }
std::unique_ptr<Module> makeSavedOutfits() { return std::make_unique<SavedOutfits>(); }
std::unique_ptr<Module> makeSavedObjects() { return std::make_unique<SavedObjects>(); }
}  // namespace sv
