#pragma once
// MG-1458 (CAP-0137 AC-1): what bound two near-identical variants of one job. Contract:
// specs/1458-mg-1458-candidate-chooser-musician-present/contracts/variant-binding.md.
// Two stored variants count as nearly identical when, inside the job's work scope, at most kNearShare of their notes
// differ (by pitch, start, length or presence), or when they are the same candidate. For each such pair the binding
// constraints of the base are named, strongest first: lock (at least kLockShare of the scope's notes locked), plan field
// (the plan gives the varied track a theme, anchors or a variation of 0 there) and range (the varied track's allowed
// span is at most kNarrowSpan semitones). A plan field or a range
// must hold at least half of the scope's notes too. None found is plain information, not a warning. Computed from stored
// candidates, the song, the plan and the constraints; nothing is stored and no provider is called. Part of mg_core.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr double kNearShare = 0.10;
inline constexpr double kLockShare = 0.50;
inline constexpr int kNarrowSpan = 7;

struct BindingScope {
    std::vector<std::string> tracks;  // the varied tracks (empty = every track)
    int fromBar = 1, toBar = 1;       // 1-based inclusive
};

struct BindingInput {
    Composition base;
    std::optional<mgl::Document> plan;
    std::vector<IntentConstraint> constraints;
    BindingScope scope;
    std::vector<std::pair<int, Composition>> variants;  // (variant index, its stored song)
    std::vector<std::pair<int, std::string>> candidates;  // optional (index, record hash): the same candidate is share 0
};

struct BindingConstraint {
    std::string kind;    // lock | plan_field | range
    std::string detail;  // e.g. "14 of 16 notes in bars 5-8 are locked"
    int fromBar = 1, toBar = 1;
};

struct NearPair {
    int a = 0, b = 0;  // variant indices from 0, a < b (text() counts from 1)
    double share = 0;  // 0..1
    std::vector<BindingConstraint> bound;  // strongest first; empty = no binding constraint found
    std::string text() const;
};

// Only near-identical pairs, ascending (a, b).
std::vector<NearPair> variantBinding(const BindingInput& in);
// [{"a":1,"b":3,"share":0.05,"bound":[{"kind":"lock","detail":"...","fromBar":5,"toBar":8}]}]
Json nearPairsJson(const std::vector<NearPair>& pairs);

}  // namespace mg::orch
