// The main menu's fifteen modules, in its order.
#pragma once
#include <memory>
#include <vector>

namespace sv {
class Module;

std::unique_ptr<Module> makePlayer();
std::unique_ptr<Module> makeVehicle();
std::unique_ptr<Module> makeWeapon();
std::unique_ptr<Module> makeTeleport();
std::unique_ptr<Module> makePed();
std::unique_ptr<Module> makeSpooner();
std::unique_ptr<Module> makeWorld();
std::unique_ptr<Module> makeTime();
std::unique_ptr<Module> makeScenarios();
std::unique_ptr<Module> makeAnimations();
std::unique_ptr<Module> makeSavedVehicles();
std::unique_ptr<Module> makeSavedOutfits();
std::unique_ptr<Module> makeSavedObjects();
std::unique_ptr<Module> makeSceneBuilder();
std::unique_ptr<Module> makeSettings();

std::vector<std::unique_ptr<Module>> makeModules();
std::vector<std::unique_ptr<Module>> makeSettingsOnly();  // while a game build is not trusted
}  // namespace sv
