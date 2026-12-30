// Playing as another ped model. The game has no working "set player model", so a new ped is made and the player is put
// in it, while the character of the story waits, hidden, for the way back. The story's saves are held meanwhile: a save
// written as another ped could break the story.
#pragma once
#include <cstdint>
#include <string>

#include "game/game.h"

namespace sv {

class Skin {
public:
    bool changed() const { return own_.valid(); }
    const std::string& name() const { return name_; }
    bool wear(uint64_t model, const std::string& name, std::string& error);  // a job
    bool restore();
    void tick();

private:
    static bool switchTo(Ped p);
    static void park(Ped p, bool on);
    void done();
    Ped own_, worn_;
    std::string name_;
};

}  // namespace sv
