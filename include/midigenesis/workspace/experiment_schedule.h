#pragma once
// MG-3630 (F21): resource-aware admission for the experiment controller (MG-3629). Part of mg_core: Qt-free.
// Spec: specs/3629-mg-3629-mgchart-experiment-lifecycle (FR-8, SC-4) and specs/3630-mg-3630-mgchart-resource-aware-scheduling.
//
// The controller starts serial. A second worker is admitted only with measured CPU, memory, scratch and build-token
// headroom; anything unknown counts as no headroom. QUIET (the build-tokens QUIET file) or scratch below its floor
// pauses dispatch (0 workers): running steps finish and are recorded, pending steps stay pending with the reason.
// Steps that need a DAW take one machine-wide exclusive audio lease; CPU-only steps never take it.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace mg::exper {

// One measurement of the machine. nullopt = unknown.
struct Resources {
    std::optional<double> cpuLoad;            // 0..1 host load over a short window
    std::optional<std::int64_t> memoryBytes;  // installed physical memory
    std::optional<std::int64_t> scratchFreeBytes;
    std::optional<bool> tokenFree;            // a build or test token is free (no token folder: unknown)
    bool quiet = false;                       // the QUIET file exists
};

class ResourceProbe {
public:
    virtual ~ResourceProbe() = default;
    virtual Resources sample() = 0;
};

// Reads the real machine: platform::hostCpuLoad (200 ms), physicalMemoryBytes, filesystem::space of `scratch` and the
// QUIET file in `tokenFolder`. Token headroom cannot be read from outside the token wrapper (the tokens are OS locks),
// so it is known only when the caller says it runs under cmake/build_token.cmake (`tokenHeld`); otherwise unknown,
// which keeps the run serial. `tokenFolder` empty: quiet is false.
std::unique_ptr<ResourceProbe> machineProbe(std::filesystem::path scratch, std::filesystem::path tokenFolder, bool tokenHeld);

// A probe that returns whatever the test sets.
class FixedProbe final : public ResourceProbe {
public:
    Resources value;
    std::function<void(Resources&)> onSample;  // optional: changes the value at each sample (fault injection)
    Resources sample() override {
        if (onSample) onSample(value);
        return value;
    }
};

struct Limits {
    int maxWorkers = 1;                           // declared cap, 1..2 (the review queue's limit)
    double maxCpuLoadForSecond = 0.50;            // a second worker needs load at or below this
    std::int64_t stepMemoryBytes = 1ll << 30;     // declared memory per step; two need 2x at most half of the memory
    std::int64_t scratchPerStepBytes = 256ll << 20;
    std::int64_t scratchFloorBytes = 512ll << 20; // below this nothing is dispatched (disk pressure)
    double stepWallSeconds = 0;                   // 0 = no per-step wall limit
    std::int64_t stepPeakBytes = 0;               // 0 = no per-step memory limit
};

struct Admission {
    int workers = 0;     // 0 = pause dispatch
    std::string reason;  // why fewer than maxWorkers: "serial start", "quiet", "disk pressure", "cpu", "memory",
                         // "scratch", "token", "unknown <what>", "" when maxWorkers are admitted
};

// The admission rule (pure). `completed` is the number of steps completed in this run so far: the first step always
// runs serially, so the serial result exists before any parallel one.
Admission admit(const Limits& limits, const Resources& r, int completed);

// The machine-wide exclusive audio (DAW) lease. One holder at a time across processes.
class AudioLease {
public:
    AudioLease();
    ~AudioLease();
    AudioLease(const AudioLease&) = delete;
    AudioLease& operator=(const AudioLease&) = delete;
    bool acquire();  // blocks until free; false when the lock cannot be created
    void release();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace mg::exper
