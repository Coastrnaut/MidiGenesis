// Workspace storage port helpers and the in-memory reference store (MG-322). See include/midigenesis/workspace/store.h.
#include "midigenesis/workspace/store.h"

#include <algorithm>
#include <functional>
#include <map>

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

std::string_view sessionModeName(SessionMode m) {
    switch (m) {
        case SessionMode::Guided: return "guided";
        case SessionMode::Collaborative: return "collaborative";
        case SessionMode::Autonomous: return "autonomous";
    }
    return "guided";
}
std::optional<SessionMode> sessionModeFromName(std::string_view name) {
    for (SessionMode m : {SessionMode::Guided, SessionMode::Collaborative, SessionMode::Autonomous})
        if (sessionModeName(m) == name) return m;
    return std::nullopt;
}
std::string_view sessionStatusName(SessionStatus s) {
    switch (s) {
        case SessionStatus::Active: return "active";
        case SessionStatus::Paused: return "paused";
        case SessionStatus::Completed: return "completed";
        case SessionStatus::Cancelled: return "cancelled";
        case SessionStatus::Interrupted: return "interrupted";
    }
    return "active";
}
std::optional<SessionStatus> sessionStatusFromName(std::string_view name) {
    for (SessionStatus s : {SessionStatus::Active, SessionStatus::Paused, SessionStatus::Completed, SessionStatus::Cancelled, SessionStatus::Interrupted})
        if (sessionStatusName(s) == name) return s;
    return std::nullopt;
}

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
    std::vector<ProviderBudgetRecord> budgets;    // MG-485, creation order
    std::vector<ProviderAttemptRecord> attempts;  // MG-485, creation order
    std::vector<ProviderAuditRecord> audit;       // MG-490, sequence order
    std::int64_t lastAuditSeq = 0;
    std::optional<TranscriptSettingsRecord> transcriptSettings;  // MG-491
    std::vector<ProviderTranscriptRecord> transcripts;
    std::int64_t lastTranscriptSeq = 0;
    std::vector<SessionRow> sessions;             // MG-359, insertion order
    std::vector<TaskRow> tasks;                   // MG-359, insertion order
    std::vector<TaskDependencyRow> dependencies;  // MG-359, insertion order
};

