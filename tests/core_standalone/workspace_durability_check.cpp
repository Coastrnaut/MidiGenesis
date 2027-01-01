// Qt-free durability policy check (MG-337): links only mg_core and runs in every preset including core-only.
// The classification matrix of effective engine settings, UNC detection, the durability event payload, the save
// tracker state machine (saved only from a commit result, sticky failure, concurrent updates) and the writer-queue
// integration: a store decorator observes the tracker at the moment the transaction commits (must be "saving", never
// "saved"), and an injected commit failure leaves the tracker failed and the head unchanged.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/writer_queue.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

EffectiveModes modes(const char* journal, int sync, bool fk, bool ro = false) {
    return EffectiveModes{"3.53.0", journal, sync, fk, ro};
}

int checkClassification() {
    const DurabilityRequest writable{};
    DurabilityRequest fallback{};
    fallback.allowRollbackFallback = true;
    DurabilityRequest ro{};
    ro.readOnly = true;
    CHECK(assessDurability(modes("wal", 2, true), writable).cls == DurabilityClass::Durable);
    CHECK(!assessDurability(modes("wal", 2, true), writable).refusal);
    CHECK(assessDurability(modes("wal", 3, true), writable).cls == DurabilityClass::Durable);
    auto normal = assessDurability(modes("wal", 1, true), writable);
    CHECK(normal.cls == DurabilityClass::Refused && normal.refusal && normal.refusal->code == "ws.store.pragma");
    CHECK(normal.refusal->message.find("synchronous=1") != std::string::npos);
    auto noFk = assessDurability(modes("wal", 2, false), fallback);
    CHECK(noFk.cls == DurabilityClass::Refused && noFk.refusal->code == "ws.store.pragma");
    auto del = assessDurability(modes("delete", 2, true), writable);
    CHECK(del.cls == DurabilityClass::Refused && del.refusal->code == "ws.store.durability");
    CHECK(del.refusal->message.find("journal_mode=delete") != std::string::npos);
    CHECK(assessDurability(modes("delete", 2, true), fallback).cls == DurabilityClass::Fallback);
    CHECK(assessDurability(modes("delete", 3, true), fallback).cls == DurabilityClass::Fallback);
    CHECK(assessDurability(modes("delete", 1, true), fallback).refusal->code == "ws.store.pragma");
    CHECK(assessDurability(modes("memory", 2, true), fallback).refusal->code == "ws.store.durability");
    CHECK(assessDurability(modes("truncate", 2, true), fallback).cls == DurabilityClass::Refused);
    CHECK(assessDurability(modes("off", 2, true), writable).cls == DurabilityClass::Refused);
    CHECK(assessDurability(modes("delete", 2, true, true), ro).cls == DurabilityClass::ReadOnly);
    CHECK(assessDurability(modes("wal", 0, false, true), ro).cls == DurabilityClass::ReadOnly);
    DurabilityRequest net{};
    net.networkPath = true;
    auto n = assessDurability(modes("wal", 2, true), net);
    CHECK(n.cls == DurabilityClass::Durable && n.warnings == std::vector<std::string>{std::string(kNetworkLocationWarning)});
    CHECK(durabilityClassName(DurabilityClass::Durable) == "durable");
    CHECK(durabilityClassName(DurabilityClass::Fallback) == "fallback");
    CHECK(durabilityClassName(DurabilityClass::ReadOnly) == "read_only");
    CHECK(durabilityClassName(DurabilityClass::Refused) == "refused");
    return 0;
}

int checkNetworkPaths() {
    CHECK(isNetworkPath("\\\\server\\share\\song\\workspace.sqlite"));
    CHECK(isNetworkPath("//server/share/workspace.sqlite"));
    CHECK(isNetworkPath("\\\\?\\UNC\\server\\share\\workspace.sqlite"));
    CHECK(isNetworkPath("\\\\?\\unc\\server\\share\\x"));
    CHECK(!isNetworkPath("\\\\?\\C:\\songs\\workspace.sqlite"));
    CHECK(!isNetworkPath("\\\\.\\pipe\\x"));
    CHECK(!isNetworkPath("C:\\songs\\workspace.sqlite"));
    CHECK(!isNetworkPath("C:/songs/workspace.sqlite"));
    CHECK(!isNetworkPath("songs/workspace.sqlite"));
    CHECK(!isNetworkPath("\\songs\\workspace.sqlite"));
    CHECK(!isNetworkPath(""));
    return 0;
}

