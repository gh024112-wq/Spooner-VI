// The player's settings: SpoonerVI\settings.json.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "core/json.h"
#include "core/keys.h"

namespace sv {

enum MenuKey { KeyOpen, KeyUp, KeyDown, KeyLeft, KeyRight, KeySelect, KeyBack, KeySearch, KeyBind, KeyPageUp, KeyPageDown, kMenuKeys };
const char* menuKeyId(int k);     // "open"
const char* menuKeyTitle(int k);  // "Open and close the menu"

struct Settings {
    Chord keys[kMenuKeys];
    std::map<std::string, Chord> hotkeys;  // a menu option's id -> the keys that run it
    std::vector<uint32_t> trustedBuilds;   // game builds SPOONER-VI does not know and the player wants it on
    std::vector<std::string> favourites;   // ids of starred names, "vehicle.spawn:banshee"
    bool starred(const std::string& id) const;
    void star(const std::string& id);      // on, or off when it was on
    int accent = 0;                        // one of ui/theme.h's accents
    float scale = 1.f;                     // 0.7 .. 1.6
    bool rightSide = false;
    float opacity = 0.94f;                 // the panel's, 0.4 .. 1
    bool animations = true;
    bool confirmDelete = true;
    bool showHints = true;                 // the help and key hints under the menu
    bool numpad = true;                    // numpad 8 2 4 6 5 0 also work the menu
    bool metric = true;                    // km/h, not mph

    Settings();
    Json toJson() const;
    // Takes what is right in J and keeps the default for the rest.
    void read(const Json& j);
};

}  // namespace sv
