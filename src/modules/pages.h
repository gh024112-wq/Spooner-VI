// Pages that more than one module shows.
#pragma once
#include <functional>
#include <string>

#include "app.h"

namespace sv {

inline constexpr float kMoveSteps[] = {0.01f, 0.05f, 0.1f, 0.25f, 0.5f, 1.f, 5.f, 10.f};
inline constexpr float kTurnSteps[] = {0.5f, 1.f, 5.f, 15.f, 45.f, 90.f};

// "why not" helpers for Item::unless.
std::function<std::string()> needVehicle();
std::function<std::string()> needOnFoot();
std::function<std::string()> needThing(App& app);
// The host and this build of the game have C, and then MORE.
std::function<std::string()> needs(Cap c, std::function<std::string()> more = {});
// Which parts of THINGS' looks can't be put on here, "handling, clothes". "" = none.
std::string leftOut(const std::vector<Placed>& things);

// Paint, rims, tint, neon, parts and handling of the vehicle WHICH gives. ID starts the options' ids, "" for none.
void addCustomize(App& app, Page& page, const std::string& id, std::function<Vehicle()> which);
// Clothing pieces and body shape of the ped WHICH gives.
void addAppearance(App& app, Page& page, const std::string& id, std::function<Ped()> which);
// Rows of saves: "Save", then a page for each with what BUILD adds, and Rename and Delete.
PageRef savesPage(App& app, const std::string& title, Store& store, std::function<void(Page& page, const std::string& name)> build);

// Copies THINGS (kept together: attachments stay) next to themselves, moved by OFFSET. A job is made for it.
void duplicate(App& app, const std::vector<int>& ids, const Vec3& offset);
// Spawns THINGS as a job, with its progress on screen, then calls DONE on the job's fiber.
void spawnThings(App& app, std::vector<Placed> things, const std::string& what, std::function<void(const std::vector<int>&)> done = {});
Placed newThing(App& app, Kind kind, const std::string& name, uint64_t model, float distance);

}  // namespace sv
