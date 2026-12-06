#pragma once
// MG-711 (R6-137) shared helpers of the property-harness checks: the test-only metrics (a correct interval metric and
// the planted bug that reads absolute pitch) and file helpers. Qt-free, offline.
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metamorphic_harness.h"

namespace pbttest {

inline int failures = 0;
inline void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

inline bool pitchedTrack(const mg::Track& t) { return t.channel != 9 && t.role != mg::TrackRole::Drums && t.role != mg::TrackRole::Percussion; }

inline mg::analysis::MetricRelation invariantUnderTranspose() {
    mg::analysis::MetricRelation d;
    d.relation = "transpose";
    d.kind = "invariant";
    d.tolerance = 1e-9;
    d.reason = "test declaration: invariant under transposition";
    return d;
}

// Planted bug (test only): mean absolute pitch of all pitched notes, declared transposition-invariant.
inline mg::analysis::pbt::MetricUnderTest plantedBug() {
    mg::analysis::pbt::MetricUnderTest m;
    m.id = "test.planted_mean_pitch";
    m.decl = invariantUnderTranspose();
    m.fn = [](const mg::Composition& c) -> std::optional<double> {
        double s = 0;
        int n = 0;
        for (const auto& t : c.tracks)
            if (pitchedTrack(t))
                for (const auto& x : t.notes) { s += x.pitch; ++n; }
        if (n == 0) return std::nullopt;
        return s / n;
    };
    return m;
}

// Correct metric (test only): mean absolute interval between consecutive notes of every pitched track.
inline mg::analysis::pbt::MetricUnderTest correctIntervals() {
    mg::analysis::pbt::MetricUnderTest m;
    m.id = "test.mean_abs_interval";
    m.decl = invariantUnderTranspose();
    m.fn = [](const mg::Composition& c) -> std::optional<double> {
        double s = 0;
        int n = 0;
        for (const auto& t : c.tracks) {
            if (!pitchedTrack(t)) continue;
            for (std::size_t i = 1; i < t.notes.size(); ++i) { s += std::abs(t.notes[i].pitch - t.notes[i - 1].pitch); ++n; }
        }
        if (n == 0) return std::nullopt;
        return s / n;
    };
    return m;
}

inline std::string readFile(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}
inline std::string noCr(const std::string& s) {
    std::string out;
    for (char c : s)
        if (c != '\r') out += c;
    return out;
}
inline bool writeFile(const std::filesystem::path& p, const std::string& bytes) {
    std::ofstream f(p, std::ios::binary);
    f << bytes;
    return static_cast<bool>(f);
}

inline mg::analysis::pbt::RunConfig plantedConfig() {
    mg::analysis::pbt::RunConfig cfg;
    cfg.seed = mg::analysis::pbt::kDefaultSeed;
    cfg.cases = 200;
    return cfg;
}

}  // namespace pbttest
