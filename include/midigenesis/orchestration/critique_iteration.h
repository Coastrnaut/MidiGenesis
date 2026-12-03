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
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/independent_critic.h"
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
    std::string model;
    int maxProviderCalls = 2;           // 0..8 for the whole iteration
    std::int64_t maxOutputTokens = 2048;  // 0..16384 for the whole iteration
    std::int64_t maxMillis = 0;         // 0..600000; 0 = no time limit (offline runs are bounded by rounds)
    std::uint64_t seed = 1;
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
    mgl::Transaction transaction;
    bool accepted = false;
    std::string reason;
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
    bool ok() const { return error.empty(); }
};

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
