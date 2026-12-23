#pragma once
// Canonical revision envelope (MG-320). Contract: specs/320-mg-320-canonical-revision-envelope/contracts/envelope-api.md.
// One version of a song = the canonical score (with its stable note/track IDs and nextId), the MGL plan AST or an
// explicit detached-plan state, the intent constraints and the lock summary. Each component has canonical bytes and a
// content hash (content_hash.h); the envelope object names the component hashes, and its own hash is the content hash
// of the version. The revision token adds the workspace sequence ("w1-<sequence>-<hash>") so equal content committed
// twice never compares equal as a revision (no ABA). The envelope never compiles MGL: a manual score edit that the plan
// may not reproduce marks the plan detached with a reason, keeps the edited score exactly and keeps the plan only as a
// reference. Reuses orch::lockSummaryOf / lockViolations / validateConstraints. Part of mg_core: no Qt, no I/O.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::ws {

inline constexpr int kEnvelopeFormat = 1;
inline constexpr const char* kEnvelopeSchema = "mg.revision.envelope/1";
inline constexpr std::size_t kMaxDetachReasonBytes = 2000;

enum class PlanState { None, Attached, Detached };
std::string_view planStateName(PlanState s);  // none | attached | detached (MG-319 revisions.plan_state)

struct RevisionEnvelope {
    Composition score;                               // authoritative music, stable IDs included
    PlanState planState = PlanState::None;
    std::optional<mgl::Document> plan;               // Attached: accepted plan; Detached: last plan, reference only
    std::string detachReason;                        // Detached only: 1..2000 bytes
    std::vector<orch::IntentConstraint> constraints; // sorted by id, unique, validated
    orch::LockSummary locks;                         // always equal to orch::lockSummaryOf(score)
};

// Constructors (validate; constraints are sorted).
Result<RevisionEnvelope> envelopeFromScore(Composition score, std::vector<orch::IntentConstraint> constraints = {});
Result<RevisionEnvelope> envelopeFromProject(const mgl::Project& project, std::vector<orch::IntentConstraint> constraints = {});

// Invariants (error codes ws.envelope.*): plan present iff state != None; detach reason only and required when
// Detached; constraints sorted, unique and valid; locks equal to the score's lock summary; score validates without
// errors; note IDs non-zero, unique and below nextId; track IDs unique.
Status validateEnvelope(const RevisionEnvelope& e);

struct ComponentBlob {
    BlobKind kind = BlobKind::Score;
    std::string bytes;
    std::string hash;  // contentHash(kind, bytes)
};
struct EncodedEnvelope {
    ComponentBlob score, constraints, locks, envelope;
    std::optional<ComponentBlob> plan;
    std::string contentHash() const { return envelope.hash; }
    std::vector<ComponentBlob> all() const;  // score, plan?, constraints, locks, envelope
};
// Canonical bytes: score = toJson(score).dump(); plan = mgl::toJson(plan).dump(); constraints = JSON array of
// constraintToJson in id order; locks = lockSummaryToJson; envelope = {"constraints":h,"detach_reason":s,"locks":h,
// "plan":h|null,"plan_state":s,"schema":"mg.revision.envelope/1","score":h}. Validates first.
Result<EncodedEnvelope> encodeEnvelope(const RevisionEnvelope& e);
std::string envelopeHash(const RevisionEnvelope& e);  // throws std::logic_error if invalid

// Rebuilds an envelope from its envelope bytes and a lookup of component bytes by hash. Every component's hash is
// recomputed and must match its name (ws.envelope.corrupt); decoding re-encodes and must reproduce the same bytes.
using BlobLookup = std::function<std::optional<std::string>(const std::string& hash)>;
Result<RevisionEnvelope> decodeEnvelope(std::string_view envelopeBytes, const BlobLookup& lookup);

// ---------------- revision token ----------------
struct RevisionToken {
    std::uint64_t sequence = 0;
    std::string contentHash;
    std::string str() const;  // "w1-<sequence>-<hash>"
    static Result<RevisionToken> parse(std::string_view text);
    bool operator==(const RevisionToken&) const = default;
};
RevisionToken tokenFor(const RevisionEnvelope& e, std::uint64_t sequence);

// ---------------- transitions (no compilation) ----------------
// A manual score edit: the edited score is kept exactly. Refused (ws.envelope.locked) when it changes locked material
// of `base` (orch::lockViolations). Then the studio edit's plan rule (envelopeWithScore, MG-4053): an attached plan
// becomes detached with `reason` ("manual edit" when empty) when the music changes, and the score's plan text is removed;
// the same music stays attached; a detached plan stays detached with its first reason.
Result<RevisionEnvelope> applyManualEdit(const RevisionEnvelope& base, Composition edited, std::string reason);
// Explicit (re)attachment of a plan with the score the caller compiled from it; the envelope never compiles.
Result<RevisionEnvelope> attachPlan(const RevisionEnvelope& base, const mgl::Project& compiled);
// Constraint edits keep score and plan unchanged.
Result<RevisionEnvelope> withConstraints(const RevisionEnvelope& base, std::vector<orch::IntentConstraint> constraints);

}  // namespace mg::ws
