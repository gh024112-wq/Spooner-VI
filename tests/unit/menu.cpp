#include <windows.h>

#include "check.h"
#include "ui/menu.h"
#include "ui/view.h"

using namespace sv;

namespace {
struct Fixture {
    Settings settings;
    Menu menu{settings};
    bool god = false;
    float speed = 1;
    int colour = 0, healed = 0, fills = 0;
    std::string said, plate;
    PageRef root = Page::make("Root"), player = Page::make("Player");
    Fixture() {
        player->action("player.heal", "Heal", [this] { healed++; });
        player->toggle("player.god", "Invincible", &god);
        player->slider("player.speed", "Speed", 0.5f, 3.f, 0.1f, [this] { return speed; }, [this](float v) { speed = v; });
        player->choice("player.colour", "Colour", {"Red", "Green", "Blue"}, &colour);
        player->input("player.plate", "Plate", [this] { return plate; }, [this](const std::string& s) { plate = s; });
        player->action("player.never", "Never", [this] { healed = 99; }).unless([] { return std::string("Not now"); });
        root->link("Player", player);
        root->link("Live", Page::live("Live", [this](Page& p) {
            p.items.clear();
            fills++;
            for (int i = 0; i < 30; i++) p.action("", "Row " + std::to_string(i), [this] { menu.refresh(); });
        }));
        menu.notify = [this](const std::string& s) { said = s; };
        menu.setRoot(root);
        menu.setOpen(true);
    }
    void go(int down) { for (int i = 0; i < down; i++) menu.nav(Nav::Down); }
};
}  // namespace

TEST("menu: moving, opening pages, going back") {
    Fixture f;
    f.menu.nav(Nav::Up);
    CHECK(f.menu.cursor() == 1);  // wraps
    f.menu.nav(Nav::Down);
    f.menu.nav(Nav::Select);
    CHECK(f.menu.depth() == 2 && f.menu.page().title == "Player" && f.menu.trail() == "Player");
    f.menu.nav(Nav::Select);
    CHECK(f.healed == 1);
    f.menu.nav(Nav::Back);
    CHECK(f.menu.depth() == 1 && f.menu.isOpen());
    f.menu.nav(Nav::Back);
    CHECK(!f.menu.isOpen());
}

TEST("menu: each kind of option") {
    Fixture f;
    f.menu.nav(Nav::Select);
    f.go(1);
    f.menu.nav(Nav::Select), CHECK(f.god);
    f.menu.nav(Nav::Left), CHECK(!f.god);
    f.go(1);
    for (int i = 0; i < 100; i++) f.menu.nav(Nav::Right);
    CHECK_NEAR(f.speed, 3, 1e-4);
    for (int i = 0; i < 20; i++) f.menu.nav(Nav::Left);
    CHECK_NEAR(f.speed, 1, 1e-4);  // whole steps, no drift
    f.menu.nav(Nav::Select);
    CHECK(f.menu.typing() && f.menu.typed() == "1" && f.menu.typedSelected());
    f.menu.type("99"), f.menu.typeEnter();
    CHECK_NEAR(f.speed, 3, 1e-4);  // kept in its range
    f.menu.nav(Nav::Select), f.menu.type("x"), f.menu.typeEnter();
    CHECK(f.said == "That is not a number");
    f.go(1);
    f.menu.nav(Nav::Left), CHECK(f.colour == 2);
    f.menu.nav(Nav::Right), CHECK(f.colour == 0);
    f.go(1);
    f.menu.nav(Nav::Select), f.menu.type("AB\n"), f.menu.type("AB"), f.menu.typeEnter();
    CHECK(f.plate == "AB");
    f.menu.nav(Nav::Select), f.menu.type("CD"), f.menu.typeCancel();
    CHECK(f.plate == "AB");
    f.menu.nav(Nav::Select), f.menu.typeKeep(), f.menu.type("C"), f.menu.typeEnter();
    CHECK(f.plate == "ABC");
    f.menu.nav(Nav::Select), f.menu.typeBackspace(), CHECK(f.menu.typed().empty());
    f.menu.type("AB"), f.menu.typeEnter();
    f.go(1);
    f.menu.nav(Nav::Select);
    CHECK(f.healed == 0 && f.said == "Not now");
}

TEST("menu: a live page can fill itself again from its own option") {
    Fixture f;
    f.go(1);
    f.menu.nav(Nav::Select);
    CHECK(f.menu.items().size() == 30);
    f.menu.nav(Nav::Last);
    const int fills = f.fills;
    f.menu.nav(Nav::Select);
    CHECK(f.fills == fills + 1 && f.menu.cursor() == 29);
}

TEST("menu: search finds options on any page and runs them") {
    Fixture f;
    f.menu.addProvider([](const std::string& q, std::vector<Item>& out) {
        if (q == "ban") { Item i; i.label = "Banshee"; out.push_back(i); }
    });
    f.menu.startSearch();
    CHECK(f.menu.items().empty());
    f.menu.type("inv");
    CHECK(f.menu.items().size() == 1 && f.menu.items()[0].label == "Invincible");
    f.menu.typeEnter();
    CHECK(f.god && f.menu.searching());  // stays, so it can be switched back
    f.menu.typeBackspace(), f.menu.typeBackspace(), f.menu.typeBackspace();
    f.menu.type("player");
    CHECK(f.menu.items().size() == 7 && f.menu.items()[0].label == "Player");  // the page, and what is on it
    for (int i = 0; i < 6; i++) f.menu.typeBackspace();
    f.menu.type("ban");
    CHECK(f.menu.items().size() == 1);
    f.menu.nav(Nav::Back);
    CHECK(!f.menu.typing() && f.menu.isOpen());
}

