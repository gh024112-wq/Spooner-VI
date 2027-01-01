// Loads the real SpoonerVI.asi into the stand-in ViceHook.dll and uses it as a player does: by pressing keys.
//   host.exe <mods folder> <src folder> <pictures folder> [filter]
#include "sim.h"

#include <objidl.h>
#pragma warning(push, 0)
#include <gdiplus.h>
#pragma warning(pop)

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <tuple>

#include "../check.h"
#include "core/hash.h"
#include "core/json.h"
#include "core/keys.h"
#include "core/math.h"
#include "core/scene.h"
#include "core/text.h"
#include "main.h"

namespace fs = std::filesystem;
using sv::Json;
using sv::Vec3;

namespace {
fs::path g_mods, g_src, g_shots;
int g_open = VK_F3;  // the key that opens the menu here

sim::State& S() { return sim::state(); }
Vec3 v3(const Vector3& v) { return {v.x, v.y, v.z}; }

bool hostHas(const char* call) { return GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), call) != nullptr; }

struct Game {
    explicit Game(const std::string& settings = "", bool ready = true) {
        const fs::path data = g_mods / "SpoonerVI";
        for (const char* d : {"saves", "exports", "imports"}) fs::remove_all(data / d);
        fs::remove(data / "settings.json"), fs::remove(data / "settings.broken.json");
        if (!settings.empty()) std::ofstream(data / "settings.json", std::ios::binary) << settings;
        sim::reset();
        start(ready);
    }
    ~Game() { stop(); }
    void start(bool ready = true) {
        CHECK(sim::load((g_mods / "SpoonerVI.asi").c_str()));
        ticks(3);
        CHECK(logged("ready:") == ready);
        CHECK_MSG(!logged("problem:"), logged("problem:") ? "a problem was logged" : "");
        up = true;
    }
    void stop() {
        if (!up) return;
        up = false;
        const uint64_t player = S().player.a;
        sim::unload();
        // A plugin that goes leaves nothing of its own behind.
        for (const auto& [k, t] : S().things) CHECK_MSG(!t.ours || k == player, "left behind: a thing it spawned");
        CHECK(S().owners == 0 && !S().pauseSaveHeld && !S().savesHeld);
        CHECK(S().gravity == 9.8f && S().timecycle == 0 && S().weather == 0 && S().timeScale == 1.f && !S().clockStopped);
        const sim::Thing& me = S().things[player];
        CHECK(me.visible && !me.frozen && !me.invincible);
        for (const std::string& e : S().errors) CHECK_MSG(false, "wrong use of the game: " + e);
        S().errors.clear();
    }
    bool up = false;

    void ticks(int n) { for (int i = 0; i < n; i++) sim::tick(); }
    void key(int vk) { sim::key(vk, true); sim::tick(); sim::key(vk, false); sim::tick(); }
    void chord(const sv::Chord& c) {
        for (auto [on, vk] : {std::pair{c.ctrl, VK_CONTROL}, {c.shift, VK_SHIFT}, {c.alt, VK_MENU}}) if (on) sim::key(vk, true);
        key(c.vk);
        for (auto [on, vk] : {std::pair{c.ctrl, VK_CONTROL}, {c.shift, VK_SHIFT}, {c.alt, VK_MENU}}) if (on) sim::key(vk, false);
        sim::tick();
    }
    void type(const std::string& s) {
        for (char c : s) {
            const bool upper = c >= 'A' && c <= 'Z';
            if (upper || c == '_') sim::key(VK_SHIFT, true);
            key(c == ' ' ? VK_SPACE : c == ',' ? VK_OEM_COMMA : c == '.' ? VK_OEM_PERIOD : c == '-' || c == '_' ? VK_OEM_MINUS : std::toupper(c));
            if (upper || c == '_') sim::key(VK_SHIFT, false);
        }
    }
    bool open() const { return S().owners > 0; }

    void root() {
        for (int i = 0; i < 20 && open(); i++) key(VK_ESCAPE), key(VK_BACK);
        key(g_open);
        CHECK(open());
    }
    // Finds LABEL on the page that is open and selects it.
    void pick(const std::string& label) {
        key(VK_TAB), type(label), key(VK_RETURN), key(VK_ESCAPE), ticks(2);
    }
    // As pick(), for an option that asks for a text: typing replaces what is there.
    void ask(const std::string& label, const std::string& text) {
        key(VK_TAB), type(label), key(VK_RETURN), type(text), key(VK_RETURN);
        ticks(12);
    }
    // From the first page: opens pages by name, then selects the last one.
    void go(std::initializer_list<const char*> labels) { root(); for (const char* l : labels) pick(l); ticks(12); }

    bool shows(const std::string& s) const {
        for (const sim::Draw& d : S().frame) if (d.op == sim::Draw::Text && d.text.find(s) != std::string::npos) return true;
        return false;
    }
    bool toast(const std::string& s) const { return std::any_of(S().toasts.begin(), S().toasts.end(), [&](const auto& t) { return t.find(s) != std::string::npos; }); }
    bool logged(const std::string& s) const { return std::any_of(S().log.begin(), S().log.end(), [&](const auto& t) { return t.find(s) != std::string::npos; }); }
    std::string toasts() const { std::string s; for (const auto& t : S().toasts) s += t + " | "; return s; }

