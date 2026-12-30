// WORLD: gravity, time's speed, traffic, water, and presets of all of it.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class WorldMenu : public Module {
    const char* title() const override { return "World"; }
    const char* help() const override { return "Gravity, traffic, people, the sea, and presets of the whole world"; }

    void build(App& app, Page& page) override {
        World& w = app.world;
        page.slider("world.gravity", "Gravity", 1.6f, 9.8f, 0.2f, [] { return host().gravityGet(); }, [&app, &w](float v) {
            if (!w.setGravity(v)) app.notify("Gravity can't be changed on this version of the game");
        }, [](float v) { return v > 9.7f ? std::string("normal") : v < 1.75f ? "the moon's" : format("%.1f m/s\xC2\xB2", v); })
            .tip("From the moon's to normal. The game takes nothing higher or lower").unless(needs(Cap::Gravity));
        page.slider("world.speed", "Speed of time", 0.1f, 1.f, 0.05f, [&w] { return w.held.timeScale.value_or(1.f); }, [&w](float v) {
            MISC::SET_TIME_SCALE(v);
            if (v >= 1.f) w.held.timeScale.reset();
            else w.held.timeScale = v;
        }, [](float v) { return format("%.0f%%", v * 100); }).tip("Slow motion for everything");
        auto times = [](float v) { return format("x%.1f", v); };
        page.slider("world.traffic", "Traffic", 0, 3, 0.1f, [&w] { return w.held.traffic.value_or(1.f); }, [&w](float v) {
            if (v == 1.f) w.held.traffic.reset(); else w.held.traffic = v;
        }, times).tip("How much new traffic there is. Cars already there stay");
        page.slider("world.people", "People", 0, 3, 0.1f, [&w] { return w.held.peds.value_or(1.f); }, [&w](float v) {
            if (v == 1.f) w.held.peds.reset(); else w.held.peds = v;
        }, times);
        page.toggle("world.nocops", "No police on patrol", &w.noCops, [](bool on) { PED::SET_CREATE_RANDOM_COPS(!on); });
        page.toggle("world.notrains", "No trains", &w.noTrains, [](bool on) { VEHICLE::SET_RANDOM_TRAINS(!on); });
        page.toggle("world.noboats", "No boats", &w.noBoats, [](bool on) { VEHICLE::SET_RANDOM_BOATS(!on); });
        page.slider("world.waves", "Waves", 0, 5, 0.25f, [&w] { return w.held.waves.value_or(1.f); }, [&w](float v) { w.setWaves(v); }, times);

        auto area = Page::make("Around me");
        area->action("world.clear", "Clear the area (50 m)", [] { MISC::CLEAR_AREA(out(position(me())), 50.f, 0); }).tip("Wrecks, bodies and traffic. What you placed stays where the game lets it");
        area->action("world.explode", "Explosion ahead", [] { FIRE::ADD_EXPLOSION(out(ahead(me(), 12.f)), 2, 1.f, TRUE, FALSE, 1.f); });
        area->action("world.repairnear", "Repair the vehicles near me", [&app] {
            const Vector3 at = out(position(me()));
            Entity v[64];
            const int n = std::min(host().worldGetNear(NearVehicles, &at, 50.f, v, 64), 64);
            for (int i = 0; i < n; i++) repair(v[i]);
            app.notify(format("Repaired %d", std::max(0, n)));
        }).unless(needs(Cap::Near));
        page.link("Around me", area);

        page.input("world.save", "Save the world as a preset", nullptr, [&app](const std::string& s) {
            const std::string name = app.savedWorlds.freeName(s);
            Json j = Json::object();
            j.set("format", "spooner-vi-world").set("version", 1).set("world", toJson(app.world.snapshot()));
            std::string error;
            app.notify(app.savedWorlds.save(name, j, error) ? "Saved as " + name : "Not saved: " + error);
        }).tip("What you changed here and in TIME & WEATHER, and the time now");
        page.link("Presets", savesPage(app, "World presets", app.savedWorlds, [&app](Page& p, const std::string& name) {
            p.action("", "Use it", [&app, name] {
                Json j;
                WorldState ws;
                std::string error;
                if (!app.savedWorlds.load(name, j, error) || !fromJson(j["world"], ws, error)) return app.notify("Not loaded: " + error);
                app.jobs.add("Changing the world", [&app, ws, name] { const std::string no = app.world.apply(ws); app.notify("World: " + name + (no.empty() ? "" : ". Not possible here: " + no)); });
            });
        }));
        page.action("world.reset", "Everything back to normal", [&app] { app.world.reset(); app.notify("The world is the game's again"); app.menu.refresh(); });
    }
};

std::unique_ptr<Module> makeWorld() { return std::make_unique<WorldMenu>(); }
}  // namespace sv
