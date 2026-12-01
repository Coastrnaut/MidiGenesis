# Contract: request journal, receipt part (MG-339)

```cpp
namespace mg::ws {
struct ReceiptInput {
    AttemptId attempt;
    RevisionEnvelope proposed;              // complete proposed version (validated: envelope invariants, locks of the base)
    std::optional<std::string> patch;       // optional exact patch bytes (blob kind patch)
    std::string metrics = "{}";             // JSON object, <= 65536 bytes
    std::string provenance;                 // JSON object, <= 4000 bytes (role, profile id, model label, seed)
    Usage usage;                            // unknown stays unknown
    std::optional<std::string> rawResponse; // stored as a response blob only when passed explicitly
};
struct Receipt { CandidateId candidate; ProposalId proposal; std::string candidateHash, envelopeHash; EventId event; };
struct RecoveryReport { std::vector<AttemptId> markedUncertain; };
struct AvailableProposal { ProposalRecord proposal; CandidateRecord candidate; RevisionEnvelope proposed; std::string envelopeHash; };
class RequestJournal {
public:
    using Clock = std::function<UtcTime()>;
    explicit RequestJournal(WorkspaceStore& store, IdGenerator& ids = processIdGenerator(), Clock clock = {});
    Result<Receipt> recordReceipt(const ReceiptInput& in);       // ws.journal.state|invalid|not_found, ws.envelope.*, ws.store.*
    Status recordFailure(const AttemptId& a, std::string code, Usage usage);  // code 1..64 [a-z0-9._-]
    Result<RecoveryReport> recover();                            // idempotent, never dispatches
    Result<std::vector<ProposalRecord>> availableProposals(std::size_t limit);  // pending, oldest first
    Result<AvailableProposal> proposal(const ProposalId& id);    // verified decode
};
}
```

Events: `candidate.received` (subject candidate), `attempt.failed` (subject attempt, payload code), `attempt.uncertain`
(subject attempt).

Child tool: `workspace_crash_child <db> <scenario>` prints `READY <scenario> <json>` then blocks on stdin; scenarios
`receipt-before-commit`, `receipt-after-commit`.
