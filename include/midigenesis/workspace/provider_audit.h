#pragma once
// Provider audit persistence (MG-490). Contract: specs/490-mg-490-audit-persistence/contracts/provider-audit.md.
// One append-only workspace row (migration 0003) per provider exchange with the MG-180 fields - provider and model,
// request-schema/request/response hashes, tool names, redacted request id, stop reason, outcome, failure, usage - plus
// session, role, profile id and the MG-485 attempt. No transcript field exists: prompts, answers, tool arguments,
// credentials, e-mail and paths are never stored. An entry can be linked once to the exact musical result: the
// content-addressed result blob (which must be stored), optionally the candidate and the committed revision. Part of
// mg_core: no Qt, no network.
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

class WriterQueue;

inline constexpr std::size_t kMaxAuditTools = 64;

// A bounded, transcript-free audit row. `seq` is assigned by the store.
std::string_view auditOutcomeName(AuditOutcome o);  // completed | failed | refused
std::optional<AuditOutcome> auditOutcomeFromName(std::string_view name);

struct AuditBinding {
    std::string sessionLabel;
    std::string role;
    std::string providerProfile;
};

// Builds the entry for one exchange (MG-180 hashing; request id redacted for key-like strings; outcome: ok ->
// completed, failedBeforeSending -> refused, otherwise failed).
ProviderAuditRecord auditEntryFromExchange(const AuditBinding& binding, const mg::ai::ModelProvider& provider,
                                           const mg::ai::StructuredRequest& request, const mg::ai::StructuredResponse& response,
                                           std::optional<ProviderAttemptId> attempt, UtcTime now);

class ProviderAuditLog {
public:
    using Clock = std::function<UtcTime()>;
    explicit ProviderAuditLog(WorkspaceStore& store, Clock clock = {});

    // Validates and appends (one write transaction). Errors: ws.audit.text, ws.audit.hash, ws.audit.tools,
    // ws.audit.usage, ws.audit.outcome, ws.audit.attempt (unknown attempt), ws.store.*.
    Result<std::int64_t> append(const ProviderAuditRecord& entry);
    // One-time link to the exact musical result. Errors: ws.audit.entry, ws.audit.linked, ws.audit.hash,
    // ws.audit.result (blob not stored), ws.audit.candidate, ws.audit.revision, ws.store.*.
    Status link(std::int64_t seq, const ResultLink& link);

    Result<std::optional<ProviderAuditRecord>> entry(std::int64_t seq);
    Result<std::vector<ProviderAuditRecord>> entries(std::size_t limit);  // oldest first, at most limit
    Result<std::vector<ProviderAuditRecord>> forSession(std::string_view label);
    Result<std::vector<ProviderAuditRecord>> forResult(std::string_view resultHash);

private:
    UtcTime now() const;
    WorkspaceStore* store_;
    Clock clock_;
};

// ---- MG-1718 audit hash chain. Contract: specs/1718-mg-1718-mgl-plan-and-diagnostics-operator-measure/contracts/
// audit-chain.md. The stores set chainHash at append and linkHash at link; `midigenesis_ws validate` verifies.
inline constexpr std::string_view kAuditChainGenesis = "0000000000000000000000000000000000000000000000000000000000000000";
// The exact text hashed for a row's chain value (append-time fields, length-prefixed, nulls as "-").
std::string auditChainText(std::string_view previous, const ProviderAuditRecord& row);
std::string auditChainHash(std::string_view previous, const ProviderAuditRecord& row);
// Present only for a linked row (resultHash set).
std::string auditLinkText(std::string_view chain, const ProviderAuditRecord& row);
std::string auditLinkHash(std::string_view chain, const ProviderAuditRecord& row);

// ---- MG-2609 the build that wrote a row ----
// Kept in an event of this kind, written in the row's own transaction. The hash chain covers a fixed set of fields and not this.
inline constexpr std::string_view kAuditBuildEvent = "provider.audit.build";
struct AuditBuilds {
    std::map<std::int64_t, Toolchain> byRow;  // rows without an entry were written before MG-2609
    std::set<std::int64_t> repeated;          // MG-4643: rows that a second record names as well
    std::size_t damaged = 0;                  // build events that cannot be read
};
Result<AuditBuilds> auditBuilds(StoreReader& reader);

