#pragma once
// MG-1439: rank candidate songs by the distance between their per-bar tonal tension (MG-262 tonalTensionCurve) and a
// drawn per-bar curve, and report the per-bar correlation between tension and note density (onsets per bar) for each
// candidate and pooled, labelled "not a quality measure". A distance to a drawn curve, not a quality judgement; the
// ranking claims no musical improvement. Read-only, deterministic, offline, Qt-free. Contract:
// specs/1439-mg-1439-auto-refine-loop-musician-present/contracts/tension-rank.md.
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kTensionRankSchema = "midigenesis.tension_rank/1";
inline constexpr std::size_t kMaxTensionCurveBars = 512;
inline constexpr std::size_t kMaxTensionCandidates = 32;
inline constexpr const char* kNotAQualityMeasure = "not a quality measure";

struct Correlation {
    std::optional<double> value;  // Pearson r; nullopt = undefined
    std::string reason;           // why undefined ("" when defined)
};

struct TensionRankRow {
    std::string id;                               // the candidate's file name
    int rank = 0;                                 // 1-based; 0 = unranked (JSON null)
    std::optional<double> distance;               // mean |curve - tension| over the bars used
    int barsUsed = 0;
    int barsUnmeasured = 0;
    std::vector<std::optional<double>> tension;   // per curve bar; nullopt = no pitched notes
    Correlation densityCorrelation;               // tension vs onsets per bar over the bars used
    std::string reason;                           // unranked only
};

struct TensionRanking {
    std::vector<double> curve;
    std::vector<TensionRankRow> rows;  // ranked (closest first, ties in input order), then unranked
    Correlation pooledCorrelation;     // over every ranked candidate's bars used
};

// Pearson r of paired values; undefined with fewer than 3 pairs or no variation in either list.
Correlation pearson(const std::vector<double>& a, const std::vector<double>& b);

// `candidates`: (id, song) pairs, ids unique per call; the caller checks the limits.
TensionRanking rankByTensionCurve(const std::vector<double>& curve, const std::vector<std::pair<std::string, const Composition*>>& candidates);

Json tensionRankJson(const TensionRanking& r);

}  // namespace mg::analysis
