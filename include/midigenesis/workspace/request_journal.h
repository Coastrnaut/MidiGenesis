#pragma once
// Request journal (MG-339 durable proposal receipt; extended by MG-340 and MG-341). Contract:
// specs/339-mg-339-durable-proposal-receipt/contracts/request-journal.md; decision: autocreator.md section 5 "Commit
// protocol and recovery" item 2.
// - recordReceipt stores a validated result in ONE store transaction: the proposed version's blobs, a mg.candidate/1
//   document, optional patch and (opt-in) raw response blobs, the candidate, a pending proposal, the attempt outcome
//   (completed, usage known or unknown), the task status waiting_review and a candidate.received event. The Receipt is
//   returned only after the commit succeeded, so a result is "available" only when it is durable at process level.
// - recover() marks dispatched attempts without a candidate uncertain (crash between response and commit), with their
//   tasks, one event each, idempotently. It never dispatches, retries or deletes anything.
// The journal performs no network access and never dispatches requests. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::size_t kMaxProvenanceBytes = 4000;
inline constexpr std::size_t kMaxMetricsBytes = 65536;
inline constexpr std::size_t kMaxDiagnosticCode = 64;

struct ReceiptInput {
    AttemptId attempt;
    RevisionEnvelope proposed;               // the complete proposed version (validated against the task's base)
    std::optional<std::string> patch;        // optional exact patch bytes (blob kind patch)
    std::string metrics = "{}";              // JSON object, <= 64 KiB
    std::string provenance = "{}";           // JSON object, <= 4000 bytes: role, opaque profile id, model label, seed
    Usage usage;                             // unknown stays unknown
    std::optional<std::string> rawResponse;  // stored (kind response) only when the caller passes it explicitly
};

struct Receipt {
    CandidateId candidate;
    ProposalId proposal;
    std::string candidateHash;  // content hash of the mg.candidate/1 document (candidates.result_hash)
    std::string envelopeHash;   // content hash of the proposed version
    EventId event;
};

struct RecoveryReport {
    std::vector<AttemptId> markedUncertain;
};

struct AvailableProposal {
    ProposalRecord proposal;
    CandidateRecord candidate;
    RevisionEnvelope proposed;
    std::string envelopeHash;
};

class RequestJournal {
public:
    using Clock = std::function<UtcTime()>;
    explicit RequestJournal(WorkspaceStore& store, IdGenerator& ids = processIdGenerator(), Clock clock = {});

    // Errors: ws.journal.not_found (attempt/task), ws.journal.state (attempt not dispatched), ws.journal.invalid
    // (envelope, locks against the base, provenance/metrics), ws.service.read_only, ws.envelope.*, ws.store.*.
    Result<Receipt> recordReceipt(const ReceiptInput& in);
    // A dispatched attempt whose response failed validation: attempt failed, task failed, attempt.failed event with
    // the diagnostic code only (1..64 of [a-z0-9._-]); no response body is stored.
    Status recordFailure(const AttemptId& attempt, const std::string& code, const Usage& usage);
    // Idempotent; never dispatches.
    Result<RecoveryReport> recover();
    Result<std::vector<ProposalRecord>> availableProposals(std::size_t limit);  // pending, oldest first
    Result<AvailableProposal> proposal(const ProposalId& id);                   // verified decode of the candidate

    WorkspaceStore& store() { return *store_; }

protected:
    UtcTime now() const;
    WorkspaceStore* store_;
    IdGenerator* ids_;
    Clock clock_;
};

// Canonical mg.candidate/1 document bytes for a proposed version.
std::string candidateDocument(const RevisionId& base, const TaskId& task, const std::string& envelopeHash);

}  // namespace mg::ws
