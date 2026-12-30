#include "modules/modules.h"

#include "app.h"

namespace sv {
std::vector<std::unique_ptr<Module>> makeModules() {
    std::vector<std::unique_ptr<Module>> m;
    for (auto make : {makePlayer, makeVehicle, makeWeapon, makeTeleport, makePed, makeSpooner, makeWorld, makeTime, makeScenarios, makeAnimations,
                      makeSavedVehicles, makeSavedOutfits, makeSavedObjects, makeSceneBuilder, makeSettings})
        m.push_back(make());
    return m;
}
std::vector<std::unique_ptr<Module>> makeSettingsOnly() {
    std::vector<std::unique_ptr<Module>> m;
    m.push_back(makeSettings());
    return m;
}
}  // namespace sv
