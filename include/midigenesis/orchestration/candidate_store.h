#pragma once
// Candidate storage (MG-363). Contract: specs/363-mg-363-candidate-storage/contracts/candidate-store.md.
// Every validated musical result (an accepted MG-362 ingestion result, or a verified staged proposal of a tool run) is
// persisted before it is shown: the exact candidate score as one agent version on its own draft branch (MG-329
// saveCandidate; never main), the exact canonical note patch (content-addressed blob of kind patch), and a
// content-addressed candidate record (mg.candidate/1: task, role, provider profile, model label, mock flag, base
// revision and token, candidate revision/branch/hash, result hash, patch hash, evaluation, time) indexed by one
// append-only candidate.stored event per task. Records never reference prompts, transcripts or raw responses, so a
// candidate stays listable, loadable (every hash verified) and approvable after reopen with transcript retention at
// zero. Approval is the person's MG-329 compare-and-commit against the record's base token with hash equality. Storing
// is idempotent per (task, base revision, result hash). No schema migration: revisions, branches, blobs and events only.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCandidateRecordSchema = "mg.candidate/1";
inline constexpr const char* kCandidateEventSchema = "mg.candidate.event/1";
inline constexpr const char* kCandidateStoredEvent = "candidate.stored";
inline constexpr const char* kCandidateBranchStem = "candidate/";
inline constexpr std::size_t kMaxCandidateModelBytes = 128;
inline constexpr std::size_t kMaxCandidateEventsScanned = 100000;

// MG-2518: the handoff the person approved that this result was launched under (ids and hashes only; never the old route).
struct HandoffStamp {
    std::string approval;                // "ha_" + 16 lowercase hex
    std::uint32_t assignmentVersion = 0;  // >= 1: the task's assignment version the result was launched on
    std::string scopeSha256;             // 64 lowercase hex: SHA-256 of the approved scope's canonical JSON
    bool operator==(const HandoffStamp&) const = default;
};

struct CandidateProvenance {
    std::string role;                        // 1..32
    std::string providerProfile = "offline";  // 1..64, "offline" or an opaque profile id (never a credential)
    std::string model;                       // label, <= 128 bytes: the model that was asked for
    bool mock = false;
    std::string servedModel;                 // MG-3798: the model that answered, only when it differs from `model`
    std::optional<HandoffStamp> handoff;     // MG-2518: only for a result launched after an approved handoff
    bool operator==(const CandidateProvenance&) const = default;
};

// MG-3798: `p` with the model name of the answer: kept only when it is known and differs; cut to the label length.
CandidateProvenance withServedModel(CandidateProvenance p, const std::string& served);

struct CandidateEvaluation {
    std::size_t added = 0, removed = 0, modified = 0;
    std::vector<std::string> footprint;  // coordinator Footprint::describe()
    bool metricsAvailable = false;
    // Baseline symbolic metrics (id -> value, nullopt = unknown); symbolic measures, not quality.
    std::vector<std::pair<std::string, std::optional<double>>> baseMetrics, candidateMetrics;
    bool operator==(const CandidateEvaluation&) const = default;
};

struct CandidateRecord {
    ws::TaskId task;
    CandidateProvenance provenance;
    ws::RevisionId baseRevision;
    std::string baseToken;
    ws::RevisionId candidateRevision;
    std::string candidateBranch;
    std::string candidateHash;  // envelope content hash
    std::string resultHash;     // notePatchHash
    std::string patchHash;      // blob hash (kind patch)
    CandidateEvaluation evaluation;
    ws::UtcTime createdAt;
    // MG-382: the branch the candidate was prepared for (JSON member "branch", written only when set so records stored
    // before keep their exact bytes and hashes). Approval on another branch is refused (ws.bridge.branch).
    std::optional<ws::BranchId> branch;
    // MG-2468: the person's edit of a waiting candidate names the record hash of the role's own candidate it was edited
    // from (JSON member "edited_from", written only when set so every other record keeps its exact bytes and hashes).
    std::optional<std::string> editedFrom;
    bool operator==(const CandidateRecord&) const = default;
};
Json candidateRecordToJson(const CandidateRecord& r);
Result<CandidateRecord> candidateRecordFromJson(const Json& j);  // cand.record

struct StoredCandidate {
    CandidateRecord record;
    std::string recordHash;  // blob hash (kind candidate)
    bool created = false;    // false when an identical candidate was already stored
};

struct LoadedCandidate {
    CandidateRecord record;
    std::string recordHash;
    NotePatch patch;
    ws::RevisionEnvelope envelope;  // the candidate version, hash-verified
};

CandidateEvaluation evaluateCandidate(const Composition& base, const Composition& candidate, const Footprint& footprint);

struct CandidateStoreOptions {
    // Refuse a task without a durable MG-359 task row (cand.task) and a provenance role other than the row's role
    // (cand.provenance). Session-driven storing sets it; core tests of free-standing results may leave it off.
    bool requireTaskRow = false;
    // MG-5278: stored in the same commit as a new candidate's record and event (the argument is the record hash). When it
    // fails, nothing of that commit is stored. Not called for a candidate that exists already.
    std::function<Status(ws::StoreTransaction&, const std::string& recordHash)> alsoInTransaction;
    // MG-4378: the person's AI step this result belongs to (ws::saveCandidate). Unset: the result is no answer of a step the
    // person started, and a change of AI-written notes is refused.
    std::optional<ws::PersonsStep> step{};
};
// MG-4378: true when `e` says that the song could not be written or read (a full disk, a song open read-only), false when the
// song refused the result itself. Such a refusal is an answer: the result is kept as a refused one and is not asked for again.
bool isStoringTrouble(const Error& e);

