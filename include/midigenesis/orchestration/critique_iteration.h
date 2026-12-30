#pragma once
// Critique iteration (MG-219). Contract: specs/219-mg-219-critique-iteration/contracts/iteration-api.md.
// A bounded critique -> revise loop on a private copy of a snapshot: each round measures the candidate with the
// independent critic (MG-216), asks the revision specialist (MG-217) for minimal patches for the findings, applies the
// best patch privately, measures again and accepts it only when the finding load (sum of |deviation| over the critic's
// findings) drops by at least the margin without more findings; otherwise the round is rejected and the candidate rolls
// back. The loop stops at the first of: the round limit, stagnation (patience consecutive rejected rounds), no
// finding, no revision candidate, the provider call or token budget (when a provider is configured), the time budget
// or cancellation. Every round is recorded with before/after measurements and content revisions. Any accepted round is
// a rollback point: `iterationProposal` turns the accepted patches up to it into one MG-202 transaction that reproduces
// it; nothing reaches the score without user approval. Improvements are measured symbolic deltas on registered metrics,
// not listening results or quality judgments. Part of mg_core (ADR 0003).
// The patches are the revision specialist's deterministic seeded regenerations (generate and test, not located note
// repair): a round improves only what another seed of the same engine happens to produce.
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/key_recheck_rule.h"  // MG-4237
#include "midigenesis/orchestration/revision_specialist.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr int kMaxIterationRounds = 8;

struct IterationOptions {
    int maxRounds = 3;                  // 1..8
    double margin = 0.01;               // accepted when load_after <= load_before - margin; finite, >= 0
    int patience = 1;                   // 1..3 consecutive rejected rounds -> stagnation
    CriticOptions critic;               // MG-216 options used every round
    RevisionRequest revision;           // MG-217 request; candidatesPerFinding 1..8
    ai::ModelProvider* provider = nullptr;  // null = offline; used only for the critic's optional commentary
    ai::PrivateMarksSource privateMarks;    // MG-4338: of the snapshot's song; without it no request passes the shared chain
    std::string model;
    int maxProviderCalls = 2;           // 0..8 for the whole iteration
    std::int64_t maxOutputTokens = 2048;  // 0..16384 for the whole iteration
    std::int64_t maxMillis = 0;         // 0..600000; 0 = no time limit (offline runs are bounded by rounds)
    std::uint64_t seed = 1;
    // MG-674 (R6-017): the brief whose satisfied constraints every round must keep (re-check gate); unset = no re-check.
    std::optional<analysis::AdherenceTargets> brief;
    // MG-2379 opt-in policies (specs/2379-mg-2379-extends-mg-219-critique-iteration); the defaults keep MG-219 exactly.
    int maxCollateralNotes = -1;        // -1 off, 0..10000: notes changed outside the finding's bars and track
    double newFindingSeverity = -1.0;   // -1 off, 0..1: a new finding at or above this severity rejects the round
    bool keepObligations = false;       // findings resolved by accepted rounds may not come back
    bool recordPareto = false;          // record whether the used candidate is non-dominated among the round's candidates
    // MG-4237: the key rule of the brief re-check (default estimate_v1, the MG-674/MG-1054 rule; new callers name
    // scale_share_v2).
    KeyRecheckRule keyRecheck = KeyRecheckRule::EstimateV1;
    // Tests only: may replace a round's proposals before the best one is taken (plants a candidate; never recorded).
    std::function<void(RevisionResult&)> candidateHook;
};
std::optional<std::string> validateIterationOptions(const IterationOptions& options);

enum class IterationStop { None, MaxRounds, Stagnation, NoFindings, NoCandidate, Budget, Time, Cancelled };
std::string iterationStopName(IterationStop s);  // none | max_rounds | stagnation | no_findings | no_candidate | budget | time | cancelled

struct IterationMeasure {
    std::size_t findings = 0;
    double load = 0;            // sum of |deviation| over the critic's findings
    std::size_t unknowns = 0;
    std::string revision;       // mgl::revisionOf of the measured project
};
double findingLoad(const CriticReport& report);

struct IterationRound {
    int index = 1;  // 1-based
    IterationMeasure before, after;
    std::string findingId, metric, track;
    int bar = 1, bars = 1;
    std::uint64_t seed = 0;
    double deviationBefore = 0, deviationAfter = 0;
    std::map<std::string, double> objectiveBefore, objectiveAfter;
    int notesAdded = 0, notesRemoved = 0, notesModified = 0;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: in this round's new notes; written to JSON only when there are any
    mgl::Transaction transaction;
    bool accepted = false;
    std::string reason;
    Json recheck;  // MG-674: RecheckResult::toJson() of the round's candidate (null without a brief)
    // MG-2379 (written to JSON only while the policy is on)
    int collateral = -1;                   // notes changed outside the finding; -1 = not measured
    std::vector<std::string> newFindings;  // finding keys new after the round (severity policy on)
    std::optional<bool> paretoNonDominated;
    int paretoCompared = 0;
};

// MG-2379: a finding resolved by an accepted round (obligation policy).
struct IterationObligation {
    std::string finding;  // iterationFindingKey
    int round = 0;
};

