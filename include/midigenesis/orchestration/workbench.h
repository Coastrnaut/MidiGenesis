#pragma once
// Composer workbench core (MG-293). Contract: specs/293-mg-293-composer-workbench/contracts/workbench.md.
// The Qt studio panel shows the MGL plan stored with the open piece, offers offline role proposals (typed MGL
// transactions, MG-159), compares a proposal on a copy (semantic diff plus independent-critic summaries), lets the
// composer revise its operations and approves exactly the previewed candidate. Every decision lives here:
//   - the plan is stored as canonical MGL text in Composition::metadata["mgl.plan"], so one composition snapshot
//     (the studio undo step) restores plan and piece together;
//   - the fingerprint is the MG-159 revision of (stored plan, piece);
//   - proposals are trial-applied and only offered when they apply cleanly (locked material is never targeted);
//   - an approval needs a successful preview of the same transaction against the current fingerprint, and the lock
//     digest (locked tracks, notes, chords, sections and plan lock ranges) must be unchanged.
// Offline and deterministic: no provider, no network, no I/O. Part of mg_core (ADR 0003): no Qt.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"

namespace mg::orch::wb {

inline constexpr const char* kPlanMetadataKey = "mgl.plan";
inline constexpr std::size_t kMaxProposals = 8;
inline constexpr std::size_t kCriticTop = 3;

// ---------------- plan storage, fingerprint, locks ----------------

struct PlanState {
    bool hasPlan = false;                       // metadata key present
    std::optional<mgl::Project> project;        // set when the stored plan parses (score = the composition itself)
    std::vector<mgl::Diagnostic> diagnostics;   // parse diagnostics of a stored plan that does not load
};
PlanState planState(const Composition& c);

// The project's score with metadata["mgl.plan"] set to the canonical text of the project's plan.
// Throws std::logic_error if the plan cannot be printed (never for plans produced by the MGL parser).
Composition withPlan(const mgl::Project& p);

// MG-159 revision of (stored plan, composition); "r1-noplan-<sha256 of the composition JSON>" without a loadable plan.
std::string fingerprint(const Composition& c);

// Canonical JSON (and its SHA-256 in lockDigest) of all locked material: locked tracks (whole track), locked notes of
// unlocked tracks, locked chord events, locked sections and the stored plan's harmony lock ranges with their chords.
// MG-3933: with region locks also `regions` (their summary keys), and with locked sections or region locks `bars`: what these
// protect of the notes, controllers and chords in their range. A song without them keeps the text it had before.
std::string lockSnapshot(const Composition& c);
std::string lockDigest(const Composition& c);

struct LoadResult {
    std::optional<Composition> composition;  // compiled piece with the plan stored; set iff no error diagnostics
    std::vector<mgl::Diagnostic> diagnostics;
    std::vector<gen::PadBassRepair> padBassRepairs;  // MG-1544: only with the pad and bass guard
    std::vector<gen::EngineSwap> engineSwaps;        // MG-4274: parts that another engine wrote, or that are silent
    bool ok() const { return composition.has_value(); }
};
// Parses `text` (MGL text or JSON), compiles it with `seed` over `current` when `current` holds locks (locks kept or
// refused by the compiler), and stores the plan. Never modifies `current`.
// guardPadBass (MG-1544): the pad and bass guard; unset = the setting stored with `current`. A value is stored with the song.
LoadResult loadPlan(std::string_view text, std::uint64_t seed, const Composition* current = nullptr,
                    std::optional<bool> guardPadBass = std::nullopt);

// MG-1109: the refusal the studio plan path gives a failed load (src/cli/studio_plan.cpp preview(), and the scoped paid
// route of mg_evidence, which copies the code verbatim into refusal_code): ws.service.locked when an error diagnostic's
// code names locked material (contains ".locked"), naming the first such diagnostic; otherwise ws.plan.invalid naming the
// first error. Both messages end "; nothing was written". Call only when !r.ok().
Error planPathRefusal(const LoadResult& r);

// ---------------- proposals ----------------

struct Proposal {
    std::string id;        // "p1", "p2", ...
    std::string role;      // built-in role profile id
    std::string title;
    std::string rationale;
    Provenance provenance; // always Offline in this feature: "offline algorithmic (no model)"
    mgl::Transaction transaction;
};

struct ProposalSet {
    std::vector<Proposal> proposals;  // <= kMaxProposals, deterministic for (composition, seed)
    std::string note;                 // why the set is empty or short
};
// Roles: harmony_specialist, expression_specialist, rhythm_specialist, revision_specialist (see spec Clarifications).
ProposalSet offlineProposals(const Composition& c, std::uint64_t seed = 1);

std::string transactionDigest(const mgl::Transaction& t);  // SHA-256 of transactionToJson(t).dump()

// ---------------- revise ----------------

struct OpRevision {
    std::size_t op = 0;
    bool remove = false;
    std::optional<int> bar;                              // revise_chord
    std::optional<std::vector<std::string>> chords;      // revise_chord (non-empty)
    std::optional<int> velocityOffset, transpose, program; // adjust_track
    std::optional<bool> mute;                            // adjust_track
    std::optional<std::uint64_t> seed;                   // regenerate_phrase
};
// Errors: workbench.revise.bad_op (index), workbench.revise.not_applicable (field does not fit the op kind or nothing
// to change), workbench.revise.range (value out of range). Unchanged on error. Lock checks happen at preview.
Status revise(Proposal& p, const OpRevision& r);

// ---------------- compare / approve ----------------

struct CriticSummary {
    std::size_t findings = 0;
    std::vector<std::string> top;  // first kCriticTop finding texts
    std::string basis;
    std::string error;             // critic error (e.g. empty score)
};
CriticSummary criticSummary(const Composition& c);

struct Preview {
    bool ok = false;
    std::string proposalId;
    std::string txDigest;
    std::string beforeRevision, afterRevision;  // fingerprints of current and candidate
    mgl::ScoreDiff diff;
    std::optional<Composition> candidate;       // set iff ok
    CriticSummary currentCritic, candidateCritic;
    std::vector<mgl::Diagnostic> diagnostics;   // refusals (mgl.tx.*, workbench.no_plan, workbench.empty_proposal)
    std::vector<gen::EngineSwap> engineSwaps;   // MG-4278: parts of the candidate that another engine wrote, or that are silent
};
// Applies the proposal to a copy; never modifies `current`. Critic summaries only when `withCritic`.
Preview preview(const Composition& current, const Proposal& p, bool withCritic = true);

// The composition an approval installs. Errors: workbench.no_preview, workbench.refused_preview,
// workbench.stale_preview (fingerprint or transaction changed since the preview), workbench.lock_changed.
Result<Composition> approvedComposition(const Composition& current, const Proposal& p, const std::optional<Preview>& pv);

}  // namespace mg::orch::wb
