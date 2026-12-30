#include "game/jobs.h"

#include <exception>

#include "game/game.h"

namespace sv {

void Jobs::runOne() {
    if (queue_.empty()) return;
    Job job = std::move(queue_.front());
    queue_.pop_front();
    running_ = job.name;
    stopping_ = false;
    try {
        job.work();
    } catch (const std::exception& e) {
        game::log(job.name + " failed: " + e.what());
        game::notify(job.name + " failed");
    }
    running_.clear();
    stopping_ = false;
}

}  // namespace sv