struct IterationResult {
    std::vector<IterationRound> rounds;
    std::vector<int> acceptedRounds;  // indices of accepted rounds
    IterationStop stop = IterationStop::None;
    std::string stopDetail;
    IterationMeasure initial, final;
    int providerCalls = 0;
    std::int64_t outputTokens = 0;
    std::string basis;   // honest statement of what the measurements mean
    std::string error;   // orch.iter.bad_request
    std::vector<Provenance> provenance;  // one per critique
    std::uint64_t baseSequence = 0;
    std::string baseRevision;
    std::vector<IterationObligation> obligations;  // MG-2379, in round order
    bool obligationsRecorded = false;
    bool newFindingsRecorded = false;  // MG-2379: the severity policy was on
    bool ok() const { return error.empty(); }
};

// ---------------- MG-2379 policies ----------------
// Contract: specs/2379-mg-2379-extends-mg-219-critique-iteration/contracts/iteration-policies.md.
std::string iterationFindingKey(const CriticFinding& f);  // metric|track|bar|bars
struct RoundDecisionInput {
    const CriticReport* before = nullptr;
    const CriticReport* after = nullptr;
    IterationMeasure beforeMeasure, afterMeasure;
    double margin = 0.0;
    std::string brokenBrief;   // MG-674 re-check: the broken fields ("" = kept)
    int collateral = -1;       // measured collateral notes (-1 = not measured)
    int maxCollateralNotes = -1;
    double newFindingSeverity = -1.0;
    const std::vector<IterationObligation>* obligations = nullptr;  // null = policy off
};
struct RoundDecision {
    bool accepted = false;
    std::string reason;
    std::vector<std::string> newFindings;  // with the severity policy on
    std::vector<std::string> resolved;     // keys present before and absent after
};
// Pure; order: brief re-check, collateral bound, new finding, prior obligation, then the MG-219 load and margin rule
// (whose reason texts are unchanged). Reads measured reports only, never commentary.
RoundDecision decideIterationRound(const RoundDecisionInput& in);
// Notes (by id) added, removed or modified whose start lies outside the finding's bars [bar, bar+bars) (1-based) or,
// for a track finding (track != ""), on another track.
int iterationCollateralNotes(const Composition& before, const Composition& after, const std::string& track, int bar, int bars);
// Lower is better; compares the names both carry. `chosen` is dominated when some other entry is no worse on every
// common name and better on one.
bool paretoNonDominated(const std::map<std::string, double>& chosen, const std::vector<std::map<std::string, double>>& all);
// The earliest accepted round whose after-load equals the final load to 6 decimals; nullopt without accepted rounds.
std::optional<int> minimalCandidateRound(const IterationResult& result);

// ---------------- MG-674 (R6-017) brief-constraint re-check gate ----------------
// Contract: specs/674-mg-674-brief-constraint-re-check-gate/contracts/recheck-and-decisions.md. Before a revision is
// committed, every brief field the song satisfied before it (tempo, metre, key, length, sections; the MG-668 adherence
// instrument's score rules, the brief targets in the plan's place) is measured again on the revised song; a field
// satisfied before and not after breaks the gate. Fields not satisfied before are never protected.
inline constexpr const char* kRecheckBrokenCode = "orch.recheck.broken";
struct BriefFieldStatus {
    std::string field;   // tempo | metre | key | length | sections
    std::string status;  // kept | broken | unsatisfied_before | fixed | not_stated | kept_estimate_flipped (MG-4237, key only)
    std::string requested, before, after;  // the instrument's texts
};
struct RecheckResult {
    std::vector<BriefFieldStatus> fields;  // fixed order tempo, metre, key, length, sections
    std::vector<std::string> broken;       // same order
    // MG-4237: set only when the estimate left the asked key under ScaleShareV2 (data-model.md KeyCheck); null otherwise.
    Json keyCheck;
    std::vector<std::string> warnings;     // MG-4237: one line when a flipped estimate was kept
    // MG-4237, never serialised: under EstimateV1, when the key field broke only because the estimate left the asked
    // key and scale_share_v2 would keep it, one line for the person naming --key-recheck scale-share-v2; "" otherwise.
    std::string hint;
    bool refused() const { return !broken.empty(); }
    std::string message() const;           // "the revision breaks satisfied brief constraint(s): tempo, key; nothing was committed"
    // {fields:[{field,status,requested,before,after}], broken:[...], refused}; MG-4237 adds key_check and warnings only when set.
    Json toJson() const;
};
// Errors: adherence.bad_request (the instrument refuses the brief's sections).
Result<RecheckResult> recheckBriefConstraints(const analysis::AdherenceTargets& brief, const Composition& before, const Composition& after,
                                              KeyRecheckRule rule = KeyRecheckRule::EstimateV1);
// The gate: ok, or kRecheckBrokenCode with message() when the revision breaks a satisfied field.
Status recheckGate(const analysis::AdherenceTargets& brief, const Composition& before, const Composition& after,
                   KeyRecheckRule rule = KeyRecheckRule::EstimateV1);

IterationResult iterateCritique(const Snapshot& snapshot, const IterationOptions& options = {}, const std::atomic<bool>* cancel = nullptr);

struct IterationProposal {
    std::optional<ChangeRequest> request;
    std::string error;  // orch.iter.bad_round | orch.iter.not_reproducible
};
// One MG-202 transaction (author revision_specialist) with the operations of the accepted rounds up to `round`, in
// order; its dry run on `snapshot` must reproduce the recorded revision of that round.
IterationProposal iterationProposal(const Snapshot& snapshot, const IterationResult& result, int round);

Json iterationResultToJson(const IterationResult& result);

}  // namespace mg::orch
