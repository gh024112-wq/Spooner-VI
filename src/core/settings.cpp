#include "core/settings.h"

#include <windows.h>

#include <algorithm>

namespace sv {
namespace {
struct KeyInfo { const char* id; const char* title; int vk; };
// F5 to F10 are VODKA's, F4 is ViceMenu's, Insert, ` and F8 are ViceHook's.
const KeyInfo kKeys[kMenuKeys] = {
    {"open", "Open and close the menu", VK_F3}, {"up", "Up", VK_UP}, {"down", "Down", VK_DOWN},
    {"left", "Left / lower", VK_LEFT}, {"right", "Right / higher", VK_RIGHT}, {"select", "Select", VK_RETURN},
    {"back", "Back", VK_BACK}, {"search", "Search", VK_TAB}, {"bind", "Give the option a hotkey", VK_F2},
    {"pageUp", "Jump up", VK_PRIOR}, {"pageDown", "Jump down", VK_NEXT},
};
}  // namespace

const char* menuKeyId(int k) { return kKeys[k].id; }
const char* menuKeyTitle(int k) { return kKeys[k].title; }

Settings::Settings() {
    for (int i = 0; i < kMenuKeys; i++) keys[i].vk = kKeys[i].vk;
}

bool Settings::starred(const std::string& id) const { return std::find(favourites.begin(), favourites.end(), id) != favourites.end(); }
void Settings::star(const std::string& id) {
    if (const auto it = std::find(favourites.begin(), favourites.end(), id); it != favourites.end()) favourites.erase(it);
    else favourites.push_back(id);
}

Json Settings::toJson() const {
    Json j = Json::object(), k = Json::object(), h = Json::object(), f = Json::array(), t = Json::array();
    for (const uint32_t b : trustedBuilds) t.push(static_cast<double>(b));
    for (const std::string& id : favourites) f.push(id);
    for (int i = 0; i < kMenuKeys; i++) k.set(kKeys[i].id, keys[i].text());
    for (const auto& [id, c] : hotkeys) h.set(id, c.text());
    j.set("version", 1).set("keys", std::move(k)).set("hotkeys", std::move(h)).set("favourites", std::move(f)).set("trustedBuilds", std::move(t));
    j.set("accent", accent).set("scale", scale).set("rightSide", rightSide).set("opacity", opacity);
    j.set("animations", animations).set("confirmDelete", confirmDelete).set("showHints", showHints);
    j.set("numpad", numpad).set("metric", metric);
    return j;
}

void Settings::read(const Json& j) {
    for (int i = 0; i < kMenuKeys; i++)
        if (const auto c = Chord::parse(j["keys"][kKeys[i].id].string())) keys[i] = *c;
    hotkeys.clear();
    for (const auto& [id, v] : j["hotkeys"].members())
        if (const auto c = Chord::parse(v.string()); c && !id.empty()) hotkeys[id] = *c;
    favourites.clear();
    for (const Json& v : j["favourites"].items())
        if (v.isString() && !starred(v.string())) favourites.push_back(v.string());
    trustedBuilds.clear();
    for (const Json& v : j["trustedBuilds"].items())
        if (const double b = v.number(-1); b >= 0 && b <= 4294967295.0) trustedBuilds.push_back(static_cast<uint32_t>(b));
    accent = std::clamp(j["accent"].integer(accent), 0, 7);
    scale = std::clamp(j["scale"].real(scale), 0.7f, 1.6f);
    opacity = std::clamp(j["opacity"].real(opacity), 0.4f, 1.f);
    rightSide = j["rightSide"].boolean(rightSide);
    animations = j["animations"].boolean(animations);
    confirmDelete = j["confirmDelete"].boolean(confirmDelete);
    showHints = j["showHints"].boolean(showHints);
    numpad = j["numpad"].boolean(numpad);
    metric = j["metric"].boolean(metric);
}

}  // namespace sv
