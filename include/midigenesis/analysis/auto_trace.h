#pragma once
// MG-922 (Round 7 G4): the E29 trace of one autonomous run, built from the decision records `studio auto log` prints
// (records[].step with kind "check" and an evaluation), in C++ instead of scripts/experiments/e29 (summary, best_trace,
// share, auc, first_full, stop_index with rule D, plan_level):
//  - per evaluation: revision, note_share (share of satisfied brief.key and chord_fit.* checks; null with none),
//    note_failed, failed, plan_ok (brief.tempo, metre, length, sections all satisfied), objective
//    (satisfied_hard, -failed_distance), guard_flagged;
//  - the best-so-far trace over evaluations 1..budget by the loop's lexicographic objective, padded with the last best
//    (a constant curve stays constant), with share (null note_share counts 0.0), anytime AUC (plain left-to-right mean,
//    null with no evaluation), first_full (1-based, null when never 1.0) and the evaluation at which E29's stop rule D
//    fires (patience 2, margin 0.01, at most 8, or the first full share);
//  - by_construction labels: plan_ok_at_first (E29's plan_level_by_construction input).
// autoTraceCensus() reports E29's seed-sensitivity census over several runs of one brief (the distinct single-pass
// shares; seed_sensitive when more than one) and the repair-vs-resample label of each run against the first
// (by_construction when the revision sequences are equal, contrast otherwise). Qt-free, offline.
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::analysis {

inline constexpr const char* kAutoTraceSchema = "mg.auto_trace/1";
inline constexpr int kAutoTraceBudget = 12;  // e29 BUDGET

Json autoTrace(const Json& records, int budget = kAutoTraceBudget);
Json autoTraceCensus(const std::vector<std::pair<long long, Json>>& traces);

}  // namespace mg::analysis
