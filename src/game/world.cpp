#include "game/world.h"

#include "core/hash.h"
#include "game/game.h"

namespace sv {

void World::setWeather(const std::string& name) {
    held.weather = name;
    MISC::SET_WEATHER_TYPE(joaat(name), TRUE, TRUE, TRUE, 0.f, TRUE, FALSE);
}
void World::clearWeather() {
    held.weather.reset();
    MISC::CLEAR_WEATHER_TYPE_PERSIST();
}
void World::setTime(int hour, int minute) {
    CLOCK::SET_CLOCK_TIME(hour, minute, 0, FALSE);
    if (held.clockPaused.value_or(false)) held.hour = hour, held.minute = minute;
}
void World::pauseClock(bool on) {
    CLOCK::PAUSE_CLOCK(on, FALSE);
    if (on) held.clockPaused = true, held.hour = CLOCK::GET_CLOCK_HOURS(), held.minute = CLOCK::GET_CLOCK_MINUTES();
    else held.clockPaused.reset(), held.hour.reset(), held.minute.reset();
}
bool World::setGravity(float strength) {
    strength = std::clamp(strength, 1.6f, 9.8f);
    if (!host().gravitySet(strength)) return false;
    if (strength > 9.79f) held.gravity.reset();
    else held.gravity = strength;
    return true;
}
bool World::setTimecycle(const std::string& name, float strength) {
    if (!host().timecycleSet(joaat(name), strength)) return false;
    held.timecycle = name;
    held.timecycleStrength = strength;
    return true;
}
void World::clearTimecycle() {
    held.timecycle.reset(), held.timecycleStrength.reset();
    host().timecycleClear();
}
void World::setRain(float v) { held.rain = v; MISC::SET_RAIN(v); }
void World::setWind(float v) { held.wind = v; MISC::SET_WIND_SPEED(v); }
void World::setWaves(float v) { held.waves = v; MISC::WATER_OVERRIDE_SET_STRENGTH(v); }

std::string World::apply(const WorldState& w) {
    std::string no;
    if (w.weather) setWeather(*w.weather);
    if (w.hour) setTime(*w.hour, w.minute.value_or(0));
    if (w.clockPaused) pauseClock(*w.clockPaused);
    if (w.gravity && !setGravity(*w.gravity)) no = "gravity";
    if (w.timeScale) held.timeScale = w.timeScale;
    if (w.traffic) held.traffic = w.traffic;
    if (w.peds) held.peds = w.peds;
    if (w.rain) setRain(*w.rain);
    if (w.wind) setWind(*w.wind);
    if (w.waves) setWaves(*w.waves);
    if (w.timecycle && !setTimecycle(*w.timecycle, w.timecycleStrength.value_or(1.f))) no += no.empty() ? "screen look" : ", screen look";
    return no;
}

WorldState World::snapshot() const {
    WorldState w = held;
    w.hour = CLOCK::GET_CLOCK_HOURS();
    w.minute = CLOCK::GET_CLOCK_MINUTES();
    return w;
}

void World::tick() {
    if (held.traffic) {
        VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(*held.traffic);
        VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(*held.traffic);
        VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(*held.traffic);
    }
    if (held.peds) {
        PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(*held.peds);
        PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(*held.peds);
    }
    if (held.timeScale) MISC::SET_TIME_SCALE(*held.timeScale);
    // The game's scripts set these back now and then.
    const unsigned long long now = GetTickCount64();
    if (now - slow_ < 500) return;
    slow_ = now;
    if (noCops) PED::SET_CREATE_RANDOM_COPS(FALSE);
    if (noTrains) VEHICLE::SET_RANDOM_TRAINS(FALSE);
    if (noBoats) VEHICLE::SET_RANDOM_BOATS(FALSE);
    if (held.weather && holdWeather) MISC::SET_WEATHER_TYPE(joaat(*held.weather), TRUE, TRUE, TRUE, 0.f, TRUE, FALSE);
}

void World::reset() {
    if (held.weather) clearWeather();
    if (held.clockPaused) pauseClock(false);
    if (held.gravity) host().gravityReset();
    if (held.timeScale) MISC::SET_TIME_SCALE(1.f);
    if (held.timecycle) clearTimecycle();
    if (held.rain) MISC::SET_RAIN(0.f);
    if (held.wind) MISC::SET_WIND_SPEED(0.f);
    if (held.waves) MISC::WATER_OVERRIDE_SET_STRENGTH(1.f);
    if (noCops) PED::SET_CREATE_RANDOM_COPS(TRUE);
    if (noTrains) VEHICLE::SET_RANDOM_TRAINS(TRUE);
    if (noBoats) VEHICLE::SET_RANDOM_BOATS(TRUE);
    held = {};
    noCops = noTrains = noBoats = false;
}

}  // namespace sv