    std::vector<sim::Thing*> ours(int kind = -1) {
        std::vector<sim::Thing*> r;
        for (auto& [k, t] : S().things) if (t.ours && (kind < 0 || t.kind == kind)) r.push_back(&t);
        return r;
    }
    sim::Thing& me() { return S().things[S().player.a]; }
    Json file(const std::string& path) {
        std::ifstream in(g_mods / "SpoonerVI" / path, std::ios::binary);
        std::stringstream ss;
        ss << in.rdbuf();
        Json j;
        std::string e;
        CHECK_MSG(in.good() || in.eof(), path);
        CHECK_MSG(Json::parse(ss.str(), j, e), path + ": " + e);
        return j;
    }
    void settle() { for (int i = 0; i < 40; i++) sim::tick(), Sleep(10); }  // the menu's movement runs on real time
    void picture(const std::string& name);
};

Gdiplus::Color colour(uint32_t c) { return Gdiplus::Color(static_cast<BYTE>(c), static_cast<BYTE>(c >> 24), static_cast<BYTE>(c >> 16), static_cast<BYTE>(c >> 8)); }

// Paints what the last frame drew over a plain backdrop, at 1920 x 1080.
void Game::picture(const std::string& name) {
    using namespace Gdiplus;
    static ULONG_PTR token = [] { ULONG_PTR t; GdiplusStartupInput in; GdiplusStartup(&t, &in, nullptr); return t; }();
    (void)token;
    const float W = 1920, H = 1080;
    Bitmap bmp(1920, 1080, PixelFormat32bppARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    LinearGradientBrush sky(PointF(0, 0), PointF(0, H), Color(255, 74, 96, 128), Color(255, 214, 150, 120));
    g.FillRectangle(&sky, 0.f, 0.f, W, H);
    auto shape = [](GraphicsPath& p, RectF r, float rad) {
        rad = (std::min)({rad, r.Width / 2, r.Height / 2});
        if (rad < 0.5f) return void(p.AddRectangle(r));
        const float d = rad * 2;
        p.AddArc(r.X, r.Y, d, d, 180, 90), p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
        p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90), p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
        p.CloseFigure();
    };
    for (const sim::Draw& d : S().frame) {
        const RectF r(d.x * W, d.y * H, d.w * W, d.h * H);
        if (d.op == sim::Draw::Clip) g.SetClip(r, CombineModeIntersect);
        else if (d.op == sim::Draw::Unclip) g.ResetClip();
        else if (d.op == sim::Draw::Text) {
            const sim::Font f = d.font >= 64 && d.font < 64 + static_cast<int>(S().fonts.size()) ? S().fonts[static_cast<size_t>(d.font - 64)] : sim::Font{L"Segoe UI", 400};
            Gdiplus::Font font(f.family.c_str(), d.size * H, f.weight >= 700 ? FontStyleBold : FontStyleRegular, UnitPixel);
            StringFormat fmt(StringFormat::GenericTypographic());
            fmt.SetFormatFlags(fmt.GetFormatFlags() | StringFormatFlagsMeasureTrailingSpaces);
            fmt.SetAlignment(d.align == 1 ? StringAlignmentCenter : d.align == 2 ? StringAlignmentFar : StringAlignmentNear);
            SolidBrush b(colour(d.from));
            g.DrawString(sv::widen(d.text).c_str(), -1, &font, PointF(d.x * W, d.y * H), &fmt, &b);
        } else {
            GraphicsPath p;
            shape(p, r, d.radius * H);
            if (d.op == sim::Draw::Outline) { Pen pen(colour(d.from), (std::max)(1.f, d.line * H)); g.DrawPath(&pen, &p); continue; }
            RectF b = r;
            b.Inflate(1, 1);
            LinearGradientBrush brush(b, colour(d.from), colour(d.to), d.across ? LinearGradientModeHorizontal : LinearGradientModeVertical);
            g.FillPath(&brush, &p);
        }
    }
    const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    CHECK(bmp.Save((g_shots / (name + ".png")).c_str(), &png) == Ok);
}
}  // namespace

struct Configured {
    explicit Configured(sim::Config c) { sim::config() = std::move(c); }
    ~Configured() { sim::config() = {}; }
};

TEST("start: ready, opens with F3, has all fifteen menus") {
    Game g;
    CHECK(!g.open());
    g.key(VK_F3);
    CHECK(g.open());
    for (const char* title : {"Player", "Vehicle", "Weapon", "Teleport", "Ped", "Object Spooner", "World", "Time & Weather", "Scenarios",
                              "Animations", "Saved Vehicles", "Saved Outfits", "Saved Objects", "Scene Builder", "Settings"}) {
        g.settle();
        CHECK_MSG(g.shows(title), title);
        g.key(VK_DOWN);
    }
    g.key(VK_F3);
    CHECK(!g.open());
}

