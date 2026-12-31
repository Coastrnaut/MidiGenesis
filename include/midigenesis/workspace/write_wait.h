#pragma once
// MG-5402: one waiting time that several writes of a song share. When another program holds the song, each write waits for it.
// The writes of a close wait together for as long as one write waits alone. After that each later write still has a short wait
// of its own, so that another short write can't make it fail, and all of these short waits together have an end too; from then
// on each write is tried once, without waiting. Contract: specs/5402-mg-5402-close-while-song-is-held/contracts/close-wait.md. Part of mg_core: no Qt.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <utility>

namespace mg::ws {

class WriteWait {
public:
    using Clock = std::function<std::int64_t()>;  // milliseconds that only go forward
    explicit WriteWait(int totalMs = 5000, Clock clock = {}, int laterMs = 250, int laterTogetherMs = 1000)
        : total_(std::max(0, totalMs)), later_(std::max(0, laterMs)), end_(total_ + std::max(0, laterTogetherMs)), clock_(std::move(clock)) {}

    int left() const { return static_cast<int>(std::max({std::int64_t{0}, total_ - spent_, std::min(later_, end_ - spent_)})); }
    // A wait can end a little later than it was allowed to. That little is not taken from the writes after it.
    void waited(std::int64_t ms) { spent_ += std::clamp<std::int64_t>(ms, 0, left()); }
    void renew() { spent_ = 0; }
    std::int64_t now() const {
        if (clock_) return clock_();
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }

private:
    std::int64_t total_, later_, end_;
    std::int64_t spent_ = 0;
    Clock clock_;
};

// Runs `take(ms)`, which waits up to `ms` for the song: `usualMs`, or less when `wait` has less left. What it took counts.
template <class Take>
auto withWriteWait(WriteWait* wait, int usualMs, Take&& take) {
    if (!wait) return take(usualMs);
    const std::int64_t from = wait->now();
    auto result = take(std::min(usualMs, wait->left()));
    wait->waited(wait->now() - from);
    return result;
}

}  // namespace mg::ws
