// OBJECT SPOONER: place things, by the menu or by hand in build mode.
#include <algorithm>

#include "core/hash.h"
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class Spooner : public Module {
    static constexpr int kFlyBit = 2;
    bool on_ = false;        // build mode
    bool wasVisible_ = true;
    int held_ = 0;           // the id carried by the camera
    float distance_ = 6.f;

    bool ground_ = true;     // put it on what is aimed at, not in the air
    bool frozen_ = true, solid_ = true;
    int wheel_ = 0;
    bool wheelKnown_ = false;
    Aim aim_;
    bool down_[256] = {};
    std::string newGroup_ = "Group 1";

    const char* title() const override { return "Object Spooner"; }
    const char* help() const override { return "Spawn, move, rotate, attach and group objects"; }

    void setMode(App& app, bool on) {
        if (on == on_) return;
        on_ = on, held_ = 0, wheelKnown_ = false;
        app.fly.set(kFlyBit, on);
        const Entity e = mover();
        if (on) wasVisible_ = ENTITY::IS_ENTITY_VISIBLE(e) != FALSE;
        ENTITY::SET_ENTITY_VISIBLE(e, on ? FALSE : wasVisible_);
        app.notify(on ? "Build mode on. The keys are at the bottom of the screen" : "Build mode off");
    }

    void hold(App& app, int id) {
        Thing* t = app.things.find(id);
        if (!t) return;
        if (!on_) setMode(app, true);
        app.things.detach(*t);
        app.things.read(*t);
        app.things.selected = held_ = id;
        distance_ = std::clamp((t->d.pos - camera().pos).length(), 2.f, 60.f);
        app.menu.setOpen(false);
    }

    void build(App& app, Page& page) override {
        app.grab = [this, &app](int id) { hold(app, id); };
        page.toggle("spooner.mode", "Build mode", [this] { return on_; }, [this, &app](bool on) { setMode(app, on); })
            .tip("Fly around, point at things and carry them with the camera. Good on a hotkey");

        auto pick = [this, &app](const Entry& e) {
            Placed d = newThing(app, Kind::Object, std::string(e.name), App::keyOf(e), 5.f);
            if (on_) d.pos = aim(40.f, mover()).at;
            d.frozen = frozen_, d.collision = solid_;
            spawnThings(app, {d}, prettyName(e.name), [this, &app](const std::vector<int>& made) {
                app.things.selected = made[0];
                Thing* t = app.things.find(made[0]);
                if (t && ground_) OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY(t->e, TRUE, FALSE), app.things.read(*t);
                if (on_ && !app.menu.isOpen()) held_ = made[0];
            });
        };
        page.link("Spawn an object", app.list("Spawn an object", app.props, "object.spawn", pick, "", Cap::SpawnObjects)).tip("26,000 objects on 36 shelves. Search finds them by name");
        app.offer(app.props, "object.spawn", "Spawn object", pick, Cap::SpawnObjects);
        page.input("spooner.byname", "Spawn an object by name or key", nullptr, [this, &app](const std::string& s) {
            const std::string n = lower(trim(s));
            if (n.empty()) return;
            const auto key = n.rfind("0x", 0) == 0 ? parseHex(n) : std::optional(modelKey(n));
            if (!key || !*key) return app.notify("That is not a name or a key");
            Placed d = newThing(app, Kind::Object, n.rfind("0x", 0) == 0 ? app.modelName(Kind::Object, *key) : n, *key, 5.f);
            d.frozen = frozen_, d.collision = solid_;
            spawnThings(app, {d}, n, [&app](const std::vector<int>& made) { app.things.selected = made[0]; });
        }).tip("For models that aren't in the lists. 64-bit keys in hex, like 0x4892BE1F9E76DE37").unless(needs(Cap::SpawnObjects));

        auto how = Page::make("Spawn settings");
        how->toggle("spooner.frozen", "Frozen in place", &frozen_);
        how->toggle("spooner.solid", "Solid", &solid_);
        how->toggle("spooner.ground", "Put on the ground", &ground_);
        page.link("Spawn settings", how);

        page.link("Selected", [&app] { return app.thingPage(app.things.selected); }).unless(needThing(app))
            .tip("Move, rotate, duplicate, attach and delete it").note([&app] { const Thing* t = app.things.current(); return t ? prettyName(t->d.title()) : "none"; });
        page.link("Everything placed", app.thingsPage("Everything placed", nullptr)).note([&app] { return format("%zu", app.things.all().size()); });
        page.action("spooner.aimed", "Select what I look at", [this, &app] { select(app, aim(100.f, mover()).entity); })
            .tip("Things you placed, and what the game lets mods touch: cars, peds and some objects").unless(needs(Cap::Aiming));
        page.action("spooner.duplicate", "Duplicate the selected", [&app] { duplicate(app, {app.things.selected}, {1.f, 0, 0}); }).unless(needThing(app));
        page.action("spooner.delete", "Delete the selected", [&app] { app.things.remove(app.things.selected); }).unless(needThing(app));

        page.link("Groups", groupsPage(app));

        auto all = Page::make("Everything at once");
        all->action("spooner.all.freeze", "Freeze", [&app] { for (Thing& t : app.things.all()) t.d.frozen = true, app.things.applyFlags(t); });
        all->action("spooner.all.unfreeze", "Let move", [&app] { for (Thing& t : app.things.all()) t.d.frozen = false, app.things.applyFlags(t); });
        all->action("spooner.all.delete", "Delete every object", [&app] {
            app.sure(format("Delete %d objects?", app.things.count(Kind::Object)), "Yes, delete them",
                     [&app] { app.things.removeAll([](const Thing& t) { return t.d.kind == Kind::Object; }); });
        });
        page.link("Everything at once", all);
    }

    void select(App& app, Entity e) {
        const int id = app.things.adopt(e);
        if (!id) return app.notify(e.valid() ? "The game does not let mods touch that" : "Nothing there that can be selected");
        app.things.selected = id;
        app.notify("Selected " + prettyName(app.things.find(id)->d.title()));
    }

    // ---- Groups ----------------------------------------------------------------------------------------------------

    PageRef groupsPage(App& app) {
        auto p = Page::live("Groups", [this, &app](Page& page) {
            page.items.clear();
            page.input("", "Name for a new group", [this] { return newGroup_; }, [this](const std::string& s) { if (!trim(s).empty()) newGroup_ = cutUtf8(trim(s), 64); });
            page.action("", "Put the selected in it", [this, &app] {
                app.things.current()->d.group = newGroup_;
                app.menu.refresh();
            }).unless(needThing(app));
            page.action("", "Put everything within 10 m in it", [this, &app] {
                const Vec3 at = position(me());
                int n = 0;
                for (Thing& t : app.things.all())
                    if ((position(t.e) - at).length() < 10.f) t.d.group = newGroup_, n++;
                app.notify(format("%d in %s", n, newGroup_.c_str()));
                app.menu.refresh();
            });
            for (const std::string& g : app.things.groups())
                page.link(g, [this, &app, g] { return groupPage(app, g); }).note([&app, g] {
                    return format("%zu", app.things.ids([&](const Thing& t) { return t.d.group == g; }).size());
                });
        });
        return p;
    }

    // Moves a whole group round its middle, keeping it together.
    static void moveGroup(App& app, const std::string& g, const Vec3& by, float turn) {
        std::vector<Placed> now;
        for (Thing& t : app.things.all())
            if (t.d.group == g) app.things.read(t), now.push_back(t.d);
        if (now.empty()) return;
        const Vec3 middle = middleOf(now);
        const Transform from{middle, {}}, to{middle + by, {0, 0, toRad(turn)}};
        for (Thing& t : app.things.all()) {
            if (t.d.group != g || t.d.attachedTo) continue;  // attached ones follow
            const Transform w = toWorld(to, toLocal(from, {t.d.pos, toRad(t.d.rot)}));
            app.things.move(t, w.pos, toDeg(w.rot));
        }
    }

    PageRef groupPage(App& app, const std::string& g) {
        auto in = [g](const Thing& t) { return t.d.group == g; };
        auto p = Page::live(g, [this, &app, g, in](Page& page) {
            page.items.clear();
            page.link("What is in it", app.thingsPage(g, in));
            page.choice("", "Move step", [] { std::vector<std::string> s; for (float f : kMoveSteps) s.push_back(format("%g m", f)); return s; }(), &app.moveStep);
            page.choice("", "Turn step", [] { std::vector<std::string> s; for (float f : kTurnSteps) s.push_back(format("%g\xC2\xB0", f)); return s; }(), &app.turnStep);
            const char* const names[] = {"X (east)", "Y (north)", "Z (up)"};
            for (int a = 0; a < 3; a++)
                page.number("", names[a], [&app] { return kMoveSteps[app.moveStep]; }, [] { return 0.f; }, [&app, g, a](float x) {
                    if (std::fabs(x) < 10000.f) moveGroup(app, g, {a == 0 ? x : 0, a == 1 ? x : 0, a == 2 ? x : 0}, 0);
                }, [](float) { return std::string("move"); }).tip("Left and Right move the group one step. Select types how far");
            page.number("", "Turn", [&app] { return kTurnSteps[app.turnStep]; }, [] { return 0.f; }, [&app, g](float x) { moveGroup(app, g, {}, x); },
                        [](float) { return std::string("turn"); }).tip("Round the group's middle");
            page.action("", "Bring it here", [&app, g] {
                std::vector<Placed> now;
                for (Thing& t : app.things.all()) if (t.d.group == g) app.things.read(t), now.push_back(t.d);
                moveGroup(app, g, app.spawnPoint(6.f) - middleOf(now), 0);
            });
            page.action("", "Duplicate", [&app, in] { duplicate(app, app.things.ids(in), {2.f, 0, 0}); });
            auto flag = [&](const char* label, bool Placed::*f) {
                page.toggle("", label, [&app, in, f] { for (const Thing& t : app.things.all()) if (in(t) && !(t.d.*f)) return false; return true; },
                            [&app, in, f](bool on) { for (Thing& t : app.things.all()) if (in(t)) t.d.*f = on, app.things.applyFlags(t); });
            };
            flag("Frozen in place", &Placed::frozen), flag("Solid", &Placed::collision), flag("Visible", &Placed::visible);
            page.input("", "Rename", [g] { return g; }, [&app, g](const std::string& s) {
                const std::string to = cutUtf8(trim(s), 64);
                if (to.empty()) return;
                for (Thing& t : app.things.all()) if (t.d.group == g) t.d.group = to;
                app.menu.back();
            });
            page.input("", "Save the group as", [g] { return g; }, [&app, g](const std::string& s) {
                Scene sc;
                for (Thing& t : app.things.all()) if (t.d.group == g) sc.things.push_back(app.things.snapshot(t));
                for (Placed& d : sc.things)
                    if (d.attachedTo && std::none_of(sc.things.begin(), sc.things.end(), [&](const Placed& o) { return o.id == d.attachedTo; })) d.attachedTo = 0;
                const std::string name = app.savedObjects.freeName(s);
                sc.name = name, sc.origin = middleOf(sc.things), sc.heading = 0;
                std::string error;
                app.notify(app.savedObjects.save(name, toJson(sc), error) ? "Saved as " + name : "Not saved: " + error);
            }).tip("Into SAVED OBJECTS");
            page.action("", "Ungroup", [&app, g] { for (Thing& t : app.things.all()) if (t.d.group == g) t.d.group.clear(); app.menu.back(); }).tip("Its things stay where they are");
            page.action("", "Delete the group", [&app, g, in] {
                app.sure("Delete everything in " + g + "?", "Yes, delete it", [&app, in] { app.things.removeAll(in); app.menu.back(); });
            });
        });
        return p;
    }

    // ---- Build mode ------------------------------------------------------------------------------------------------

    bool pressed(int vk) {
        const bool now = host().keyIsDown(vk) != FALSE, was = down_[vk];
        down_[vk] = now;
        return now && !was;
    }

    void tick(App& app, float dt) override {
        if (!on_) return;
        const Entity self = mover();
        ENTITY::SET_ENTITY_VISIBLE(self, FALSE);
        if (app.menu.isOpen()) { aim_ = {}; return; }
        Thing* t = app.things.find(held_);
        if (!t) held_ = 0;
        aim_ = aim(held_ ? distance_ : 100.f, held_ ? t->e : self);

        host().blockGameInput(BlockMouse);
        for (int vk : {'E', 'Q', 'R', 'X', 'C', 'G', 'F', 'T', 'Z'}) host().blockGameKey(vk);
        Mouse m;
        int turns = 0;
        if (host().getMouseState(&m)) {
            if (wheelKnown_) turns = (m.wheel - wheel_) / WHEEL_DELTA;
            if (!wheelKnown_ || turns) wheel_ = m.wheel;
            wheelKnown_ = true;
        }
        if (held_) {
            distance_ = std::clamp(distance_ + static_cast<float>(turns) * std::max(0.25f, distance_ * 0.08f), 1.5f, 100.f);
            Vec3 rot = t->d.rot;
            const float turn = (host().keyIsDown(VK_SHIFT) ? 15.f : 90.f) * dt;
            if (host().keyIsDown('Q')) rot.z += turn;
            if (host().keyIsDown('R')) rot.z -= turn;
            const game::Camera c = camera();
            app.things.move(*t, ground_ && aim_.hit ? aim_.at : c.pos + lookDirection(c.rot) * distance_, rot);
            if (ground_ && aim_.hit && t->d.kind == Kind::Object) OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY(t->e, TRUE, FALSE);
            else if (ground_ && aim_.hit && t->d.kind == Kind::Ped) setPosition(t->e, aim_.at + Vec3{0, 0, 1.f});
        }
        if (pressed('T')) ground_ = !ground_, app.notify(ground_ ? "Things snap to what you aim at" : "Things hang where you hold them");
        if (pressed('E')) {
            if (held_) app.things.read(*t), app.things.applyFlags(*t), held_ = 0;
            else if (aim_.entity.valid()) {
                select(app, aim_.entity);
                if (app.things.current() && app.things.current()->e == aim_.entity) {
                    held_ = app.things.selected;
                    app.things.detach(*app.things.current());
                    distance_ = std::max(1.5f, (aim_.at - camera().pos).length());
                }
            }
            return;
        }
        const int target = held_ ? held_ : [&] { const Thing* a = app.things.find(aim_.entity); return a ? a->d.id : 0; }();
        if (pressed('X') && target) return app.things.remove(target), void(held_ = 0);
        if (pressed('C') && target) duplicate(app, {target}, {0.5f, 0.5f, 0});
        if (pressed('G') && target) {
            Thing& g = *app.things.find(target);
            g.d.frozen = !g.d.frozen, app.things.applyFlags(g);
            app.notify(g.d.frozen ? "Frozen in place" : "Free to move");
        }
        if (pressed('Z') && target) app.things.move(*app.things.find(target), position(app.things.find(target)->e), {0, 0, app.things.find(target)->d.rot.z});
        if (pressed('F') && target) {
            held_ = 0;
            app.menu.setOpen(true);
            app.menu.push(app.thingPage(target));
        }
    }

    void draw(App& app, Canvas& c) override {
        const uint32_t accent = kAccents[static_cast<size_t>(app.settings.accent)].rgb << 8 | 0xFF;
        // A mark on the selected thing while the menu or build mode is up.
        if (on_ || app.menu.isOpen())
            if (const Thing* t = app.things.current()) {
                const Vector3 at = out(position(t->e));
                float x = 0, y = 0;
                if (host().worldToScreen(&at, &x, &y)) {
                    x *= c.aspect();
                    c.outline(x - 0.008f, y - 0.008f, 0.016f, 0.016f, accent, 0.008f, 0.002f);
                    c.text(prettyName(t->d.title()), x, y + 0.012f, 0.016f, 0xFFFFFFD0, 1);
                }
            }
        if (!on_ || app.menu.isOpen()) return;
        const float x = c.aspect() / 2;
        const bool good = held_ || app.things.find(aim_.entity);
        const uint32_t cross = good ? accent : aim_.entity.valid() ? 0xFFFFFFFF : 0xFFFFFF80;
        c.rect(x - 0.008f, 0.4994f, 0.016f, 0.0012f, cross);
        c.rect(x - 0.0006f, 0.492f, 0.0012f, 0.016f, cross);
        const std::string keys = held_ ? "E put down    Q R turn    Wheel nearer, farther    T snap    X delete    C copy    G freeze    Z level    F edit"
                                       : "E pick up    X delete    C copy    G freeze    F edit    W A S D fly    Space Ctrl up, down    Shift fast";
        const float size = 0.017f, w = c.textWidth(keys, size) + 0.03f;
        c.rect(x - w / 2, 0.945f, w, 0.034f, 0x0E1116E0, 0.008f);
        c.text(keys, x, 0.9515f, size, 0xE9EDF2FF, 1);
    }

    void unload(App& app) override {
        if (on_) app.fly.set(kFlyBit, false), ENTITY::SET_ENTITY_VISIBLE(mover(), wasVisible_);
        on_ = false;
    }
};

std::unique_ptr<Module> makeSpooner() { return std::make_unique<Spooner>(); }
}  // namespace sv
