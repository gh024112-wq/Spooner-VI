// VEHICLE: spawn, repair, customize, drive.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class VehicleMenu : public Module {
    bool enter_ = true, replace_ = true, spawnGod_ = false;
    bool god_ = false, keepFixed_ = false, fly_ = false;
    float power_ = 1.f;
    int siren_ = 0;
    std::string plate_;
    double slow_ = 0;
    Vehicle flying_, guarded_;

    const char* title() const override { return "Vehicle"; }
    const char* help() const override { return "Spawn, customize, repair and manage vehicles"; }

    void spawn(App& app, const Entry& e) {
        Placed d = newThing(app, Kind::Vehicle, std::string(e.name), App::keyOf(e), 6.f);
        d.frozen = false, d.invincible = spawnGod_;
        d.vehicle.plate = plate_;
        d.vehicle.engineOn = enter_;
        if (!enter_) d.rot.z = wrapDeg(d.rot.z + 90.f);
        const Vehicle old = replace_ ? myVehicle() : Vehicle{};
        const Thing* was = app.things.find(old);
        const int oldId = was && !was->adopted ? was->d.id : 0;
        spawnThings(app, {d}, prettyName(e.name), [this, &app, oldId](const std::vector<int>& made) {
            Thing* t = app.things.find(made[0]);
            if (!t) return;
            app.things.selected = made[0];
            VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(t->e, TRUE, 0, FALSE);
            if (enter_) PED::SET_PED_INTO_VEHICLE(me(), t->e, -1);
            if (oldId) app.things.remove(oldId);
        });
    }

    static void setGod(Vehicle v, bool on) {
        ENTITY::SET_ENTITY_INVINCIBLE(v, on);
        VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, !on);
        VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(v, !on);
    }

    void build(App& app, Page& page) override {
        auto pick = [this, &app](const Entry& e) { spawn(app, e); };
        page.link("Spawn a vehicle", app.list("Spawn a vehicle", app.vehicles, "vehicle.spawn", pick, "", Cap::SpawnVehicles));
        app.offer(app.vehicles, "vehicle.spawn", "Spawn vehicle", pick, Cap::SpawnVehicles);

        auto how = Page::make("Spawn settings");
        how->toggle("vehicle.enter", "Get in", &enter_);
        how->toggle("vehicle.replace", "Delete the one I'm in", &replace_).tip("Only a vehicle you spawned before is deleted, never one of the game's");
        how->toggle("vehicle.spawngod", "Can't be damaged", &spawnGod_);
        how->input("vehicle.plate", "Number plate", [this] { return plate_; }, [this, &app](const std::string& t) {
            std::string s = trim(t).substr(0, 8);
            for (char& c : s) {
                if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
                if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ')) return app.notify("A plate takes A to Z, 0 to 9 and spaces");
            }
            plate_ = s;
        }).tip("For the next ones you spawn, up to 8 characters: the game only takes a plate as a vehicle is made. Empty for the game's own");
        page.link("Spawn settings", how);

        auto now = Page::make("The one I'm in");
        now->action("vehicle.repair", "Repair", [&app] { repair(myVehicle()); app.notify("Repaired"); }).unless(needVehicle());
        now->action("vehicle.clean", "Clean", [] { VEHICLE::SET_VEHICLE_DIRT_LEVEL(myVehicle(), 0.f); }).unless(needVehicle());
        now->slider("vehicle.dirt", "Dirt", 0, 15, 1, [] { const Vehicle v = myVehicle(); return v.valid() ? VEHICLE::GET_VEHICLE_DIRT_LEVEL(v) : 0.f; },
                    [](float v) { VEHICLE::SET_VEHICLE_DIRT_LEVEL(myVehicle(), v); }).unless(needVehicle());
        now->action("vehicle.flip", "Turn it the right way up", [] {
            const Vehicle v = myVehicle();
            setRotation(v, {0, 0, rotation(v).z});
            VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v, TRUE, 0, FALSE);
        }).unless(needVehicle());
        now->toggle("vehicle.god", "Can't be damaged", &god_, [this](bool on) {
            if (!on && exists(guarded_)) setGod(guarded_, false), guarded_ = {};
        }).tip("Whatever you drive, until you switch it off");
        now->toggle("vehicle.keepfixed", "Repair it all the time", &keepFixed_);
        now->toggle("vehicle.engine", "Engine", [] { const Vehicle v = myVehicle(); return v.valid() && _UNNAMED::GET_IS_VEHICLE_ENGINE_RUNNING(v); },
                    [](bool on) { VEHICLE::SET_VEHICLE_ENGINE_ON(myVehicle(), on, TRUE, !on); }).unless(needVehicle());
        now->toggle("vehicle.lights", "Lights always on", [&app] { const Thing* t = app.things.find(myVehicle()); return t && t->d.vehicle.lights == 3; },
                    [&app](bool on) {
                        VEHICLE::SET_VEHICLE_LIGHTS(myVehicle(), on ? 3 : 0);
                        if (Thing* t = app.things.find(app.things.adopt(myVehicle()))) t->d.vehicle.lights = on ? 3 : 0;
                    }).unless(needVehicle());
        now->choice("vehicle.siren", "Siren", {"Off", "Lights only", "Lights and sound"}, &siren_, [](int s) {
            VEHICLE::SET_VEHICLE_SIREN(myVehicle(), s > 0);
            VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(myVehicle(), s == 1);
        }).unless(needVehicle());
        now->action("vehicle.dooropen", "Open the doors", [] { for (int d = 0; d < 6; d++) VEHICLE::SET_VEHICLE_DOOR_OPEN(myVehicle(), d, FALSE, FALSE); }).unless(needVehicle());
        now->action("vehicle.doorshut", "Shut the doors", [] { VEHICLE::SET_VEHICLE_DOORS_SHUT(myVehicle(), FALSE); }).unless(needVehicle());
        now->toggle("vehicle.locked", "Doors locked", [] { const Vehicle v = myVehicle(); return v.valid() && VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(v) == 2; },
                    [](bool on) { VEHICLE::SET_VEHICLE_DOORS_LOCKED(myVehicle(), on ? 2 : 1); }).unless(needVehicle());
        now->action("vehicle.edit", "Edit and place it", [&app] { app.menu.push(app.thingPage(app.things.adopt(myVehicle()))); }).unless(needVehicle())
            .tip("Position, rotation, opacity, attaching: the spooner's page for it");
        page.link("The one I'm in", now);

        auto drive = Page::make("Driving");
        drive->slider("vehicle.power", "Engine power", 1, 20, 0.5f, [this] { return power_; }, [this](float v) {
            power_ = v;
            if (v == 1.f && myVehicle().valid()) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(myVehicle(), 1.f);
        }, [](float v) { return format("x%.1f", v); });
        drive->action("vehicle.boost", "Boost", [] {
            const Vehicle v = myVehicle();
            VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, ENTITY::GET_ENTITY_SPEED(v) + 20.f, FALSE);
        }).tip("72 km/h more at once. Good on a hotkey").unless(needVehicle());
        drive->action("vehicle.stop", "Stop at once", [] { VEHICLE::SET_VEHICLE_FORWARD_SPEED(myVehicle(), 0.f, FALSE); }).unless(needVehicle());
        drive->toggle("vehicle.fly", "Fly it", &fly_).tip("W flies where the camera looks, S goes back, nothing held hovers");
        drive->action("vehicle.wander", "Drive itself around", [] { TASK::TASK_VEHICLE_DRIVE_WANDER(me(), myVehicle(), 20.f, 786603, FALSE); }).unless(needVehicle());
        drive->action("vehicle.towaypoint", "Drive itself to the waypoint", [&app] {
            if (!HUD::IS_WAYPOINT_ACTIVE()) return app.notify("Set a waypoint on the map first");
            TASK::TASK_VEHICLE_DRIVE_TO_COORD(me(), myVehicle(), MAP::_GET_WAYPOINT_COORDS(), 25.f, 0, 0, 0, 10.f, -1.f);
        }).unless(needVehicle());
        drive->action("vehicle.takewheel", "Take the wheel back", [] { TASK::CLEAR_PED_TASKS(me(), TRUE, FALSE); });
        drive->info("Speed", [&app] {
            const Vehicle v = myVehicle();
            const float s = v.valid() ? ENTITY::GET_ENTITY_SPEED(v) : 0;
            return app.settings.metric ? format("%.0f km/h", s * 3.6f) : format("%.0f mph", s * 2.237f);
        });
        page.link("Driving", drive);

        auto custom = Page::make("Customize");
        addCustomize(app, *custom, "vehicle", [] { return myVehicle(); });
        page.link("Customize", custom).tip("Paint, tint, neon, wheels, parts and handling of the vehicle you are in");

        page.input("vehicle.save", "Save the one I'm in as", nullptr, [&app](const std::string& s) {
            Thing* t = app.things.find(app.things.adopt(myVehicle()));
            if (!t) return app.notify("This vehicle can't be read");
            const Placed d = app.things.snapshot(*t);
            const std::string name = app.savedVehicles.freeName(trim(s).empty() ? prettyName(d.name) : s);
            Json j = Json::object();
            j.set("format", "spooner-vi-vehicle").set("version", 1).set("model", hex(d.model, 16)).set("name", d.name).set("vehicle", toJson(d.vehicle));
            std::string error;
            app.notify(app.savedVehicles.save(name, j, error) ? "Saved as " + name : "Not saved: " + error);
        }).tip("Its model, parts, paint, plate and handling. It shows under SAVED VEHICLES").unless(needVehicle());

        page.link("Spawned vehicles", app.thingsPage("Spawned vehicles", [](const Thing& t) { return t.d.kind == Kind::Vehicle; }))
            .note([&app] { return format("%d", app.things.count(Kind::Vehicle)); });
        page.action("vehicle.nearest", "Get in the nearest vehicle", [&app] {
            const Vehicle v = nearestVehicle(50.f, myVehicle());
            if (!v.valid()) return app.notify("No vehicle within 50 m");
            if (!VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1)) return app.notify("Someone is driving it");
            PED::SET_PED_INTO_VEHICLE(me(), v, -1);
        });
        page.action("vehicle.deleteall", "Delete every spawned vehicle", [&app] {
            app.sure(format("Delete %d vehicles?", app.things.count(Kind::Vehicle)), "Yes, delete them",
                     [&app] { app.things.removeAll([](const Thing& t) { return t.d.kind == Kind::Vehicle; }); });
        });
    }

    void tick(App&, float) override {
        const Vehicle v = myVehicle();
        if (flying_.valid() && (!fly_ || v != flying_)) {
            if (exists(flying_)) VEHICLE::SET_VEHICLE_GRAVITY(flying_, TRUE);
            flying_ = {};
        }
        if (!v.valid()) return;
        if (power_ != 1.f) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(v, power_);
        if (fly_) {
            flying_ = v;
            VEHICLE::SET_VEHICLE_GRAVITY(v, FALSE);
            const float speed = host().keyIsDown('W') ? (host().keyIsDown(VK_SHIFT) ? 90.f : 40.f) : host().keyIsDown('S') ? -15.f : 0.f;
            ENTITY::SET_ENTITY_VELOCITY(v, out(lookDirection(camera().rot) * speed));
        }
        const double now = seconds();
        if (now - slow_ < 0.5) return;
        slow_ = now;
        if (god_) {
            if (guarded_ != v && exists(guarded_)) setGod(guarded_, false);
            setGod(guarded_ = v, true);
        }
        if (keepFixed_) repair(v);
    }

    void unload(App&) override {
        if (exists(guarded_)) setGod(guarded_, false);
        if (exists(flying_)) VEHICLE::SET_VEHICLE_GRAVITY(flying_, TRUE);
        if (power_ != 1.f && myVehicle().valid()) VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(myVehicle(), 1.f);
    }
};

std::unique_ptr<Module> makeVehicle() { return std::make_unique<VehicleMenu>(); }
}  // namespace sv
