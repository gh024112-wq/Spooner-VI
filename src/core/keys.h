// Keys by name, and a key with Ctrl, Shift and Alt.
#pragma once
#include <optional>
#include <string>

namespace sv {

// "F3", "Numpad 8", "Page Up"; "Key 0xNN" for one without a name.
std::string keyName(int vk);
std::optional<int> keyFrom(const std::string& name);
bool isModifier(int vk);

struct Chord {
    int vk = 0;
    bool ctrl = false, shift = false, alt = false;
    bool operator==(const Chord&) const = default;
    bool valid() const { return vk > 0 && vk < 255 && !isModifier(vk); }
    std::string text() const;  // "Ctrl+Shift+F3"
    static std::optional<Chord> parse(const std::string& text);
};

}  // namespace sv