// Errors: cand.not_accepted, cand.task, cand.provenance, cand.base, ws.service.*, ws.store.*, ws.blob.*.
Result<StoredCandidate> storeIngestedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                               const CandidateProvenance& provenance, const ws::Snapshot& base,
                                               const IngestResult& accepted, ws::UtcTime at, const CandidateStoreOptions& options = {});
Result<StoredCandidate> storeStagedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                             const CandidateProvenance& provenance, const ws::Snapshot& base,
                                             const StagedCandidateCheck& verified, ws::UtcTime at, const CandidateStoreOptions& options = {});
// MG-2468 (contracts/edited-candidate.md in specs/2468-mg-2468-extends-mg-367-guided-mode): the person's edit of a
// stored candidate whose task waits for approval. `edited` is the whole edited song. The edit is checked like a role
// result (checkNotePatch over the whole song) after the lock check, saved as one person version on the original's own
// draft branch (never main or the target branch) and stored as a new record that copies the original's task, role,
// mock flag, base revision and token and names it in `editedFrom`. An edit of an edit names the same original. An edit
// equal to the original returns the original (created = false). Errors: orch.guided.not_permitted (agent or system),
// cand.edit.not_waiting (task not waiting approval, or the original rejected), cand.edit.lock, cand.edit.invalid,
// cand.base, ws.service.read_only, cand.*, ws.service.*, ws.store.*, ws.blob.*. A discard is the person's MG-509
// rejectCandidate on the edited record (candidate_rejection.h); it moves no task and writes no decision.
Result<StoredCandidate> storeEditedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const TaskActor& actor,
                                             std::string_view originalRecordHash, const Composition& edited, ws::UtcTime at);
// The task's candidates in storage order (oldest first), records hash-verified.
Result<std::vector<StoredCandidate>> listCandidates(ws::WorkspaceService& service, const ws::TaskId& task);
// MG-2524: the same records one by one, so one unreadable record does not hide the others. Each entry names the record
// hash its candidate event points to ("" when the event itself is malformed) and holds the verified candidate or the
// error that reading it gave (cand.record, cand.integrity, ws.blob.*). Errors of the whole call: reading the store or
// its events (ws.store.*).
struct CandidateRead {
    std::string recordHash;
    std::optional<StoredCandidate> candidate;
    std::optional<Error> error;
};
Result<std::vector<CandidateRead>> listCandidatesEach(ws::WorkspaceService& service, const ws::TaskId& task);
// Record, patch (blob hash and result hash) and candidate version, all verified. Errors: cand.integrity, cand.record,
// ws.blob.*, ws.workbench.hash, ws.service.*.
Result<LoadedCandidate> loadCandidate(ws::WorkspaceService& service, std::string_view recordHash);
// The person's approval of a stored candidate (MG-329 acceptStoredCandidate against the record's base token); refused
// with ws.bridge.branch when the record names another branch than the person's active one (MG-382). MG-561:
// `alsoInTransaction` (optional) is stored in the same transaction as the approved version.
Result<ws::CommitResult> approveCandidate(ws::DocumentBridge& person, const CandidateRecord& record, std::string label,
                                          const ws::TransactionHook& alsoInTransaction = {});

// MG-1072 distinctness key. Contract: specs/1072-mg-1072-variant-distinctness-reject-all-aligned/contracts/
// distinctness-and-reject-all.md. Canonical event lines, sorted bytewise and LF-joined (no trailing newline):
//   n|<track>|<channel>|<start>|<duration>|<pitch>|<velocity>   one per note
//   t|<tick>|<micros per quarter>                              one per tempo change
//   m|<bar>|<numerator>/<denominator>                          one per meter change
// <track> = stable track id (StableId) or 0-based track position (Order). With a scope: only the scope's tracks (by
// name; all when the list is empty) and, unless wholeSong, notes whose onset lies in bars fromBar..toBar (1-based,
// inclusive); tempo and meter lines always whole. Names, colours, note ids, programs, controls and metadata are ignored.
enum class TrackKeying { StableId, Order };
std::string canonicalEventLines(const Composition& c, const std::optional<IngestScope>& scope = std::nullopt,
                                TrackKeying keying = TrackKeying::StableId);
inline constexpr const char* kDistinctKeyPrefix = "ev1:";
// "ev1:" + lowercase hex SHA-256 of canonicalEventLines.
std::string distinctKey(const Composition& c, const std::optional<IngestScope>& scope = std::nullopt,
                        TrackKeying keying = TrackKeying::StableId);

// MG-1072 reject-all write: one write transaction with one MG-509 candidate.rejected event (schema mg.rejection/1:
// candidate, candidate_hash, record, actor, rationale) per target, one commit; all or none. The current disposition of
// each target is re-read inside the transaction. Errors: ws.service.read_only, ws.service.not_permitted,
// cand.reject.text, cand.reject.already, ws.store.*.
struct RejectionTarget {
    ws::RevisionId candidate;   // the candidate version
    std::string candidateHash;  // its envelope content hash
    std::string recordHash;     // MG-363 record hash ("" when unknown)
};
Status rejectCandidatesAtomically(ws::WorkspaceService& service, ws::IdGenerator& ids, const std::vector<RejectionTarget>& targets,
                                  const std::string& rationale, const ws::Actor& caller, ws::UtcTime at);

}  // namespace mg::orch
