// SCENE BUILDER: everything placed, with the world around it, as one file.
#include <algorithm>

#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class SceneBuilder : public Module {
    std::string name_ = "My scene";
    bool world_ = true, clear_ = true;

    const char* title() const override { return "Scene Builder"; }
    const char* help() const override { return "Save and load whole scenes: objects, vehicles, peds and the world"; }

    Scene capture(App& app) const {
        Scene s;
        s.name = name_;
        for (Thing& t : app.things.all()) s.things.push_back(app.things.snapshot(t));
        s.origin = middleOf(s.things);
        s.heading = 0;
        if (world_) s.world = app.world.snapshot();
        return s;
    }

    void save(App& app, const Store& store, const std::string& name, bool exporting) {
        if (app.things.all().empty()) return app.notify("Place something first");
        const Scene s = capture(app);
        std::string error;
        if (!store.save(name, toJson(s), error)) return app.notify("Not saved: " + error);
        app.notify(exporting ? "Exported to SpoonerVI\\exports\\" + safeFileName(name) + ".json" : format("Saved %s: %zu things", name.c_str(), s.things.size()));
    }

    void load(App& app, const Store& store, const std::string& name, bool here) {
        Json j;
        Scene s;
        std::string error;
        if (!store.load(name, j, error) || !fromJson(j, s, error)) return app.notify("Not loaded: " + error);
        if (here) moveScene(s, app.spawnPoint(8.f), heading(mover()));
        name_ = name;
        app.jobs.add("Loading " + name, [this, &app, s = std::move(s), name] {
            if (clear_) app.things.removeAll(), host().wait(0);
            if (world_ && s.world)
                if (const std::string no = app.world.apply(*s.world); !no.empty()) app.notify("Not possible here: " + no);
            std::string first;
            const int of = static_cast<int>(s.things.size());
            const int came = app.things.spawnAll(s.things, [&](int n, int all) {
                app.jobs.say(format("%s: %d / %d", name.c_str(), n + 1, all));
                return !app.jobs.stopping();
            }, first);
            app.notify(came == of ? format("Loaded %s: %d things", name.c_str(), came) : format("%s: %d of %d things came. ", name.c_str(), came, of) + first);
            app.menu.refresh();
        });
    }

    void build(App& app, Page& page) override {
        page.input("scene.name", "Scene name", [this] { return name_; }, [this, &app](const std::string& s) {
            if (safeFileName(s).empty()) return app.notify("That name can't be used");
            name_ = safeFileName(s);
        });
        page.action("scene.save", "Save the scene", [this, &app] {
            auto go = [this, &app] { save(app, app.scenes, name_, false); };
            if (app.scenes.has(name_)) app.sure("Save over \"" + name_ + "\"?", "Yes, save over it", go);
            else go();
        }).tip("Everything placed: objects, vehicles, peds, what they do and what is attached to what");
        page.link("My scenes", savesPage(app, "My scenes", app.scenes, [this, &app](Page& p, const std::string& name) {
            p.action("", "Load it where it was", [this, &app, name] { load(app, app.scenes, name, false); }).tip("Only what is near you shows: go there first when it is far");
            p.action("", "Load it in front of me", [this, &app, name] { load(app, app.scenes, name, true); });
            p.action("", "Go to where it is", [&app, name] {
                Json j;
                Scene s;
                std::string error;
                if (!app.scenes.load(name, j, error) || !fromJson(j, s, error)) return app.notify("Not loaded: " + error);
                teleport(mover(), s.origin + Vec3{0, 0, 2});
            });
            p.action("", "Export it", [&app, name] {
                Json j;
                std::string error;
                if (app.scenes.load(name, j, error) && app.exports.save(name, j, error)) app.notify("Exported to SpoonerVI\\exports\\" + name + ".json");
                else app.notify("Not exported: " + error);
            }).tip("A copy to share, in the exports folder");
        })).note([&app] { return format("%zu placed now", app.things.all().size()); });

        auto add = Page::make("Add to the scene");
        add->link("An object", [&app] { app.menu.runById("spooner.byname"); return PageRef(); }).tip("By name. OBJECT SPOONER has the whole list");
        add->action("scene.addvehicle", "The vehicle I'm in", [&app] { app.notify(app.things.adopt(myVehicle()) ? "Added" : "It can't be added"); }).unless(needVehicle());
        add->action("scene.addnearvehicle", "The nearest vehicle", [&app] { app.notify(app.things.adopt(nearestVehicle(30.f)) ? "Added" : "None within 30 m"); });
        add->action("scene.addped", "The nearest ped", [&app] { app.notify(app.things.adopt(nearestPed(15.f)) ? "Added" : "None within 15 m"); });
        page.link("Add to the scene", add).tip("What you spawn from any menu is in the scene already. These take over the game's own");
        page.link("What is in it", app.thingsPage("What is in it", nullptr)).note([&app] {
            return format("%d objects, %d vehicles, %d peds", app.things.count(Kind::Object), app.things.count(Kind::Vehicle), app.things.count(Kind::Ped));
        });
        page.toggle("scene.world", "Time and weather too", &world_).tip("Saves and loads the time, the weather and the WORLD settings with the scene");
        page.toggle("scene.clear", "Clear what is placed before loading", &clear_);

        page.action("scene.export", "Export what is placed now", [this, &app] { save(app, app.exports, app.exports.freeName(name_), true); });
        auto import = Page::live("Import", [&app](Page& p) {
            p.items.clear();
            for (const std::string& n : app.imports.list())
                p.action("", n, [&app, n] {
                    Json j;
                    Scene s;
                    std::string error;
                    // Read, checked and written again, so only what SPOONER-VI understands is kept.
                    if (!app.imports.load(n, j, error) || !fromJson(j, s, error)) return app.notify("Not imported: " + error);
                    const std::string name = app.scenes.freeName(n);
                    app.notify(app.scenes.save(name, toJson(s), error) ? format("Imported as %s: %zu things", name.c_str(), s.things.size()) : "Not imported: " + error);
                });
        });
        import->empty = "Put scene files in the folder SpoonerVI\\imports";
        page.link("Import", import).tip("Scene files from other people, from SpoonerVI\\imports");
        page.action("scene.stop", "Stop loading", [&app] { app.jobs.stop(); }).unless([&app] { return app.jobs.busy() ? std::string() : std::string("Nothing is loading"); });
        page.action("scene.clearall", "Clear the scene", [&app] {
            app.sure(format("Delete everything placed (%zu)?", app.things.all().size()), "Yes, delete it", [&app] { app.jobs.stop(), app.things.removeAll(); });
        });
    }
};

std::unique_ptr<Module> makeSceneBuilder() { return std::make_unique<SceneBuilder>(); }
}  // namespace sv