// Runs every option with an id, on foot, in a car, and once more. The plugin may refuse, not misuse the game.
void smoke(bool whole = true) {
    // The ids as the source has them; each gets a hotkey, as a player could give it.
    std::vector<std::string> ids;
    const std::regex re("(?:action|toggle|choice|slider|number|input)\\(\"([a-z]+\\.[a-z.]+)\"");
    for (const auto& f : fs::directory_iterator(g_src / "modules")) {
        std::ifstream in(f.path());
        std::stringstream ss;
        ss << in.rdbuf();
        const std::string t = ss.str();
        for (std::sregex_iterator i(t.begin(), t.end(), re), end; i != end; ++i) ids.push_back((*i)[1]);
    }
    std::erase(ids, "settings.folder");  // opens Explorer
    std::erase(ids, "settings.reset");
    for (const char* more : {"vehicle.spawn:banshee", "object.spawn:nothing_like_it", "time.night", "time.noon"}) ids.push_back(more);
    CHECK_MSG(ids.size() > 100, std::to_string(ids.size()));
    Json keys = Json::object();
    std::vector<sv::Chord> chords;
    for (size_t i = 0; i < ids.size(); i++) {
        sv::Chord c{static_cast<int>('A' + i % 26), true, (i / 26 & 1) != 0, (i / 26 & 2) != 0};
        if (i >= 104) c = {static_cast<int>(VK_F13 + i % 12), (i / 12 & 1) != 0, (i / 12 & 2) != 0, (i / 12 & 4) != 0};
        CHECK(std::find(chords.begin(), chords.end(), c) == chords.end());
        chords.push_back(c), keys.set(ids[i], c.text());
    }
    Game g(Json::object().set("hotkeys", keys).dump());
    for (int round = 0; round < (whole ? 3 : 2); round++) {  // on foot, in a car, and every toggle back
        if (round == 1) {
            const Entity car = sim::add(VH_WORLD_VEHICLES, sv::modelKey("banshee"), {103, 200, 0});
            g.me().car = car, g.me().seat = -1;
        }
        for (size_t i = 0; i < ids.size(); i++) {
            const size_t before = S().errors.size();
            S().toasts.clear();
            g.chord(chords[i]);
            if (g.open()) {  // it asks: a value, a text or a yes
                g.type("1"), g.key(VK_RETURN), g.key(VK_DOWN), g.key(VK_RETURN), g.key(VK_ESCAPE);
                for (int k = 0; k < 12 && g.open(); k++) g.key(VK_BACK);
            }
            g.ticks(8);
            CHECK_MSG(ids[i].find("nothing") != std::string::npos || !g.toast("isn't there any more"), ids[i]);
            CHECK_MSG(S().errors.size() == before, ids[i] + ": " + (S().errors.empty() ? "" : S().errors.back()));
            CHECK_MSG(!g.logged("error in a frame"), ids[i]);
            S().toasts.clear();
            if (S().log.size() > 50) S().log.resize(1);
        }
    }
    g.ticks(300);
    g.go({});
    g.stop();
}
TEST("smoke: every option with an id runs, on foot and in a car") { smoke(); }

TEST("player: heal, god mode, wanted level, invisible") {
    Game g;
    g.me().health = 40;
    g.root(), g.pick("heal and restore vitals");
    CHECK(g.me().health == 200);
    g.go({"Player", "Health", "invincible"});
    g.ticks(5);
    CHECK(g.me().invincible);
    S().wanted = 3;
    g.go({"clear the wanted level"});
    CHECK(S().wanted == 0);
    g.go({"never wanted"});
    CHECK(S().maxWanted == 0);
    g.go({"invisible"});
    g.ticks(3);
    CHECK(!g.me().visible);
}

TEST("vehicle: spawned by search, painted, saved, and back from its save") {
    Game g;
    g.root(), g.pick("banshee"), g.ticks(20);
    auto cars = g.ours(VH_WORLD_VEHICLES);
    if (!CHECK_MSG(cars.size() == 1, g.toasts())) return;
    CHECK(cars[0]->model == sv::modelKey("banshee") && g.me().car == cars[0]->handle);
    g.root(), g.ask("nearest to a colour", "FF4F9A");
    CHECK(std::count(cars[0]->parts.begin(), cars[0]->parts.end(), 0xBD7415B9u) == 1);
    g.root(), g.ask("tyre grip", "0.5");
    CHECK(cars[0]->handling.size() == 1 && cars[0]->handling.begin()->second == 0.5f);
    cars[0]->dirt = 4;
    const auto parts = cars[0]->parts;
    g.go({"Vehicle"}), g.ask("save the one", "Pink");
    Json saved = g.file("saves/vehicles/Pink.json");
    CHECK(saved["format"].string() == "spooner-vi-vehicle" && saved["model"].string() == sv::hex(sv::modelKey("banshee"), 16));
    g.go({"delete every spawned vehicle"}), g.key(VK_DOWN), g.key(VK_RETURN), g.ticks(10);
    CHECK_MSG(g.ours().empty(), std::to_string(g.ours().size()));
    g.go({"Saved Vehicles", "my vehicles", "pink", "spawn it and get in"}), g.ticks(30);
    cars = g.ours(VH_WORLD_VEHICLES);
    if (!CHECK_MSG(cars.size() == 1, g.toasts())) return;
    CHECK(g.me().car == cars[0]->handle && cars[0]->handling.size() == 1 && cars[0]->dirt == 4);
    CHECK(std::is_permutation(parts.begin(), parts.end(), cars[0]->parts.begin(), cars[0]->parts.end()));
}

