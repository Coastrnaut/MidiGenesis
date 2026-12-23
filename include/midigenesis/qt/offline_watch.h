#pragma once
// MG-4227 layer 2: the watch over a running Claude Code program. While it lives, the studio's Offline check is read about
// every 250 ms on its own thread; the first time it says Offline, `stop` is called once and the watch ends. One watch for
// the factory's calls and for the studio's single sends (factory_cli_route.cpp, cli_studio_route.cpp).
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

namespace mg::qt {

inline constexpr int kOfflineWatchMs = 250;

class OfflineWatch {
public:
    // An empty `offline` (no studio, as on the command line) or an empty `stop` watches nothing.
    OfflineWatch(std::function<bool()> offline, std::function<void()> stop) {
        if (!offline || !stop) return;
        thread_ = std::thread([this, offline = std::move(offline), stop = std::move(stop)] {
            std::unique_lock lock(m_);
            while (!cv_.wait_for(lock, std::chrono::milliseconds(kOfflineWatchMs), [this] { return ended_; })) {
                lock.unlock();
                const bool off = offline();
                lock.lock();
                if (!off || ended_) continue;  // the program ended by itself while the check was read: nothing to stop
                stopped_ = true;
                stop();
                return;
            }
        });
    }
    ~OfflineWatch() { (void)end(); }
    OfflineWatch(const OfflineWatch&) = delete;
    OfflineWatch& operator=(const OfflineWatch&) = delete;

    // Ends the watch and answers whether it stopped the program.
    bool end() {
        {
            std::lock_guard lock(m_);
            ended_ = true;
        }
        cv_.notify_all();
        if (thread_.joinable()) thread_.join();
        return stopped_;
    }

private:
    std::mutex m_;
    std::condition_variable cv_;
    bool ended_ = false, stopped_ = false;
    std::thread thread_;
};

}  // namespace mg::qt
