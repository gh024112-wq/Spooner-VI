// Turns ViceMenu's generated name lists (scripts\gen-catalog.ps1 fetches them) into data\catalog\*.tsv.
// It also checks that every key in them is the hash of its name, so the catalogs only need to hold names.
#include <cstdio>
#include <iterator>
#include <string>

#include "cliplist.h"
#include "landmarks.h"
#include "scenariolist.h"
#include "spawnlist.h"
#include "weaponlist.h"
#include "weatherlist.h"

#include "core/hash.h"

namespace {
int g_bad = 0;
std::string g_dir;
struct Out {
    FILE* f;
    explicit Out(const char* name, const char* what) {
        if (fopen_s(&f, (g_dir + "\\" + name + ".tsv").c_str(), "wb")) { std::printf("can't write %s\n", name); std::exit(1); }
        std::fprintf(f, "# %s\n# From ViceMenu's lists in ViceHook 0.38.0 (MIT, see THIRD-PARTY.md). Made by tools/gen_catalog.cpp: do not edit.\n", what);
    }
    ~Out() { std::fclose(f); }
};
int models(FILE* f, const SpawnShelf& s, bool shelf) {
    int n = 0;
    for (int g = 0; g < s.count; g++) {
        if (shelf) std::fprintf(f, "@%s/%s\n", s.title, s.groups[g].title);
        else std::fprintf(f, "@%s\n", s.groups[g].title);
        for (int m = 0; m < s.groups[g].count; m++, n++) {
            const SpawnModel& x = s.groups[g].models[m];
            if (sv::modelKey(x.name) == x.key) std::fprintf(f, "%s\n", x.name);
            else std::fprintf(f, "%s\t0x%016llX\n", x.name, static_cast<unsigned long long>(x.key)), g_bad++;
        }
    }
    return n;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    g_dir = argv[1];
    {
        Out v("vehicles", "Vehicle models: name");
        std::printf("vehicles %d\n", models(v.f, kVehicles, false));
        Out p("peds", "Ped models: name");
        std::printf("peds %d\n", models(p.f, kPeds, false));
        Out o("props", "Object models: name");
        int n = 0;
        for (const SpawnShelf& s : kProps) n += models(o.f, s, true);
        std::printf("props %d, names whose key is not their hash: %d\n", n, g_bad);
    }
    {
        Out o("looks", "Vehicle parts by slot: name, part id");
        for (const LookSlot& s : kLooks) {
            std::fprintf(o.f, "@%s\n", s.title);
            for (int i = 0; i < s.count; i++) {
                const char* name = s.names ? s.names[i] : nullptr;
                if (name) std::fprintf(o.f, "%s\t0x%08X\n", name, s.ids[i]);
                else std::fprintf(o.f, "%s %d\t0x%08X\n", s.title, i + 1, s.ids[i]);
            }
        }
    }
    {
        Out o("weapons", "Weapons: name, weapon key, 'every' when Give every weapon includes it");
        for (const WeaponGroup& g : kWeapons) {
            std::fprintf(o.f, "@%s\n", g.title);
            for (int i = 0; i < g.count; i++) std::fprintf(o.f, "%s\t0x%08X%s\n", g.weapons[i].name, g.weapons[i].key, g.every ? "\tevery" : "");
        }
    }
    {
        Out o("scenarios", "Scenarios: name, key, 'animal' when only an animal can play it");
        int n = 0;
        for (const ScenarioGroup& g : kScenarioGroups) {
            std::fprintf(o.f, "@%s\n", g.title);
            for (int i = 0; i < g.count; i++, n++) std::fprintf(o.f, "%s\t0x%08X%s\n", g.items[i].name, g.items[i].hash, g.animal ? "\tanimal" : "");
        }
        std::printf("scenarios %d\n", n);
    }
    {
        Out o("animations", "Animations: dictionary, clips joined by |");
        for (const ClipGroup& g : kClipGroups) {
            std::fprintf(o.f, "@%s\n", g.title);
            for (int i = 0; i < g.count; i++) std::fprintf(o.f, "%s\t%s\n", g.dicts[i].dict, g.dicts[i].clips);
        }
    }
    {
        Out o("weather", "Weather types: name");
        std::fprintf(o.f, "@Weather\n");
        for (const WeatherType& w : kWeatherTypes) std::fprintf(o.f, "%s\n", w.name);
        Out t("timecycles", "Time-cycle modifiers (screen looks): name");
        for (const TimecycleGroup& g : kTimecycles) {
            std::fprintf(t.f, "@%s\n", g.title);
            for (int i = 0; i < g.count; i++) std::fprintf(t.f, "%s\n", g.names[i]);
        }
    }
    {
        Out o("places", "Places: name, x, y, z (the story's mission start points)");
        std::fprintf(o.f, "@Mission starts\n");
        for (const Landmark& l : kLandmarks) std::fprintf(o.f, "%s\t%.1f\t%.1f\t%.2f\n", l.name, l.x, l.y, l.z);
    }
    return 0;
}
