#include "app.h"

#include <algorithm>

#include "core/hash.h"
#include "core/text.h"
#include "modules/modules.h"

namespace sv {

double seconds() {
    static LARGE_INTEGER f = [] { LARGE_INTEGER x; QueryPerformanceFrequency(&x); return x; }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}

App::App(std::wstring dir)
    : folder(std::move(dir)), scenes(folder + L"\\saves\\scenes"), savedVehicles(folder + L"\\saves\\vehicles"),
      savedOutfits(folder + L"\\saves\\outfits"), savedObjects(folder + L"\\saves\\objects"), savedWorlds(folder + L"\\saves\\worlds"),
      savedPlaces(folder + L"\\saves\\places"), exports(folder + L"\\exports"), imports(folder + L"\\imports") {}

void App::start() {
    std::string text, error;
    const std::wstring path = folder + L"\\settings.json";
    bool own = false;  // the player's settings were read
    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        Json j;
        if (readFile(path, text, error) && Json::parse(text, j, error)) settings.read(j), own = true;
        else {
            // A file that can't be read is kept: the player may have edited it by hand.
            MoveFileExW(path.c_str(), (folder + L"\\settings.broken.json").c_str(), MOVEFILE_REPLACE_EXISTING);
            problems.push_back("settings.json could not be read (" + error + "): kept as settings.broken.json");
        }
    }
    const std::pair<Catalog*, const wchar_t*> lists[] = {{&vehicles, L"vehicles"}, {&peds, L"peds"}, {&props, L"props"}, {&looks, L"looks"},
        {&weapons, L"weapons"}, {&scenarios, L"scenarios"}, {&animations, L"animations"}, {&weather, L"weather"},
        {&timecycles, L"timecycles"}, {&places, L"places"}};
    for (const auto& [c, name] : lists)
        if (!c->load(folder + L"\\catalog\\" + name + L".tsv", error)) problems.push_back(narrow(name) + ".tsv: " + error);
    for (const Catalog* c : {&props, &peds, &vehicles})
        for (const Entry& e : c->entries()) names_[keyOf(e)] = e.name;
    things.setNamer([this](Kind k, uint64_t key) { return modelName(k, key); });

    menu.notify = [this](const std::string& t) { notify(t); };
    menu.settingsChanged = [this] { saveSettings(); };
    compat().start();
    game::log(compat().report());
    if (!own) pickKeys(settings);  // later the keys are the player's: Settings only warns
    buildMenus();
    for (const std::string& p : problems) game::log("problem: " + p);
    if (!problems.empty()) notify("SPOONER-VI: " + problems[0]);
    last_ = seconds();
    if (host().feature("drawText") == FeatureMissing && host().feature("drawTextFont") == FeatureMissing)
        return notify("SPOONER-VI can't show the menu: " + compat().hostText() + " is too old");
    const std::string key = settings.keys[KeyOpen].text();
    if (held()) return notify("SPOONER-VI does not know this version of the game and holds back. " + key + " says more");
    game::log(format("ready: %zu options, %zu vehicles, %zu peds, %zu objects", menu.indexed(), vehicles.entries().size(),
                     peds.entries().size(), props.entries().size()));
    notify("SPOONER-VI is ready. " + key + " opens it");
    if (takesKey(compat().runtime, settings.keys[KeyOpen].vk)) notify(std::string(compat().runtime->name) + " uses " + key + " too. Settings > Menu keys changes it");
}

void App::pickKeys(Settings& s) {
    s.keys[KeyOpen].vk = freeKey(compat().runtime, {VK_F3, VK_F11, VK_F6, VK_F4});
    s.keys[KeyBind].vk = freeKey(compat().runtime, {VK_F2, VK_F11, VK_F6, VK_F4}, s.keys[KeyOpen].vk);
}

bool App::held() const {
    const std::vector<uint32_t>& t = settings.trustedBuilds;
    return !compat().build && std::find(t.begin(), t.end(), compat().host.build) == t.end();
}

void App::trustBuild() {
    settings.trustedBuilds.push_back(compat().host.build);
    saveSettings();
    rebuild_ = true;  // not now: this was called from one of the pages that go
}

