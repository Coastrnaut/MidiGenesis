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
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCandidateRecordSchema = "mg.candidate/1";
inline constexpr const char* kCandidateEventSchema = "mg.candidate.event/1";
inline constexpr const char* kCandidateStoredEvent = "candidate.stored";
inline constexpr const char* kCandidateBranchStem = "candidate/";
inline constexpr std::size_t kMaxCandidateModelBytes = 128;
inline constexpr std::size_t kMaxCandidateEventsScanned = 100000;

struct CandidateProvenance {
    std::string role;                        // 1..32
    std::string providerProfile = "offline";  // 1..64, "offline" or an opaque profile id (never a credential)
    std::string model;                       // label, <= 128 bytes
    bool mock = false;
    bool operator==(const CandidateProvenance&) const = default;
};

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
};

// Errors: cand.not_accepted, cand.task, cand.provenance, cand.base, ws.service.*, ws.store.*, ws.blob.*.
Result<StoredCandidate> storeIngestedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                               const CandidateProvenance& provenance, const ws::Snapshot& base,
                                               const IngestResult& accepted, ws::UtcTime at, const CandidateStoreOptions& options = {});
Result<StoredCandidate> storeStagedCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task,
                                             const CandidateProvenance& provenance, const ws::Snapshot& base,
                                             const StagedCandidateCheck& verified, ws::UtcTime at, const CandidateStoreOptions& options = {});
// The task's candidates in storage order (oldest first), records hash-verified.
Result<std::vector<StoredCandidate>> listCandidates(ws::WorkspaceService& service, const ws::TaskId& task);
// Record, patch (blob hash and result hash) and candidate version, all verified. Errors: cand.integrity, cand.record,
// ws.blob.*, ws.workbench.hash, ws.service.*.
Result<LoadedCandidate> loadCandidate(ws::WorkspaceService& service, std::string_view recordHash);
// The person's approval of a stored candidate (MG-329 acceptStoredCandidate against the record's base token); refused
// with ws.bridge.branch when the record names another branch than the person's active one (MG-382). MG-561:
// `alsoInTransaction` (optional) is stored in the same transaction as the approved version.
Result<ws::CommitResult> approveCandidate(ws::DocumentBridge& person, const CandidateRecord& record, std::string label,
                                          const ws::TransactionHook& alsoInTransaction = {});

}  // namespace mg::orch
