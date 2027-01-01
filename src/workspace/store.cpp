// Workspace storage port helpers and the in-memory reference store (MG-322). See include/midigenesis/workspace/store.h.
#include "midigenesis/workspace/store.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/revision_provenance.h"

#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <set>

namespace mg::ws {

std::string_view branchKindName(BranchKind k) {
    switch (k) {
        case BranchKind::Main: return "main";
        case BranchKind::Draft: return "draft";
        case BranchKind::Alternative: return "alternative";
    }
    return "main";
}
std::optional<BranchKind> branchKindFromName(std::string_view name) {
    for (BranchKind k : {BranchKind::Main, BranchKind::Draft, BranchKind::Alternative})
        if (branchKindName(k) == name) return k;
    return std::nullopt;
}
std::string_view checkpointReasonName(CheckpointReason r) {
    switch (r) {
        case CheckpointReason::Timer: return "timer";
        case CheckpointReason::Stage: return "stage";
        case CheckpointReason::Close: return "close";
        case CheckpointReason::Manual: return "manual";
    }
    return "manual";
}
std::optional<CheckpointReason> checkpointReasonFromName(std::string_view name) {
    for (CheckpointReason r : {CheckpointReason::Timer, CheckpointReason::Stage, CheckpointReason::Close, CheckpointReason::Manual})
        if (checkpointReasonName(r) == name) return r;
    return std::nullopt;
}


// ---------------- MG-338 orchestration record names (schema spellings) ----------------

namespace {
template <class E, std::size_t N>
std::optional<E> fromTable(const std::pair<E, std::string_view> (&t)[N], std::string_view n) {
    for (const auto& [e, s] : t)
        if (s == n) return e;
    return std::nullopt;
}
template <class E, std::size_t N>
std::string_view toTable(const std::pair<E, std::string_view> (&t)[N], E v) {
    for (const auto& [e, s] : t)
        if (e == v) return s;
    return t[0].second;
}
constexpr std::pair<SessionMode, std::string_view> kSessionModes[] = {
    {SessionMode::Guided, "guided"}, {SessionMode::Collaborative, "collaborative"}, {SessionMode::Autonomous, "autonomous"}};
constexpr std::pair<SessionStatus, std::string_view> kSessionStatuses[] = {
    {SessionStatus::Active, "active"}, {SessionStatus::Paused, "paused"}, {SessionStatus::Completed, "completed"},
    {SessionStatus::Cancelled, "cancelled"}, {SessionStatus::Interrupted, "interrupted"}};
constexpr std::pair<TaskStatus, std::string_view> kTaskStatuses[] = {
    {TaskStatus::Queued, "queued"}, {TaskStatus::Running, "running"}, {TaskStatus::WaitingReview, "waiting_review"},
    {TaskStatus::Approved, "approved"}, {TaskStatus::Rejected, "rejected"}, {TaskStatus::Failed, "failed"},
    {TaskStatus::Interrupted, "interrupted"}, {TaskStatus::Uncertain, "uncertain"}, {TaskStatus::Cancelled, "cancelled"},
    {TaskStatus::Skipped, "skipped"}};
constexpr std::pair<CandidateValidation, std::string_view> kValidations[] = {
    {CandidateValidation::Valid, "valid"}, {CandidateValidation::Invalid, "invalid"}};
constexpr std::pair<ProposalStatus, std::string_view> kProposalStatuses[] = {
    {ProposalStatus::Pending, "pending"}, {ProposalStatus::Approved, "approved"}, {ProposalStatus::Rejected, "rejected"},
    {ProposalStatus::Stale, "stale"}, {ProposalStatus::Superseded, "superseded"}};
constexpr std::pair<DecisionKind, std::string_view> kDecisionKinds[] = {
    {DecisionKind::Approve, "approve"}, {DecisionKind::Reject, "reject"}, {DecisionKind::Revise, "revise"},
    {DecisionKind::Promote, "promote"}, {DecisionKind::Restore, "restore"}, {DecisionKind::Merge, "merge"},
    {DecisionKind::Lock, "lock"}, {DecisionKind::DetachPlan, "detach_plan"}};
}  // namespace

std::string_view dispatchStateName(DispatchState v) {
    switch (v) {
        case DispatchState::Intent: return "intent";
        case DispatchState::Dispatched: return "dispatched";
        case DispatchState::Completed: return "completed";
        case DispatchState::Failed: return "failed";
        case DispatchState::Uncertain: return "uncertain";
        case DispatchState::Cancelled: return "cancelled";
    }
    return "intent";
}
std::optional<DispatchState> dispatchStateFromName(std::string_view n) {
    for (DispatchState v : {DispatchState::Intent, DispatchState::Dispatched, DispatchState::Completed, DispatchState::Failed,
                            DispatchState::Uncertain, DispatchState::Cancelled})
        if (dispatchStateName(v) == n) return v;
    return std::nullopt;
}
std::string_view responseStateName(ResponseState v) {
    switch (v) {
        case ResponseState::None: return "none";
        case ResponseState::Incomplete: return "incomplete";
        case ResponseState::Complete: return "complete";
    }
    return "none";
}
std::string_view resolutionName(Resolution v) {
    switch (v) {
        case Resolution::Send: return "send";
        case Resolution::Retry: return "retry";
        case Resolution::Abandon: return "abandon";
    }
    return "send";
}
std::optional<ResponseState> responseStateFromName(std::string_view n) {
    for (ResponseState v : {ResponseState::None, ResponseState::Incomplete, ResponseState::Complete})
        if (responseStateName(v) == n) return v;
    return std::nullopt;
}
std::optional<Resolution> resolutionFromName(std::string_view n) {
    for (Resolution v : {Resolution::Send, Resolution::Retry, Resolution::Abandon})
        if (resolutionName(v) == n) return v;
    return std::nullopt;
}
std::string_view sessionModeName(SessionMode v) { return toTable(kSessionModes, v); }
std::string_view sessionStatusName(SessionStatus v) { return toTable(kSessionStatuses, v); }
std::string_view taskStatusName(TaskStatus v) { return toTable(kTaskStatuses, v); }
std::string_view candidateValidationName(CandidateValidation v) { return toTable(kValidations, v); }
std::string_view proposalStatusName(ProposalStatus v) { return toTable(kProposalStatuses, v); }
std::string_view decisionKindName(DecisionKind v) { return toTable(kDecisionKinds, v); }
std::optional<SessionMode> sessionModeFromName(std::string_view n) { return fromTable(kSessionModes, n); }
std::optional<SessionStatus> sessionStatusFromName(std::string_view n) { return fromTable(kSessionStatuses, n); }
std::optional<TaskStatus> taskStatusFromName(std::string_view n) { return fromTable(kTaskStatuses, n); }
std::optional<CandidateValidation> candidateValidationFromName(std::string_view n) { return fromTable(kValidations, n); }
std::optional<ProposalStatus> proposalStatusFromName(std::string_view n) { return fromTable(kProposalStatuses, n); }
std::optional<DecisionKind> decisionKindFromName(std::string_view n) { return fromTable(kDecisionKinds, n); }
std::string_view budgetKindName(BudgetKind k) { return k == BudgetKind::Role ? "role" : "session"; }
std::optional<BudgetKind> budgetKindFromName(std::string_view name) {
    if (name == "session") return BudgetKind::Session;
    if (name == "role") return BudgetKind::Role;
    return std::nullopt;
}
std::string_view attemptStateName(AttemptState s) {
    switch (s) {
        case AttemptState::Reserved: return "reserved";
        case AttemptState::Dispatched: return "dispatched";
        case AttemptState::Completed: return "completed";
        case AttemptState::FailedUnsent: return "failed_unsent";
        case AttemptState::FailedSent: return "failed_sent";
        case AttemptState::Uncertain: return "uncertain";
        case AttemptState::Cancelled: return "cancelled";
    }
    return "reserved";
}
std::optional<AttemptState> attemptStateFromName(std::string_view name) {
    for (AttemptState s : {AttemptState::Reserved, AttemptState::Dispatched, AttemptState::Completed, AttemptState::FailedUnsent,
                           AttemptState::FailedSent, AttemptState::Uncertain, AttemptState::Cancelled})
        if (attemptStateName(s) == name) return s;
    return std::nullopt;
}
bool attemptStateOpen(AttemptState s) { return s == AttemptState::Reserved || s == AttemptState::Dispatched; }

// ---------------- in-memory reference store ----------------

struct StoredBlob {
    BlobKind kind;
    std::shared_ptr<const std::string> bytes;
};
using BlobMap = std::map<std::string, StoredBlob, std::less<>>;

struct MemoryWorkspaceStore::State {
    std::optional<WorkspaceRecord> workspace;
    std::vector<BranchRecord> branches;
    std::map<RevisionId, RevisionRecord> revisions;
    std::vector<CheckpointRecord> checkpoints;
    std::vector<EventRecord> events;
    BlobMap blobs;
    std::uint64_t maxSequence = 0;
    // MG-338
    std::map<CandidateId, CandidateRecord> candidates;
    std::map<ProposalId, ProposalRecord> proposals;
    std::vector<DecisionRecord> decisions;  // insertion order
    // MG-339
    std::map<AttemptId, AttemptRecord> taskAttempts;
    std::vector<AttemptId> attemptOrder;
    std::vector<ProposalId> proposalOrder;
    std::map<AttemptId, JournalEntry> journal;  // MG-340
    std::vector<ProviderBudgetRecord> budgets;    // MG-485, creation order
    std::vector<ProviderAttemptRecord> attempts;  // MG-485, creation order
    std::vector<ProviderAuditRecord> audit;       // MG-490, sequence order
    std::int64_t lastAuditSeq = 0;
    std::optional<TranscriptSettingsRecord> transcriptSettings;  // MG-491
    std::vector<ProviderTranscriptRecord> transcripts;
    std::int64_t lastTranscriptSeq = 0;
    std::vector<WorkspaceSessionRecord> sessions;  // MG-338/MG-359, insertion order
    std::vector<TaskRecord> tasks;                 // MG-338/MG-359, insertion order
    std::vector<TaskDependencyRow> dependencies;  // MG-359, insertion order
    std::map<std::pair<std::string, std::string>, std::string> viewPrefs;  // MG-404 (scope, key) -> value
    std::vector<PromptRecord> prompts;            // MG-450, seq order
    std::int64_t lastPromptSeq = 0;
    bool subjectReadsFailForTest = false;  // MG-4169 test hook: eventsFor() refuses with ws.store.io
};

namespace {

using State = MemoryWorkspaceStore::State;

// Ruling 611: the diagnostic line of a damaged stored copy that the same content repaired.
static void logBlobRepaired(const std::string& hash) { std::fprintf(stderr, "ws.blob.repaired %s\n", hash.c_str()); }

// Verified BlobStore view over a blob map (read-only when `writable` is null).
class MapBlobStore final : public BlobStore {
public:
    MapBlobStore(const BlobMap* readMap, BlobMap* writable) : read_(readMap), write_(writable) {}
    Result<PutResult> put(BlobKind kind, std::string_view bytes) override {
        if (!write_) return Result<PutResult>::fail("ws.store.read_only", "blob writes need a write transaction");
        if (bytes.size() > kMaxBlobBytes) return tooLargeToStore(kind, bytes.size()).error();
        const std::string h = contentHash(kind, bytes);
        BlobRef ref{h, kind, bytes.size()};
        if (auto it = write_->find(h); it != write_->end()) {
            if (contentHash(it->second.kind, *it->second.bytes) != h) {  // ruling 611: repair the damaged copy with the same content
                it->second = StoredBlob{kind, std::make_shared<const std::string>(bytes)};
                logBlobRepaired(h);
                return PutResult{ref, true};
            }
            if (it->second.kind != kind || *it->second.bytes != bytes)
                return Result<PutResult>::fail("ws.blob.collision", "different content under " + h);
            return PutResult{ref, false};
        }
        (*write_)[h] = StoredBlob{kind, std::make_shared<const std::string>(bytes)};
        return PutResult{ref, true};
    }
    Result<std::string> get(std::string_view hash, std::optional<BlobKind> expected) const override {
        if (!isContentHash(hash)) return Result<std::string>::fail("ws.blob.bad_hash", "not a content hash");
        const BlobMap& m = write_ ? *write_ : *read_;
        auto it = m.find(hash);
        if (it == m.end()) return Result<std::string>::fail("ws.blob.not_found", "no blob " + std::string(hash));
        if (contentHash(it->second.kind, *it->second.bytes) != hash)
            return Result<std::string>::fail("ws.blob.corrupt", "blob " + std::string(hash) + " does not match its hash");
        if (expected && *expected != it->second.kind)
            return Result<std::string>::fail("ws.blob.kind", "blob " + std::string(hash) + " has kind " + std::string(blobKindName(it->second.kind)));
        return *it->second.bytes;
    }
    bool contains(std::string_view hash) const override {
        const BlobMap& m = write_ ? *write_ : *read_;
        return m.find(hash) != m.end();
    }
    BlobStats stats() const override {
        const BlobMap& m = write_ ? *write_ : *read_;
        BlobStats s;
        for (const auto& [h, b] : m) {
            ++s.blobs;
            s.bytes += b.bytes->size();
        }
        return s;
    }
    std::vector<BlobProblem> verifyAll() const override {
        const BlobMap& m = write_ ? *write_ : *read_;
        std::vector<BlobProblem> out;
        for (const auto& [h, b] : m)
            if (contentHash(b.kind, *b.bytes) != h) out.push_back({h, "ws.blob.corrupt"});
        return out;
    }

private:
    const BlobMap* read_;
    BlobMap* write_;
};

Status fail(const char* code, std::string message) { return Status::fail(code, std::move(message)); }

// Read queries shared by readers and transactions (no virtual inheritance: MSVC C4250 under /WX).
#define MG_MEMORY_READ_METHODS                                                                                                Result<std::optional<WorkspaceRecord>> workspace() override { return st().workspace; }                                  Result<std::vector<BranchRecord>> branches() override { return st().branches; }                                         Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override { return findRevision(st(), id); }        Result<std::vector<CheckpointRecord>> draftCheckpoints(const BranchId& branch, std::size_t limit) override { return findDraftCheckpoints(st(), branch, limit); } Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& branch) override {                                 return findCheckpoint(st(), branch);                                                                                }                                                                                                                       Result<std::uint64_t> maxSequence() override { return st().maxSequence; }                                               Result<std::vector<EventRecord>> events(std::size_t limit) override { return newestEvents(st(), limit); }

// True when `ancestor` is `id` or reachable from it through parent links (MG-377 head-advance rule).
bool descendsFrom(const State& s, const RevisionId& id, const RevisionId& ancestor) {
    std::vector<RevisionId> stack{id};
    std::set<RevisionId> seen;
    while (!stack.empty()) {
        RevisionId cur = stack.back();
        stack.pop_back();
        if (cur == ancestor) return true;
        if (!seen.insert(cur).second) continue;
        auto it = s.revisions.find(cur);
        if (it == s.revisions.end()) continue;
        for (const auto& p : it->second.parents) stack.push_back(p);
    }
    return false;
}

template <class M, class K>
std::optional<typename M::mapped_type> findIn(const M& m, const K& k) {
    auto it = m.find(k);
    if (it == m.end()) return std::nullopt;
    return it->second;
}
template <class T>
std::vector<T> newest(const std::vector<T>& v, std::size_t limit) {
    std::vector<T> out;
    for (auto it = v.rbegin(); it != v.rend() && out.size() < limit; ++it) out.push_back(*it);
    return out;
}

std::optional<RevisionRecord> findRevision(const State& s, const RevisionId& id) {
    auto it = s.revisions.find(id);
    if (it == s.revisions.end()) return std::nullopt;
    return it->second;
}
std::optional<CheckpointRecord> findCheckpoint(const State& s, const BranchId& branch) {
    for (auto it = s.checkpoints.rbegin(); it != s.checkpoints.rend(); ++it)
        if (it->branch == branch) return *it;
    return std::nullopt;
}
std::vector<CheckpointRecord> findDraftCheckpoints(const State& s, const BranchId& branch, std::size_t limit) {
    std::vector<CheckpointRecord> out;
    for (auto it = s.checkpoints.rbegin(); it != s.checkpoints.rend() && out.size() < limit; ++it)
        if (it->branch == branch && it->draftHash) out.push_back(*it);
    return out;
}
std::vector<EventRecord> newestEvents(const State& s, std::size_t limit) {
    std::vector<EventRecord> out;
    for (auto it = s.events.rbegin(); it != s.events.rend() && out.size() < limit; ++it) out.push_back(*it);
    return out;
}

std::optional<ProviderBudgetRecord> findBudget(const State& s, const BudgetId& id) {
    for (const auto& b : s.budgets)
        if (b.id == id) return b;
    return std::nullopt;
}
std::optional<ProviderBudgetRecord> findSessionBudget(const State& s, std::string_view label) {
    for (const auto& b : s.budgets)
        if (b.kind == BudgetKind::Session && b.sessionLabel == label) return b;
    return std::nullopt;
}
std::vector<ProviderBudgetRecord> findSessionBudgets(const State& s) {
    std::vector<ProviderBudgetRecord> out;
    for (const auto& b : s.budgets)
        if (b.kind == BudgetKind::Session) out.push_back(b);
    return out;
}
std::vector<ProviderBudgetRecord> findRoleBudgets(const State& s, const BudgetId& session) {
    std::vector<ProviderBudgetRecord> out;
    for (const auto& b : s.budgets)
        if (b.kind == BudgetKind::Role && b.parent == session) out.push_back(b);
    return out;
}
std::optional<ProviderAttemptRecord> findAttempt(const State& s, const ProviderAttemptId& id) {
    for (const auto& a : s.attempts)
        if (a.id == id) return a;
    return std::nullopt;
}
std::vector<ProviderAttemptRecord> findAttempts(const State& s, const BudgetId& session) {
    std::vector<ProviderAttemptRecord> out;
    for (const auto& a : s.attempts)
        if (a.sessionBudget == session) out.push_back(a);
    return out;
}
std::vector<ProviderAttemptRecord> findOpenAttempts(const State& s) {
    std::vector<ProviderAttemptRecord> out;
    for (const auto& a : s.attempts)
        if (attemptStateOpen(a.state)) out.push_back(a);
    return out;
}

// Mirrors the CHECK constraints of migration 0002 so the reference store refuses what SQLite refuses.
bool budgetRowValid(const ProviderBudgetRecord& b) {
    const auto& l = b.limits;
    if (b.id.isNull() || b.sessionLabel.empty() || b.sessionLabel.size() > 64) return false;
    if (l.maxRequests < 0 || l.maxInputTokens < 0 || l.maxOutputTokens < 0 || l.maxCostMicros < 0) return false;
    if (l.currency.empty() || l.currency.size() > 8) return false;
    // MG-2529: guard bounds as in migration 0012.
    if (b.maxCallCostMicros && (*b.maxCallCostMicros < 0 || *b.maxCallCostMicros > 1'000'000'000'000'000'000LL)) return false;
    if (b.breakerThreshold && (*b.breakerThreshold < 0 || *b.breakerThreshold > 1000)) return false;
    if (b.kind == BudgetKind::Session) return !b.parent && b.role.empty();
    return b.parent && !b.role.empty() && b.role.size() <= 32;
}
bool attemptRowValid(const ProviderAttemptRecord& a) {
    if (a.id.isNull() || a.role.empty() || a.role.size() > 32 || a.providerProfile.empty() || a.providerProfile.size() > 64) return false;
    if (a.model.size() > 128 || a.failureCode.size() > 64) return false;
    if (a.reservedInputTokens < 0 || a.reservedOutputTokens < 0 || (a.reservedCostMicros && *a.reservedCostMicros < 0)) return false;
    if (!a.usageKnown && (a.inputTokens || a.outputTokens)) return false;
    for (const auto* v : {&a.inputTokens, &a.outputTokens, &a.costMicros})
        if (*v && **v < 0) return false;
    if (a.state == AttemptState::Dispatched && !a.dispatched) return false;
    if (a.retainedContextTokens < 0 || a.retainedContextTokens > 1'000'000'000'000LL) return false;  // MG-2529
    return true;
}

std::vector<ProviderAuditRecord> auditWhere(const State& s, const std::function<bool(const ProviderAuditRecord&)>& keep,
                                            std::size_t limit = static_cast<std::size_t>(-1)) {
    std::vector<ProviderAuditRecord> out;
    for (const auto& e : s.audit)
        if (out.size() < limit && keep(e)) out.push_back(e);
    return out;
}
std::optional<ProviderAuditRecord> findAudit(const State& s, std::int64_t seq) {
    for (const auto& e : s.audit)
        if (e.seq == seq) return e;
    return std::nullopt;
}

std::optional<ProviderTranscriptRecord> findTranscript(const State& s, std::int64_t seq) {
    for (const auto& t : s.transcripts)
        if (t.info.seq == seq) return t;
    return std::nullopt;
}
std::optional<TranscriptInfo> findTranscriptForAudit(const State& s, std::int64_t auditSeq) {
    for (const auto& t : s.transcripts)
        if (t.info.auditSeq == auditSeq) return t.info;
    return std::nullopt;
}
std::vector<TranscriptInfo> transcriptInfos(const State& s) {
    std::vector<TranscriptInfo> out;
    for (const auto& t : s.transcripts) out.push_back(t.info);
    return out;
}
std::vector<std::int64_t> expiredSeqs(const State& s, UtcTime now) {
    std::vector<std::int64_t> out;
    for (const auto& t : s.transcripts)
        if (t.info.expiresAt <= now) out.push_back(t.info.seq);
    return out;
}

#define MG_MEMORY_PROVIDER_READ_METHODS                                                                                \
    Result<std::optional<ProviderBudgetRecord>> providerBudget(const BudgetId& id) override { return findBudget(st(), id); } \
    Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view label) override {                       \
        return findSessionBudget(st(), label);                                                                         \
    }                                                                                                                  \
    Result<std::vector<ProviderBudgetRecord>> sessionBudgets() override { return findSessionBudgets(st()); }           \
    Result<std::vector<ProviderBudgetRecord>> roleBudgets(const BudgetId& session) override {                          \
        return findRoleBudgets(st(), session);                                                                         \
    }                                                                                                                  \
    Result<std::optional<ProviderAttemptRecord>> providerAttempt(const ProviderAttemptId& id) override {               \
        return findAttempt(st(), id);                                                                                  \
    }                                                                                                                  \
    Result<std::vector<ProviderAttemptRecord>> providerAttempts(const BudgetId& session) override {                    \
        return findAttempts(st(), session);                                                                            \
    }                                                                                                                  \
    Result<std::vector<ProviderAttemptRecord>> openProviderAttempts() override { return findOpenAttempts(st()); }   \
    Result<std::optional<ProviderAuditRecord>> providerAudit(std::int64_t seq) override { return findAudit(st(), seq); } \
    Result<std::vector<ProviderAuditRecord>> providerAuditEntries(std::size_t limit) override {                        \
        return auditWhere(st(), [](const ProviderAuditRecord&) { return true; }, limit);                              \
    }                                                                                                                  \
    Result<std::vector<ProviderAuditRecord>> providerAuditForSession(std::string_view label) override {                \
        return auditWhere(st(), [&](const ProviderAuditRecord& e) { return e.sessionLabel == label; });                \
    }                                                                                                                  \
    Result<std::vector<ProviderAuditRecord>> providerAuditForResult(std::string_view hash) override {                  \
        return auditWhere(st(), [&](const ProviderAuditRecord& e) { return e.resultHash && *e.resultHash == hash; });  \
    }                                                                                                                  \
    Result<bool> candidateExists(const CandidateId& id) override { return st().candidates.count(id) != 0; } /* MG-338 */  \
    Result<std::optional<TranscriptSettingsRecord>> transcriptSettings() override { return st().transcriptSettings; } \
    Result<std::optional<ProviderTranscriptRecord>> transcript(std::int64_t seq) override { return findTranscript(st(), seq); } \
    Result<std::optional<TranscriptInfo>> transcriptForAudit(std::int64_t a) override { return findTranscriptForAudit(st(), a); } \
    Result<std::vector<TranscriptInfo>> transcriptList() override { return transcriptInfos(st()); }                  \
    Result<std::vector<std::int64_t>> expiredTranscripts(UtcTime now) override { return expiredSeqs(st(), now); }

// MG-359: mirrors the CHECK constraints of the MG-319 sessions / tasks tables.
bool sessionRowValid(const WorkspaceSessionRecord& r) {
    return !r.id.isNull() && !r.branch.isNull() && r.policy.size() <= 16384 && (!r.briefHash || isContentHash(*r.briefHash));
}
bool taskRowValid(const TaskRecord& t) {
    return !t.id.isNull() && !t.session.isNull() && !t.baseRevision.isNull() && !t.role.empty() && t.role.size() <= 32 &&
           t.scope.size() <= 4000 && t.readSet.size() <= 16384 && t.writeSet.size() <= 16384 && !t.providerProfile.empty() &&
           t.providerProfile.size() <= 64 && t.callBudget >= 0 && t.reason.size() <= 2000;
}
std::optional<WorkspaceSessionRecord> findSession(const State& s, const SessionId& id) {
    for (const auto& r : s.sessions)
        if (r.id == id) return r;
    return std::nullopt;
}
std::optional<TaskRecord> findTask(const State& s, const TaskId& id) {
    for (const auto& t : s.tasks)
        if (t.id == id) return t;
    return std::nullopt;
}
std::vector<TaskRecord> sessionTasks(const State& s, const SessionId& id) {
    std::vector<TaskRecord> out;
    for (const auto& t : s.tasks)
        if (t.session == id) out.push_back(t);
    return out;
}
std::vector<TaskDependencyRow> sessionDependencies(const State& s, const SessionId& id) {
    std::vector<TaskDependencyRow> out;
    for (const auto& d : s.dependencies) {
        auto t = findTask(s, d.task);
        if (t && t->session == id) out.push_back(d);
    }
    return out;
}
Result<std::vector<EventRecord>> subjectEvents(const State& s, std::string_view subject) {
    if (s.subjectReadsFailForTest)
        return Result<std::vector<EventRecord>>::fail("ws.store.io", "simulated subject read failure (test hook)");
    std::vector<EventRecord> out;
    for (const auto& e : s.events)
        if (e.subject && *e.subject == subject) out.push_back(e);
    return out;
}

#define MG_MEMORY_SESSION_READ_METHODS                                                                                  \
    Result<std::vector<WorkspaceSessionRecord>> sessions() override { return st().sessions; }                                      \
    Result<std::optional<WorkspaceSessionRecord>> session(const SessionId& id) override { return findSession(st(), id); }        \
    Result<std::vector<TaskRecord>> tasks(const SessionId& id) override { return sessionTasks(st(), id); }                \
    Result<std::optional<TaskRecord>> task(const TaskId& id) override { return findTask(st(), id); }                    \
    Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& id) override {                            \
        return sessionDependencies(st(), id);                                                                          \
    }                                                                                                                  \
    Result<std::vector<EventRecord>> eventsFor(std::string_view subject) override { return subjectEvents(st(), subject); } \
    Result<std::optional<std::string>> viewPreference(std::string_view scope, std::string_view key) override {             \
        const auto it = st().viewPrefs.find({std::string(scope), std::string(key)});                                       \
        if (it == st().viewPrefs.end()) return std::optional<std::string>{};                                               \
        return std::optional<std::string>(it->second);                                                                     \
    }                                                                                                                     \
    Result<std::vector<PromptRecord>> promptHistory() override { return st().prompts; } /* MG-450 */                    \
    Result<std::optional<PromptRecord>> promptEntry(std::int64_t seq) override {                                       \
        for (const auto& p : st().prompts)                                                                             \
            if (p.seq == seq) return std::optional<PromptRecord>(p);                                                   \
        return std::optional<PromptRecord>{};                                                                          \
    }

}  // namespace

