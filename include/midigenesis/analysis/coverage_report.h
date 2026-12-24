#pragma once
// MG-3043: which parts really play, which have only a stray note and which are silent, by the bars each part sounds in.
// Contract: specs/3043-mg-3043-cap-evaluation-metrics-role-coverage-metric-eng/contracts/coverage-report.md.
// Not the song-wide instrumentation coverage; read by no CHART, range, score or gate. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct PartCoverage {
    std::string part, role;
    int notes = 0;
    int barsSounded = 0;
    std::string state;  // playing, stray or silent
};

struct RoleCoverage {
    std::string role;
    std::vector<std::string> parts;
    std::string state;  // of its best part: playing before stray before silent
};

struct CoverageReport {
    int songBars = 0;
    std::vector<PartCoverage> parts;  // score order
    int playingParts = 0, partCount = 0;
    bool full = false;
    std::vector<RoleCoverage> roles;  // score model's role order
    bool empty() const { return parts.empty(); }
};

CoverageReport coverageReport(const Composition& song);
Json coverageReportToJson(const CoverageReport& report);

}  // namespace mg::analysis
