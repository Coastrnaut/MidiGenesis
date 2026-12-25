#pragma once
// MG-3045: how many notes start and how long notes sound, per part and per section (quarter-note beats).
// Contract: specs/3045-mg-3045-cap-evaluation-metrics-density-metric-eng/contracts/density-report.md.
// Not one of the song's density metrics; read by no CHART, range, score or gate. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct PartDensity {
    std::string part, role;
    int notes = 0;
    double notesPerBar = 0, soundingBeats = 0, soundingShare = 0;
};

struct SectionDensity {
    std::string section;
    int startBar = 0, bars = 0;
    int notes = 0;
    double notesPerBar = 0, soundingBeats = 0, soundingShare = 0;
};

struct DensityReport {
    int songBars = 0;
    double songBeats = 0;
    std::vector<PartDensity> parts;        // score order
    std::vector<SectionDensity> sections;  // stored order
    bool empty() const { return parts.empty(); }
};

DensityReport densityReport(const Composition& song);
Json densityReportToJson(const DensityReport& report);  // every number rounded to 4 decimals

}  // namespace mg::analysis