namespace {

using State = MemoryWorkspaceStore::State;

// Verified BlobStore view over a blob map (read-only when `writable` is null).
class MapBlobStore final : public BlobStore {
public:
    MapBlobStore(const BlobMap* readMap, BlobMap* writable) : read_(readMap), write_(writable) {}
    Result<PutResult> put(BlobKind kind, std::string_view bytes) override {
        if (!write_) return Result<PutResult>::fail("ws.store.read_only", "blob writes need a write transaction");
        if (bytes.size() > kMaxBlobBytes) return Result<PutResult>::fail("ws.blob.too_large", "blob exceeds 64 MiB");
        const std::string h = contentHash(kind, bytes);
        BlobRef ref{h, kind, bytes.size()};
        if (auto it = write_->find(h); it != write_->end()) {
            if (contentHash(it->second.kind, *it->second.bytes) != h)
                return Result<PutResult>::fail("ws.blob.corrupt", "stored copy of " + h + " no longer matches its hash");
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
#define MG_MEMORY_READ_METHODS                                                                                                Result<std::optional<WorkspaceRecord>> workspace() override { return st().workspace; }                                  Result<std::vector<BranchRecord>> branches() override { return st().branches; }                                         Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override { return findRevision(st(), id); }        Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& branch) override {                                 return findCheckpoint(st(), branch);                                                                                }                                                                                                                       Result<std::uint64_t> maxSequence() override { return st().maxSequence; }                                               Result<std::vector<EventRecord>> events(std::size_t limit) override { return newestEvents(st(), limit); }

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
    Result<bool> candidateExists(const CandidateId&) override { return false; } /* candidates arrive with MG-363 */ \
    Result<std::optional<TranscriptSettingsRecord>> transcriptSettings() override { return st().transcriptSettings; } \
    Result<std::optional<ProviderTranscriptRecord>> transcript(std::int64_t seq) override { return findTranscript(st(), seq); } \
    Result<std::optional<TranscriptInfo>> transcriptForAudit(std::int64_t a) override { return findTranscriptForAudit(st(), a); } \
    Result<std::vector<TranscriptInfo>> transcriptList() override { return transcriptInfos(st()); }                  \
    Result<std::vector<std::int64_t>> expiredTranscripts(UtcTime now) override { return expiredSeqs(st(), now); }

// MG-359: mirrors the CHECK constraints of the MG-319 sessions / tasks tables.
bool sessionRowValid(const SessionRow& r) {
    return !r.id.isNull() && !r.branch.isNull() && r.policy.size() <= 16384 && (!r.briefHash || isContentHash(*r.briefHash));
}
bool taskStatusValid(std::string_view s) {
    for (const char* v : {"queued", "running", "waiting_review", "approved", "rejected", "failed", "interrupted", "uncertain", "cancelled", "skipped"})
        if (s == v) return true;
    return false;
}
bool taskRowValid(const TaskRow& t) {
    return !t.id.isNull() && !t.session.isNull() && !t.baseRevision.isNull() && !t.role.empty() && t.role.size() <= 32 &&
           t.scope.size() <= 4000 && t.readSet.size() <= 16384 && t.writeSet.size() <= 16384 && !t.providerProfile.empty() &&
           t.providerProfile.size() <= 64 && t.callBudget >= 0 && taskStatusValid(t.status) && t.reason.size() <= 2000;
}
std::optional<SessionRow> findSession(const State& s, const SessionId& id) {
    for (const auto& r : s.sessions)
        if (r.id == id) return r;
    return std::nullopt;
}
std::optional<TaskRow> findTask(const State& s, const TaskId& id) {
    for (const auto& t : s.tasks)
        if (t.id == id) return t;
    return std::nullopt;
}
std::vector<TaskRow> sessionTasks(const State& s, const SessionId& id) {
    std::vector<TaskRow> out;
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
std::vector<EventRecord> subjectEvents(const State& s, std::string_view subject) {
    std::vector<EventRecord> out;
    for (const auto& e : s.events)
        if (e.subject && *e.subject == subject) out.push_back(e);
    return out;
}

#define MG_MEMORY_SESSION_READ_METHODS                                                                                  \
    Result<std::vector<SessionRow>> sessions() override { return st().sessions; }                                      \
    Result<std::optional<SessionRow>> session(const SessionId& id) override { return findSession(st(), id); }          \
    Result<std::vector<TaskRow>> tasks(const SessionId& id) override { return sessionTasks(st(), id); }                \
    Result<std::optional<TaskRow>> task(const TaskId& id) override { return findTask(st(), id); }                      \
    Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& id) override {                            \
        return sessionDependencies(st(), id);                                                                          \
    }                                                                                                                  \
    Result<std::vector<EventRecord>> eventsFor(std::string_view subject) override { return subjectEvents(st(), subject); }

class MemoryReader final : public StoreReader {
public:
    MG_MEMORY_READ_METHODS
    MG_MEMORY_PROVIDER_READ_METHODS
    MG_MEMORY_SESSION_READ_METHODS
    explicit MemoryReader(std::shared_ptr<const State> s) : s_(std::move(s)), blobs_(&s_->blobs, nullptr) {}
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
    MemoryTransaction(MemoryWorkspaceStore& owner, std::unique_lock<std::timed_mutex> lock, const State& base)
        : owner_(owner), lock_(std::move(lock)), s_(base), blobs_(nullptr, &s_.blobs) {}
    const BlobStore& blobs() override { return blobs_; }
    BlobStore& writeBlobs() override { return blobs_; }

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
                return okStatus();
            }
        return fail("ws.store.constraint", "unknown audit row");
    }
    Status putTranscriptSettings(const TranscriptSettingsRecord& t) override {
        if (done_) return closed();
        if (t.retentionDays < 1 || t.retentionDays > 365) return fail("ws.store.constraint", "retention must be 1..365 days");
        s_.transcriptSettings = t;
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
    Status insertSession(const SessionRow& r) override {
        if (done_) return closed();
        if (!sessionRowValid(r)) return fail("ws.store.constraint", "session out of bounds");
        if (findSession(s_, r.id)) return fail("ws.store.constraint", "session id exists");
        if (std::none_of(s_.branches.begin(), s_.branches.end(), [&](const BranchRecord& b) { return b.id == r.branch; }))
            return fail("ws.store.constraint", "session branch does not exist");
        if (r.briefHash && !s_.blobs.count(*r.briefHash)) return fail("ws.store.constraint", "session brief blob does not exist");
        s_.sessions.push_back(r);
        return okStatus();
    }
    Status updateSession(const SessionRow& r) override {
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
    Status insertTask(const TaskRow& t) override {
        if (done_) return closed();
        if (!taskRowValid(t)) return fail("ws.store.constraint", "task out of bounds");
        if (findTask(s_, t.id)) return fail("ws.store.constraint", "task id exists");
        if (!findSession(s_, t.session)) return fail("ws.store.constraint", "task session does not exist");
        if (!s_.revisions.count(t.baseRevision)) return fail("ws.store.constraint", "task base revision does not exist");
        s_.tasks.push_back(t);
        return okStatus();
    }
    Status updateTask(const TaskRow& t) override {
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
        auto next = std::make_shared<const State>(std::move(s_));
        {
            std::lock_guard g(owner_.stateMutex_);
            owner_.state_ = std::move(next);
        }
        lock_.unlock();
        return okStatus();
    }

private:
    const State& st() const { return s_; }
    static Status closed() { return fail("ws.store.closed", "transaction already finished"); }
    MemoryWorkspaceStore& owner_;
    std::unique_lock<std::timed_mutex> lock_;
    State s_;
    MapBlobStore blobs_;
    bool done_ = false;
};

MemoryWorkspaceStore::MemoryWorkspaceStore(bool readOnly, std::chrono::milliseconds busyTimeout)
    : state_(std::make_shared<const State>()), busyTimeout_(busyTimeout), readOnly_(readOnly) {}
MemoryWorkspaceStore::~MemoryWorkspaceStore() = default;

std::shared_ptr<const MemoryWorkspaceStore::State> MemoryWorkspaceStore::current() const {
    std::lock_guard g(stateMutex_);
    return state_;
}

Result<std::unique_ptr<StoreReader>> MemoryWorkspaceStore::read() {
    return std::unique_ptr<StoreReader>(std::make_unique<MemoryReader>(current()));
}

Result<std::unique_ptr<StoreTransaction>> MemoryWorkspaceStore::write() {
    if (readOnly_) return Result<std::unique_ptr<StoreTransaction>>::fail("ws.store.read_only", "workspace storage is read-only");
    std::unique_lock<std::timed_mutex> lock(writer_, std::defer_lock);
    if (!lock.try_lock_for(busyTimeout_))
        return Result<std::unique_ptr<StoreTransaction>>::fail("ws.store.busy", "another writer holds the workspace");
    auto base = current();  // taken after the writer lock: the transaction sees the latest committed state
    return std::unique_ptr<StoreTransaction>(std::make_unique<MemoryTransaction>(*this, std::move(lock), *base));
}

bool MemoryWorkspaceStore::readOnly() const { return readOnly_; }
void MemoryWorkspaceStore::setReadOnly(bool readOnly) { readOnly_ = readOnly; }
void MemoryWorkspaceStore::failNextCommitForTest() { failNextCommit_ = true; }

bool MemoryWorkspaceStore::corruptBlobForTest(std::string_view hash, std::string bytes) {
    std::lock_guard w(writer_);
    std::lock_guard g(stateMutex_);
    auto next = std::make_shared<State>(*state_);
    auto it = next->blobs.find(hash);
    if (it == next->blobs.end()) return false;
    it->second.bytes = std::make_shared<const std::string>(std::move(bytes));
    state_ = std::move(next);
    return true;
}

}  // namespace mg::ws
