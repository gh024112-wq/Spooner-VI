// SCENARIOS and ANIMATIONS: what a ped does.
#include "core/hash.h"
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;
namespace {

// Remembers what a placed ped does, so a saved scene has it.
void note(App& app, Entity e, const std::function<void(PedLook&)>& set) {
    if (Thing* t = app.things.find(e)) {
        PedLook& l = t->d.ped;
        l.scenario = 0, l.scenarioName.clear(), l.animDict.clear(), l.animClip.clear();
        set(l);
    }
}

void stopAll(App& app) {
    for (const Entity e : app.targets()) {
        TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
        note(app, e, [](PedLook&) {});
        if (const Thing* t = app.things.find(e)) applyBehaviour(e, t->d.ped.behaviour);
    }
}

}  // namespace

class Scenarios : public Module {
    const char* title() const override { return "Scenarios"; }
    const char* help() const override { return "Sit, lean, smoke, fish: 1,200 things the game's people do"; }

    void build(App& app, Page& page) override {
        app.addWho(page, "scenario.who");
        auto pick = [&app](const Entry& e) {
            const auto key = static_cast<uint32_t>(App::keyOf(e));
            for (const Entity p : app.targets()) {
                if (PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) { app.notify("Not in a vehicle"); continue; }
                playScenario(p, key);
                note(app, p, [&](PedLook& l) { l.scenario = key, l.scenarioName = e.name; });
            }
        };
        page.link("Every scenario", app.list("Every scenario", app.scenarios, "scenario.play", pick, "Animals' scenarios only work on that animal"));
        app.offer(app.scenarios, "scenario.play", "Scenario", pick);
        page.action("scenario.stop", "Stop", [&app] { stopAll(app); });
    }
};

class Animations : public Module {
    bool loop_ = true;
    std::string dict_, clip_;

    const char* title() const override { return "Animations"; }
    const char* help() const override { return "7,000 sets of the game's animation clips"; }

    void play(App& app, const std::string& dict, const std::string& clip) {
        dict_ = dict, clip_ = clip;
        for (const Entity p : app.targets()) {
            if (PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE)) { app.notify("Not in a vehicle"); continue; }
            app.jobs.add("Loading an animation", [&app, p, dict, clip, loop = loop_] {
                std::string error;
                if (!playClip(p, dict, clip, loop, error)) return app.notify("Not played: " + error);
                note(app, p, [&](PedLook& l) { l.animDict = dict, l.animClip = clip, l.animLoop = loop; });
            });
        }
    }

    void build(App& app, Page& page) override {
        app.addWho(page, "anim.who");
        page.toggle("anim.loop", "Play again and again", &loop_);
        auto open = [this, &app](const Entry& e) {
            auto p = Page::make(std::string(e.name));
            for (const std::string& clip : split(e.extra, '|'))
                p->action("", clip, [this, &app, dict = std::string(e.name), clip] { play(app, dict, clip); });
            app.menu.push(p);
        };
        page.link("Every animation", app.list("Every animation", app.animations, "anim.open", open, "Opens its clips"));
        app.offer(app.animations, "anim.open", "Animation set", open);
        page.action("anim.again", "Play the last one again", [this, &app] { play(app, dict_, clip_); })
            .unless([this] { return dict_.empty() ? std::string("Nothing played yet") : std::string(); }).note([this] { return clip_; });
        page.input("anim.byname", "Play by name (set, clip)", nullptr, [this, &app](const std::string& s) {
            const auto parts = split(s, ',');
            if (parts.size() != 2 || trim(parts[0]).empty() || trim(parts[1]).empty()) return app.notify("Type the set, a comma and the clip");
            play(app, trim(parts[0]), trim(parts[1]));
        });
        page.action("anim.stop", "Stop", [this, &app] {
            if (!dict_.empty())
                for (const Entity e : app.targets(false)) TASK::STOP_ANIM_TASK(e, static_cast<int>(joaat(dict_)), static_cast<int>(joaat(clip_)), 1.f);
            stopAll(app);
        });
    }
};

std::unique_ptr<Module> makeScenarios() { return std::make_unique<Scenarios>(); }
std::unique_ptr<Module> makeAnimations() { return std::make_unique<Animations>(); }
}  // namespace sv
