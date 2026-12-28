#pragma once
// MG-3000: which roles carry the accents, the local key of each section with its coverage, and the metre map.
// Contract: specs/3000-mg-3000-cap-evaluation-metrics-analysis-screen-eng/contracts/song-context.md.
// A report beside the metrics, not a metric; read by no CHART, range, score or gate. Part of mg_core: no Qt, no I/O.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct RoleAccents {
    std::string role;
    std::vector<std::string> tracks;
    int notes = 0, accented = 0, barsCovered = 0;
    double accentedShare = 0, coverage = 0;
};

struct KeyStretch {
    int firstBar = 0;  // 0-based here, 1-based in the JSON
    int bars = 0;
    std::string label;
    std::optional<std::string> key;  // "C major"
    std::string reason;              // when unknown: no notes, tied, no clear key, no section
};

struct MetreRun {
    int numerator = 4, denominator = 4;
    int firstBar = 0;  // 0-based here, 1-based in the JSON
    int bars = 0;
};

struct SongContext {
    int bars = 0;  // from bar 1 to the bar of the later of the last note end and the last section end
    std::vector<RoleAccents> roles;  // in order of each role's first track, roles with notes
    std::vector<KeyStretch> keys;
    double keyCoverage = 0;
    std::vector<MetreRun> metres;
    double metreCoverage = 0;
};

inline constexpr int kAccentAboveMedian = 10;  // convention, not measured with listeners

SongContext songContext(const Composition& song);
Json songContextToJson(const SongContext& context);

}  // namespace mg::analysis
