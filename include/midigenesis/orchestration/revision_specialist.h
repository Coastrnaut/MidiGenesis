#pragma once
// Revision specialist role (MG-217). Contract: specs/217-mg-217-revision-specialist/contracts/revision-api.md.
// Turns findings of the independent critic (MG-216) into minimal, lock-respecting patches: for a bar-localized finding
// it regenerates only that track over only those bars with the track's planned engine and a new seed (an MGL
// regenerate_phrase transaction), dry-runs each variant on a private copy with the MG-202 lock invariant, and keeps it
// only when nothing outside the window changed, the finding's own deviation shrinks when the metric is localized
// again, and no guarded objective regresses beyond the stated tolerance. Accepted variants are compared by Pareto
// fronts over the guarded objectives (MG-274 ranking) and report exactly what changed (notes added, removed,
// modified). User intent is protected: locked material and tracks the user protects are never revised, track-wide
// findings are skipped (no minimal window), and nothing is applied without MG-202 approval. Offline, deterministic and
// bounded. Part of mg_core (ADR 0003).
// What the reviser is (research mismatch item 12): deterministic seeded regeneration, generate and test. Each variant
// re-runs the track's planned engine over the window with another seed and is kept only if the re-measured finding
// shrank; it never edits individual notes or targets the cause of a finding (located repair is not implemented). The
// finding's deviation is relative to the piece's own median for that slice kind (MG-272 localization), not to a brief
// or intent constraint. See docs/lab/design/orchestration/revision-specialist.md
// (research/paper, 4dfaf356b).
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/ranking.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr const char* kRevisionSpecialistRole = "revision_specialist";
inline constexpr std::size_t kMaxRevisionFindings = 16;
inline constexpr std::size_t kMaxRevisionCandidates = 8;
inline constexpr double kMinRevisionDistance = 0.1;

struct RevisionGuard {
    // Guarded objectives on the common 0..1 scale (MG-274). Empty = a Target objective on the registry's advisory band
    // for every metric the critic evaluated.
    std::vector<analysis::Objective> objectives;
    double maxRegression = 0.02;  // an objective may drop by at most this much (>= 0)
    std::vector<std::string> protectTracks;  // tracks the user keeps as they are
};

struct RevisionRequest {
    std::vector<std::string> findings;   // finding ids; empty = the most severe ones
    std::size_t maxFindings = 4;         // 1..16
    std::size_t candidatesPerFinding = 2;  // 1..8 accepted variants per finding; at most 4 x as many attempts
    RevisionGuard constraints;
};

struct RevisionCandidate {
    std::string id;
    std::string findingId, metric, track;
    int bar = 1, bars = 1;  // window, 1-based score bars
    std::uint64_t seed = 0;
    double deviationBefore = 0, deviationAfter = 0;
    std::map<std::string, double> objectiveBefore, objectiveAfter;  // known objective values (common scale)
    int notesAdded = 0, notesRemoved = 0, notesModified = 0;
    int front = 0;
    std::optional<double> preference;
    std::string rationale;
    mgl::Transaction transaction;
    std::string source = "offline";
};

struct RevisionRejection {
    std::string findingId;
    std::string candidate;  // "seed N" or "" for a skipped finding
    std::string reason;
};

struct RevisionError {
    std::string code;  // orch.revision.*
    std::string message;
};

struct RevisionResult {
    std::vector<RevisionCandidate> candidates;  // front asc, then preference desc, then |deviation after| asc
    std::vector<RevisionRejection> skipped;     // findings that cannot be revised, with the reason
    std::vector<RevisionRejection> rejected;    // variants that failed a check, with the reason
    std::vector<analysis::Objective> objectives;  // the guarded objectives used
    RevisionError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

RevisionResult proposeRevisions(const Snapshot& snapshot, const CriticReport& critique, const RevisionRequest& request = {}, const RoleContext& ctx = {});
ChangeRequest revisionProposal(const Snapshot& snapshot, const RevisionCandidate& candidate);

}  // namespace mg::orch
