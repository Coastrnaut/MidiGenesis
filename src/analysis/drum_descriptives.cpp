// MG-3708 drum window descriptives (see drum_descriptives.h). Descriptive only; never a metric or a target.
#include "midigenesis/analysis/drum_descriptives.h"

#include <algorithm>
#include <cmath>

#include "midigenesis/analysis/experiment_stats.h"

namespace mg::analysis {

std::optional<DrumGroup> drumGroupOf(int pitch) {
    switch (pitch) {
        case 35: case 36: return DrumGroup::Kick;
        case 38: case 40: return DrumGroup::Snare;
        case 42: case 44: case 46: return DrumGroup::Hat;
        default: return std::nullopt;
    }
}

const char* drumGroupName(DrumGroup g) {
    switch (g) {
        case DrumGroup::Kick: return "kick";
        case DrumGroup::Snare: return "snare";
        case DrumGroup::Hat: return "hat";
    }
    return "kick";
}

WindowDescriptives describeDrumWindow(const Composition& window) {
    WindowDescriptives d;
    std::vector<double> snare, hat;
    const TimeMap& map = window.timeMap;
    const Tick unit = map.ppq() / 4;
    for (const auto& t : window.tracks)
        for (const auto& n : t.notes) {
            const auto g = drumGroupOf(n.pitch);
            if (!g) continue;
            if (*g == DrumGroup::Snare) snare.push_back(n.velocity);
            if (*g == DrumGroup::Hat) hat.push_back(n.velocity);
            const auto pos = map.tickToBar(n.start);
            const auto meter = map.meterAtBar(pos.bar);
            if (meter.numerator != 4 || meter.denominator != 4 || unit <= 0) {
                ++d.non44Onsets;
                continue;
            }
            const Tick barStart = map.barToTick(pos.bar);
            const long long slot = std::llround(static_cast<double>(n.start - barStart) / static_cast<double>(unit));
            const Tick grid = barStart + static_cast<Tick>(slot) * unit;
            const double ms = (map.tickToSeconds(n.start) - map.tickToSeconds(grid)) * 1000.0;
            d.offsets.push_back({*g, static_cast<int>(slot % 16), ms});  // slot 16 = the next bar's first 16th
        }
    if (!snare.empty()) {
        const double m = xstats::median(snare);
        std::vector<double> ghost, rest;
        for (double v : snare) (v < 0.5 * m ? ghost : rest).push_back(v);
        d.ghostShare = static_cast<double>(ghost.size()) / static_cast<double>(snare.size());
        if (!ghost.empty() && !rest.empty()) d.velocityGap = xstats::median(rest) - xstats::median(ghost);
    }
    if (hat.size() >= 2) d.hatIqr = xstats::quantile7(hat, 0.75) - xstats::quantile7(hat, 0.25);
    return d;
}

}  // namespace mg::analysis