TEST("spooner: spawn, move, turn, copy, delete") {
    Game g;
    g.root(), g.pick("prop_am_evac_chair_01a"), g.ticks(20);
    auto o = g.ours(VH_WORLD_OBJECTS);
    if (!CHECK_MSG(o.size() == 1, g.toasts())) return;
    CHECK(o[0]->frozen && std::fabs(o[0]->pos.z - S().ground) < 0.01f);
    const Vector3 was = o[0]->pos;
    g.go({"Object Spooner", "selected"});
    g.ask("z up", "12.5");
    CHECK_NEAR(o[0]->pos.z, 12.5, 1e-3);
    CHECK_NEAR(o[0]->pos.x, was.x, 1e-3);
    g.ask("yaw", "90");
    CHECK_NEAR(o[0]->rot.z, sv::kPi / 2, 1e-3);
    g.pick("solid"), CHECK(!o[0]->collision);
    g.pick("duplicate"), g.ticks(20);
    CHECK(g.ours(VH_WORLD_OBJECTS).size() == 2);
    g.go({"Object Spooner", "delete the selected"});
    CHECK(g.ours(VH_WORLD_OBJECTS).size() == 1);
}

TEST("spooner: attached things keep their place, whichever way the game takes angles") {
    for (bool degrees : {false, true}) {
        Game g;
        S().attachInDegrees = degrees;
        g.root(), g.pick("banshee"), g.ticks(20);
        g.root(), g.pick("prop_am_evac_chair_01a"), g.ticks(20);
        auto o = g.ours(VH_WORLD_OBJECTS);
        if (!CHECK_MSG(o.size() == 1, g.toasts())) return;
        g.go({"Object Spooner", "selected"});
        g.ask("yaw", "40"), g.ask("pitch", "20");
        const Vector3 was = o[0]->pos;
        g.pick("attach it to"), g.pick("my vehicle"), g.ticks(30);
        CHECK_MSG(o[0]->on == g.me().car, g.toasts());
        const sim::Thing& car = S().things[g.me().car.a];
        const sv::Transform now = sv::toWorld({v3(car.pos), v3(car.rot)}, {v3(o[0]->off), v3(o[0]->offRot)});
        CHECK_NEAR((now.pos - v3(was)).length(), 0, 0.01);
        CHECK_NEAR(sv::angleBetween(now.rot, sv::toRad(Vec3{20, 0, 40})), 0, 0.02);
    }
}

TEST("spooner: a copied group is attached as the first one is") {
    Game g;
    const char *child = "prop_am_evac_chair_01a", *middle = "prop_am_tool_bench_01a";
    for (const char* name : {child, middle, "banshee"}) g.root(), g.pick(name), g.ticks(20);
    auto named = [&](const char* name) {
        std::vector<sim::Thing*> r;
        for (sim::Thing* t : g.ours()) if (t->model == sv::modelKey(name)) r.push_back(t);
        return r;
    };
    if (!CHECK_MSG(named(child).size() == 1 && named(middle).size() == 1 && named("banshee").size() == 1, g.toasts())) return;
    // The one that sits on the other was placed first.
    const std::pair<const char*, const char*> pairs[] = {{child, middle}, {middle, "banshee"}};
    for (const auto& [what, on] : pairs) {
        g.go({"Object Spooner", "everything placed"}), g.pick(what), g.ask("group", "Set");
        g.pick("attach it to"), g.pick(on), g.ticks(30);
    }
    const Entity car = named("banshee")[0]->handle;
    if (!CHECK_MSG(named(child)[0]->on == named(middle)[0]->handle && named(middle)[0]->on == car, g.toasts())) return;
    g.go({"Object Spooner", "groups", "Set", "duplicate"}), g.ticks(60);
    if (!CHECK_MSG(named(child).size() == 2 && named(middle).size() == 2, g.toasts())) return;
    for (const sim::Thing* t : named(middle)) CHECK(t->on == car);
    CHECK(named(child)[0]->on != named(child)[1]->on);
    for (const sim::Thing* t : named(child)) CHECK(t->on == named(middle)[0]->handle || t->on == named(middle)[1]->handle);
}

TEST("spooner: a frozen thing the game won't attach stays frozen") {
    Game g;
    g.root(), g.pick("prop_am_evac_chair_01a"), g.ticks(20), g.root(), g.pick("banshee"), g.ticks(20);
    const auto placed = g.ours();
    const auto it = std::ranges::find(placed, sv::modelKey("prop_am_evac_chair_01a"), &sim::Thing::model);
    if (!CHECK(it != placed.end() && (*it)->frozen)) return;
    const Entity chair = (*it)->handle;
    S().refuseAttach = true;
    g.go({"Object Spooner", "everything placed"}), g.pick("prop_am_evac_chair_01a"), g.pick("attach it to"), g.pick("banshee"), g.ticks(30);
    const sim::Thing& t = S().things[chair.a];
    CHECK_MSG(g.toast("did not attach") && t.frozen && !t.on.a, g.toasts());
}

TEST("spooner: build mode carries a thing with the camera") {
    Game g;
    g.root(), g.pick("prop_am_evac_chair_01a"), g.ticks(20);
    auto o = g.ours(VH_WORLD_OBJECTS);
    if (!CHECK(o.size() == 1)) return;
    g.go({"Object Spooner", "build mode"});
    CHECK(!g.me().visible);
    g.go({"Object Spooner", "selected", "hold it in build mode"});
    CHECK(!g.open());
    S().camera = {-0.5f, 0, 1.f};
    g.ticks(5);
    const Vector3 a = o[0]->pos;
    S().camera = {-0.5f, 0, 2.f};
    g.ticks(5);
    CHECK((v3(a) - v3(o[0]->pos)).length() > 0.5f);
    CHECK_NEAR(o[0]->pos.z, S().ground, 0.05);
    g.settle(), g.picture("build-mode");
    g.key('E');
    const Vector3 put = o[0]->pos;
    S().camera = {-0.5f, 0, 0};
    g.ticks(5);
    CHECK((v3(put) - v3(o[0]->pos)).length() < 0.01f);
    S().camera = {-0.5f, 0, 2.f};
    g.ticks(5), g.key('X'), g.ticks(3);
    CHECK(g.ours(VH_WORLD_OBJECTS).empty());
}

