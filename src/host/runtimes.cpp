#include "host/runtimes.h"

#include <windows.h>

#include <algorithm>
#include <cctype>

namespace sv {
namespace {
std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
}  // namespace

// The first that fits is taken: Suspect is a VIctory fork and may have both words in its name.
const std::vector<Runtime>& runtimes() {
    static const std::vector<Runtime> all = {
        {"suspect", "VIctory Suspect", "suspect", {VK_F1, VK_F9, VK_F10, VK_END}},
        {"victory", "VIctory or a fork of it", "victory", {VK_F1, VK_F2, VK_F3, VK_F7, VK_F8, VK_F9}},
        {"vodka", "VODKA", "vodka", {VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10}},
        {"tequila", "Tequila", "tequila", {VK_F6, VK_F7, VK_F8, VK_F9, VK_F10}},
        {"tequila", "Tequila", "merlin", {VK_F6, VK_F7, VK_F8, VK_F9, VK_F10}},
        {"darner", "darner", "darner", {VK_F1, VK_F5, VK_F6, VK_F8, VK_F9, VK_F10}},
        // LarpCity, CNF-Larp and LarpMoreBetter all run as larp.exe: the keys of all of them.
        {"larp", "larp (LarpCity, CNF-Larp, LarpMoreBetter or another)", "larp", {VK_F2, VK_F5, VK_F6, VK_F7, VK_F8, VK_F9, VK_F10}},
    };
    return all;
}

const Runtime* findRuntime(const std::string& program, const std::string& layer) {
    for (const std::string& where : {lower(program), lower(layer)})
        for (const Runtime& r : runtimes())
            if (where.find(r.word) != std::string::npos) return &r;
    return nullptr;
}

const GameBuild* findBuild(uint32_t stamp) {
    static const GameBuild builds[] = {{1794606036u, "Xbox Series 1.0.2.1"}};
    for (const GameBuild& b : builds)
        if (b.stamp == stamp) return &b;
    return nullptr;
}

bool takesKey(const Runtime* r, int vk) { return r && std::find(r->keys.begin(), r->keys.end(), vk) != r->keys.end(); }

int freeKey(const Runtime* r, std::initializer_list<int> wanted, int taken) {
    for (int vk : wanted)
        if (vk != taken && !takesKey(r, vk)) return vk;
    return *wanted.begin();
}

}  // namespace sv
