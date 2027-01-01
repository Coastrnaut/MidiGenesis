#pragma once
// Located repair and resample revision arms for the loop (MG-682, R6-037). Contract:
// specs/682-mg-682-located-repair-and-resample-strategies-for-the-l/contracts/revision-arms.md.
// Two strategies revise a realised song that fails a located constraint, at the same evaluation budget (one round = one
// realisation plus its checks, refused rounds included): located repair re-realises only the located track in the
// located bars with a new seed (MGL transaction regenerate_phrase), resample re-realises the whole plan with a new seed
// and takes the located track from it (MG-4158: the rest of the song stays the start's).
// Every round records the constraint distance, the MG-674 brief re-check and, for located repair, the hash of every
// note outside the span before and after (a change is refused as a span leak). MG-4158: the arm starts from the song
// it is given (the person's current version, with its edits, numbers, locks and settings), never from a new realisation
// of the plan, and a candidate that changes locked music is refused. Offline engines only; part of mg_core: no Qt, no
// I/O, no threads.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/key_recheck_rule.h"  // MG-4237

namespace mg::orch {

inline constexpr const char* kRevisionArmSchema = "midigenesis.r6.revision_arm.v1";
inline constexpr int kMaxArmRounds = 8;

enum class RevisionArm { LocatedRepair, Resample };
std::string revisionArmName(RevisionArm a);  // located_repair | resample

struct LocatedConstraint {
    std::string track;
    int fromBar = 1, toBar = 1;  // MGL bars, 1 <= from <= to
    std::string kind;            // max_pitch | min_pitch | note_count
    int bound = 127;             // pitch kinds
    int lo = 0, hi = 0;          // note_count
};

// Offending notes of the track that belong to the span (MG-5404, core/owned_bars.h: an early first note counts in the bar it opens) (pitch kinds) or the distance of the onset count to lo..hi.
// Errors: revision.bad_constraint (unknown kind, bad bars or bounds), revision.timeline (the plan has no timeline).
Result<int> constraintDistance(const LocatedConstraint& c, const mgl::Document& plan, const Composition& song);

// sha256 over every note (start, duration, pitch, velocity, articulation, locked, motif id; the stable id excluded) of
// every other track and of the located track outside the span (the same rule), in a fixed order.
Result<std::string> spanHash(const LocatedConstraint& c, const mgl::Document& plan, const Composition& song);

struct ArmOptions {
    int rounds = kMaxArmRounds;        // the budget: 1..8 evaluations
    std::uint64_t seedBase = 1000;     // round r uses seedBase + r (MG-4158: the start is the given song)
    bool stopOnSatisfied = false;      // comparisons keep it off so both arms spend the full budget
    std::optional<analysis::AdherenceTargets> brief;  // MG-674 re-check against the start
    KeyRecheckRule keyRecheck = KeyRecheckRule::EstimateV1;  // MG-4237: the key rule of that re-check (default estimate_v1)
    // Tests only: may alter a candidate after realisation and before the checks (plants a leak or a broken brief).
    std::function<void(Composition&)> candidateHook;
};
std::optional<std::string> validateArmOptions(const ArmOptions& o);  // reason, or nullopt when valid

struct ArmRound {
    int index = 1;
    std::uint64_t seed = 0;
    int distance = -1;          // -1 when the round was refused before measuring
    bool satisfied = false, accepted = false;
    std::string refusal;        // "" | tx:<code> | compile:<code> | span_leak | part_leak | locked | recheck_broken
    Json recheck;               // RecheckResult::toJson() or null without a brief
    std::string hashBefore, hashAfter;  // located repair only
    std::string hint;           // MG-4237, never serialised: RecheckResult::hint of a round refused only for the key
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: in the part this round wrote; in json() only when there are any
};

struct ArmRecord {
    std::string arm, caseId;
    int budget = 0, roundsRun = 0, evaluations = 0, unusedRounds = 0;
    int initialDistance = 0, finalDistance = 0;
    bool satisfied = false;
    std::string refused;        // arm-level: not_located:<code> (no round run)
    std::vector<ArmRound> rounds;
    std::vector<int> curve;     // best distance after each round
    // MG-2720: the best accepted project (the start when no round was accepted); always set on success. Not serialised:
    // json() is unchanged.
    std::optional<mgl::Project> best;
    Json json() const;
};

// Runs one arm from `start` (MG-4158): start.plan is the plan, start.score the song the rounds revise; the initial
// distance and the brief re-check are measured on start.score. Located repair changes only the located bars of the
// located track; resample takes the whole located track (its unlocked notes) from the plan realised at the round's seed
// with the start's pad and bass guard (MG-1544), so every other track, the settings and the locks stay the start's
// (refused as part_leak otherwise). A candidate whose music breaks a lock of the start is refused as locked.
// Errors: revision.bad_options, revision.bad_constraint, revision.timeline, revision.start_mismatch (the plan has no such
// track, or its resolution, tempos or metres differ from the start's time map).
Result<ArmRecord> runArm(RevisionArm arm, const std::string& caseId, const mgl::Project& start, const LocatedConstraint& c,
                         const ArmOptions& options = {});

// MG-2720: the JSON form of a located constraint: {"track", "from_bar", "to_bar", "kind", "bound"} for the pitch kinds,
// {"track", "from_bar", "to_bar", "kind", "lo", "hi"} for note_count. Shape only (an object, the named fields with the
// right types, no other field); the values are checked by constraintDistance. Errors: revision.constraint_json.
Result<LocatedConstraint> locatedConstraintFromJson(const Json& j);

// Errors: revision.budget_mismatch (budgets or evaluations differ), revision.case_mismatch.
Result<Json> compareArms(const ArmRecord& a, const ArmRecord& b);

}  // namespace mg::orch
