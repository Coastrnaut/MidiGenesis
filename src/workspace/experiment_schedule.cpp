// MG-3630 (F21): resource-aware admission (see include/midigenesis/workspace/experiment_schedule.h).
#include "midigenesis/workspace/experiment_schedule.h"

#include <system_error>

#include "midigenesis/core/platform.h"

namespace mg::exper {

namespace fs = std::filesystem;

namespace {
class MachineProbe final : public ResourceProbe {
public:
    MachineProbe(fs::path scratch, fs::path tokens, bool held)
        : scratch_(std::move(scratch)), tokens_(std::move(tokens)), held_(held) {}
    Resources sample() override {
        Resources r;
        r.cpuLoad = platform::hostCpuLoad(std::chrono::milliseconds(200));
        r.memoryBytes = platform::physicalMemoryBytes();
        std::error_code ec;
        const auto space = fs::space(scratch_, ec);
        if (!ec) r.scratchFreeBytes = static_cast<std::int64_t>(space.available);
        if (held_) r.tokenFree = true;
        if (!tokens_.empty()) r.quiet = fs::exists(tokens_ / "QUIET", ec);
        return r;
    }

private:
    fs::path scratch_, tokens_;
    bool held_;
};
}  // namespace

std::unique_ptr<ResourceProbe> machineProbe(fs::path scratch, fs::path tokenFolder, bool tokenHeld) {
    return std::make_unique<MachineProbe>(std::move(scratch), std::move(tokenFolder), tokenHeld);
}

Admission admit(const Limits& limits, const Resources& r, int completed) {
    if (r.quiet) return {0, "quiet"};
    if (!r.scratchFreeBytes) return {0, "unknown scratch"};
    if (*r.scratchFreeBytes < limits.scratchFloorBytes + limits.scratchPerStepBytes) return {0, "disk pressure"};
    const int cap = limits.maxWorkers < 1 ? 1 : (limits.maxWorkers > 2 ? 2 : limits.maxWorkers);
    if (cap == 1) return {1, ""};
    if (completed < 1) return {1, "serial start"};
    if (!r.cpuLoad) return {1, "unknown cpu"};
    if (*r.cpuLoad > limits.maxCpuLoadForSecond) return {1, "cpu"};
    if (!r.memoryBytes) return {1, "unknown memory"};
    if (2 * limits.stepMemoryBytes > *r.memoryBytes / 2) return {1, "memory"};
    if (*r.scratchFreeBytes < limits.scratchFloorBytes + 2 * limits.scratchPerStepBytes) return {1, "scratch"};
    if (!r.tokenFree) return {1, "unknown token"};
    if (!*r.tokenFree) return {1, "token"};
    return {2, ""};
}

struct AudioLease::Impl {
    platform::NamedProcessLock lock{"midigenesis-daw-exclusive"};
};

AudioLease::AudioLease() : impl_(std::make_unique<Impl>()) {}
AudioLease::~AudioLease() = default;
bool AudioLease::acquire() { return impl_->lock.acquire(true); }
void AudioLease::release() { impl_ = std::make_unique<Impl>(); }

}  // namespace mg::exper
