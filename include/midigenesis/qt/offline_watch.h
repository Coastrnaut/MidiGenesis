#pragma once
// MG-4227 layer 2: the watch over a running Claude Code program. While it lives, the studio's network check is read about
// every 250 ms on its own thread; the first time it holds Claude Code back, `stop` is called once and the watch ends. One watch for
// the factory's calls and for the studio's single sends (factory_cli_route.cpp, cli_studio_route.cpp).
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>

namespace mg::qt {

inline constexpr int kOfflineWatchMs = 250;

// MG-4279: what the studio's stored network mode says about Claude Code, which sends to Anthropic. A check that answers true or
// false still works: true means Offline.
struct NetworkHold {
    enum Reason { None, Offline, LocalOnly, ModeLost };  // ModeLost (MG-4379): a mode was stored and cannot be read any more
    Reason reason = None;
    NetworkHold(bool offline = false) : reason(offline ? Offline : None) {}
    NetworkHold(Reason r) : reason(r) {}
    operator bool() const { return reason != None; }  // true: Claude Code may not run
};
using NetworkCheck = std::function<NetworkHold()>;

class OfflineWatch {
public:
    // An empty `check` (no studio, as on the command line) or an empty `stop` watches nothing. `stop` gets the reason.
    OfflineWatch(NetworkCheck check, std::function<void(NetworkHold)> stop) {
        if (!check || !stop) return;
        thread_ = std::thread([this, check = std::move(check), stop = std::move(stop)] {
            std::unique_lock lock(m_);
            while (!cv_.wait_for(lock, std::chrono::milliseconds(kOfflineWatchMs), [this] { return ended_; })) {
                lock.unlock();
                const NetworkHold hold = check();
                lock.lock();
                if (!hold || ended_) continue;  // the program ended by itself while the check was read: nothing to stop
                stopped_ = hold;
                stop(hold);
                return;
            }
        });
    }
    ~OfflineWatch() { (void)end(); }
    OfflineWatch(const OfflineWatch&) = delete;
    OfflineWatch& operator=(const OfflineWatch&) = delete;

    // Ends the watch and answers whether, and for which reason, it stopped the program.
    NetworkHold end() {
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
    bool ended_ = false;
    NetworkHold stopped_;
    std::thread thread_;
};

}  // namespace mg::qt
