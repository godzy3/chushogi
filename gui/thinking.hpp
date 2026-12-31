#pragma once

#include "chushogi/ai.hpp"

#include <chrono>
#include <future>
#include <thread>

namespace gui {
// The worker owns a complete game snapshot. Only the UI thread can commit
// its result. Discard and join a cancelled task before changing positions.
class Thinking {
    std::future<chushogi::ai::Result> result;
    std::jthread worker;
    std::chrono::steady_clock::time_point started;
public:
    bool active() const { return result.valid(); }
    std::chrono::seconds elapsed() const {
        return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - started);
    }
    void start(const chushogi::Game& game, chushogi::ai::Level level) {
        std::packaged_task<chushogi::ai::Result(std::stop_token)> task(
            [snapshot=game,level](std::stop_token stop) mutable {
                return chushogi::ai::search(std::move(snapshot),chushogi::ai::limits(level),stop);
            });
        result=task.get_future();
        started=std::chrono::steady_clock::now();
        worker=std::jthread(std::move(task));
    }
    void cancel() {
        worker=std::jthread{};
        result={};
    }
    bool ready() const {
        return active() && result.wait_for(std::chrono::seconds(0))==std::future_status::ready;
    }
    chushogi::ai::Result take() {
        worker.join();
        return result.get();
    }
};
} // namespace gui
