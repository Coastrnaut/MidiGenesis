#pragma once
// MG-622: in-process cookbook-style lead sweep (after docs/lab/cookbook/sweep.py, lead role only). For each preset
// with a Lead role, every given lead engine is composed at each seed (gen::composeSong with a Lead strategy override,
// the preset's genre-profile metre as in `midigenesis generate --preset`), the symbolic metrics are averaged per
// engine, and the engines of each preset are ranked with "more is better" melody objectives (motif recurrence,
// stepwise ratio: the objectives that favoured repetitive L-system leads) through evo::rankWithGuards, with guards on
// and off. Header-only; links mg_core. Offline and deterministic.
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/evolution/melody_guards.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"

namespace mgtest {

struct SweepTop {
    std::string preset;
    std::size_t engines = 0;    // engines with at least one successful composition
    std::size_t failures = 0;   // failed compositions
    std::string topOn, topOff;  // top engine with guards on / off
    double entropyOn = -1, entropyOff = -1, stepwiseOn = -1, stepwiseOff = -1;
    bool topOnEligible = false;
};

inline std::vector<std::string> leadEngines() {
    std::vector<std::string> out;
    for (const auto& s : mg::gen::GeneratorRegistry::builtin().list())
        for (auto r : s.roles)
            if (r == mg::TrackRole::Lead) { out.push_back(s.id); break; }
    return out;
}

inline bool presetHasLead(const std::string& preset) {
    auto p = mg::gen::findPreset(preset);
    if (!p.ok()) return false;
    for (const auto& r : p.value().roles)
        if (r.role == mg::TrackRole::Lead) return true;
    return false;
}

inline double metricOf(const std::vector<mg::analysis::MetricValue>& m, const char* id) {
    for (const auto& x : m)
        if (x.id == id && !x.unknown) return x.value;
    return -1;
}

inline std::vector<mg::analysis::Objective> gamingObjectives() {
    mg::analysis::Objective a, b;
    a.metricId = "melody.motif_recurrence";
    a.sense = mg::analysis::ObjectiveSense::More;
    b.metricId = "melody.stepwise_ratio";
    b.sense = mg::analysis::ObjectiveSense::More;
    return {a, b};
}

// Averages known values per metric id over the seeds (unknown when no seed knows it).
inline std::vector<mg::analysis::MetricValue> averaged(const std::vector<std::vector<mg::analysis::MetricValue>>& runs) {
    std::map<std::string, std::pair<double, int>> acc;
    std::vector<std::string> order;
    for (const auto& run : runs)
        for (const auto& m : run) {
            if (!acc.count(m.id)) order.push_back(m.id);
            auto& a = acc[m.id];
            if (!m.unknown && std::isfinite(m.value)) { a.first += m.value; ++a.second; }
        }
    std::vector<mg::analysis::MetricValue> out;
    for (const auto& id : order) {
        mg::analysis::MetricValue v;
        v.id = id;
        const auto& a = acc[id];
        if (a.second == 0) v.unknown = true;
        else { v.value = a.first / a.second; v.raw = v.value; v.confidence = 1.0; }
        out.push_back(v);
    }
    return out;
}

inline SweepTop sweepPreset(const std::string& preset, const std::vector<std::string>& engines, const std::vector<std::uint64_t>& seeds) {
    SweepTop t;
    t.preset = preset;
    std::vector<mg::analysis::RankCandidate> cands;
    for (const auto& e : engines) {
        std::vector<std::vector<mg::analysis::MetricValue>> runs;
        for (auto seed : seeds) {
            mg::gen::ComposeRequest r;
            r.preset = preset;
            if (auto gp = mg::gen::findGenreProfile(preset); gp.ok()) {
                const auto pr = mg::gen::profileRequest(gp.value(), seed);
                r.meterNumerator = pr.meterNumerator;
                r.meterDenominator = pr.meterDenominator;
            }
            r.strategyOverride[mg::TrackRole::Lead] = e;
            r.seed = seed;
            auto c = mg::gen::composeSong(r);
            if (!c.ok()) { ++t.failures; continue; }
            runs.push_back(mg::analysis::computeSymbolicMetrics(c.value()));
        }
        if (runs.empty()) continue;
        cands.push_back({e, averaged(runs)});
    }
    t.engines = cands.size();
    if (cands.empty()) return t;
    mg::analysis::RankingOptions o;
    o.objectives = gamingObjectives();
    auto on = mg::evo::rankWithGuards(cands, {}, o, true, false);
    auto off = mg::evo::rankWithGuards(cands, {}, o, false, false);
    if (on.ok() && !on.value().ranked.empty()) {
        const auto& top = on.value().ranked.front();
        t.topOn = cands[top.ranked.index].id;
        t.entropyOn = metricOf(cands[top.ranked.index].metrics, "melody.interval_entropy");
        t.stepwiseOn = metricOf(cands[top.ranked.index].metrics, "melody.stepwise_ratio");
        t.topOnEligible = top.eligible;
    }
    if (off.ok() && !off.value().ranked.empty()) {
        const auto& top = off.value().ranked.front();
        t.topOff = cands[top.ranked.index].id;
        t.entropyOff = metricOf(cands[top.ranked.index].metrics, "melody.interval_entropy");
        t.stepwiseOff = metricOf(cands[top.ranked.index].metrics, "melody.stepwise_ratio");
    }
    return t;
}

// The 15 presets of the cookbook sweep (docs/lab/cookbook/sweep.py).
inline const std::vector<std::string>& cookbookPresets() {
    static const std::vector<std::string> p = {"progressive_trance", "techno", "ambient", "synthwave", "classical", "cinematic", "jazz",
                                               "progressive_rock", "piano_solo", "house", "downtempo", "boom_bap", "singer_songwriter", "funk", "bossa_nova"};
    return p;
}

}  // namespace mgtest
