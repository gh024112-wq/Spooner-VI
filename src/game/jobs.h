// Work that has to wait for the game (spawning, loading an outfit) runs here, one job at a time, on a script fiber of
// its own, so the menu keeps drawing meanwhile. Other fibers run while a job waits: a job looks things up again by id
// after each wait and keeps no pointers into the registry across one.
#pragma once
#include <deque>
#include <functional>
#include <string>

namespace sv {

class Jobs {
public:
    using Work = std::function<void()>;
    void add(std::string name, Work work) { queue_.push_back({std::move(name), std::move(work)}); }
    bool busy() const { return !running_.empty() || !queue_.empty(); }
    // What to show while it runs: "Spawning 12 / 40".
    const std::string& status() const { return running_; }
    void say(std::string status) { running_ = std::move(status); }
    // Drops what waits and asks the running job to stop: long ones look at stopping().
    void stop() { queue_.clear(); stopping_ = !running_.empty(); }
    bool stopping() const { return stopping_; }
    void runOne();  // the runner's fiber calls it each frame

private:
    struct Job { std::string name; Work work; };
    std::deque<Job> queue_;
    std::string running_;
    bool stopping_ = false;
};

}  // namespace sv
