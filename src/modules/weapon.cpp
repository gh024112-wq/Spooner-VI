// WEAPON: give weapons, ammunition, what shots do.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class WeaponMenu : public Module {
    bool endless_ = false, oneShot_ = false, explosive_ = false;
    int mode_ = 0;
    double slow_ = 0;

    const char* title() const override { return "Weapon"; }
    const char* help() const override { return "Give weapons, ammunition and gun modes"; }

    static void give(App& app, const std::string& what, std::vector<std::pair<uint32_t, std::string>> list) {
        app.jobs.add("Giving " + what, [&app, what, list = std::move(list)] {
            int refused = 0;
            for (size_t i = 0; i < list.size() && !app.jobs.stopping(); i++) {
                if (list.size() > 1) app.jobs.say(format("Weapon %zu / %zu", i + 1, list.size()));
                if (!host().giveWeapon(me(), list[i].first)) refused++, log("the game refused " + list[i].second);
            }
            app.notify(refused ? format("The game refused %d of %zu (the log says why)", refused, list.size()) : "Gave " + what);
        });
    }

    void build(App& app, Page& page) override {
        auto one = [&app](const Entry& e) { give(app, std::string(e.name), {{static_cast<uint32_t>(App::keyOf(e)), std::string(e.name)}}); };
        page.link("Give a weapon", app.list("Give a weapon", app.weapons, "weapon.give", one, "", Cap::Weapons));
        app.offer(app.weapons, "weapon.give", "Give weapon", one, Cap::Weapons);
        page.link("Give a whole group", Page::live("Give a whole group", [&app](Page& p) {
            p.items.clear();
            for (size_t g = 0; g < app.weapons.groups().size(); g++) {
                const Group& gr = app.weapons.groups()[g];
                p.action("", std::string(gr.title), [&app, g] {
                    const Group& it = app.weapons.groups()[g];
                    std::vector<std::pair<uint32_t, std::string>> list;
                    for (size_t i = it.first; i < it.first + it.count; i++) {
                        const Entry& e = app.weapons.entries()[i];
                        list.emplace_back(static_cast<uint32_t>(App::keyOf(e)), e.name);
                    }
                    give(app, std::string(it.title), std::move(list));
                }).note([&app, g] { return format("%zu", app.weapons.groups()[g].count); }).unless(needs(Cap::Weapons));
            }
        }));
        page.action("weapon.giveall", "Give every weapon", [&app] {
            std::vector<std::pair<uint32_t, std::string>> list;
            for (const Entry& e : app.weapons.entries())
                if (e.extra.ends_with("\tevery")) list.emplace_back(static_cast<uint32_t>(App::keyOf(e)), e.name);
            give(app, "every weapon", std::move(list));
        }).unless(needs(Cap::Weapons));

        auto ammo = Page::make("Ammunition");
        ammo->toggle("weapon.endless", "Never reload", &endless_, [](bool on) { WEAPON::SET_PED_INFINITE_AMMO_CLIP(me(), on); });
        ammo->action("weapon.refill", "Fill all ammunition", [&app] {
            Ammo a[64];
            const int n = host().pedAmmo(me(), a, 64);
            int filled = 0;
            for (int i = 0; i < std::min(n, 64); i++) filled += host().pedAmmoSet(me(), a[i].weapon, a[i].magazineSize, 9999) ? 1 : 0;
            app.notify(n <= 0 ? "You carry no weapon with ammunition" : format("Filled %d of %d", filled, n));
        }).unless(needs(Cap::Ammo));
        page.link("Ammunition", ammo);

        auto shots = Page::make("What shots do");
        shots->choice("weapon.mode", "Gun mode", {"Normal", "Delete", "Push", "Freeze", "Set on fire", "Take me there", "Select for the spooner"}, &mode_)
            .tip("What a shot does to what you aim at");
        shots->toggle("weapon.oneshot", "One shot kills", &oneShot_);
        shots->toggle("weapon.explosive", "Explosive shots", &explosive_);
        page.link("What shots do", shots);
    }

    void act(App& app, Entity target) {
        const Vec3 at = position(target);
        if (oneShot_ && ENTITY::IS_ENTITY_A_PED(target)) ENTITY::SET_ENTITY_HEALTH(target, 0, me(), FALSE, FALSE);
        if (explosive_) FIRE::ADD_EXPLOSION(out(at), 2, 1.f, TRUE, FALSE, 0.5f);
        switch (mode_) {
        case 1: {
            const Thing* t = app.things.find(target);
            if (t) app.things.remove(t->d.id);
            else game::remove(target);
            break;
        }
        case 2: {
            const Vec3 way = lookDirection(camera().rot);
            const float k = ENTITY::IS_ENTITY_A_VEHICLE(target) ? 240.f : 60.f;
            ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(target, 1, out({way.x * k, way.y * k, way.z * k + k / 4}), FALSE, FALSE, TRUE, FALSE);
            break;
        }
        case 3: ENTITY::FREEZE_ENTITY_POSITION(target, TRUE); break;
        case 4: FIRE::START_ENTITY_FIRE(target, 1.f, 0, 0); break;
        case 5: teleport(mover(), at + Vec3{0, 0, 2}); break;
        case 6:
            if (const int id = app.things.adopt(target)) app.things.selected = id, app.notify("Selected " + prettyName(app.things.find(id)->d.title()));
            break;
        default: break;
        }
    }

    void tick(App& app, float) override {
        const Ped p = me();
        if ((mode_ || oneShot_ || explosive_) && PED::IS_PED_SHOOTING(p)) {
            alignas(16) Entity target;
            if (PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::GET_PLAYER_INDEX(), reinterpret_cast<Any>(&target)) && exists(target) &&
                target != p && target != myVehicle())
                act(app, target);
        }
        if (const double now = seconds(); endless_ && now - slow_ > 0.5) slow_ = now, WEAPON::SET_PED_INFINITE_AMMO_CLIP(p, TRUE);
    }

    void unload(App&) override {
        if (endless_) WEAPON::SET_PED_INFINITE_AMMO_CLIP(me(), FALSE);
    }
};

std::unique_ptr<Module> makeWeapon() { return std::make_unique<WeaponMenu>(); }
}  // namespace sv