void App::buildMenus() {
    auto root = Page::make("SPOONER-VI");
    modules = held() ? makeSettingsOnly() : makeModules();
    if (held()) {
        root->info("Unknown game build", [] { return compat().buildText(); }).tip("SPOONER-VI is made for " + std::string("Xbox Series 1.0.2.1") + ". On another build a call can do something else, or stop the game");
        root->action("compat.trust", "Use it on this build anyway", [this] {
            menu.confirm("Go on with a game build nobody tried? Keep a copy of your saves", "Yes, go on", [this] { trustBuild(); });
        }).tip("It is remembered for this build only. Everything stays off until then");
    }
    for (auto& m : modules) {
        auto p = Page::make(m->title());
        m->build(*this, *p);
        root->link(m->title(), p).tip(m->help());
    }
    menu.setRoot(root);
    for (const std::string& id : menu.duplicateIds()) problems.push_back("two options have the id " + id);
}

void App::saveSettings() {
    std::string error;
    if (!makeFolder(folder) || !writeFile(folder + L"\\settings.json", settings.toJson().dump(), error)) notify("Settings not saved: " + error);
}

void App::sure(const std::string& question, const std::string& yes, std::function<void()> then) {
    if (settings.confirmDelete) menu.confirm(question, yes, std::move(then));
    else then(), menu.refresh();
}

// ---- Frame ---------------------------------------------------------------------------------------------------------

void App::frame() {
    const double now = seconds();
    const float dt = static_cast<float>(std::clamp(now - last_, 0.0, 0.1));
    last_ = now;
    if (rebuild_) rebuild_ = false, buildMenus(), notify("SPOONER-VI is on for this build. Try one thing at a time");
    keys(now);
    things.sweep();
    skin.tick();
    world.tick();
    fly.tick(dt, !menu.typing() && !menu.binding());
    canvas.begin();
    for (auto& m : modules) m->tick(*this, dt), m->draw(*this, canvas);
    const std::string busy = jobs.status();
    view.draw(canvas, menu, settings, now, busy);
    if (!menu.isOpen() && !busy.empty()) canvas.text(busy, canvas.aspect() / 2, 0.91f, 0.02f, 0xFFFFFFE0, 1, Font::Regular);
}

void App::stop() {
    if (owner_) host().inputOwnerPop(owner_), owner_ = 0;
    for (auto& m : modules) m->unload(*this);
    fly.stop();
    skin.restore();
    world.reset();
    things.removeAll();
}

// ---- Keys ----------------------------------------------------------------------------------------------------------

void App::input(DWORD vk, bool up, bool wasDown) {
    if (presses_.size() < 256) presses_.push_back({static_cast<int>(vk), up, wasDown});
}

static Chord chordOf(int vk) { return {vk, host().keyIsDown(VK_CONTROL) != FALSE, host().keyIsDown(VK_SHIFT) != FALSE, host().keyIsDown(VK_MENU) != FALSE}; }

bool App::isMenuKey(int k, int vk) const {
    if (settings.keys[k].vk == vk) return true;
    if (!settings.numpad) return false;
    static const std::pair<int, int> pad[] = {{KeyUp, VK_NUMPAD8}, {KeyDown, VK_NUMPAD2}, {KeyLeft, VK_NUMPAD4}, {KeyRight, VK_NUMPAD6},
                                              {KeySelect, VK_NUMPAD5}, {KeyBack, VK_NUMPAD0}};
    for (const auto& [key, code] : pad)
        if (key == k && code == vk) return true;
    return false;
}

