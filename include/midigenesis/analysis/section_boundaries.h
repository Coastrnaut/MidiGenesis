#pragma once
// MG-2992: every section with its plan label and the bar where the notes really change, or "unknown". The changes come from the
// notes alone (which parts play and how much, bar by bar); labels, plan, markers and metadata are never read for them.
// Contract: specs/2992-mg-2992-cap-arrangement-structure-form-analysis-eng/contracts/song-sections.md. Qt-free, read-only.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr int kBoundaryReachBars = 1;  // a change belongs to a section that starts at most this many bars away

struct SectionBoundary {
    std::string label;
    int plannedBar = 1;  // 1-based
    int bars = 0;
    int boundaryBar = 0;  // 1-based; only when known
    bool known = false;
    std::string reason;  // no_notes | no_change_near; empty when known
    bool operator==(const SectionBoundary&) const = default;
};

struct SectionBoundaryReport {
    std::string outcome;  // all_found | some_unknown | no_sections
    std::vector<SectionBoundary> sections;
    std::vector<int> changes;         // 1-based bars, ascending; the first sounding bar is the first change
    std::vector<int> unnamedChanges;  // changes that no section took
};

// The bars (1-based) where the notes change. Reads the time map and the notes of the parts that are not muted, nothing else.
std::vector<int> noteChanges(const Composition& song);
SectionBoundaryReport sectionBoundaries(const Composition& song);
// Codes: sections.missing, .label, .boundary, .unknown, .changes, .outcome; the message names the section.
Status verifySectionBoundaries(const SectionBoundaryReport& report, const Composition& song);
Json sectionBoundariesJson(const SectionBoundaryReport& report);

}  // namespace mg::analysis
