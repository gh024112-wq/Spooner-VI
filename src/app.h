// What the modules share, and what a module is.
#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/catalog.h"
#include "core/settings.h"
#include "core/store.h"
#include "game/fly.h"
#include "game/jobs.h"
#include "game/overlay.h"
#include "game/skin.h"
#include "game/things.h"
#include "game/world.h"
#include "ui/menu.h"
#include "ui/view.h"

namespace sv {

struct App;

// One main menu entry with everything behind it. A module keeps its own state and gets at the rest through App; it
// knows no other module. To add one: make a class, give it a factory in modules/modules.h, and add it to the list in
// modules/modules.cpp (docs/ARCHITECTURE.md).
class Module {
public:
    virtual ~Module() = default;
    virtual const char* title() const = 0;
    virtual const char* help() const = 0;
    virtual void build(App& app, Page& page) = 0;   // once, on the script fiber
    virtual void tick(App&, float /*dt*/) {}        // every frame
    virtual void draw(App&, Canvas&) {}             // every frame, under the menu
    virtual void unload(App&) {}                    // put the game back; must not wait
};

struct App {
    explicit App(std::wstring folder);

    std::wstring folder;  // ...\mods\SpoonerVI
    Settings settings;
    Menu menu{settings};
    View view;
    Overlay canvas;
    Jobs jobs;
    Things things;
    World world;
    Fly fly;
    Skin skin;
    Catalog vehicles, peds, props, looks, weapons, scenarios, animations, weather, timecycles, places;
    Store scenes, savedVehicles, savedOutfits, savedObjects, savedWorlds, savedPlaces, exports, imports;
    std::vector<std::unique_ptr<Module>> modules;
    std::vector<std::string> problems;  // what didn't load, for Settings > Diagnostics

    void start();
    bool held() const;  // an unknown game build the player has not agreed to: only Settings is there
    void trustBuild();  // the player says to go on with a game build SPOONER-VI does not know
    void frame();
    void stop();   // the unload handler: no waiting

    void notify(const std::string& s) { game::notify(s); }
    void saveSettings();
    static void pickKeys(Settings& s);  // gives the default S the keys this runtime leaves alone
    // A question first when Settings > Ask before deleting is on.
    void sure(const std::string& question, const std::string& yes, std::function<void()> then);

    std::string modelName(Kind k, uint64_t key) const;  // from the lists, else the key in hex
    static uint64_t keyOf(const Entry& e);              // a model entry's key

    // A page for a whole list: shelves, groups, names, starred names on top, and its own search. PICK is the id's part
    // before the colon ("vehicle.spawn"); hotkeys and stars are kept as "pick:name". NEED is what using one takes, if anything.
    PageRef list(const std::string& title, const Catalog& c, const std::string& pick, std::function<void(const Entry&)> use,
                 const std::string& help = "", Cap need = Cap::Count);
    // Makes list ids work as hotkeys, and puts the names in the main search.
    void offer(const Catalog& c, const std::string& pick, const std::string& what, std::function<void(const Entry&)> use, Cap need = Cap::Count);

    // Me, the selected ped or all spawned peds: who SCENARIOS, ANIMATIONS and SAVED OUTFITS act on.
    int who = 0;
    void addWho(Page& p, const std::string& id);
    std::vector<Entity> targets(bool say = true);
    // Pages for one placed thing, used by several modules (modules/thing_pages.cpp).
    PageRef thingPage(int id);
    PageRef thingsPage(const std::string& title, std::function<bool(const Thing&)> which);

    std::function<void(int)> grab = [](int) {};  // picks a thing up in build mode; OBJECT SPOONER sets it
    int moveStep = 2, turnStep = 1, axes = 0;    // of the edit pages: kMoveSteps, kTurnSteps, world or its own

    // Where new things go: in front of the player, on the ground there.
    Vec3 spawnPoint(float distance);

    void input(DWORD vk, bool up, bool wasDown);

private:
    void buildMenus();
    struct Press { int vk; bool up, wasDown; };
    void keys(double now);
    void press(int vk);
    bool isMenuKey(int k, int vk) const;
    void entryItem(std::vector<Item>& out, const Entry& e, const std::string& pick, const std::function<void(const Entry&)>& use, const std::string& help, Cap need);
    std::vector<Press> presses_;
    int owner_ = 0;
    bool rebuild_ = false;
    int held_ = 0;
    bool heldTyping_ = false;  // held_ was pressed while typing
    double repeatAt_ = 0, last_ = 0;
    std::unordered_map<uint64_t, std::string_view> names_;
};

double seconds();  // a steady clock

}  // namespace sv