int checkPayload() {
    DurabilityRequest net{};
    net.networkPath = true;
    const auto rep = assessDurability(modes("wal", 2, true), net);
    const std::string p = durabilityEventPayload(rep);
    auto j = mg::Json::parse(p);
    CHECK(j.ok());
    CHECK(j.value()["actor"].asString() == "system");
    CHECK(j.value()["class"].asString() == "durable");
    CHECK(j.value()["engine"].asString() == "3.53.0");
    CHECK(j.value()["journal_mode"].asString() == "wal");
    CHECK(j.value()["synchronous"].asInt() == 2);
    CHECK(j.value()["foreign_keys"].asBool() == true);
    CHECK(j.value()["warnings"].size() == 1 && j.value()["warnings"].asArray()[0].asString() == "network_location");
    CHECK(j.value().size() == 7);  // nothing else (no path)
    CHECK(p.size() < 16384);
    return 0;
}

int checkTracker() {
    SaveTracker t;
    CHECK(t.view().state == SaveState::Clean && t.criticalPersistenceAvailable());
    t.markPending();
    CHECK(t.view().state == SaveState::Pending);
    t.beginSave();
    CHECK(t.view().state == SaveState::Saving && t.view().saving);
    const RevisionToken tok{7, std::string(64, 'a')};
    t.committed(tok);
    CHECK(t.view().state == SaveState::Saved && !t.view().saving && t.view().token == tok && t.view().commits == 1);
    t.markPending();
    t.beginSave();
    t.failed({"ws.store.io", "disk error"});
    CHECK(t.view().state == SaveState::Failed && t.view().error && t.view().error->code == "ws.store.io");
    CHECK(!t.criticalPersistenceAvailable());
    CHECK(t.view().token == tok);  // the last committed version is still known
    t.markPending();
    t.beginSave();
    CHECK(t.view().state == SaveState::Failed && t.view().saving);  // sticky
    t.failed({"ws.store.disk_full", "full"});
    CHECK(t.view().failures == 2 && t.view().error->code == "ws.store.disk_full");
    t.committed();  // a later successful mutation without a new revision clears the failure
    CHECK(t.view().state == SaveState::Saved && !t.view().error && t.view().token == tok && t.criticalPersistenceAvailable());
    // finish() maps results.
    mg::Result<CommitResult> bad = mg::Result<CommitResult>::fail("ws.service.stale", "stale");
    t.finish(bad);
    CHECK(t.view().state == SaveState::Failed);
    CommitResult good;
    good.token = RevisionToken{8, std::string(64, 'b')};
    t.finish(mg::Result<CommitResult>(good));
    CHECK(t.view().state == SaveState::Saved && t.view().token->sequence == 8);
    CHECK(saveStateName(SaveState::Clean) == "clean" && saveStateName(SaveState::Pending) == "pending" &&
          saveStateName(SaveState::Saving) == "saving" && saveStateName(SaveState::Saved) == "saved" &&
          saveStateName(SaveState::Failed) == "failed");
    // Concurrent updates stay consistent.
    SaveTracker c;
    std::vector<std::thread> th;
    for (int i = 0; i < 4; ++i)
        th.emplace_back([&c, i] {
            for (int k = 0; k < 500; ++k) {
                c.beginSave();
                if ((k + i) % 2) c.committed(RevisionToken{static_cast<std::uint64_t>(k + 1), std::string(64, 'c')});
                else c.failed({"ws.store.io", "x"});
                (void)c.view();
            }
        });
    for (auto& x : th) x.join();
    CHECK(c.view().commits + c.view().failures == 2000);
    return 0;
}