TEST("ped: spawned, given a scenario and an animation") {
    Game g;
    g.root(), g.pick("Ped"), g.pick("spawn a ped"), g.pick("a"), g.ticks(30);
    auto p = g.ours(VH_WORLD_PEDS);
    if (!CHECK_MSG(p.size() == 1, g.toasts())) return;
    CHECK(!p[0]->task.empty());
    g.go({"Scenarios"}), g.key(VK_RIGHT), g.pick("every scenario"), g.pick("smok"), g.ticks(5);
    CHECK_MSG(p[0]->task.rfind("scenario ", 0) == 0, p[0]->task + " " + g.toasts());
    g.go({"Animations"}), g.ask("play by name", "some set, some clip");
    CHECK_MSG(p[0]->task == "clip " + std::to_string(sv::joaat("some set")) + " " + std::to_string(sv::joaat("some clip")) + " loop", p[0]->task);
    CHECK(g.me().task.empty());
}

TEST("outfit: saved, changed, worn again") {
    Game g;
    const auto mine = g.me().worn;
    g.go({"Saved Outfits"}), g.ask("save the outfit as", "Beach");
    CHECK_MSG(g.toast("Saved as Beach"), g.toasts());
    g.me().worn = {{9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 0xFF}};
    g.go({"Saved Outfits", "my outfits", "beach", "wear it"}), g.ticks(40);
    CHECK_MSG(std::is_permutation(mine.begin(), mine.end(), g.me().worn.begin(), g.me().worn.end()), g.toasts());
}

TEST("outfit: clothes that can't be read are not saved as an empty outfit") {
    Configured c({.feature = {{"pedWornKeys", 0}}});
    Game g;
    g.root(), g.pick("Ped"), g.pick("spawn a ped"), g.pick("a"), g.ticks(30);
    g.go({"Object Spooner", "selected"}), g.ask("save it as", "Mine");
    CHECK_MSG(g.toast("can't be read") && !fs::exists(g_mods / "SpoonerVI/saves/outfits/Mine.json"), g.toasts());
}

TEST("scene: built, saved, cleared, loaded: everything is where it was") {
    Game g;
    g.root(), g.pick("banshee"), g.ticks(20);
    g.root(), g.pick("prop_am_evac_chair_01a"), g.ticks(20);
    g.go({"Object Spooner", "selected"}), g.pick("attach it to"), g.pick("my vehicle"), g.ticks(30);
    g.root(), g.pick("Ped"), g.pick("spawn a ped"), g.pick("a"), g.ticks(30);
    g.go({"World"}), g.ask("gravity", "3");
    const float gravity = hostHas("gravitySet") ? 3.f : 9.8f;  // VISE's bridge has no gravity
    CHECK_NEAR(S().gravity, gravity, 0.01);
    S().hour = 22, S().minute = 30;
    const auto where = [&](int kind) { const sim::Thing& t = *g.ours(kind)[0]; return v3(t.pos); };
    if (!CHECK_MSG(g.ours().size() == 3, std::to_string(g.ours().size()) + g.toasts())) return;
    const Vec3 car = where(VH_WORLD_VEHICLES), ped = where(VH_WORLD_PEDS);
    const Vec3 off = v3(g.ours(VH_WORLD_OBJECTS)[0]->off);
    g.go({"Scene Builder", "save the scene"});
    CHECK_MSG(g.toast("Saved My scene: 3 things"), g.toasts());
    g.go({"Scene Builder", "export what is placed"});
    sv::Scene s;
    std::string e;
    CHECK_MSG(sv::fromJson(g.file("exports/My scene.json"), s, e) && s.things.size() == 3, e);
    g.go({"Scene Builder", "clear the scene"}), g.key(VK_DOWN), g.key(VK_RETURN), g.ticks(5);
    CHECK(g.ours().empty());
    S().hour = 9;
    g.me().pos = {500, 500, 1};
    g.go({"Scene Builder", "my scenes", "my scene", "load it where it was"}), g.ticks(120);
    if (!CHECK_MSG(g.ours().size() == 3, std::to_string(g.ours().size()) + " " + g.toasts())) return;
    CHECK_NEAR((where(VH_WORLD_VEHICLES) - car).length(), 0, 0.02);
    CHECK_NEAR((where(VH_WORLD_PEDS) - ped).length(), 0, 0.02);
    const sim::Thing& o = *g.ours(VH_WORLD_OBJECTS)[0];
    CHECK(o.on == g.ours(VH_WORLD_VEHICLES)[0]->handle);
    CHECK_NEAR((v3(o.off) - off).length(), 0, 0.02);
    CHECK(S().hour == 22 && std::fabs(S().gravity - gravity) < 0.01f);
    // Again, here: the old ones go, and it comes round the player.
    g.go({"Scene Builder", "my scenes", "my scene", "load it in front of me"}), g.ticks(120);
    CHECK_MSG(g.ours().size() == 3, std::to_string(g.ours().size()));
    CHECK((where(VH_WORLD_VEHICLES) - Vec3{500, 500, 0}).length() < 25);
}