Result<ReadableHistory> StoreReader::readableHistory() {
    ReadableHistory out;
    auto all = branches();
    if (!all.ok()) return all.error();
    out.branches = std::move(all).take();
    auto stock = inventory();
    if (!stock.ok()) return stock.error();
    for (const auto& id : stock->revisions) {
        auto r = revision(id);
        ReadableHistory::VersionRow row;
        row.id = id.str();
        if (r.ok() && r.value()) {
            row.sequence = r.value()->sequence;
            row.branch = r.value()->branch.str();
            row.createdAt = r.value()->createdAt;
        }
        out.versions.push_back(std::move(row));
    }
    auto events = this->events(std::max<std::size_t>(stock->events, 1));
    if (events.ok())
        for (auto e = events->rbegin(); e != events->rend(); ++e) out.records.push_back({e->kind, e->subject.value_or(""), e->payload, e->createdAt});
    out.recordsToEnd = out.whole = events.ok() && whole().ok();
    return out;
}

namespace {

class MemoryReader final : public StoreReader {
public:
    MG_MEMORY_READ_METHODS
    MG_MEMORY_PROVIDER_READ_METHODS
    MG_MEMORY_SESSION_READ_METHODS
    Status whole() override { return okStatus(); }  // MG-5313
    explicit MemoryReader(std::shared_ptr<const State> s) : s_(std::move(s)), blobs_(&s_->blobs, nullptr) {}
    // MG-1624
    Result<std::vector<CheckpointRecord>> checkpointDrafts() override {
        std::map<std::string, CheckpointRecord> drafts;  // stored oldest first, so the last one stays
        for (const auto& c : st().checkpoints)
            if (c.draftHash) drafts.insert_or_assign(*c.draftHash, c);
        std::vector<CheckpointRecord> out;
        for (auto& [hash, c] : drafts) out.push_back(std::move(c));
        return out;
    }
    // MG-347
    Result<SnapshotInventory> inventory() override {
        SnapshotInventory inv;
        inv.schemaVersion = kSchemaVersion;
        std::vector<const RevisionRecord*> revs;
        for (const auto& [id, r] : st().revisions) revs.push_back(&r);
        std::sort(revs.begin(), revs.end(), [](const RevisionRecord* a, const RevisionRecord* b) { return a->sequence < b->sequence; });
        for (const auto* r : revs) inv.revisions.push_back(r->id);
        for (const auto& [hash, blob] : st().blobs) inv.blobHashes.push_back(hash);  // map order = sorted
        inv.events = st().events.size();
        inv.candidates = st().candidates.size();
        inv.proposals = st().proposals.size();
        inv.decisions = st().decisions.size();
        inv.sessions = st().sessions.size();
        inv.tasks = st().tasks.size();
        return inv;
    }
    // MG-338
    Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) override { return findIn(st().candidates, id); }
    Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) override { return findIn(st().proposals, id); }
    Result<std::vector<DecisionRecord>> decisions(std::size_t limit) override { return newest(st().decisions, limit); }
    // MG-339
    Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) override { return findIn(st().taskAttempts, id); }
    Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> state, std::size_t limit) override {
        std::vector<AttemptRecord> out;
        for (const auto& id : st().attemptOrder) {
            if (out.size() >= limit) break;
            const auto& a = st().taskAttempts.at(id);
            if (!state || a.state == *state) out.push_back(a);
        }
        return out;
    }
    // MG-340
    Result<std::optional<JournalEntry>> journalEntry(const AttemptId& id) override { return findIn(st().journal, id); }
    Result<std::optional<JournalEntry>> journalEntryForProviderAttempt(const ProviderAttemptId& id) override {  // MG-2529
        for (const auto& [aid, e] : st().journal)
            if (e.providerAttempt && *e.providerAttempt == id) return std::optional<JournalEntry>(e);
        return std::optional<JournalEntry>{};
    }
    Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) override {
        std::vector<AttemptRecord> out;
        for (const auto& id : st().attemptOrder) {
            const auto& a = st().taskAttempts.at(id);
            auto t = findTask(st(), a.task);
            if (t && t->session == session) out.push_back(a);
        }
        return out;
    }
    Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) override {
        for (const auto& [cid, c] : st().candidates)
            if (c.attempt && *c.attempt == id) return std::optional<CandidateRecord>(c);
        return std::optional<CandidateRecord>{};
    }
    Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> status, std::size_t limit) override {
        std::vector<ProposalRecord> out;
        for (const auto& id : st().proposalOrder) {
            if (out.size() >= limit) break;
            const auto& p = st().proposals.at(id);
            if (!status || p.status == *status) out.push_back(p);
        }
        return out;
    }

    const BlobStore& blobs() override { return blobs_; }

