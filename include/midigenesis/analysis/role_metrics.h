#pragma once
// MG-3041: every registered metric computed on each role's parts alone (`midigenesis analyze --by-role`).
// Contract: specs/3041-mg-3041-cap-evaluation-metrics-calibrated-metric-bands-eng/contracts/analyze-by-role.md.
// Values only: never read by the CHART, a range profile, a stored score or a gate. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct ListedMetric {
    std::string id;
    double value = 0, confidence = 0;
    bool unknown = false;
    std::string explanation;
};

// The entries `analyze --all` lists (without --melody-track): the registry values in registry order, each baseline
// entry as the first metric version reads it.
std::vector<ListedMetric> listedMetricValues(const Composition& song);
Json listedMetricEntry(const ListedMetric& m);  // {value, unknown, confidence, explanation}

struct RoleSong {
    std::string role;
    std::vector<std::string> parts;
    int notes = 0;
    Composition song;  // only this role's parts, with every song-level element
};

std::vector<RoleSong> roleOnlySongs(const Composition& song);  // score model's role order, roles with parts
Json roleMetricsJson(const Composition& song);                 // the byRole array

}  // namespace mg::analysis
