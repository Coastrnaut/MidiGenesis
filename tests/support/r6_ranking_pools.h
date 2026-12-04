// MG-647 synthetic candidate pools with known structure for the core.r6_* ranking checks. The metric ids are registered
// metrics used as labels only; the values are synthetic numbers on the common 0..1 scale, not metric computations.
#pragma once
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/ranking.h"

namespace r6pools {

inline const std::vector<std::string>& labels() {
    static const std::vector<std::string> l = {"pitch.range_semitones", "rhythm.syncopation", "texture.polyphony_mean"};
    return l;
}

using Vals = std::vector<std::optional<double>>;

inline mg::analysis::RankCandidate cand(const std::string& id, const Vals& v) {
    mg::analysis::RankCandidate c;
    c.id = id;
    for (std::size_t k = 0; k < v.size(); ++k) {
        mg::analysis::MetricValue m;
        m.id = labels()[k];
        m.unknown = !v[k].has_value();
        m.value = v[k].value_or(0.0);
        m.raw = m.value;
        m.confidence = m.unknown ? 0.0 : 1.0;
        m.explanation = "synthetic MG-647 pool value";
        c.metrics.push_back(m);
    }
    return c;
}

inline std::vector<mg::analysis::Objective> objectives(std::size_t m, std::vector<double> w = {}) {
    std::vector<mg::analysis::Objective> o;
    for (std::size_t k = 0; k < m; ++k) {
        mg::analysis::Objective x{labels()[k], mg::analysis::ObjectiveSense::More};
        if (k < w.size()) x.weight = w[k];
        o.push_back(x);
    }
    return o;
}

inline std::string id(std::size_t i) {
    char b[8];
    std::snprintf(b, sizeof b, "c%02zu", i);
    return b;
}

// 10 candidates, both objectives equal to (i + 1) / 10: identical order.
inline std::vector<mg::analysis::RankCandidate> identicalPool() {
    std::vector<mg::analysis::RankCandidate> p;
    for (std::size_t i = 0; i < 10; ++i) p.push_back(cand(id(i), {(i + 1) / 10.0, (i + 1) / 10.0}));
    return p;
}
// 10 candidates, second objective in exactly reverse order of the first.
inline std::vector<mg::analysis::RankCandidate> reversedPool() {
    std::vector<mg::analysis::RankCandidate> p;
    for (std::size_t i = 0; i < 10; ++i) p.push_back(cand(id(i), {(i + 1) / 10.0, (10 - i) / 10.0}));
    return p;
}
// x = (0.1,0.2,0.2,0.3,0.4), y = (0.1,0.3,0.2,0.5,0.4): C 8, D 1, 1 pair tied in x only: tau-b = 7 / sqrt(90).
inline std::vector<mg::analysis::RankCandidate> tiePool() {
    const double x[] = {0.1, 0.2, 0.2, 0.3, 0.4}, y[] = {0.1, 0.3, 0.2, 0.5, 0.4};
    std::vector<mg::analysis::RankCandidate> p;
    for (std::size_t i = 0; i < 5; ++i) p.push_back(cand(id(i), {x[i], y[i]}));
    return p;
}
// 20 candidates over 2 objectives, objective 0 unknown for c00, c01, c02 and objective 1 unknown for c19.
inline std::vector<mg::analysis::RankCandidate> missingPool() {
    std::vector<mg::analysis::RankCandidate> p;
    for (std::size_t i = 0; i < 20; ++i) {
        std::optional<double> a = (i * 7 % 11) / 10.0, b = (i * 3 % 7) / 10.0;
        if (i < 3) a.reset();
        if (i == 19) b.reset();
        p.push_back(cand(id(i), {a, b}));
    }
    return p;
}

}  // namespace r6pools
