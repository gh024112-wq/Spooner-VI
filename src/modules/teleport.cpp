// TELEPORT: the waypoint, known places, your own places.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class Teleport : public Module {
    std::optional<Transform> back_;

    const char* title() const override { return "Teleport"; }
    const char* help() const override { return "The waypoint, places on the map, and places you save"; }

    // Goes there and waits, held, until the ground has streamed in. A job. FINDGROUND: Z isn't known (a waypoint).
    void go(App& app, const Vec3& to, bool findGround, const std::string& name) {
        app.jobs.add("Going to " + name, [this, &app, to, findGround, name] {
            const Entity e = mover();
            const Vec3 from = position(e);
            back_ = Transform{from, rotation(e)};
            // The game only streams the ground in near the player: from 150 m up it comes, from 800 m it doesn't.
            const Vec3 wait = {to.x, to.y, findGround ? 150.f : to.z + 1.f};
            ENTITY::FREEZE_ENTITY_POSITION(e, TRUE);
            setPosition(e, wait);
            STREAMING::REQUEST_COLLISION_AT_COORD(out(to));
            const double until = seconds() + 15;
            bool ready = false;
            while (seconds() < until && exists(e) && !app.jobs.stopping()) {
                host().wait(100);
                if ((ready = ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(e) != FALSE)) break;
            }
            if (!exists(e)) return;
            Vec3 land = to;
            bool found = !findGround;
            if (findGround && ready)
                for (int i = 0; i < 20 && !found; i++) {
                    if (const auto z = groundUnder({to.x, to.y, 900.f}, e, 1000.f)) land.z = *z, found = true;
                    else host().wait(100);
                }
            if (found) teleport(e, land);
            else setPosition(e, from), app.notify("The ground there did not load: you are back where you were");
            if (!app.fly.on()) ENTITY::FREEZE_ENTITY_POSITION(e, FALSE);
        });
    }

    void build(App& app, Page& page) override {
        page.action("teleport.waypoint", "To the waypoint", [this, &app] {
            if (!HUD::IS_WAYPOINT_ACTIVE()) return app.notify("Set a waypoint on the map first");
            go(app, in(MAP::_GET_WAYPOINT_COORDS()), true, "the waypoint");
        });
        page.action("teleport.back", "Back to where I was", [this, &app] {
            const Transform t = *back_;
            go(app, t.pos, false, "the last place");
        }).unless([this] { return back_ ? std::string() : std::string("You haven't teleported yet"); });

        auto place = [this, &app](const Entry& e) {
            if (const auto v = parseFloats(e.extra, 3)) go(app, {(*v)[0], (*v)[1], (*v)[2]}, false, std::string(e.name));
        };
        page.link("Places", app.list("Places", app.places, "teleport.place", place, "Where a story mission starts"));
        app.offer(app.places, "teleport.place", "Go to", place);

        page.input("teleport.save", "Save this place as", nullptr, [&app](const std::string& s) {
            const std::string name = app.savedPlaces.freeName(s);
            const Vec3 at = position(mover());
            Json p = Json::array(), j = Json::object();
            p.push(at.x), p.push(at.y), p.push(at.z);
            j.set("format", "spooner-vi-place").set("version", 1).set("position", std::move(p)).set("heading", heading(mover()));
            std::string error;
            app.notify(app.savedPlaces.save(name, j, error) ? "Saved as " + name : "Not saved: " + error);
        });
        page.link("My places", savesPage(app, "My places", app.savedPlaces, [this, &app](Page& p, const std::string& name) {
            p.action("", "Go there", [this, &app, name] {
                Json j;
                std::string error;
                if (!app.savedPlaces.load(name, j, error)) return app.notify("Not loaded: " + error);
                const auto& v = j["position"].items();
                const Vec3 at = v.size() == 3 ? Vec3{v[0].real(NAN), v[1].real(NAN), v[2].real(NAN)} : Vec3{NAN, 0, 0};
                if (!at.finite() || at.length() > 100000.f) return app.notify("That file has no usable place in it");
                go(app, at, false, name);
            });
        }));

        auto step = Page::make("Step");
        static float length = 5.f;
        step->slider("teleport.step", "Step length", 1, 100, 1, [] { return length; }, [](float v) { length = v; }, [](float v) { return format("%.0f m", v); });
        const struct { const char *id, *name; Vec3 way; } ways[] = {{"forward", "Forward", {0, 1, 0}}, {"back", "Backward", {0, -1, 0}}, {"up", "Up", {0, 0, 1}}, {"down", "Down", {0, 0, -1}}};
        for (const auto& w : ways)
            step->action(std::string("teleport.step.") + w.id, w.name, [way = w.way] {
                const Entity e = mover();
                setPosition(e, ahead(e, way.y * length, way.z * length));
            }).tip("Through what is in the way");
        page.link("Step", step);

        page.input("teleport.coords", "To coordinates (x, y, z)", [] { const Vec3 p = position(mover()); return format("%.1f, %.1f, %.1f", p.x, p.y, p.z); },
                   [this, &app](const std::string& s) {
                       const auto v = parseFloats(s, 3);
                       if (!v || Vec3{(*v)[0], (*v)[1], (*v)[2]}.length() > 100000.f) return app.notify("Type three numbers, like 658.5, 359.7, 4.7");
                       go(app, {(*v)[0], (*v)[1], (*v)[2]}, false, "coordinates");
                   });
    }
};

std::unique_ptr<Module> makeTeleport() { return std::make_unique<Teleport>(); }
}  // namespace sv