// A store decorator: forwards everything to a memory store and calls `onCommit` right before the inner commit.
class ObservedTransaction final : public StoreTransaction {
public:
    ObservedTransaction(std::unique_ptr<StoreTransaction> in, std::function<void()> onCommit) : in_(std::move(in)), on_(std::move(onCommit)) {}
    mg::Result<std::optional<WorkspaceRecord>> workspace() override { return in_->workspace(); }
    mg::Result<std::vector<BranchRecord>> branches() override { return in_->branches(); }
    mg::Status whole() override { return in_->whole(); }
    mg::Result<std::optional<RevisionRecord>> revision(const RevisionId& id) override { return in_->revision(id); }
    mg::Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& b) override { return in_->latestCheckpoint(b); }
    mg::Result<std::vector<CheckpointRecord>> draftCheckpoints(const BranchId& b, std::size_t limit) override { return in_->draftCheckpoints(b, limit); }
    mg::Result<std::uint64_t> maxSequence() override { return in_->maxSequence(); }
    mg::Result<std::vector<EventRecord>> events(std::size_t limit) override { return in_->events(limit); }
    const BlobStore& blobs() override { return in_->blobs(); }
    BlobStore& writeBlobs() override { return in_->writeBlobs(); }
    mg::Status insertWorkspace(const WorkspaceRecord& w) override { return in_->insertWorkspace(w); }
    mg::Status insertBranch(const BranchRecord& b) override { return in_->insertBranch(b); }
    mg::Status setBranchHead(const BranchId& b, const RevisionId& h) override { return in_->setBranchHead(b, h); }
    mg::Status insertRevision(const RevisionRecord& r) override { return in_->insertRevision(r); }
    mg::Status insertCheckpoint(const CheckpointRecord& c) override { return in_->insertCheckpoint(c); }
    mg::Status appendEvent(const EventRecord& e) override { return in_->appendEvent(e); }
    mg::Result<std::optional<WorkspaceSessionRecord>> session(const SessionId& id) override { return in_->session(id); }
    mg::Result<std::optional<TaskRecord>> task(const TaskId& id) override { return in_->task(id); }
    mg::Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) override { return in_->candidate(id); }
    mg::Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) override { return in_->proposal(id); }
    mg::Result<std::vector<DecisionRecord>> decisions(std::size_t limit) override { return in_->decisions(limit); }
    mg::Status insertSession(const WorkspaceSessionRecord& s) override { return in_->insertSession(s); }
    mg::Status insertTask(const TaskRecord& t) override { return in_->insertTask(t); }
    mg::Status insertCandidate(const CandidateRecord& c) override { return in_->insertCandidate(c); }
    mg::Status insertProposal(const ProposalRecord& p) override { return in_->insertProposal(p); }
    mg::Status insertDecision(const DecisionRecord& d) override { return in_->insertDecision(d); }
    mg::Status setProposalStatus(const ProposalId& id, ProposalStatus e, ProposalStatus n, UtcTime at) override {
        return in_->setProposalStatus(id, e, n, at);
    }
    mg::Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) override { return in_->attempt(id); }
    mg::Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> s, std::size_t l) override { return in_->attempts(s, l); }
    mg::Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) override { return in_->candidateForAttempt(id); }
    mg::Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> s, std::size_t l) override { return in_->proposals(s, l); }
    mg::Status insertAttempt(const AttemptRecord& a) override { return in_->insertAttempt(a); }
    mg::Result<std::optional<JournalEntry>> journalEntry(const AttemptId& id) override { return in_->journalEntry(id); }
    mg::Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& s) override { return in_->attemptsForSession(s); }
    // MG-485/490/491 provider persistence (forwarded unchanged).
    mg::Result<std::optional<ProviderBudgetRecord>> providerBudget(const BudgetId& id) override { return in_->providerBudget(id); }
    mg::Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view l) override { return in_->sessionBudget(l); }
    mg::Result<std::vector<ProviderBudgetRecord>> roleBudgets(const BudgetId& s) override { return in_->roleBudgets(s); }
    mg::Result<std::vector<ProviderBudgetRecord>> sessionBudgets() override { return in_->sessionBudgets(); }
    mg::Result<std::optional<ProviderAttemptRecord>> providerAttempt(const ProviderAttemptId& id) override { return in_->providerAttempt(id); }
    mg::Result<std::vector<ProviderAttemptRecord>> providerAttempts(const BudgetId& s) override { return in_->providerAttempts(s); }
    mg::Result<std::vector<ProviderAttemptRecord>> openProviderAttempts() override { return in_->openProviderAttempts(); }
    mg::Result<std::optional<ProviderAuditRecord>> providerAudit(std::int64_t seq) override { return in_->providerAudit(seq); }
    mg::Result<std::vector<ProviderAuditRecord>> providerAuditEntries(std::size_t l) override { return in_->providerAuditEntries(l); }
    mg::Result<std::vector<ProviderAuditRecord>> providerAuditForSession(std::string_view l) override { return in_->providerAuditForSession(l); }
    mg::Result<std::vector<ProviderAuditRecord>> providerAuditForResult(std::string_view h) override { return in_->providerAuditForResult(h); }
    mg::Result<bool> candidateExists(const CandidateId& id) override { return in_->candidateExists(id); }
    mg::Result<std::optional<TranscriptSettingsRecord>> transcriptSettings() override { return in_->transcriptSettings(); }
    mg::Result<std::optional<ProviderTranscriptRecord>> transcript(std::int64_t seq) override { return in_->transcript(seq); }
    mg::Result<std::optional<TranscriptInfo>> transcriptForAudit(std::int64_t a) override { return in_->transcriptForAudit(a); }
    mg::Result<std::vector<TranscriptInfo>> transcriptList() override { return in_->transcriptList(); }
    mg::Result<std::vector<std::int64_t>> expiredTranscripts(UtcTime now) override { return in_->expiredTranscripts(now); }
    mg::Status insertProviderBudget(const ProviderBudgetRecord& b) override { return in_->insertProviderBudget(b); }
    mg::Status insertProviderAttempt(const ProviderAttemptRecord& a) override { return in_->insertProviderAttempt(a); }
    mg::Status updateProviderAttempt(const ProviderAttemptRecord& a) override { return in_->updateProviderAttempt(a); }
    mg::Result<std::int64_t> appendProviderAudit(const ProviderAuditRecord& e) override { return in_->appendProviderAudit(e); }
    mg::Status linkProviderAudit(std::int64_t seq, const ResultLink& link, UtcTime at) override { return in_->linkProviderAudit(seq, link, at); }
    mg::Status putTranscriptSettings(const TranscriptSettingsRecord& s) override { return in_->putTranscriptSettings(s); }
    mg::Result<std::int64_t> insertTranscript(const ProviderTranscriptRecord& t) override { return in_->insertTranscript(t); }
    mg::Status eraseTranscript(std::int64_t seq) override { return in_->eraseTranscript(seq); }
    // MG-359 orchestration sessions (forwarded unchanged).
    mg::Result<std::vector<WorkspaceSessionRecord>> sessions() override { return in_->sessions(); }
    mg::Result<std::vector<TaskRecord>> tasks(const SessionId& s) override { return in_->tasks(s); }
    mg::Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& s) override { return in_->taskDependencies(s); }
    mg::Result<std::vector<EventRecord>> eventsFor(std::string_view subject) override { return in_->eventsFor(subject); }
    mg::Status updateSession(const WorkspaceSessionRecord& s) override { return in_->updateSession(s); }
    mg::Status updateTask(const TaskRecord& t) override { return in_->updateTask(t); }
    mg::Status insertTaskDependency(const TaskDependencyRow& d) override { return in_->insertTaskDependency(d); }
    mg::Status insertJournalEntry(const JournalEntry& e) override { return in_->insertJournalEntry(e); }
    mg::Status updateJournalEntry(const JournalEntry& e) override { return in_->updateJournalEntry(e); }
    mg::Status transitionAttempt(const AttemptId& id, DispatchState e, DispatchState n, const Usage& u, const std::optional<std::string>& h,
                                 UtcTime at) override {
        return in_->transitionAttempt(id, e, n, u, h, at);
    }
    mg::Status setTaskStatus(const TaskId& id, TaskStatus st, const std::string& reason, UtcTime at) override {
        return in_->setTaskStatus(id, st, reason, at);
    }
    mg::Status commit() override {
        on_();
        return in_->commit();
    }