void App::press(int vk) {
    if (menu.binding()) {
        if (isModifier(vk)) return;
        if (vk == VK_ESCAPE) return menu.cancelBind();
        return menu.giveChord(vk == settings.keys[KeyBack].vk ? Chord{} : chordOf(vk));
    }
    if (menu.typing()) {
        if (vk == VK_ESCAPE) return menu.typeCancel();
        if (vk == VK_RETURN) return menu.typeEnter();
        if (vk == VK_BACK) return menu.typed().empty() ? menu.typeCancel() : menu.typeBackspace();
        if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_HOME || vk == VK_END) return menu.typeKeep();
        if (menu.searching()) {
            if (vk == VK_UP) return menu.nav(Nav::Up);
            if (vk == VK_DOWN) return menu.nav(Nav::Down);
            if (vk == VK_PRIOR) return menu.nav(Nav::PageUp);
            if (vk == VK_NEXT) return menu.nav(Nav::PageDown);
            if (vk == settings.keys[KeyBind].vk) return menu.startBind();
        }
        if (vk == 'V' && host().keyIsDown(VK_CONTROL) && OpenClipboard(nullptr)) {
            if (HANDLE h = GetClipboardData(CF_UNICODETEXT))
                if (const auto* w = static_cast<const wchar_t*>(GlobalLock(h))) {
                    const std::string t = trim(narrow(std::wstring_view(w, wcsnlen(w, 200))));
                    GlobalUnlock(h);
                    menu.type(t.substr(0, t.find_first_of("\r\n")));
                }
            CloseClipboard();
            return;
        }
        char utf8[16] = {};
        if (const int n = host().keyToText(static_cast<DWORD>(vk), utf8, sizeof utf8); n > 0 && n < static_cast<int>(sizeof utf8)) menu.type(utf8);
        return;
    }
    if (chordOf(vk) == settings.keys[KeyOpen]) return menu.setOpen(!menu.isOpen());
    if (menu.isOpen()) {
        const std::pair<int, Nav> moves[] = {{KeyUp, Nav::Up}, {KeyDown, Nav::Down}, {KeyLeft, Nav::Left}, {KeyRight, Nav::Right},
                                             {KeySelect, Nav::Select}, {KeyBack, Nav::Back}, {KeyPageUp, Nav::PageUp}, {KeyPageDown, Nav::PageDown}};
        for (const auto& [k, n] : moves)
            if (isMenuKey(k, vk)) return menu.nav(n);
        if (isMenuKey(KeySearch, vk)) return menu.startSearch();
        if (isMenuKey(KeyBind, vk)) return menu.startBind();
    }
    menu.runChord(chordOf(vk));
}

void App::keys(double now) {
    std::vector<Press> list;
    list.swap(presses_);
    for (const Press& p : list) {
        if (p.up) { if (p.vk == held_) held_ = 0; continue; }
        if (p.wasDown) continue;  // Windows' repeats: the menu makes its own, the same on every PC
        press(p.vk);
        bool repeats = menu.typing() && p.vk != VK_RETURN && p.vk != VK_ESCAPE;
        for (int k : {KeyUp, KeyDown, KeyLeft, KeyRight, KeyPageUp, KeyPageDown}) repeats |= menu.isOpen() && isMenuKey(k, p.vk);
        held_ = repeats ? p.vk : 0, heldTyping_ = menu.typing();
        repeatAt_ = now + 0.35;
    }
    if (held_ && !host().keyIsDown(held_)) held_ = 0;
    // A held key only repeats what it did: Backspace stops at an empty text, and no repeat becomes a hotkey.
    if (held_ && (menu.binding() || menu.typing() != heldTyping_ || (held_ == VK_BACK && menu.typing() && menu.typed().empty()))) held_ = 0;
    if (held_ && now >= repeatAt_) repeatAt_ = now + 0.045, press(held_);

    // The menu's keys are kept from the game while it is open; typing keeps the whole keyboard.
    if (menu.isOpen() && !owner_) owner_ = host().inputOwnerPush("SPOONER-VI", 0);
    if (!menu.isOpen() && owner_) host().inputOwnerPop(owner_), owner_ = 0;
    if (!menu.isOpen()) return host().blockGameKey(settings.keys[KeyOpen].vk);
    if (menu.typing() || menu.binding()) return host().blockGameInput(BlockKeyboard);
    for (const Chord& c : settings.keys) host().blockGameKey(c.vk);
    if (settings.numpad)
        for (int vk : {VK_NUMPAD8, VK_NUMPAD2, VK_NUMPAD4, VK_NUMPAD6, VK_NUMPAD5, VK_NUMPAD0}) host().blockGameKey(vk);
}

// ---- Lists ---------------------------------------------------------------------------------------------------------

uint64_t App::keyOf(const Entry& e) {
    if (e.extra.rfind("0x", 0) == 0) return parseHex(e.extra.substr(0, e.extra.find('\t'))).value_or(0);
    return modelKey(e.name);
}

std::string App::modelName(Kind, uint64_t key) const {
    const auto it = names_.find(key);
    return it == names_.end() ? hex(key, 16) : std::string(it->second);
}

void App::entryItem(std::vector<Item>& out, const Entry& e, const std::string& pick, const std::function<void(const Entry&)>& use, const std::string& help, Cap need) {
    Item i;
    i.kind = Item::Kind::Action;
    i.id = pick + ":" + std::string(e.name);
    i.label = prettyName(e.name);
    i.help = help.empty() ? std::string(e.name) : help;
    i.run = [&e, use] { use(e); };
    i.side = [this, id = i.id] { settings.star(id), saveSettings(); };
    i.detail = [this, id = i.id] { return settings.starred(id) ? std::string("\xE2\x98\x85") : std::string(); };
    if (need != Cap::Count) i.blocked = [need] { return compat().why(need); };
    out.push_back(std::move(i));
}

