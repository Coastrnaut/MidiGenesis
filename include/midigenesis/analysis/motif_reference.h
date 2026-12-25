#pragma once
// MG-3003: which cell the development metrics measure against (the opening cell, perhaps an intro figure), and the theme
// after a leading intro with the distances of the later cells to it. A report only: the metrics are unchanged.
// Contract: specs/3003-mg-3003-cap-evaluation-metrics-metrics-motif-edit-distance-eng/contracts/analyze-motif-reference.md.
// Part of mg_core: no Qt, no I/O, offline.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

struct MotifReference {
    std::vector<std::string> tracks;  // the tracks of the development metrics' melody line
    std::optional<int> referenceBar;  // 1-based; none: no full cell
    bool referenceInIntro = false;
    std::string referenceReason;      // "no full cell"
    std::optional<int> introEndBar;   // 1-based bar after the last leading intro section; none without one
    std::optional<int> themeBar;      // 1-based; none: unknown
    bool themeIsReference = false;
    std::string themeReason;          // "no full cell", "no full cell after the intro"
    int laterCells = 0;
    std::optional<double> meanDistance;  // none when unknown or without later cells
    int exactRepeats = 0;
};

MotifReference motifReference(const Composition& song);
Json motifReferenceToJson(const MotifReference& report);

}  // namespace mg::analysis
