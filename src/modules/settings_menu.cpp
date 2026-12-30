// SETTINGS: the menu's look, keys, other plugins, and what works here.

#include "core/text.h"
#include "modules/pages.h"
#include "version.h"

#include <shellapi.h>

namespace sv {
using namespace game;

class SettingsMenu : public Module {
    const char* title() const override { return "Settings"; }
    const char* help() const override { return "The menu's look, keys and hotkeys, plugins, and diagnostics"; }

    // A page another plugin registered with ViceHook (menuPageAdd), shown in this menu.
    static PageRef pluginPage(App& app, int id, const std::string& title) {
        return Page::live(title, [&app, id](Page& p) {
            p.items.clear();
            char label[260], options[4100];
            VhMenuItem it{};
            it.size = sizeof it;
            const int n = ::menuPageInfo(id, label, sizeof label);
            for (int i = 0; i < n; i++) {
                if (::menuItemInfo(id, i, &it, label, sizeof label, options, sizeof options) < 0) continue;
                auto value = [id, i] {
                    VhMenuItem now{};
                    now.size = sizeof now;
                    char l[2], o[2];
                    ::menuItemInfo(id, i, &now, l, sizeof l, o, sizeof o);
                    return now.value;
                };
                auto use = [id, i](int v) { ::menuItemUse(id, i, v); };
                switch (it.kind) {
                case VH_ITEM_ACTION: p.action("", label, [use] { use(0); }); break;
                case VH_ITEM_TOGGLE: p.toggle("", label, [value] { return value() != 0; }, [use](bool on) { use(on); }); break;
                case VH_ITEM_CHOICE: p.choice("", label, split(options, '\n'), value, use); break;
                case VH_ITEM_SLIDER:
                    p.slider("", label, static_cast<float>(it.min), static_cast<float>(it.max), static_cast<float>(std::max(1, it.step)),
                             [value] { return static_cast<float>(value()); }, [use](float v) { use(static_cast<int>(std::lround(v))); });
                    break;
                case VH_ITEM_LINK: p.link(label, [&app, link = it.link, t = std::string(label)] { return pluginPage(app, link, t); }); break;
                default: p.info(label); break;
                }
            }
        });
    }

