// What is known about the runtimes and game builds SPOONER-VI may find itself in. Only facts from their sources and
// documentation (docs/COMPATIBILITY.md says which); nothing here decides how anything is loaded.
#pragma once
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

namespace sv {

struct Runtime {
    const char* id;             // "vodka"
    const char* name;
    const char* word;           // in the program's name, or in the host's name for the layer
    std::vector<int> keys;      // virtual keys it or its launcher takes for itself
};
const std::vector<Runtime>& runtimes();
// By the program ("vodka.exe"), else by the host's name for the layer. nullptr = none we know.
const Runtime* findRuntime(const std::string& program, const std::string& layer);

struct GameBuild { uint32_t stamp; const char* name; };  // the executable's PE timestamp
const GameBuild* findBuild(uint32_t stamp);

bool takesKey(const Runtime* r, int vk);
// The first of WANTED that R leaves alone and that isn't TAKEN; WANTED's first when none is.
int freeKey(const Runtime* r, std::initializer_list<int> wanted, int taken = 0);

}  // namespace sv
