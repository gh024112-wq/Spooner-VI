// Free flight: the player (or their vehicle) is held in the air and moved the way the camera looks. W A S D, Space up,
// Ctrl down, Shift faster. PLAYER's Free flight and the spooner's build mode both use it.
#pragma once
#include "game/game.h"

namespace sv {

class Fly {
public:
    float speed = 15.f;  // m/s
    bool on() const { return users_ != 0; }
    // WHO is a bit, so one user switching off doesn't drop the other.
    void set(int who, bool on);
    bool has(int who) const { return (users_ & who) != 0; }
    void tick(float dt, bool keysFree);
    void stop();

private:
    int users_ = 0;
    Entity held_;
};

}  // namespace sv
