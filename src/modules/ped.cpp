// PED: spawn people and animals and tell them what to do.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class PedMenu : public Module {
    int behaviour_ = 1;
    bool safe_ = false, frozen_ = false;
    double slow_ = 0;
    Entity attacked_;

    const char* title() const override { return "Ped"; }
    const char* help() const override { return "Spawn people and animals, dress them and give them orders"; }

    void build(App& app, Page& page) override {
        auto pick = [this, &app](const Entry& e) {
            Placed d = newThing(app, Kind::Ped, std::string(e.name), App::keyOf(e), 3.f);
            d.pos.z += 1.f;  // a ped's position is its middle
            d.rot.z = wrapDeg(d.rot.z + 180.f);
            d.ped.behaviour = static_cast<Behaviour>(behaviour_);
            d.invincible = safe_, d.frozen = frozen_;
            spawnThings(app, {d}, prettyName(e.name), [&app](const std::vector<int>& made) { app.things.selected = made[0]; });
        };
        page.link("Spawn a ped", app.list("Spawn a ped", app.peds, "ped.spawn", pick, "", Cap::SpawnPeds));
        app.offer(app.peds, "ped.spawn", "Spawn ped", pick, Cap::SpawnPeds);

        auto how = Page::make("Spawn settings");
        how->choice("ped.behaviour", "Behaviour", {"What it likes", "Stand still", "Walk around", "Follow me", "Guard me", "Hands up"}, &behaviour_);
        how->toggle("ped.safe", "Can't be damaged", &safe_);
        how->toggle("ped.frozen", "Frozen in place", &frozen_);
        page.link("Spawn settings", how);

        page.link("Spawned peds", app.thingsPage("Spawned peds", [](const Thing& t) { return t.d.kind == Kind::Ped; }))
            .tip("Appearance, animations, weapon, orders and place of each").note([&app] { return format("%d", app.things.count(Kind::Ped)); });
        page.action("ped.takenear", "Take over the nearest ped", [&app] {
            const int id = app.things.adopt(nearestPed(15.f));
            if (!id) return app.notify("No ped within 15 m");
            app.menu.push(app.thingPage(id));
        }).tip("One of the game's own: change it like one you spawned");

        auto all = Page::make("All spawned peds");
        const struct { const char *id, *name; Behaviour b; } orders[] = {{"stand", "Stand still", Behaviour::Stand}, {"wander", "Walk around", Behaviour::Wander},
            {"follow", "Follow me", Behaviour::Follow}, {"guard", "Guard me", Behaviour::Guard}, {"handsup", "Hands up", Behaviour::HandsUp}};
        for (const auto& o : orders)
            all->action(std::string("ped.all.") + o.id, o.name, [&app, b = o.b] {
                for (Thing& t : app.things.all())
                    if (t.d.kind == Kind::Ped) {
                        t.d.ped = [&] { PedLook l = t.d.ped; l.behaviour = b, l.scenario = 0, l.animDict.clear(), l.animClip.clear(); return l; }();
                        if (b != Behaviour::Stand && b != Behaviour::HandsUp) t.d.frozen = false, app.things.applyFlags(t);
                        applyBehaviour(t.e, b);
                    }
            });
        all->action("ped.all.heal", "Heal", [&app] { for (Thing& t : app.things.all()) if (t.d.kind == Kind::Ped) heal(t.e); });
        all->action("ped.all.bring", "Bring them here", [&app] {
            float side = 0;
            for (Thing& t : app.things.all())
                if (t.d.kind == Kind::Ped && !t.d.attachedTo) teleport(t.e, ahead(me(), 3.f, 0, side)), side = side <= 0 ? 1.f - side : -side;
        });
        page.link("All spawned peds", all);
        page.action("ped.deleteall", "Delete every spawned ped", [&app] {
            app.sure(format("Delete %d peds?", app.things.count(Kind::Ped)), "Yes, delete them",
                     [&app] { app.things.removeAll([](const Thing& t) { return t.d.kind == Kind::Ped; }); });
        });
    }

    // Guards attack who the player shoots at.
    void tick(App& app, float) override {
        if (!PED::IS_PED_SHOOTING(me())) return;
        alignas(16) Entity target;
        if (!PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::GET_PLAYER_INDEX(), reinterpret_cast<Any>(&target))) return;
        const double now = seconds();
        if (!exists(target) || !ENTITY::IS_ENTITY_A_PED(target) || (target == attacked_ && now - slow_ < 5)) return;
        const Thing* own = app.things.find(target);
        if (own && own->d.ped.behaviour == Behaviour::Guard) return;
        attacked_ = target, slow_ = now;
        for (const Thing& t : app.things.all())
            if (t.d.kind == Kind::Ped && t.d.ped.behaviour == Behaviour::Guard && !ENTITY::IS_ENTITY_DEAD(t.e)) {
                TASK::TASK_COMBAT_PED(t.e, target, 0, 16, 0, 0);
                fighting_ = true;
            }
    }
    void draw(App& app, Canvas&) override {
        // Back to the player when the fight is over.
        if (!fighting_ || seconds() - slow_ < 1 || (exists(attacked_) && !ENTITY::IS_ENTITY_DEAD(attacked_) && seconds() - slow_ < 60)) return;
        fighting_ = false;
        for (const Thing& t : app.things.all())
            if (t.d.kind == Kind::Ped && t.d.ped.behaviour == Behaviour::Guard && !ENTITY::IS_ENTITY_DEAD(t.e)) applyBehaviour(t.e, Behaviour::Guard);
    }
    bool fighting_ = false;
};

std::unique_ptr<Module> makePed() { return std::make_unique<PedMenu>(); }
}  // namespace sv