TEST("scene: a bad import is refused, a good one is checked in") {
    Game g;
    const fs::path in = g_mods / "SpoonerVI" / "imports";
    fs::create_directories(in);
    std::ofstream(in / "bad.json") << R"({"format":"menyoo","things":[]})";
    std::ofstream(in / "cut.json") << R"({"format":"spooner-vi-scene","version":1,"things":[{)";
    sv::Scene s;
    sv::Placed p;
    p.id = 1, p.name = "x", p.model = 5;
    s.things = {p};
    std::ofstream(in / "good.json", std::ios::binary) << sv::toJson(s).dump();
    g.go({"Scene Builder", "import"});
    g.pick("bad"), g.pick("cut");
    CHECK_MSG(S().toasts.size() >= 3 && g.toast("Not imported"), g.toasts());
    CHECK(!fs::exists(g_mods / "SpoonerVI/saves/scenes/bad.json") && !fs::exists(g_mods / "SpoonerVI/saves/scenes/cut.json"));
    g.pick("good");
    CHECK_MSG(g.toast("Imported as good: 1 things") && fs::exists(g_mods / "SpoonerVI/saves/scenes/good.json"), g.toasts());
}

TEST("world: weather, time, presets, back to normal") {
    Game g;
    g.go({"Time & Weather"}); g.root();
    g.pick("night");
    CHECK(S().hour == 22);
    g.go({"stop the clock"});
    CHECK(S().clockStopped);
    g.root(), g.pick("Weather"), g.pick("fog"), g.ticks(5);
    CHECK_MSG(S().weather != 0, g.toasts());
    g.go({"World"}), g.ask("save the world", "Foggy");
    const uint32_t fog = S().weather;
    g.go({"everything back to normal"});
    CHECK(S().weather == 0 && !S().clockStopped);
    g.go({"World", "presets", "foggy", "use it"}), g.ticks(20);
    CHECK(S().weather == fog && S().clockStopped);
}

TEST("teleport: waypoint, coordinates, back") {
    Game g;
    g.go({"to the waypoint"});
    CHECK(g.toast("Set a waypoint"));
    S().waypoint = true, S().waypointAt = {900, -300, 0};
    g.go({"to the waypoint"}), g.ticks(40);
    CHECK_NEAR(g.me().pos.x, 900, 0.1);
    CHECK(std::fabs(g.me().pos.z - S().ground) < 2.5f && !g.me().frozen);
    g.root(), g.ask("to coordinates", "10, 20, 30"), g.ticks(20);
    CHECK_NEAR(g.me().pos.y, 20, 0.1);
    g.go({"back to where i was"}), g.ticks(20);
    CHECK_NEAR(g.me().pos.x, 900, 0.1);
}

TEST("trouble: refused spawns, things the game takes away, a new player ped") {
    Game g;
    S().refuseSpawns = true;
    g.root(), g.pick("banshee"), g.ticks(20);
    CHECK_MSG(g.toast("Not spawned"), g.toasts());
    S().refuseSpawns = false;
    g.go({"Vehicle", "spawn settings", "get in"});
    g.root(), g.pick("banshee"), g.ticks(20);
    if (!CHECK(g.ours().size() == 1)) return;
    g.go({"Vehicle", "spawned vehicles", "banshee"});
    S().things.erase(g.ours()[0]->handle.a);
    g.ticks(5), g.pick("yaw"), g.key(VK_ESCAPE);
    for (int i = 0; i < 12; i++) g.key(VK_DOWN), g.key(VK_RIGHT);
    Sleep(600), g.ticks(5);
    g.root();
    S().player = sim::add(VH_WORLD_PEDS, 77, {5, 5, 1});
    g.ticks(5);
    g.me().health = 10;
    g.pick("heal and restore vitals");
    CHECK(g.me().health == 200);
}

TEST("settings: a key is changed, kept, and a damaged file is set aside") {
    {
        Game g;
        g.go({"Settings", "menu keys"}), g.ask("open", "Home");
        for (int i = 0; i < 8 && g.open(); i++) g.key(VK_BACK);
        CHECK(!g.open());
        g.key(VK_F3), CHECK(!g.open());
        g.key(VK_HOME), CHECK(g.open());
        g.stop();
        S().log.clear();
        g.start();
        g.key(VK_HOME), CHECK(g.open());
    }
    std::ofstream(g_mods / "SpoonerVI/settings.json") << "{ broken";
    sim::reset();
    CHECK(sim::load((g_mods / "SpoonerVI.asi").c_str()));
    for (int i = 0; i < 5; i++) sim::tick();
    CHECK(fs::exists(g_mods / "SpoonerVI/settings.broken.json") && !S().log.empty());
    sim::unload();
    CHECK(S().errors.empty());
}

TEST("settings: putting them back gives keys this runtime leaves alone") {
    Configured c({.layer = "VIctory (or a fork)"});
    Game g(R"({"keys":{"open":"Home"}})");
    g_open = VK_HOME;
    g.go({"Settings", "put the settings back"}), g.pick("yes, put them back");
    g_open = VK_F3;
    CHECK(g.file("settings.json")["keys"]["open"].string() == "F11");
}

TEST("settings: a damaged file gives keys this runtime leaves alone") {
    Configured c({.layer = "VIctory (or a fork)"});
    Game g;
    g.stop();
    std::ofstream(g_mods / "SpoonerVI/settings.json") << "{ broken";
    sim::reset();
    CHECK(sim::load((g_mods / "SpoonerVI.asi").c_str()));
    g.ticks(5);
    CHECK_MSG(g.toast("F11 opens it"), g.toasts());
    sim::unload();
}

