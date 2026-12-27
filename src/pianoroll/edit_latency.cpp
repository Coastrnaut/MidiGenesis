// MG-2500: active-track edit latency on a huge score (header edit_latency.h).
#include "midigenesis/pianoroll/edit_latency.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <vector>

#include "midigenesis/pianoroll/scene.h"

namespace mg::roll {
namespace {

double nearestRank(const std::vector<double>& sorted, double q) {
    if (sorted.empty()) return 0.0;
    const auto rank = static_cast<std::size_t>(std::ceil(q * static_cast<double>(sorted.size())));
    return sorted[std::max<std::size_t>(rank, 1) - 1];
}

EditTimingStats stats(std::vector<double> samples) {
    std::sort(samples.begin(), samples.end());
    return {nearestRank(samples, 0.50), nearestRank(samples, 0.95), samples.empty() ? 0.0 : samples.back()};
}

double msSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

}  // namespace

ActiveTrackEditTiming activeTrackEditTiming(const Composition& song, StableId activeTrack, int warmup, int iterations,
                                            int fullWarmup, int fullIterations) {
    ActiveTrackEditTiming out;
    out.warmups = warmup;
    out.edits = iterations;
    out.fullWarmups = fullWarmup;
    out.fullEdits = fullIterations;
    out.tracks = song.tracks.size();
    for (const auto& t : song.tracks) out.notes += t.notes.size();
    Composition work = song;
    Track* track = nullptr;
    for (auto& t : work.tracks)
        if (t.id == activeTrack) track = &t;
    if (!track || track->notes.empty()) {
        out.error = "roll.edit_latency.no_track";
        return out;
    }
    out.activeTrack = track->name;
    std::size_t next = 0;
    auto editOne = [&] {
        Note& n = track->notes[next++ % track->notes.size()];
        n.pitch = n.pitch >= 127 ? 0 : n.pitch + 1;
    };
    auto previous = Scene::build(work);
    if (!previous.ok()) {
        out.error = previous.error().code;
        return out;
    }
    Scene scene = std::move(previous).take();
    std::vector<double> samples;
    bool first = true;
    for (int i = 0; i < warmup + iterations; ++i) {
        editOne();
        const auto t0 = std::chrono::steady_clock::now();
        auto rebuilt = Scene::rebuild(work, scene);
        const double ms = msSince(t0);
        if (!rebuilt.ok()) {
            out.error = rebuilt.error().code;
            return out;
        }
        if (i >= warmup) {
            samples.push_back(ms);
            const std::size_t reused = rebuilt->reusedTracks();
            out.reusedMin = first ? reused : std::min(out.reusedMin, reused);
            out.reusedMax = first ? reused : std::max(out.reusedMax, reused);
            first = false;
        }
        scene = std::move(rebuilt).take();
    }
    out.active = stats(samples);
    samples.clear();
    for (int i = 0; i < fullWarmup + fullIterations; ++i) {
        editOne();
        const auto t0 = std::chrono::steady_clock::now();
        auto built = Scene::build(work);
        const double ms = msSince(t0);
        if (!built.ok()) {
            out.error = built.error().code;
            return out;
        }
        if (i >= fullWarmup) {
            samples.push_back(ms);
            out.fullReusedMax = std::max(out.fullReusedMax, built->reusedTracks());
        }
    }
    out.full = stats(samples);
    return out;
}

}  // namespace mg::roll