TEST("menu: hotkeys are given, moved, run and removed") {
    Fixture f;
    const Chord k = *Chord::parse("Ctrl+H"), g = *Chord::parse("F11");
    f.menu.startBind();
    CHECK(!f.menu.binding() && !f.said.empty());  // a link has no hotkey
    f.menu.nav(Nav::Select);
    f.menu.startBind();
    CHECK(f.menu.binding());
    f.menu.giveChord(k);
    f.menu.setOpen(false);
    CHECK(f.menu.runChord(k) && f.healed == 1 && !f.menu.runChord(g));
    f.menu.setOpen(true);
    f.go(1);
    f.menu.startBind(), f.menu.giveChord(k);  // the same keys: they move to this option
    CHECK(f.settings.hotkeys.size() == 1 && f.settings.hotkeys.count("player.god"));
    CHECK(f.menu.runChord(k) && f.god && f.said == "Invincible: on");
    f.menu.startBind(), f.menu.giveChord(f.settings.keys[KeyOpen]);
    CHECK(f.settings.hotkeys["player.god"] == k);  // the menu's own key is refused
    f.menu.startBind(), f.menu.giveChord({});
    CHECK(f.settings.hotkeys.empty());
    std::string got;
    f.menu.addResolver("vehicle.spawn", [&](const std::string& r) { got = r; return true; });
    CHECK(f.menu.runById("vehicle.spawn:banshee") && got == "banshee" && !f.menu.runById("nothing") && !f.menu.runById("no:thing"));
}

TEST("menu: confirm runs only on yes, and doubles are found") {
    Fixture f;
    int done = 0;
    f.menu.confirm("Delete?", "Yes", [&] { done++; });
    CHECK(f.menu.cursor() == 0);  // starts on No
    f.menu.nav(Nav::Select);
    CHECK(done == 0 && f.menu.depth() == 1);
    f.menu.confirm("Delete?", "Yes", [&] { done++; });
    f.go(1), f.menu.nav(Nav::Select);
    CHECK(done == 1 && f.menu.depth() == 1);
    CHECK(f.menu.duplicateIds().empty());
    f.player->action("player.heal", "Again", [] {});
    f.menu.setRoot(f.root);
    CHECK(f.menu.duplicateIds().size() == 1);
}

TEST("menu: a question asked by a hotkey is seen") {
    Fixture f;
    int done = 0;
    f.player->action("player.clear", "Clear", [&] { f.menu.confirm("Delete?", "Yes", [&] { done++; }); });
    f.menu.setRoot(f.root);
    f.menu.setOpen(false);
    CHECK(f.menu.runById("player.clear") && f.menu.isOpen() && f.menu.page().title == "Delete?");
    f.go(1), f.menu.nav(Nav::Select);
    CHECK(done == 1 && f.menu.depth() == 1);
}

namespace {
// Counts what is drawn, and checks that every number is one.
struct Counting : Canvas {
    int texts = 0, clips = 0;
    bool sane = true;
    std::vector<std::string> said;
    void num(std::initializer_list<float> l) { for (float f : l) sane &= std::isfinite(f) && std::fabs(f) < 100; }
    float aspect() const override { return 16.f / 9; }
    void rect(float x, float y, float w, float h, uint32_t, float r) override { num({x, y, w, h, r}); sane &= w >= 0 && h >= 0; }
    void fade(float x, float y, float w, float h, uint32_t, uint32_t, bool, float r) override { num({x, y, w, h, r}); }
    void outline(float x, float y, float w, float h, uint32_t, float r, float l) override { num({x, y, w, h, r, l}); }
    void blur(float x, float y, float w, float h, float s) override { num({x, y, w, h, s}); }
    void text(const std::string& s, float x, float y, float z, uint32_t, int, Font) override { num({x, y, z}); texts++; said.push_back(s); }
    float textWidth(const std::string& s, float size, Font) override { return static_cast<float>(s.size()) * size * 0.5f; }
    void clip(float x, float y, float w, float h) override { num({x, y, w, h}); clips++; }
    void unclip() override { clips--; }
};
}  // namespace

TEST("view: draws every state, long and empty lists, and goes away") {
    Fixture f;
    View v;
    double t = 0;
    auto frames = [&](int n) {
        Counting c;
        for (int i = 0; i < n; i++) c.said.clear(), v.draw(c, f.menu, f.settings, t += 1 / 60.0, "");
        CHECK(c.sane && c.clips == 0);
        return c;
    };
    CHECK(frames(30).texts > 0);
    f.go(1), f.menu.nav(Nav::Select);
    for (Nav n : {Nav::Down, Nav::PageDown, Nav::Last, Nav::Down, Nav::Up, Nav::First, Nav::PageDown}) {
        f.menu.nav(n);
        frames(3);
        // The option under the cursor is on screen once it has settled.
        const Counting c = frames(60);
        const std::string& want = f.menu.items()[static_cast<size_t>(f.menu.cursor())].label;
        CHECK_MSG(std::find(c.said.begin(), c.said.end(), want) != c.said.end(), want);
    }
    f.menu.startSearch(), frames(2), f.menu.type("nothing like it"), frames(2), f.menu.type(std::string(150, 'w')), frames(2);
    f.menu.typeCancel(), f.menu.back();
    for (bool anim : {false, true}) f.settings.animations = anim, f.menu.push(Page::make("Empty")), frames(2), f.menu.back(), frames(2);
    f.menu.setOpen(false);
    Counting c;
    bool drawn = true;
    for (int i = 0; i < 120; i++) drawn = v.draw(c, f.menu, f.settings, t += 1 / 60.0, "");
    CHECK(!drawn);
}