TEST("settings: a held key stops where it should") {
    Game g;
    auto hold = [&](int vk) {
        sim::key(vk, true);
        for (int i = 0; i < 60; i++) sim::tick(), Sleep(10);
        sim::key(vk, false), sim::tick();
    };
    g.root(), g.pick("World"), g.key(VK_TAB), g.type("ab");
    hold(VK_BACK);
    CHECK_MSG(g.open(), "holding Backspace in the search closed the menu");
    g.root(), g.pick("World"), g.key(VK_TAB), g.type("gravity");
    hold(VK_F2);  // it asks for a hotkey, and F2 itself, still held, is not the answer
    g.key(VK_ESCAPE);
    CHECK_MSG(!g.toast("F2: "), g.toasts());
}

TEST("settings: a question asked by a hotkey is on screen") {
    Game g(R"({"hotkeys":{"scene.clearall":"F12"}})");
    g.key(VK_F12);
    CHECK(g.open());
    g.settle();
    CHECK(g.shows("Yes, delete it"));
}

TEST("plugins: another plugin's page works in this menu") {
    Game g;
    g.go({"Settings", "plugins", "pretend plugin"});
    g.settle();
    CHECK(g.shows("Read me"));
    g.pick("switch"), g.pick("pick");
    CHECK(S().menuUsed[1] == 1 && S().menuUsed[2] == 1);
}

// ---- Other hosts and other games -----------------------------------------------------------------------------------

// Run with the stand-in that exports nothing but what the plugin imports.
TEST("bare: a host with nothing but the oldest calls: no fault, and it is told") {
    CHECK(!hostHas("spawnVehicle"));
    Game g("", false);
    CHECK(g.logged("Gravity: ViceHook 0.38.0 does not have this") && g.toast("can't show the menu"));
    for (int vk = VK_BACK; vk < VK_OEM_CLEAR; vk++) g.key(vk);
    g.ticks(200);
    CHECK(!g.logged("error in a frame"));
}

// Run with the stand-in that has the calls and the version of VISE's ViceHook bridge.
TEST("vise034: without the newest calls only what needs them is off") {
    Game g;
    CHECK(g.logged("0.34.0") && g.logged("Gravity: ViceHook 0.34.0 does not have this"));
    g.go({"World", "gravity"}), g.key(VK_RIGHT);
    CHECK(S().gravity == 9.8f && g.toast("does not have this"));
    g.go({"banshee"}), g.ticks(20);
    CHECK(g.ours(VH_WORLD_VEHICLES).size() == 1);
}

TEST("compat: a host that says no feature works here: everything runs or says why") {
    Configured c({.feature = {{"", 0}}});
    {
        Game g;
        g.go({"World", "gravity"}), g.key(VK_RIGHT);
        CHECK(S().gravity == 9.8f);
        g.go({"banshee"});
        CHECK_MSG(g.toast("Not available on this version of the game") && g.ours().empty(), g.toasts());
        g.go({"Settings", "compatibility"});
        g.settle();
        CHECK(g.shows("Spawning objects") && g.shows("off"));
    }
    smoke(false);
}

TEST("compat: a host that can't tell what works: everything is tried") {
    Configured c({.feature = {{"", -1}}});
    Game g;
    g.go({"banshee"}), g.ticks(20);
    CHECK(g.ours(VH_WORLD_VEHICLES).size() == 1);
}

TEST("compat: natives the game does not have are never called") {
    sim::Config c;
    for (const char* n : {"MISC::SET_TIME_SCALE", "PED::SET_PED_MOVE_RATE_OVERRIDE", "VEHICLE::SET_VEHICLE_FIXED", "CLOCK::SET_CLOCK_TIME", "MISC::SET_WEATHER_TYPE",
                          "ENTITY::SET_ENTITY_ALPHA", "ENTITY::ATTACH_ENTITY_TO_ENTITY", "FIRE::ADD_EXPLOSION", "TASK::TASK_HANDS_UP", "PLAYER::SET_MAX_WANTED_LEVEL"})
        c.noNatives.insert(n);
    Configured with(c);
    {
        Game g;
        CHECK(g.logged("natives this game does not have") && g.logged("CLOCK::SET_CLOCK_TIME"));
        g.go({"Settings", "compatibility"});
        CHECK(g.shows("Compatibility"));
    }
    smoke(false);  // the stand-in calls it an error when one of them is called
}

TEST("compat: an unknown build of the game is left alone until the player says so") {
    Configured c({.game = 1800000000, .build = ""});
    Game g("", false);
    CHECK(g.logged("not one SPOONER-VI knows") && g.toast("does not know this version"));
    const auto calls = S().calls.size();
    g.key(g_open), g.settle();
    CHECK(g.open() && g.shows("Unknown game build") && g.shows("Settings") && !g.shows("Player") && !g.shows("Vehicle"));
    CHECK_MSG(S().calls.size() == calls && calls <= 2, std::to_string(S().calls.size()));  // it only looked for the player
    g.pick("use it on this build"), g.settle();
    CHECK(g.shows("Yes, go on"));
    g.pick("yes, go on"), g.ticks(3), g.settle();
    CHECK(g.shows("Player") && g.shows("Vehicle"));
    CHECK(g.file("settings.json")["trustedBuilds"].items().size() == 1);
    g.stop();
    S().log.clear();
    g.start();  // it is remembered
}