private:
    const State& st() const { return *s_; }
    std::shared_ptr<const State> s_;
    MapBlobStore blobs_;
};

}  // namespace

class MemoryTransaction final : public StoreTransaction {
public:
    MG_MEMORY_READ_METHODS
    MG_MEMORY_PROVIDER_READ_METHODS
    MG_MEMORY_SESSION_READ_METHODS
    Status whole() override { return okStatus(); }  // MG-5313
    MemoryTransaction(MemoryWorkspaceStore& owner, std::unique_lock<std::timed_mutex> lock, const State& base)
        : owner_(owner), lock_(std::move(lock)), s_(base), blobs_(nullptr, &s_.blobs) {}
    const BlobStore& blobs() override { return blobs_; }
    BlobStore& writeBlobs() override { return blobs_; }
    // MG-338
    Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) override { return findIn(st().candidates, id); }
    Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) override { return findIn(st().proposals, id); }
    Result<std::vector<DecisionRecord>> decisions(std::size_t limit) override { return newest(st().decisions, limit); }
    // MG-339
    Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) override { return findIn(st().taskAttempts, id); }
    Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> state, std::size_t limit) override {
        std::vector<AttemptRecord> out;
        for (const auto& id : st().attemptOrder) {
            if (out.size() >= limit) break;
            const auto& a = st().taskAttempts.at(id);
            if (!state || a.state == *state) out.push_back(a);
        }
        return out;
    }
    // MG-340
    Result<std::optional<JournalEntry>> journalEntry(const AttemptId& id) override { return findIn(st().journal, id); }
    Result<std::optional<JournalEntry>> journalEntryForProviderAttempt(const ProviderAttemptId& id) override {  // MG-2529
        for (const auto& [aid, e] : st().journal)
            if (e.providerAttempt && *e.providerAttempt == id) return std::optional<JournalEntry>(e);
        return std::optional<JournalEntry>{};
    }
    Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) override {
        std::vector<AttemptRecord> out;
        for (const auto& id : st().attemptOrder) {
            const auto& a = st().taskAttempts.at(id);
            auto t = findTask(st(), a.task);
            if (t && t->session == session) out.push_back(a);
        }
        return out;
    }
    Status insertJournalEntry(const JournalEntry& e) override {
        if (done_) return closed();
        if (auto s = checkJournal(e); !s.ok()) return s;
        if (s_.journal.count(e.attempt)) return fail("ws.store.constraint", "journal entry exists");
        s_.journal.emplace(e.attempt, e);
        return okStatus();
    }
    Status updateJournalEntry(const JournalEntry& e) override {
        if (done_) return closed();
        if (auto s = checkJournal(e); !s.ok()) return s;
        auto it = s_.journal.find(e.attempt);
        if (it == s_.journal.end()) return fail("ws.store.constraint", "no journal entry");
        it->second = e;
        return okStatus();
    }
    Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) override {
        for (const auto& [cid, c] : st().candidates)
            if (c.attempt && *c.attempt == id) return std::optional<CandidateRecord>(c);
        return std::optional<CandidateRecord>{};
    }
    Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> status, std::size_t limit) override {
        std::vector<ProposalRecord> out;
        for (const auto& id : st().proposalOrder) {
            if (out.size() >= limit) break;
            const auto& p = st().proposals.at(id);
            if (!status || p.status == *status) out.push_back(p);
        }
        return out;
    }
    Status insertAttempt(const AttemptRecord& a) override {
        if (done_) return closed();
        if (s_.taskAttempts.count(a.id)) return fail("ws.store.constraint", "attempt id exists");
        if (!findTask(s_, a.task)) return fail("ws.store.constraint", "attempt task does not exist");
        if (auto s = checkAttemptFields(a.reservedBudgetMicros, a.usage, a.responseHash); !s.ok()) return s;
        s_.taskAttempts.emplace(a.id, a);
        s_.attemptOrder.push_back(a.id);
        return okStatus();
    }
    Status transitionAttempt(const AttemptId& id, DispatchState expected, DispatchState next, const Usage& usage,
                             const std::optional<std::string>& responseHash, UtcTime at) override {
        if (done_) return closed();
        auto it = s_.taskAttempts.find(id);
        if (it == s_.taskAttempts.end() || it->second.state != expected)
            return fail("ws.store.constraint", "attempt is missing or not " + std::string(dispatchStateName(expected)));
        if (auto s = checkAttemptFields(it->second.reservedBudgetMicros, usage, responseHash); !s.ok()) return s;
        it->second.state = next;
        it->second.usage = usage;
        if (responseHash) it->second.responseHash = responseHash;
        it->second.updatedAt = at;
        return okStatus();
    }
    Status setTaskStatus(const TaskId& id, TaskStatus status, const std::string& reason, UtcTime at) override {
        if (done_) return closed();
        if (reason.size() > 2000) return fail("ws.store.constraint", "task reason too long");
        for (auto& x : s_.tasks)
            if (x.id == id) {
                x.status = status;
                x.reason = reason;
                x.updatedAt = at;
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown task");
    }
    Status insertCandidate(const CandidateRecord& c) override {
        if (done_) return closed();
        if (s_.candidates.count(c.id)) return fail("ws.store.constraint", "candidate id exists");
        if (!findTask(s_, c.task)) return fail("ws.store.constraint", "candidate task does not exist");
        if (!s_.revisions.count(c.baseRevision)) return fail("ws.store.constraint", "candidate base revision does not exist");
        if (!s_.blobs.count(c.resultHash) || (c.patchHash && !s_.blobs.count(*c.patchHash)))
            return fail("ws.store.constraint", "candidate references a missing blob");
        if (c.attempt && !attemptExists(*c.attempt)) return fail("ws.store.constraint", "candidate attempt does not exist");
        if (c.metrics.size() > 65536 || c.provenance.size() > 4000) return fail("ws.store.constraint", "candidate field out of bounds");
        s_.candidates.emplace(c.id, c);
        return okStatus();
    }
    Status insertProposal(const ProposalRecord& p) override {
        if (done_) return closed();
        if (s_.proposals.count(p.id)) return fail("ws.store.constraint", "proposal id exists");
        if (!s_.candidates.count(p.candidate)) return fail("ws.store.constraint", "proposal candidate does not exist");
        s_.proposals.emplace(p.id, p);
        s_.proposalOrder.push_back(p.id);
        return okStatus();
    }
    Status insertDecision(const DecisionRecord& d) override {
        if (done_) return closed();
        for (const auto& x : s_.decisions)
            if (x.id == d.id) return fail("ws.store.constraint", "decision id exists");
        if (d.proposal && !s_.proposals.count(*d.proposal)) return fail("ws.store.constraint", "decision proposal does not exist");
        if (!s_.revisions.count(d.baseRevision) || (d.resultRevision && !s_.revisions.count(*d.resultRevision)))
            return fail("ws.store.constraint", "decision revision does not exist");
        if (d.actor.empty() || d.actor.size() > 32 || d.rationale.size() > 2000) return fail("ws.store.constraint", "decision field out of bounds");
        s_.decisions.push_back(d);
        return okStatus();
    }
    Status setProposalStatus(const ProposalId& id, ProposalStatus expected, ProposalStatus next, UtcTime at) override {
        if (done_) return closed();
        auto it = s_.proposals.find(id);
        if (it == s_.proposals.end() || it->second.status != expected)
            return fail("ws.store.constraint", "proposal is missing or not " + std::string(proposalStatusName(expected)));
        it->second.status = next;
        it->second.updatedAt = at;
        return okStatus();
    }

    Status insertWorkspace(const WorkspaceRecord& w) override {
        if (done_) return closed();
        if (s_.workspace) return fail("ws.store.constraint", "workspace record already exists");
        s_.workspace = w;
        return okStatus();
    }
    Status insertBranch(const BranchRecord& b) override {
        if (done_) return closed();
        for (const auto& x : s_.branches)
            if (x.id == b.id || x.name == b.name) return fail("ws.store.constraint", "branch id or name already exists");
        if (b.head && !s_.revisions.count(*b.head)) return fail("ws.store.constraint", "branch head does not exist");
        s_.branches.push_back(b);
        return okStatus();
    }
    Status setBranchHead(const BranchId& branch, const RevisionId& head) override {
        if (done_) return closed();
        if (!s_.revisions.count(head)) return fail("ws.store.constraint", "head revision does not exist");
        for (auto& b : s_.branches)
            if (b.id == branch) {
                // MG-377: no destructive rewrite - a head only advances to itself or a descendant.
                if (b.head && !descendsFrom(s_, head, *b.head))
                    return fail("ws.store.constraint", "a branch head may only advance to a descendant of " + b.head->str());
                b.head = head;
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown branch");
    }
    Status insertRevision(const RevisionRecord& r) override {
        if (done_) return closed();
        if (s_.revisions.count(r.id)) return fail("ws.store.constraint", "revision id exists");
        if (r.sequence <= s_.maxSequence) return fail("ws.store.constraint", "revision sequence must increase");
        if (r.parents.size() > 8) return fail("ws.store.constraint", "too many parents");
        if (r.engineVersion && (r.engineVersion->empty() || r.engineVersion->size() > kMaxEngineVersionBytes))
            return fail("ws.store.constraint", "engine version must be 1..64 bytes");
        if (!validRevisionProvenance(r))  // MG-645
            return fail("ws.store.constraint", "build provenance values must be 1..64 bytes");
        for (const auto& p : r.parents)
            if (!s_.revisions.count(p)) return fail("ws.store.constraint", "parent revision does not exist");
        for (const auto* h : {&r.envelopeHash, &r.scoreHash, &r.constraintHash, &r.lockHash})
            if (!s_.blobs.count(*h)) return fail("ws.store.constraint", "revision references a missing blob");
        if (r.planHash && !s_.blobs.count(*r.planHash)) return fail("ws.store.constraint", "revision references a missing plan blob");
        s_.revisions.emplace(r.id, r);
        s_.maxSequence = r.sequence;
        return okStatus();
    }
    Status insertCheckpoint(const CheckpointRecord& c) override {
        if (done_) return closed();
        if (!s_.revisions.count(c.revision)) return fail("ws.store.constraint", "checkpoint revision does not exist");
        if (c.draftHash && !s_.blobs.count(*c.draftHash)) return fail("ws.store.constraint", "checkpoint draft blob missing");
        s_.checkpoints.push_back(c);
        return okStatus();
    }
    Status appendEvent(const EventRecord& e) override {
        if (done_) return closed();
        if (e.kind.empty() || e.kind.size() > 64 || e.payload.size() > 16384) return fail("ws.store.constraint", "event out of bounds");
        s_.events.push_back(e);
        return okStatus();
    }
    Status insertProviderBudget(const ProviderBudgetRecord& b) override {
        if (done_) return closed();
        if (!budgetRowValid(b)) return fail("ws.store.constraint", "provider budget out of bounds");
        for (const auto& x : s_.budgets) {
            if (x.id == b.id) return fail("ws.store.constraint", "provider budget id exists");
            if (b.kind == BudgetKind::Session && x.kind == BudgetKind::Session && x.sessionLabel == b.sessionLabel)
                return fail("ws.store.constraint", "a session budget with this label exists");
            if (b.kind == BudgetKind::Role && x.kind == BudgetKind::Role && x.parent == b.parent && x.role == b.role)
                return fail("ws.store.constraint", "a budget for this role exists");
        }
        if (b.parent && !findBudget(s_, *b.parent)) return fail("ws.store.constraint", "parent budget does not exist");
        s_.budgets.push_back(b);
        return okStatus();
    }
    Status updateProviderBudgetGuards(const ProviderBudgetRecord& b) override {  // MG-2529
        if (done_) return closed();
        if (!budgetRowValid(b)) return fail("ws.store.constraint", "provider budget out of bounds");
        for (auto& x : s_.budgets)
            if (x.id == b.id) {
                x.maxCallCostMicros = b.maxCallCostMicros;
                x.breakerThreshold = b.breakerThreshold;
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown provider budget " + b.id.str());
    }
    Status insertProviderAttempt(const ProviderAttemptRecord& a) override {
        if (done_) return closed();
        if (!attemptRowValid(a)) return fail("ws.store.constraint", "provider attempt out of bounds");
        if (findAttempt(s_, a.id)) return fail("ws.store.constraint", "provider attempt id exists");
        if (!findBudget(s_, a.sessionBudget) || (a.roleBudget && !findBudget(s_, *a.roleBudget)))
            return fail("ws.store.constraint", "attempt references a missing budget");
        s_.attempts.push_back(a);
        return okStatus();
    }
    Status updateProviderAttempt(const ProviderAttemptRecord& a) override {
        if (done_) return closed();
        if (!attemptRowValid(a)) return fail("ws.store.constraint", "provider attempt out of bounds");
        for (auto& x : s_.attempts)
            if (x.id == a.id) {
                x.state = a.state;
                x.dispatched = a.dispatched;
                x.usageKnown = a.usageKnown;
                x.inputTokens = a.inputTokens;
                x.outputTokens = a.outputTokens;
                x.costMicros = a.costMicros;
                x.overrun = a.overrun;
                x.failureCode = a.failureCode;
                x.updatedAt = a.updatedAt;
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown provider attempt");
    }
    Result<std::int64_t> appendProviderAudit(const ProviderAuditRecord& e) override {
        if (done_) return closed().error();
        if (e.attempt && !findAttempt(s_, *e.attempt)) return fail("ws.store.constraint", "audit references a missing attempt").error();
        if (e.resultHash || e.linkedAt) return fail("ws.store.constraint", "a new audit row carries no link").error();
        ProviderAuditRecord row = e;
        row.seq = ++s_.lastAuditSeq;
        // MG-1718: chain to the last chained row (genesis when none); a caller's values are never trusted.
        std::string prev(kAuditChainGenesis);
        for (auto it = s_.audit.rbegin(); it != s_.audit.rend(); ++it)
            if (it->chainHash) {
                prev = *it->chainHash;
                break;
            }
        row.linkHash.reset();
        row.chainHash = auditChainHash(prev, row);
        s_.audit.push_back(row);
        return row.seq;
    }
    Status linkProviderAudit(std::int64_t seq, const ResultLink& link, UtcTime at) override {
        if (done_) return closed();
        if (!s_.blobs.count(link.resultHash)) return fail("ws.store.constraint", "result blob missing");
        if (link.revision && !s_.revisions.count(*link.revision)) return fail("ws.store.constraint", "revision missing");
        if (link.candidate) return fail("ws.store.constraint", "candidate missing");
        for (auto& e : s_.audit)
            if (e.seq == seq) {
                if (e.resultHash) return fail("ws.store.constraint", "audit row already linked");
                e.resultHash = link.resultHash;
                e.candidate = link.candidate;
                e.revision = link.revision;
                e.linkedAt = at;
                if (e.chainHash) e.linkHash = auditLinkHash(*e.chainHash, e);  // MG-1718: unchained rows stay unchained
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown audit row");
    }
    Status eraseProviderAudit(UtcTime) override {  // MG-4207; lastAuditSeq stays, so no number is given twice
        if (done_) return closed();
        if (!s_.transcripts.empty()) return fail("ws.store.constraint", "a transcript refers to an audit row");
        s_.audit.clear();
        std::erase_if(s_.events, [](const EventRecord& e) { return e.kind == kAuditBuildEvent; });
        return okStatus();
    }
    Status putTranscriptSettings(const TranscriptSettingsRecord& t) override {
        if (done_) return closed();
        if (t.retentionDays < 1 || t.retentionDays > 365) return fail("ws.store.constraint", "retention must be 1..365 days");
        s_.transcriptSettings = t;
        return okStatus();
    }
    Status putViewPreference(std::string_view scope, std::string_view key, std::string_view value, UtcTime) override {
        if (done_) return closed();
        // The same limits as the view_preferences CHECK constraints (MG-319 schema).
        if (scope.empty() || scope.size() > 64 || key.empty() || key.size() > 128 || value.size() > 4096)
            return fail("ws.store.constraint", "view preference outside the column limits");
        s_.viewPrefs[{std::string(scope), std::string(key)}] = std::string(value);
        return okStatus();
    }
    Result<std::int64_t> insertTranscript(const ProviderTranscriptRecord& t) override {
        if (done_) return closed().error();
        if (!findAudit(s_, t.info.auditSeq)) return fail("ws.store.constraint", "transcript references a missing audit row").error();
        if (findTranscriptForAudit(s_, t.info.auditSeq)) return fail("ws.store.constraint", "audit row already has a transcript").error();
        if (t.ciphertext.empty() || t.ciphertext.size() > 2097152 || !(t.info.expiresAt > t.info.createdAt) ||
            (t.info.scheme != "dpapi-user-v1" && t.info.scheme != "test-only-v1"))
            return fail("ws.store.constraint", "transcript out of bounds").error();
        ProviderTranscriptRecord row = t;
        row.info.seq = ++s_.lastTranscriptSeq;
        row.info.cipherBytes = static_cast<std::int64_t>(row.ciphertext.size());
        s_.transcripts.push_back(std::move(row));
        return s_.lastTranscriptSeq;
    }
    // MG-338/MG-359: the same referential and size rules as schema 0001.
    Status insertSession(const WorkspaceSessionRecord& r) override {
        if (done_) return closed();
        if (!sessionRowValid(r)) return fail("ws.store.constraint", "session out of bounds");
        if (findSession(s_, r.id)) return fail("ws.store.constraint", "session id exists");
        if (std::none_of(s_.branches.begin(), s_.branches.end(), [&](const BranchRecord& b) { return b.id == r.branch; }))
            return fail("ws.store.constraint", "session branch does not exist");
        if (r.briefHash && !s_.blobs.count(*r.briefHash)) return fail("ws.store.constraint", "session brief blob does not exist");
        s_.sessions.push_back(r);
        return okStatus();
    }
    Status updateSession(const WorkspaceSessionRecord& r) override {
        if (done_) return closed();
        if (!sessionRowValid(r)) return fail("ws.store.constraint", "session out of bounds");
        if (r.briefHash && !s_.blobs.count(*r.briefHash)) return fail("ws.store.constraint", "session brief blob does not exist");
        for (auto& x : s_.sessions)
            if (x.id == r.id) {
                x.mode = r.mode;
                x.briefHash = r.briefHash;
                x.policy = r.policy;
                x.status = r.status;
                x.updatedAt = r.updatedAt;
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown session");
    }
    Status insertTask(const TaskRecord& t) override {
        if (done_) return closed();
        if (!taskRowValid(t)) return fail("ws.store.constraint", "task out of bounds");
        if (findTask(s_, t.id)) return fail("ws.store.constraint", "task id exists");
        if (!findSession(s_, t.session)) return fail("ws.store.constraint", "task session does not exist");
        if (!s_.revisions.count(t.baseRevision)) return fail("ws.store.constraint", "task base revision does not exist");
        s_.tasks.push_back(t);
        return okStatus();
    }
    Status updateTask(const TaskRecord& t) override {
        if (done_) return closed();
        if (!taskRowValid(t)) return fail("ws.store.constraint", "task out of bounds");
        if (!s_.revisions.count(t.baseRevision)) return fail("ws.store.constraint", "task base revision does not exist");
        for (auto& x : s_.tasks)
            if (x.id == t.id) {
                if (x.session != t.session) return fail("ws.store.constraint", "a task cannot move to another session");
                const UtcTime created = x.createdAt;
                x = t;
                x.createdAt = created;
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown task");
    }
    Status insertTaskDependency(const TaskDependencyRow& d) override {
        if (done_) return closed();
        if (d.task == d.dependsOn) return fail("ws.store.constraint", "a task cannot depend on itself");
        if (!findTask(s_, d.task) || !findTask(s_, d.dependsOn)) return fail("ws.store.constraint", "dependency references a missing task");
        for (const auto& x : s_.dependencies)
            if (x.task == d.task && x.dependsOn == d.dependsOn) return fail("ws.store.constraint", "dependency exists");
        s_.dependencies.push_back(d);
        return okStatus();
    }
    // MG-389: referential checks mirror the schema's ON DELETE RESTRICT foreign keys.
    Status deleteBranch(const BranchId& id) override {
        if (done_) return closed();
        for (const auto& s : s_.sessions)
            if (s.branch == id) return fail("ws.store.constraint", "a session uses branch " + id.str());
        for (const auto& c : s_.checkpoints)
            if (c.branch == id) return fail("ws.store.constraint", "a checkpoint uses branch " + id.str());
        // Versions recorded on the branch are a deferred reference (as in the schema): the caller removes them in the same
        // transaction (MemoryWorkspaceStore keeps no commit-time check; the SQLite adapter checks at commit).
        auto it = std::find_if(s_.branches.begin(), s_.branches.end(), [&](const BranchRecord& b) { return b.id == id; });
        if (it == s_.branches.end()) return fail("ws.store.constraint", "unknown branch " + id.str());
        s_.branches.erase(it);
        return okStatus();
    }
    Status deleteRevision(const RevisionId& id) override {
        if (done_) return closed();
        if (!s_.revisions.count(id)) return fail("ws.store.constraint", "unknown version " + id.str());
        auto used = [&](const std::string& what) { return fail("ws.store.constraint", what + " references version " + id.str()); };
        for (const auto& [rid, r] : s_.revisions)
            if (rid != id && std::find(r.parents.begin(), r.parents.end(), id) != r.parents.end()) return used("version " + rid.str());
        const BranchId own = s_.revisions.at(id).branch;
        for (const auto& b : s_.branches)
            if (b.id != own && (b.head == id || b.forkedFrom == id)) return used("branch " + b.name);
        for (const auto& d : s_.decisions)
            if (d.baseRevision == id || d.resultRevision == id) return used("a decision");
        for (const auto& t : s_.tasks)
            if (t.baseRevision == id) return used("a task");
        for (const auto& [cid, c] : s_.candidates)
            if (c.baseRevision == id) return used("a candidate row");
        for (const auto& c : s_.checkpoints)
            if (c.revision == id) return used("a checkpoint");
        // The version's own branch stops pointing at it (the caller removes that branch in the same transaction).
        for (auto& b : s_.branches)
            if (b.id == own) {
                if (b.head == id) b.head.reset();
                if (b.forkedFrom == id) b.forkedFrom.reset();
            }
        s_.revisions.erase(id);
        return okStatus();
    }
    Status deleteBlob(const std::string& hash) override {
        if (done_) return closed();
        auto it = s_.blobs.find(hash);
        if (it == s_.blobs.end()) return fail("ws.store.constraint", "unknown content " + hash);
        auto used = [&](const std::string& what) { return fail("ws.store.constraint", what + " references content " + hash); };
        for (const auto& [rid, r] : s_.revisions)
            if (r.envelopeHash == hash || r.scoreHash == hash || r.constraintHash == hash || r.lockHash == hash || r.planHash == hash)
                return used("version " + rid.str());
        for (const auto& [cid, c] : s_.candidates)
            if (c.resultHash == hash || c.patchHash == hash) return used("a candidate row");
        for (const auto& [aid, a] : s_.taskAttempts)
            if (a.responseHash == hash) return used("an attempt");
        for (const auto& s : s_.sessions)
            if (s.briefHash == hash) return used("a session");
        for (const auto& c : s_.checkpoints)
            if (c.draftHash == hash) return used("a checkpoint");
        s_.blobs.erase(it);
        return okStatus();
    }
    // MG-450: the same rules as migration 0008.
    Result<std::int64_t> insertPrompt(const PromptRecord& r) override {
        if (done_) return closed().error();
        if (r.source != "plan" && r.source != "quick_start" && r.source != "reuse")
            return fail("ws.store.constraint", "unknown prompt source").error();
        if (r.promptText.size() > 16384 || r.briefJson.size() > 65536 || r.erasedAt)
            return fail("ws.store.constraint", "prompt out of bounds").error();
        bool branch = false;
        for (const auto& b : s_.branches) branch = branch || b.id == r.branch;
        if (!branch || !s_.revisions.count(r.revision)) return fail("ws.store.constraint", "prompt references a missing branch or version").error();
        PromptRecord row = r;
        row.seq = ++s_.lastPromptSeq;
        s_.prompts.push_back(std::move(row));
        return s_.lastPromptSeq;
    }
    Status erasePrompt(std::int64_t seq, UtcTime at) override {
        if (done_) return closed();
        for (auto& p : s_.prompts)
            if (p.seq == seq) {
                if (p.erasedAt) return fail("ws.store.constraint", "prompt already erased");
                std::fill(p.promptText.begin(), p.promptText.end(), '\0');
                std::fill(p.briefJson.begin(), p.briefJson.end(), '\0');
                p.promptText.clear();
                p.briefJson.clear();
                p.erasedAt = at;
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown prompt");
    }
    Status eraseTranscript(std::int64_t seq) override {
        if (done_) return closed();
        for (auto it = s_.transcripts.begin(); it != s_.transcripts.end(); ++it)
            if (it->info.seq == seq) {
                std::fill(it->ciphertext.begin(), it->ciphertext.end(), '\0');
                s_.transcripts.erase(it);
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown transcript");
    }
    Status commit() override {
        if (done_) return closed();
        done_ = true;
        if (owner_.failNextCommit_.exchange(false)) return fail("ws.store.io", "simulated commit failure (test hook)");
        if (int left = owner_.failCommitAfter_.load(); left >= 0) {  // MG-4109 test hook
            owner_.failCommitAfter_ = left - 1;
            if (left == 0) return fail("ws.store.io", "simulated commit failure (test hook)");
        }
        auto next = std::make_shared<const State>(std::move(s_));
        {
            std::lock_guard g(owner_.published_->mutex);
            owner_.published_->state = std::move(next);
        }
        ++owner_.publishedCommits_;
        lock_.unlock();
        // MG-563 test hook: the change is published, yet the caller sees a failure (uncertain outcome).
        if (owner_.reportNextCommitFailed_.exchange(false)) return fail("ws.store.io", "commit outcome uncertain (test hook)");
        return okStatus();
    }

private:
    const State& st() const { return s_; }
    static Status closed() { return fail("ws.store.closed", "transaction already finished"); }
    bool hasBranch(const BranchId& b) const {
        for (const auto& x : s_.branches)
            if (x.id == b) return true;
        return false;
    }
    bool attemptExists(const AttemptId& id) const { return s_.taskAttempts.count(id) != 0; }
    Status checkJournal(const JournalEntry& e) const {
        if (!s_.taskAttempts.count(e.attempt)) return fail("ws.store.constraint", "journal attempt does not exist");
        if (e.retryOf && (!s_.taskAttempts.count(*e.retryOf) || *e.retryOf == e.attempt))
            return fail("ws.store.constraint", "journal retry_of must name another existing attempt");
        if (e.requestDigest.size() != 64 ||
            !std::all_of(e.requestDigest.begin(), e.requestDigest.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }))
            return fail("ws.store.constraint", "request digest must be 64 lowercase hex characters");
        if (e.resolvedBy && (e.resolvedBy->empty() || e.resolvedBy->size() > 32)) return fail("ws.store.constraint", "resolved_by out of bounds");
        if (e.providerAttempt) {  // migration 0006: existing provider attempt, linked by at most one entry
            if (!findAttempt(s_, *e.providerAttempt)) return fail("ws.store.constraint", "journal provider attempt does not exist");
            for (const auto& [id, x] : s_.journal)
                if (id != e.attempt && x.providerAttempt && *x.providerAttempt == *e.providerAttempt)
                    return fail("ws.store.constraint", "provider attempt is already linked to another journal entry");
        }
        return okStatus();
    }
    Status checkAttemptFields(std::int64_t reserved, const Usage& u, const std::optional<std::string>& responseHash) const {
        if (reserved < 0) return fail("ws.store.constraint", "reserved budget must be >= 0");
        const bool anyUsage = u.inputTokens || u.outputTokens || u.costMicros;
        if (!u.known && anyUsage) return fail("ws.store.constraint", "unknown usage carries no numbers");
        for (const auto& v : {u.inputTokens, u.outputTokens, u.costMicros})
            if (v && *v < 0) return fail("ws.store.constraint", "usage must be >= 0");
        if (responseHash && !s_.blobs.count(*responseHash)) return fail("ws.store.constraint", "attempt response blob missing");
        return okStatus();
    }
    MemoryWorkspaceStore& owner_;
    std::unique_lock<std::timed_mutex> lock_;
    State s_;
    MapBlobStore blobs_;
    bool done_ = false;
};

MemoryWorkspaceStore::MemoryWorkspaceStore(bool readOnly, std::chrono::milliseconds busyTimeout)
    : published_(std::make_shared<Published>()), busyTimeout_(busyTimeout), readOnly_(readOnly) {
    published_->state = std::make_shared<const State>();
}
MemoryWorkspaceStore::~MemoryWorkspaceStore() = default;

std::shared_ptr<const MemoryWorkspaceStore::State> MemoryWorkspaceStore::current() const {
    std::lock_guard g(published_->mutex);
    return published_->state;
}

Result<std::unique_ptr<StoreReader>> MemoryWorkspaceStore::read() {
    return std::unique_ptr<StoreReader>(std::make_unique<MemoryReader>(current()));
}

Result<std::unique_ptr<StoreTransaction>> MemoryWorkspaceStore::write() {
    // MG-1146: no song workspace write inside a GEN tool call (the guard records it; nothing is written).
    if (core::guardWrite("ws.store.write"))
        return Result<std::unique_ptr<StoreTransaction>>::fail("gen.not_read_only", "a GEN tool call may not write the song workspace");
    if (readOnly_) return Result<std::unique_ptr<StoreTransaction>>::fail("ws.store.read_only", "workspace storage is read-only");
    std::unique_lock<std::timed_mutex> lock(writer_, std::defer_lock);
    const bool mine = withWriteWait(writeWait_, static_cast<int>(busyTimeout_.count()),
                                    [&](int ms) { return lock.try_lock_for(std::chrono::milliseconds(ms)); });
    if (!mine)
        return Result<std::unique_ptr<StoreTransaction>>::fail("ws.store.busy", "another writer holds the workspace");
    auto base = current();  // taken after the writer lock: the transaction sees the latest committed state
    return std::unique_ptr<StoreTransaction>(std::make_unique<MemoryTransaction>(*this, std::move(lock), *base));
}

bool MemoryWorkspaceStore::readOnly() const { return readOnly_; }
void MemoryWorkspaceStore::setReadOnly(bool readOnly) { readOnly_ = readOnly; }
WorkspaceStore::ReadingOpener MemoryWorkspaceStore::readingOpener() const {
    return [published = published_]() -> Result<std::unique_ptr<WorkspaceStore>> {
        auto store = std::make_unique<MemoryWorkspaceStore>(true);
        store->published_ = published;
        return std::unique_ptr<WorkspaceStore>(std::move(store));
    };
}
void MemoryWorkspaceStore::failNextCommitForTest() { failNextCommit_ = true; }
void MemoryWorkspaceStore::failCommitAfterForTest(int letThrough) { failCommitAfter_ = letThrough; }
std::size_t MemoryWorkspaceStore::publishedCommitsForTest() const { return publishedCommits_.load(); }
void MemoryWorkspaceStore::reportNextCommitFailedForTest() { reportNextCommitFailed_ = true; }
void MemoryWorkspaceStore::failSubjectReadsForTest() {
    std::lock_guard w(writer_);
    std::lock_guard g(published_->mutex);
    auto next = std::make_shared<State>(*published_->state);
    next->subjectReadsFailForTest = true;
    published_->state = std::move(next);
}

bool MemoryWorkspaceStore::corruptBlobForTest(std::string_view hash, std::string bytes) {
    std::lock_guard w(writer_);
    std::lock_guard g(published_->mutex);
    auto next = std::make_shared<State>(*published_->state);
    auto it = next->blobs.find(hash);
    if (it == next->blobs.end()) return false;
    it->second.bytes = std::make_shared<const std::string>(std::move(bytes));
    published_->state = std::move(next);
    return true;
}

std::optional<std::string> MemoryWorkspaceStore::storedBlobBytesForTest(std::string_view hash) const {
    const auto state = current();
    const auto it = state->blobs.find(hash);
    if (it == state->blobs.end()) return std::nullopt;
    return *it->second.bytes;
}

bool MemoryWorkspaceStore::loseRevisionForTest(const RevisionId& id) {
    std::lock_guard w(writer_);
    std::lock_guard g(published_->mutex);
    auto next = std::make_shared<State>(*published_->state);
    if (next->revisions.erase(id) == 0) return false;
    published_->state = std::move(next);
    return true;
}

Result<std::uint64_t> pinnedRunOrdinal(StoreReader& reader, UtcTime clock) {
    // MG-5341: all events, as songLabel (song_origin.cpp). An event left out would give a later run the ids of an earlier one.
    auto events = reader.events(static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));
    if (!events.ok()) return events.error();
    std::uint64_t n = 0;
    for (const auto& e : events.value())
        if (e.createdAt.ms == clock.ms) ++n;
    return n;
}

}  // namespace mg::ws