    void build(App& app, Page& page) override {
        Settings& s = app.settings;
        auto saved = [&app](auto) { app.saveSettings(); };

        auto look = Page::make("Look");
        std::vector<std::string> accents;
        for (const Accent& a : kAccents) accents.push_back(a.name);
        look->choice("settings.accent", "Colour", accents, &s.accent, saved);
        look->slider("settings.scale", "Size", 0.7f, 1.6f, 0.05f, [&s] { return s.scale; }, [&s, saved](float v) { s.scale = v, saved(0); }, [](float v) { return format("%.0f%%", v * 100); });
        look->slider("settings.opacity", "Panel", 0.4f, 1.f, 0.05f, [&s] { return s.opacity; }, [&s, saved](float v) { s.opacity = v, saved(0); }, [](float v) { return format("%.0f%%", v * 100); });
        look->choice("settings.side", "Side of the screen", {"Left", "Right"}, [&s] { return s.rightSide ? 1 : 0; }, [&s, saved](int i) { s.rightSide = i == 1, saved(0); });
        look->toggle("settings.animations", "Smooth movement", &s.animations, saved);
        look->toggle("settings.hints", "Help under the menu", &s.showHints, saved);
        look->toggle("settings.metric", "Speeds in km/h", &s.metric, saved);
        page.link("Look", look);

        auto keys = Page::make("Menu keys");
        for (int k = 0; k < kMenuKeys; k++)
            keys->input(std::string("settings.key.") + menuKeyId(k), menuKeyTitle(k), [&s, k] { return s.keys[k].text(); }, [&app, &s, k](const std::string& t) {
                const auto c = Chord::parse(t);
                if (!c) return app.notify("Type a key's name, like F3, Home, Numpad 8 or Ctrl+M");
                if (k != KeyOpen && (c->ctrl || c->shift || c->alt)) return app.notify("Only the key that opens the menu can have Ctrl, Shift or Alt");
                for (int o = 0; o < kMenuKeys; o++)
                    if (o != k && s.keys[o] == *c) return app.notify(c->text() + " is used for: " + menuKeyTitle(o));
                if (!c->ctrl && !c->shift && !c->alt && c->vk >= VK_F5 && c->vk <= VK_F10) app.notify("VODKA uses F5 to F10 itself: this may do both");
                s.keys[k] = *c;
                app.saveSettings();
            }).tip("Select, then type the key's name");
        keys->toggle("settings.numpad", "The number pad works the menu too", &s.numpad, saved).tip("8 2 4 6 to move, 5 to select, 0 to go back");
        page.link("Menu keys", keys);

        page.link("Hotkeys", Page::live("Hotkeys", [&app](Page& p) {
            p.items.clear();
            p.empty = app.settings.keys[KeyBind].text() + " on any option gives it one";
            for (const auto& [id, c] : app.settings.hotkeys)
                p.action("", app.menu.labelOf(id), [&app, id = id] {
                    app.settings.hotkeys.erase(id);
                    app.saveSettings();
                    app.menu.refresh();
                }).note([t = c.text()] { return t; }).tip("Select removes it");
        })).note([&s] { return format("%zu", s.hotkeys.size()); });

        page.toggle("settings.confirm", "Ask before deleting", &s.confirmDelete, saved);

        auto plugins = Page::live("Plugins", [&app](Page& p) {
            p.items.clear();
            int ids[64];
            const int n = std::min(::menuPageList(ids, 64), 64);
            for (int i = 0; i < n; i++) {
                char title[160] = {};
                if (::menuPageInfo(ids[i], title, sizeof title) >= 0) p.link(title, [&app, id = ids[i], t = std::string(title)] { return pluginPage(app, id, t); });
            }
        });
        plugins->empty = "No other plugin has a menu page";
        page.link("Plugins", plugins).tip("Pages other ViceHook plugins and Lua mods made");

        page.link("Diagnostics", Page::live("Diagnostics", [&app](Page& p) {
            p.items.clear();
            char b[128] = {};
            auto say = [&p](const std::string& k, const std::string& v) { p.info(k, [v] { return v; }); };
            say("SPOONER-VI", SPOONER_VERSION);
            const uint32_t v = ::getHookVersion();
            say("ViceHook", format("%u.%u.%u", v >> 16, v >> 8 & 0xFF, v & 0xFF));
            ::getGameBuildName(b, sizeof b);
            say("Game", *b ? b : format("unknown build %u", ::getGameVersion()));
            b[0] = 0, ::getLayerName(b, sizeof b);
            say("Runs on", *b ? b : "unknown");
            for (const std::string& pr : app.problems) p.info("Problem").tip(pr);
            const struct { const char *name, *what; } features[] = {{"spawnObject", "Spawning objects"}, {"spawnVehicle", "Spawning vehicles"}, {"spawnPed", "Spawning peds"},
                {"giveWeapon", "Giving weapons"}, {"addVehiclePart", "Vehicle parts"}, {"vehiclePaintNearest", "Paint by colour"}, {"vehiclePlateSet", "Number plates"},
                {"vehicleHandlingSet", "Handling"}, {"pedWornKeys", "Reading clothes"}, {"pedWornEquip", "Putting clothes on"}, {"pedBodySet", "Body shape"}, {"gravitySet", "Gravity"},
                {"timecycleSet", "Screen looks"}, {"raycast", "Aiming at things"}, {"worldGetNear", "Finding things near"}, {"holdPauseSave", "Holding saves (change model)"}};
            for (const auto& f : features) {
                const int ok = ::getHookFeature(f.name);
                say(f.what, ok == 1 ? "works" : ok == 0 ? "not on this game build" : "needs a newer ViceHook");
            }
            const struct { int kind; const char* what; } kinds[] = {{VH_WORLD_VEHICLES, "Vehicles from mods"}, {VH_WORLD_PEDS, "Peds from mods"}, {VH_WORLD_OBJECTS, "Objects from mods"}};
            for (const auto& k : kinds) {
                int n = 0, most = 0;
                if (::scriptSpawnCount(k.kind, &n, &most)) say(k.what, most > 0 ? format("%d of %d", n, most) : format("%d", n));
            }
        })).tip("Versions, and which features this game build and ViceHook have");
        page.action("settings.folder", "Open the SPOONER-VI folder", [&app] {
            ShellExecuteW(nullptr, L"open", app.folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }).tip("Saves, exports, imports and settings.json");
        page.action("settings.reset", "Put the settings back", [&app] {
            app.sure("Put every setting and key back? Hotkeys and stars stay", "Yes, put them back", [&app] {
                Settings fresh;
                fresh.hotkeys = app.settings.hotkeys, fresh.favourites = app.settings.favourites;
                app.settings = fresh;
                app.saveSettings();
            });
        });
    }
};

std::unique_ptr<Module> makeSettings() { return std::make_unique<SettingsMenu>(); }
}  // namespace sv
