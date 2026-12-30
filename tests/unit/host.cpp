#include <windows.h>

#include <set>

#include "check.h"
#include "core/json.h"
#include "core/settings.h"
#include "host/runtimes.h"

using namespace sv;

TEST("runtimes: told by the program, else by the host's name for the layer") {
    const struct { const char *program, *layer, *id; } known[] = {
        {"vodka.exe", "", "vodka"}, {"VODKA-Continued.exe", "", "vodka"}, {"larp.exe", "", "larp"}, {"merlin.exe", "", "tequila"},
        {"victory-nvidia.exe", "", "victory"}, {"suspect-native.exe", "", "suspect"}, {"darner.exe", "", "darner"},
        {"game.exe", "VIctory (or a fork)", "victory"}, {"larp.exe", "VODKA", "larp"},  // the program comes first
    };
    for (const auto& k : known) {
        const Runtime* r = findRuntime(k.program, k.layer);
        CHECK_MSG(r && r->id == std::string(k.id), k.program);
    }
    CHECK(!findRuntime("", "") && !findRuntime("notepad.exe", "something"));
}

TEST("runtimes: the keys picked are ones the runtime leaves alone") {
    for (const Runtime& r : runtimes()) {
        const int open = freeKey(&r, {VK_F3, VK_F11});
        const int bind = freeKey(&r, {VK_F2, VK_F11, VK_F12}, open);
        CHECK_MSG(!takesKey(&r, open) && !takesKey(&r, bind) && open != bind, r.name);
    }
    CHECK(freeKey(nullptr, {VK_F3, VK_F11}) == VK_F3);
    CHECK(freeKey(nullptr, {VK_F2, VK_F11}, VK_F2) == VK_F11);
    const Runtime all{"", "", "", {VK_F3, VK_F11}};
    CHECK(freeKey(&all, {VK_F3, VK_F11}) == VK_F3);  // nothing free: the usual one, and the menu warns
}

TEST("builds: only the one that was worked with is known") {
    CHECK(findBuild(1794606036u) && !findBuild(0) && !findBuild(1794606037u));
    Settings s;
    s.trustedBuilds = {1800000000u, 4294967295u};
    Json j;
    std::string e;
    CHECK(Json::parse(s.toJson().dump(), j, e));
    Settings back;
    back.read(j);
    CHECK(back.trustedBuilds == s.trustedBuilds);
    CHECK(Json::parse(R"({"trustedBuilds":["x",-1,5000000000,7]})", j, e));
    back.read(j);
    CHECK(back.trustedBuilds == std::vector<uint32_t>{7});
}
