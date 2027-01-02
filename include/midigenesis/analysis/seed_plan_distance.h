#pragma once
// MG-2309 (extends MG-085 originality screening, source R8-036): between-seed and between-plan song distances for the seed
// variation report (`studio analyze seeds --compare`). Every song of every plan gets the transposition-tolerant invariant
// fingerprint of MG-270 (units of 4 steps, top line per pitched track); each pair of songs gets the fingerprint distance
// (1 - Jaccard). Pairs of two seeds of the same plan are between_seed, pairs of one song of each of two plans are
// between_plan. A pair whose fingerprint cannot be made is unknown: its distance is null and it never enters a mean.
// Melodic material only; no quality or originality judgement. Not a registered metric and not a CHART input. Qt-free, no I/O.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

// One plan realised with seeds 1..N: one song per seed, in seed order.
struct PlanSongs {
    std::string file;    // last path component only
    std::string sha256;  // of the plan file
    std::vector<std::uint64_t> seeds;
    std::vector<Composition> songs;
};

inline constexpr int kMaxComparedSongs = 64;  // plans x seeds
inline constexpr const char* kSeedPlanDistanceStatement =
    "Compares melodic material only (transposition-tolerant fingerprints of the top lines); says nothing about quality or "
    "about originality against other music.";

// Errors: analysis.seeds.compare (fewer than 2 plans, seed lists that differ or do not match the songs, more than
// kMaxComparedSongs songs). Output: data-model.md of specs/2309-mg-2309-extends-mg-085-originality-screening.
Result<Json> seedPlanDistanceJson(const std::vector<PlanSongs>& plans);

}  // namespace mg::analysis
