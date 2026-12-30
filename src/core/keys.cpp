#include "core/keys.h"

#include <windows.h>

#include "core/text.h"

namespace sv {
namespace {
struct Named { int vk; const char* name; };
const Named kNamed[] = {
    {VK_BACK, "Backspace"}, {VK_TAB, "Tab"}, {VK_RETURN, "Enter"}, {VK_PAUSE, "Pause"}, {VK_CAPITAL, "Caps Lock"},
    {VK_ESCAPE, "Escape"}, {VK_SPACE, "Space"}, {VK_PRIOR, "Page Up"}, {VK_NEXT, "Page Down"}, {VK_END, "End"},
    {VK_HOME, "Home"}, {VK_LEFT, "Left"}, {VK_UP, "Up"}, {VK_RIGHT, "Right"}, {VK_DOWN, "Down"}, {VK_INSERT, "Insert"},
    {VK_DELETE, "Delete"}, {VK_MULTIPLY, "Numpad *"}, {VK_ADD, "Numpad Plus"}, {VK_SUBTRACT, "Numpad -"},
    {VK_DECIMAL, "Numpad ."}, {VK_DIVIDE, "Numpad /"}, {VK_NUMLOCK, "Num Lock"}, {VK_SCROLL, "Scroll Lock"},
    {VK_OEM_1, ";"}, {VK_OEM_PLUS, "="}, {VK_OEM_COMMA, ","}, {VK_OEM_MINUS, "-"}, {VK_OEM_PERIOD, "."}, {VK_OEM_2, "/"},
    {VK_OEM_3, "`"}, {VK_OEM_4, "["}, {VK_OEM_5, "\\"}, {VK_OEM_6, "]"}, {VK_OEM_7, "'"}, {VK_OEM_102, "<"},
    {VK_XBUTTON1, "Mouse 4"}, {VK_XBUTTON2, "Mouse 5"}, {VK_MBUTTON, "Middle Mouse"},
};
}  // namespace

bool isModifier(int vk) {
    return vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || (vk >= VK_LSHIFT && vk <= VK_RMENU) || vk == VK_LWIN || vk == VK_RWIN;
}

std::string keyName(int vk) {
    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) return std::string(1, static_cast<char>(vk));
    if (vk >= VK_F1 && vk <= VK_F24) return format("F%d", vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return format("Numpad %d", vk - VK_NUMPAD0);
    for (const Named& n : kNamed)
        if (n.vk == vk) return n.name;
    return format("Key 0x%02X", vk);
}

std::optional<int> keyFrom(const std::string& name) {
    const std::string want = lower(trim(name));
    for (int vk = 1; vk < 255; vk++)
        if (lower(keyName(vk)) == want) return vk;
    return {};
}

std::string Chord::text() const {
    if (!valid()) return "None";
    return std::string(ctrl ? "Ctrl+" : "") + (shift ? "Shift+" : "") + (alt ? "Alt+" : "") + keyName(vk);
}

std::optional<Chord> Chord::parse(const std::string& text) {
    Chord c;
    std::string rest = trim(text);
    for (;;) {
        const std::string l = lower(rest);
        if (l.rfind("ctrl+", 0) == 0) c.ctrl = true, rest.erase(0, 5);
        else if (l.rfind("shift+", 0) == 0) c.shift = true, rest.erase(0, 6);
        else if (l.rfind("alt+", 0) == 0) c.alt = true, rest.erase(0, 4);
        else break;
    }
    const auto vk = keyFrom(rest);
    if (!vk) return {};
    c.vk = *vk;
    if (!c.valid()) return {};
    return c;
}

}  // namespace sv