private:
    std::unique_ptr<StoreTransaction> in_;
    std::function<void()> on_;
};

class ObservedStore final : public WorkspaceStore {
public:
    ObservedStore(std::shared_ptr<MemoryWorkspaceStore> mem, std::function<void()> onCommit) : mem_(std::move(mem)), on_(std::move(onCommit)) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return mem_->read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override {
        auto tx = mem_->write();
        if (!tx.ok()) return tx.error();
        return std::unique_ptr<StoreTransaction>(std::make_unique<ObservedTransaction>(std::move(tx).take(), on_));
    }
    bool readOnly() const override { return mem_->readOnly(); }

private:
    std::shared_ptr<MemoryWorkspaceStore> mem_;
    std::function<void()> on_;
};

int checkQueueIntegration() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WorkspaceService::create(*mem, "durability").ok());
    SaveTracker tracker;
    std::atomic<int> commitsSeen{0}, savedAtCommit{0}, notSavingAtCommit{0};
    auto observed = std::make_shared<ObservedStore>(mem, [&] {
        ++commitsSeen;
        const auto v = tracker.view();
        if (v.state == SaveState::Saved) ++savedAtCommit;
        if (!v.saving) ++notSavingAtCommit;
    });
    StoreFactory factory = [observed]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(observed); };
    auto q = WriterQueue::start(factory);
    CHECK(q.ok());
    WriterQueue& queue = *q.value();
    queue.setSaveTracker(&tracker);
    for (int i = 0; i < 5; ++i) {
        tracker.markPending();
        auto snap = queue.snapshot("main").get();
        CHECK(snap.ok());
        mg::Composition c;
        mg::Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        mg::Note n;
        n.id = c.allocateId();
        n.pitch = 60 + i;
        n.duration = 120;
        t.notes.push_back(n);
        c.tracks.push_back(t);
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = snap->token.str();
        r.proposed = envelopeFromScore(c).value();
        r.reason = "edit";
        auto res = queue.commit(r, Actor::user()).get();
        CHECK(res.ok());
        CHECK(tracker.view().state == SaveState::Saved && tracker.view().token == res->token);
    }
    CHECK(commitsSeen == 5 && savedAtCommit == 0 && notSavingAtCommit == 0);

    // Injected failure at the final commit: tracker failed (sticky), head unchanged, critical persistence unavailable.
    auto before = queue.snapshot("main").get();
    CHECK(before.ok());
    mem->failNextCommitForTest();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = before->token.str();
    r.proposed = envelopeFromScore(mg::Composition{}).value();
    r.reason = "edit";
    auto res = queue.commit(r, Actor::user()).get();
    CHECK(!res.ok() && res.error().code == "ws.store.io");
    CHECK(tracker.view().state == SaveState::Failed && !tracker.criticalPersistenceAvailable());
    auto after = queue.snapshot("main").get();
    CHECK(after.ok() && after->token == before->token);
    // Checkpoints and branch creation also drive the tracker; a successful one clears the failure.
    auto cp = queue.checkpoint("main", CheckpointReason::Manual, std::nullopt, Actor::user()).get();
    CHECK(cp.ok() && tracker.view().state == SaveState::Saved && tracker.criticalPersistenceAvailable());
    CHECK(tracker.view().token == before->token);
    queue.setSaveTracker(nullptr);
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_durability_core_check) {
    if (checkClassification()) return 1;
    if (checkNetworkPaths()) return 1;
    if (checkPayload()) return 1;
    if (checkTracker()) return 1;
    if (checkQueueIntegration()) return 1;
    std::printf("workspace_durability_check: OK\n");
    return 0;
}
