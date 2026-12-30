#include "game/fly.h"

namespace sv {

void Fly::set(int who, bool on) {
    users_ = on ? users_ | who : users_ & ~who;
    if (!users_) stop();
}

void Fly::stop() {
    users_ = 0;
    if (game::exists(held_)) {
        ENTITY::FREEZE_ENTITY_POSITION(held_, FALSE);
        ENTITY::SET_ENTITY_COLLISION(held_, TRUE, TRUE, FALSE);
    }
    held_ = {};
}

void Fly::tick(float dt, bool keysFree) {
    if (!users_) return;
    const Entity e = game::mover();
    if (!game::exists(e)) return;
    if (e != held_) {  // got in or out of a vehicle
        const int users = users_;
        stop();
        users_ = users, held_ = e;
        ENTITY::SET_ENTITY_COLLISION(e, FALSE, FALSE, FALSE);
        ENTITY::FREEZE_ENTITY_POSITION(e, TRUE);
    }
    if (!keysFree) return;
    for (int vk : std::initializer_list<int>{'W', 'A', 'S', 'D', VK_SPACE, VK_CONTROL, VK_SHIFT}) host().blockGameKey(vk);
    auto key = [](int vk) { return host().keyIsDown(vk) ? 1.f : 0.f; };
    const float f = key('W') - key('S'), r = key('D') - key('A'), u = key(VK_SPACE) - key(VK_CONTROL);
    if (f == 0 && r == 0 && u == 0) return;
    const game::Camera c = game::camera();
    const Vec3 look = lookDirection(c.rot), side{std::cos(c.rot.z), std::sin(c.rot.z), 0};
    const float step = speed * (host().keyIsDown(VK_SHIFT) ? 4.f : 1.f) * dt;
    game::setPosition(e, game::position(e) + (look * f + side * r + Vec3{0, 0, u}) * step);
    game::setHeading(e, toDeg(c.rot.z));
}

}  // namespace sv