struct AuditChainReport {
    std::string status = "empty";  // empty | intact | unchecked (rows, but none with a chain value) | incomplete (build records can't be read) | broken
    std::size_t chained = 0, unchained = 0;
    std::int64_t brokenAt = 0;  // seq of the first broken row (broken only)
    std::string reason;         // chain_mismatch | chain_missing | chain_malformed | link_mismatch | link_missing | link_unexpected | row_missing
};
// Rows in seq order. Rows before the first chained row are unchained (not a problem); from the first chained row on
// every row must carry a well-formed chain value equal to the recomputed one and a matching link value when linked.
// MG-4643: a build record is the witness of its row: the row must be there, be named once and carry a chain value.
// Build records that cannot be read (damaged > 0) leave the check incomplete: never intact, unchecked or empty. The chain
// has no secret key: it shows careless edits, not a forger who recomputes it (contracts/audit-chain-witness.md of MG-4643).
AuditChainReport verifyAuditChain(const std::vector<ProviderAuditRecord>& rows, const AuditBuilds& builds = {});

// MG-4207: after the records were deleted, the last number that was given (a view preference of the song).
inline constexpr const char* kExchangeRecordsScope = "provider.audit";
inline constexpr const char* kExchangeRecordsLastKey = "last_deleted";

class ProviderAuditPort {
public:
    virtual ~ProviderAuditPort() = default;
    virtual Result<std::int64_t> append(const ProviderAuditRecord& entry) = 0;
};

class DirectAuditPort final : public ProviderAuditPort {
public:
    explicit DirectAuditPort(WorkspaceStore& store) : log_(store) {}
    Result<std::int64_t> append(const ProviderAuditRecord& entry) override { return log_.append(entry); }

private:
    ProviderAuditLog log_;
};

// Runs each append as a writer-queue job and waits for it. Not callable from a writer-queue job.
class QueuedAuditPort final : public ProviderAuditPort {
public:
    explicit QueuedAuditPort(WriterQueue& queue) : queue_(queue) {}
    Result<std::int64_t> append(const ProviderAuditRecord& entry) override;

private:
    WriterQueue& queue_;
};

// MG-4207: opens the song store for each append (a new or shared connection per call, as OpenOnUseBudgetPort), so a
// worker thread never shares the document's connection. Errors: ws.store.closed, ProviderAuditLog::append errors.
class OpenOnUseAuditPort final : public ProviderAuditPort {
public:
    using StoreOpener = std::function<Result<std::shared_ptr<WorkspaceStore>>()>;
    explicit OpenOnUseAuditPort(StoreOpener open) : open_(std::move(open)) {}
    Result<std::int64_t> append(const ProviderAuditRecord& entry) override;
    // MG-4207: the same connection rule for the other uses of a recorded exchange (transcript, accepted score).
    Result<std::shared_ptr<WorkspaceStore>> open();

private:
    std::mutex m_;
    StoreOpener open_;
};


// ModelProvider decorator: forwards, then appends one audit entry. An append failure never alters the response; it is
// counted (auditFailures) and kept (lastAuditError). `attemptSource` names the MG-485 attempt of the exchange.
class PersistentAuditProvider : public mg::ai::ModelProvider {
public:
    using AttemptSource = std::function<std::optional<ProviderAttemptId>()>;
    PersistentAuditProvider(mg::ai::ModelProvider& inner, ProviderAuditPort& port, AuditBinding binding,
                            AttemptSource attemptSource = {});
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override;
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    int auditFailures() const { return failures_.load(); }
    std::optional<Error> lastAuditError() const;
    std::optional<std::int64_t> lastSeq() const { return lastSeq_; }
    // MG-4207: called once after each appended row with its seq and the exchange (as this layer saw it); never after a
    // failed append, and it cannot alter the answer. After a stored row the response also carries its seq
    // (StructuredResponse::recordedExchange), so a result can say which exchange it came from.
    using RecordedHook = std::function<void(std::int64_t seq, const mg::ai::StructuredRequest&, const mg::ai::StructuredResponse&)>;
    void setRecordedHook(RecordedHook hook) { hook_ = std::move(hook); }

private:
    RecordedHook hook_;
    mg::ai::ModelProvider& inner_;
    ProviderAuditPort& port_;
    AuditBinding binding_;
    AttemptSource attemptSource_;
    std::atomic<int> failures_{0};
    std::optional<Error> lastError_;
    std::optional<std::int64_t> lastSeq_;
};

}  // namespace mg::ws
