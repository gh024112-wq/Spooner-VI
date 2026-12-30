// TIME & WEATHER: the clock, the sky, screen looks.
#include "core/text.h"
#include "modules/pages.h"

namespace sv {
using namespace game;

class TimeMenu : public Module {
    bool real_ = false;
    int lastMinute_ = -1;
    float strength_ = 1.f;

    const char* title() const override { return "Time & Weather"; }
    const char* help() const override { return "The clock, the weather, wind and rain, and screen looks"; }

    void look(App& app, const std::string& name) {
        app.jobs.add("Loading a look", [this, &app, name] {
            if (!app.world.setTimecycle(name, strength_)) app.notify("The game has no look with that name");
        });
    }

    void build(App& app, Page& page) override {
        World& w = app.world;
        auto clock = Page::make("Time");
        clock->slider("time.hour", "Hour", 0, 23, 1, [] { return static_cast<float>(CLOCK::GET_CLOCK_HOURS()); },
                      [&w](float v) { w.setTime(static_cast<int>(v), CLOCK::GET_CLOCK_MINUTES()); }, [](float v) { return format("%02.0f", v); });
        clock->slider("time.minute", "Minute", 0, 59, 1, [] { return static_cast<float>(CLOCK::GET_CLOCK_MINUTES()); },
                      [&w](float v) { w.setTime(CLOCK::GET_CLOCK_HOURS(), static_cast<int>(v)); }, [](float v) { return format("%02.0f", v); });
        const struct { const char *id, *name; int h; } times[] = {{"dawn", "Dawn", 6}, {"morning", "Morning", 9}, {"noon", "Noon", 12}, {"dusk", "Sunset", 19}, {"night", "Night", 22}, {"midnight", "Midnight", 0}};
        for (const auto& t : times) clock->action(std::string("time.") + t.id, t.name, [&w, h = t.h] { w.setTime(h, 0); });
        clock->toggle("time.pause", "Stop the clock", [&w] { return w.held.clockPaused.value_or(false); }, [&w](bool on) { w.pauseClock(on); });
        clock->toggle("time.real", "Same time as this PC", &real_, [this](bool) { lastMinute_ = -1; });
        page.link("Time", clock).note([] { return format("%02d:%02d", CLOCK::GET_CLOCK_HOURS(), CLOCK::GET_CLOCK_MINUTES()); });

        auto pick = [&app](const Entry& e) { app.world.setWeather(std::string(e.name)); app.notify("Weather: " + prettyName(lower(e.name))); };
        page.link("Weather", app.list("Weather", app.weather, "weather.set", pick)).note([&w] { return w.held.weather ? prettyName(lower(*w.held.weather)) : "the game's"; });
        app.offer(app.weather, "weather.set", "Weather", pick);
        page.toggle("weather.hold", "Hold the weather", &w.holdWeather).tip("Sets it again when a mission changes it");
        page.action("weather.clear", "Back to the game's weather", [&app] { app.world.clearWeather(); app.notify("The game picks the weather again"); });
        page.slider("weather.rain", "Rain", 0, 1, 0.1f, [&w] { return w.held.rain.value_or(0.f); }, [&w](float v) { w.setRain(v); }, [](float v) { return format("%.0f%%", v * 100); });
        page.slider("weather.wind", "Wind", 0, 40, 1, [&w] { return w.held.wind.value_or(0.f); }, [&w](float v) { w.setWind(v); }, [](float v) { return format("%.0f m/s", v); });
        page.action("weather.lightning", "Lightning", [] { MISC::FORCE_LIGHTNING_FLASH(); });

        auto pickLook = [this, &app](const Entry& e) { look(app, std::string(e.name)); };
        auto looks = Page::make("Screen looks");
        looks->link("Every look", app.list("Every look", app.timecycles, "look.set", pickLook, "", Cap::ScreenLooks)).note([&w] { return w.held.timecycle.value_or("none"); });
        looks->slider("look.strength", "Strength", 0, 2, 0.1f, [this] { return strength_; }, [this, &app](float v) {
            strength_ = v;
            if (app.world.held.timecycle) look(app, *app.world.held.timecycle);
        });
        looks->action("look.clear", "No look", [&app] { app.world.clearTimecycle(); });
        page.link("Screen looks", looks).tip("The game's own colour and light settings, by the names its files give them");
        app.offer(app.timecycles, "look.set", "Screen look", pickLook, Cap::ScreenLooks);
    }

    void tick(App& app, float) override {
        if (!real_) return;
        SYSTEMTIME t;
        GetLocalTime(&t);
        if (t.wMinute != lastMinute_) lastMinute_ = t.wMinute, app.world.setTime(t.wHour, t.wMinute);
    }
};

std::unique_ptr<Module> makeTime() { return std::make_unique<TimeMenu>(); }
}  // namespace sv