TEST("compat: another version of the game than the trusted one is held back again") {
    Configured c({.game = 1900000000, .build = ""});
    Game g(Json::object().set("trustedBuilds", [] { Json a = Json::array(); a.push(1800000000.0); return a; }()).dump(), false);
    CHECK(g.logged("1900000000"));
}

TEST("compat: a second copy in the same game waits for the first") {
    Game g;
    const fs::path other = g_mods / "another";
    fs::create_directories(other);
    fs::copy_file(g_mods / "SpoonerVI.asi", other / "SpoonerVI.asi", fs::copy_options::overwrite_existing);
    const HMODULE second = LoadLibraryW((other / "SpoonerVI.asi").c_str());
    CHECK(second);
    g.ticks(60);
    CHECK(g.logged("another copy of SPOONER-VI is running"));
    CHECK(std::count_if(S().log.begin(), S().log.end(), [](const auto& t) { return t.find("ready:") != std::string::npos; }) == 1);
    g.key(g_open);
    CHECK(g.open());
    sim::unload();
    FreeLibrary(second);
    S().errors.clear();  // the stand-in knows one plugin: the second's key handler outlived its check
    g.up = false;
}

// This program is started under the runtimes' names (scripts\test.ps1), as the plugin tells them apart by that.
TEST("runtime: the plugin knows where it is and picks keys that are free") {
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    const std::string program = sv::narrow(fs::path(path).filename().wstring());
    const std::map<std::string, std::tuple<const char*, int, int>> expected = {
        {"vodka.exe", {"(VODKA)", VK_F3, VK_F2}}, {"larp.exe", {"(larp (LarpCity", VK_F3, VK_F11}}, {"victory-nvidia.exe", {"(VIctory or a fork", VK_F11, VK_F6}},
        {"suspect-native.exe", {"(VIctory Suspect)", VK_F3, VK_F2}}, {"tequila.exe", {"(Tequila)", VK_F3, VK_F2}}, {"darner.exe", {"(darner)", VK_F3, VK_F2}},
        {"host.exe", {"does not know", VK_F3, VK_F2}}};
    const auto it = expected.find(program);
    CHECK_MSG(it != expected.end(), program);
    if (it == expected.end()) return;
    const auto& [name, open, bind] = it->second;
    Game g;
    CHECK_MSG(g.logged(name), name);
    g.key(open);
    CHECK(g.open());
    g.key(open);
    CHECK(!g.open());
    const std::string key = sv::Chord{open}.text();
    CHECK_MSG(g.toast(key + " opens it"), g.toasts());
    g_open = open;
    g.root(), g.pick("World"), g.key(bind);
    CHECK(g.shows("hotkey") || g.shows("Press"));
}

TEST("runtime: a player's own keys stay, with a word about a clash") {
    Configured c({.layer = "VIctory (or a fork)"});
    Game g(R"({"keys":{"open":"F3"}})");
    CHECK_MSG(g.toast("uses F3 too"), g.toasts());
    g.key(VK_F3);
    CHECK(g.open());
}

TEST("speed: a frame of the menu is a small part of the game's") {
    Game g;
    g.root(), g.pick("Object Spooner"), g.pick("spawn an object"), g.settle();
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    g.ticks(500);
    QueryPerformanceCounter(&b);
    const double ms = static_cast<double>(b.QuadPart - a.QuadPart) * 1000 / static_cast<double>(f.QuadPart) / 500;
    std::printf("    %.3f ms a frame\n", ms);
    const double slow = GetEnvironmentVariableA("GITHUB_ACTIONS", nullptr, 0) ? 5 : 1;  // a shared machine with a few cores
    CHECK_MSG(ms < 1.0 * slow, std::to_string(ms));
    g.key(VK_TAB);
    QueryPerformanceCounter(&a);
    g.type("chair");
    QueryPerformanceCounter(&b);
    const double key = static_cast<double>(b.QuadPart - a.QuadPart) * 1000 / static_cast<double>(f.QuadPart) / 5;
    std::printf("    %.3f ms a key in search over 26,000 objects\n", key);
    CHECK_MSG(key < 16 * slow, std::to_string(key));
}

TEST("pictures: the menu as it is drawn") {
    Game g;
    g.key(VK_F3), g.settle(), g.picture("menu");
    g.key(VK_TAB), g.type("grav"), g.settle(), g.picture("search");
    g.root(), g.pick("banshee"), g.ticks(20);
    g.root(), g.pick("Player"), g.pick("Movement"), g.settle(), g.picture("movement");
    g.go({"Object Spooner", "selected"}), g.settle(), g.picture("edit");
    g.root(), g.pick("Object Spooner"), g.pick("spawn an object"), g.settle(), g.picture("objects");
    g.go({"Settings", "diagnostics"}), g.settle(), g.picture("diagnostics");
    g.go({"Settings", "compatibility"}), g.settle(), g.picture("compatibility");
}

int wmain(int argc, wchar_t** argv) {
    if (argc < 4) return std::printf("host.exe <mods folder> <src folder> <pictures folder> [filter]\n"), 2;
    g_mods = argv[1], g_src = argv[2], g_shots = argv[3];
    setvbuf(stdout, nullptr, _IONBF, 0);
    return runTests(argc > 4 ? sv::narrow(argv[4]) : "");
}
