// The world's settings that have to be held: what was changed, put on each frame or now and then, and put back at the end.
#pragma once
#include <string>

#include "core/scene.h"

namespace sv {

class World {
public:
    WorldState held;             // only what the player changed
    bool holdWeather = true;     // sets the weather again when the game's scripts change it
    bool noCops = false, noTrains = false, noBoats = false;

    void setWeather(const std::string& name);
    void clearWeather();
    void setTime(int hour, int minute);
    void pauseClock(bool on);
    bool setGravity(float strength);  // FALSE when this ViceHook or game build can't
    bool setTimecycle(const std::string& name, float strength);  // a job: it waits a frame or two
    void clearTimecycle();
    void setRain(float v);
    void setWind(float v);
    void setWaves(float v);

    std::string apply(const WorldState& w);  // gives back what could not be done here, "" for nothing. A job: a preset or a scene's world; what W leaves out stays as it is
    WorldState snapshot() const;      // HELD, with the time now
    void tick();
    void reset();                     // everything back to the game's own

private:
    unsigned long long slow_ = 0;
};

}  // namespace sv