PageRef App::list(const std::string& title, const Catalog& c, const std::string& pick, std::function<void(const Entry&)> use, const std::string& help, Cap need) {
    const std::string tip = (help.empty() ? "" : help + ". ") + "Left or Right stars it";
    auto find = [this, &c, pick, use, tip, need](const std::string& q, std::vector<Item>& out) {
        for (const Entry* e : c.search(q, 100)) entryItem(out, *e, pick, use, tip, need);
    };
    auto groupPage = [this, &c, pick, use, tip, find, need](size_t g) {
        auto p = Page::live(std::string(c.groups()[g].title), [this, &c, pick, use, tip, g, need](Page& page) {
            page.items.clear();
            const Group& gr = c.groups()[g];
            for (size_t i = gr.first; i < gr.first + gr.count; i++) entryItem(page.items, c.entries()[i], pick, use, tip, need);
        });
        return p;
    };
    auto addGroup = [&c, groupPage](Page& page, size_t g) {
        page.link(std::string(c.groups()[g].title), [groupPage, g] { return groupPage(g); }).note([&c, g] { return format("%zu", c.groups()[g].count); });
    };
    auto p = Page::live(title, [this, &c, pick, use, tip, addGroup, find, need](Page& page) {
        page.items.clear();
        page.link("\xE2\x98\x85  Starred", Page::live("Starred", [this, &c, pick, use, tip, need](Page& s) {
            s.empty = "Press Left or Right on a name to star it";
            s.items.clear();
            for (const std::string& id : settings.favourites)
                if (id.rfind(pick + ":", 0) == 0)
                    if (const Entry* e = c.find(id.substr(pick.size() + 1))) entryItem(s.items, *e, pick, use, tip, need);
        }));
        std::string_view shelf;
        for (size_t g = 0; g < c.groups().size(); g++) {
            const Group& gr = c.groups()[g];
            if (gr.shelf.empty()) { addGroup(page, g); continue; }
            if (gr.shelf == shelf) continue;
            shelf = gr.shelf;
            page.link(std::string(shelf), [&c, shelf, addGroup, find] {
                auto sp = Page::live(std::string(shelf), [&c, shelf, addGroup](Page& s) {
                    s.items.clear();
                    for (size_t k = 0; k < c.groups().size(); k++)
                        if (c.groups()[k].shelf == shelf) addGroup(s, k);
                });
                sp->search = find;
                return sp;
            });
        }
    });
    p->empty = "The list did not load. Settings > Diagnostics says why";
    p->search = find;
    return p;
}

void App::offer(const Catalog& c, const std::string& pick, const std::string& what, std::function<void(const Entry&)> use, Cap need) {
    menu.addResolver(pick, [this, &c, use, need](const std::string& name) {
        const Entry* e = c.find(name);
        const std::string no = need == Cap::Count ? "" : compat().why(need);
        if (e && !no.empty()) notify(no);
        else if (e) use(*e);
        return e != nullptr;
    });
    menu.addProvider([this, &c, pick, what, use, need](const std::string& q, std::vector<Item>& out) {
        for (const Entry* e : c.search(q, 25)) {
            entryItem(out, *e, pick, use, what + ". Left or Right stars it", need);
            out.back().detail = [what] { return what; };
        }
    });
}

// ---- Who and where -------------------------------------------------------------------------------------------------

void App::addWho(Page& p, const std::string& id) {
    p.choice(id, "Who", {"Me", "The selected ped", "Every spawned ped"}, &who).tip("Select a ped in PED > Spawned peds or with the spooner");
}

std::vector<Entity> App::targets(bool say) {
    std::vector<Entity> out;
    if (who == 0) out.push_back(game::me());
    if (who == 1) {
        const Thing* t = things.current();
        if (t && t->d.kind == Kind::Ped && game::exists(t->e)) out.push_back(t->e);
        else if (say) notify("No ped is selected");
    }
    if (who == 2) {
        for (const Thing& t : things.all())
            if (t.d.kind == Kind::Ped && game::exists(t.e)) out.push_back(t.e);
        if (out.empty() && say) notify("No peds are spawned");
    }
    return out;
}

Vec3 App::spawnPoint(float distance) {
    const Entity from = game::mover();
    Vec3 at = game::ahead(from, distance, 0.5f);
    if (const auto z = game::groundUnder(at, from)) at.z = *z;
    return at;
}

}  // namespace sv
