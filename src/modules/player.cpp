// PLAYER: health, movement, the police, looks.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class Player : public Module {
    bool god_ = false, noRagdoll_ = false, stamina_ = false, superJump_ = false, freeze_ = false;
    bool neverWanted_ = false, police_ = false, everyone_ = false, invisible_ = false;
    float run_ = 1.f, regen_ = 1.f;
    int stars_ = 1, wantedBefore_ = 5;
    bool jumped_ = false;
    double slow_ = 0;
    Ped last_;

    const char* title() const override { return "Player"; }
    const char* help() const override { return "Health, movement, wanted level, clothes and model"; }

    void setGod(bool on) {
        ENTITY::SET_ENTITY_INVINCIBLE(me(), on);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(me(), !on);
    }
    void setNeverWanted(bool on) {
        if (on) {
            if (const int most = PLAYER::GET_MAX_WANTED_LEVEL(); most > 0) wantedBefore_ = most;
            PLAYER::SET_MAX_WANTED_LEVEL(0);
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me());
        } else {
            PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(me(), FALSE);
            PLAYER::SET_MAX_WANTED_LEVEL(wantedBefore_);
        }
    }

    void build(App& app, Page& page) override {
        auto health = Page::make("Health");
        health->toggle("player.god", "Invincible", &god_, [this](bool on) { setGod(on); }).tip("Nothing hurts you");
        health->action("player.heal", "Heal and restore vitals", [&app] { heal(me()); app.notify("Healed"); });
        health->slider("player.regen", "Health regeneration", 0, 10, 0.5f, [this] { return regen_; }, [this](float v) {
            regen_ = v;
            PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(PLAYER::GET_PLAYER_INDEX(), v);
        }, [](float v) { return format("x%.1f", v); });
        health->toggle("player.noragdoll", "Never fall over", &noRagdoll_, [](bool on) { PED::SET_PED_CAN_RAGDOLL(me(), !on); });
        page.link("Health", health);

        auto move = Page::make("Movement");
        move->slider("player.run", "Running speed", 0.5f, 3.f, 0.1f, [this] { return run_; }, [this](float v) {
            run_ = v;
            if (v == 1.f) PED::VI_CLEAR_PED_MOVE_RATE_OVERRIDE(me());
        }, [](float v) { return format("x%.1f", v); });
        move->toggle("player.superjump", "Super jump", &superJump_);
        move->toggle("player.stamina", "Never out of breath", &stamina_);
        move->toggle("player.fly", "Free flight", [&app] { return app.fly.has(1); }, [&app](bool on) { app.fly.set(1, on); })
            .tip("W A S D where you look, Space up, Ctrl down, Shift faster. Through walls, and with your vehicle too");
        move->slider("player.flyspeed", "Flight speed", 1, 100, 1, [&app] { return app.fly.speed; }, [&app](float v) { app.fly.speed = v; },
                     [](float v) { return format("%.0f m/s", v); });
        move->toggle("player.freeze", "Freeze in place", &freeze_, [](bool on) { ENTITY::FREEZE_ENTITY_POSITION(me(), on); });
        page.link("Movement", move);

        auto wanted = Page::make("Wanted level");
        wanted->toggle("player.neverwanted", "Never wanted", &neverWanted_, [this](bool on) { setNeverWanted(on); });
        wanted->action("player.clearwanted", "Clear the wanted level", [&app] { PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me()); app.notify("Wanted level cleared"); });
        wanted->choice("player.stars", "Stars to set", {"1", "2", "3", "4", "5"}, [this] { return stars_ - 1; }, [this](int i) { stars_ = i + 1; });
        wanted->action("player.setwanted", "Set the wanted level", [this, &app] {
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me());
            PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(me(), stars_);
            app.notify(format("Asked for %d, the game says %d", stars_, PLAYER::GET_PLAYER_WANTED_LEVEL(me())));
        }).tip("The game decides: in ViceHook's tests every number gave 5 stars").unless([this] { return neverWanted_ ? std::string("Switch Never wanted off first") : std::string(); });
        wanted->toggle("player.policeignore", "Police ignore you", &police_, [](bool on) { PLAYER::SET_POLICE_IGNORE_PLAYER(me(), on); });
        wanted->toggle("player.everyoneignore", "Everyone ignores you", &everyone_, [](bool on) { PLAYER::SET_EVERYONE_IGNORE_PLAYER(me(), on); });
        page.link("Wanted level", wanted).note([] { return format("%d now", PLAYER::GET_PLAYER_WANTED_LEVEL(me())); });

        auto looks = Page::make("Appearance");
        looks->toggle("player.invisible", "Invisible", &invisible_, [](bool on) { ENTITY::SET_ENTITY_VISIBLE(me(), !on); });
        addAppearance(app, *looks, "player", [] { return me(); });
        auto wear = [&app](const Entry& e) {
            app.sure("Play as " + prettyName(e.name) + "? The story can't be saved until you change back", "Yes, change model", [&app, &e] {
                app.jobs.add("Changing model", [&app, key = App::keyOf(e), name = std::string(e.name)] {
                    std::string error;
                    app.notify(app.skin.wear(key, name, error) ? "You are " + prettyName(name) : "Not changed: " + error);
                });
            });
        };
        looks->link("Change model", app.list("Change model", app.peds, "player.model", wear, "", Cap::ChangeModel))
            .tip("Play as another ped. Your own character waits, and saving is off until you change back");
        looks->action("player.ownmodel", "Back to my own character", [&app] {
            app.notify(app.skin.restore() ? "You are yourself again" : "The game would not switch you back yet");
        }).unless([&app] { return app.skin.changed() ? std::string() : std::string("You are your own character"); });
        page.link("Appearance", looks);
    }

    void tick(App&, float) override {
        const Ped p = me();
        if (run_ != 1.f) PED::SET_PED_MOVE_RATE_OVERRIDE(p, run_);
        if (neverWanted_) PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p), PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, TRUE);
        if (superJump_) {
            const bool jumping = PED::IS_PED_JUMPING(p) != FALSE;
            if (jumping && !jumped_) {
                const Vec3 f = in(ENTITY::GET_ENTITY_FORWARD_VECTOR(p));
                ENTITY::SET_ENTITY_VELOCITY(p, out({f.x * 8.f, f.y * 8.f, 16.f}));
            }
            jumped_ = jumping;
        }
        // The game's scripts set these back now and then, and a new character starts without them.
        const double now = seconds();
        if (now - slow_ < 0.5 && p == last_) return;
        slow_ = now, last_ = p;
        if (god_) setGod(true);
        if (noRagdoll_) PED::SET_PED_CAN_RAGDOLL(p, FALSE);
        if (stamina_) PED::_RESTORE_PED_STAMINA(p, 100.f);
        if (neverWanted_) PLAYER::SET_MAX_WANTED_LEVEL(0);
        if (police_) PLAYER::SET_POLICE_IGNORE_PLAYER(p, TRUE);
        if (everyone_) PLAYER::SET_EVERYONE_IGNORE_PLAYER(p, TRUE);
        if (invisible_) ENTITY::SET_ENTITY_VISIBLE(p, FALSE);
        if (freeze_) ENTITY::FREEZE_ENTITY_POSITION(p, TRUE);
    }

    void unload(App&) override {
        const Ped p = me();
        if (god_) setGod(false);
        if (noRagdoll_) PED::SET_PED_CAN_RAGDOLL(p, TRUE);
        if (run_ != 1.f) PED::VI_CLEAR_PED_MOVE_RATE_OVERRIDE(p);
        if (regen_ != 1.f) PLAYER::SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER(PLAYER::GET_PLAYER_INDEX(), 1.f);
        if (neverWanted_) setNeverWanted(false);
        if (police_) PLAYER::SET_POLICE_IGNORE_PLAYER(p, FALSE);
        if (everyone_) PLAYER::SET_EVERYONE_IGNORE_PLAYER(p, FALSE);
        if (invisible_) ENTITY::SET_ENTITY_VISIBLE(p, TRUE);
        if (freeze_) ENTITY::FREEZE_ENTITY_POSITION(p, FALSE);
    }
};

std::unique_ptr<Module> makePlayer() { return std::make_unique<Player>(); }
}  // namespace sv
