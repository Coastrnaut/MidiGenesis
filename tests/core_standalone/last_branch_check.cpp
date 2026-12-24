// MG-1643 AC-2 (backlog.cap_0231.ac02_last_branch_explicit): returning to the studio names the last viewed branch
// explicitly and does not apply a candidate to main. Qt-free; links only mg_core; memory workspace.
// Draft "Bridge idea" with a pending proposal (request journal receipt on a task of a session targeting the draft);
// recordLastBranch(draft); reopenBranch -> the draft, lastViewed, "Opened on Bridge idea (last viewed)."; main's and
// the draft's heads, the version count, events and decisions unchanged; the proposal still pending. No record -> main,
// "No branch was recorded; main is open."; an archived recorded branch -> main, "<name> is archived; main is open.";
// an unknown branch id cannot be recorded. Planted faults: (c) reopen ignores the record (main, silently) and (d) reopen
// approves the pending candidate each fail this check.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/workspace/branch_switch.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/last_branch.h"
#include "midigenesis/workspace/request_journal.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition song(int offset) {
    mg::Composition c;
    c.title = "Return";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.role = mg::TrackRole::Bass;
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 1920;
        n.duration = 480;
        n.pitch = 40 + (i + offset) % 7;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct State {
    std::string mainHead, draftHead;
    std::size_t versions = 0, events = 0, decisions = 0, pending = 0;
    bool operator==(const State&) const = default;
};
State stateOf(WorkspaceService& s, MemoryWorkspaceStore& store, const std::string& draft) {
    State st;
    if (auto m = s.snapshot("main"); m.ok()) st.mainHead = m->revision.id.str();
    if (auto d = s.snapshot(draft); d.ok()) st.draftHead = d->revision.id.str();
    if (auto g = s.graph(); g.ok()) st.versions = g->size();
    if (auto rd = store.read(); rd.ok()) {
        if (auto e = rd.value()->events(1000000); e.ok()) st.events = e->size();
        if (auto d = rd.value()->decisions(1000000); d.ok()) st.decisions = d->size();
    }
    if (auto w = pendingWork(s, draft); w.ok()) st.pending = w->proposals.size();
    return st;
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    {
        auto main = DocumentBridge::attach(svc).take();
        CHECK(main.edit(song(0), "seed").ok());
    }
    // Nothing recorded yet: main, said so.
    auto first = reopenBranch(svc);
    CHECK(first.ok());
    CHECK(first->branch.name == "main" && !first->lastViewed);
    CHECK(first->message == "No branch was recorded; main is open.");

    auto draft = svc.createBranch("Bridge idea", BranchKind::Draft, "main", Actor::user());
    CHECK(draft.ok());
    {
        auto d = DocumentBridge::attach(svc, "Bridge idea").take();
        CHECK(d.edit(song(1), "draft edit").ok());
    }
    // A pending proposal on the draft (request journal receipt of a task in a session targeting the draft).
    const auto draftHead = svc.snapshot("Bridge idea").take();
    TaskId task;
    {
        IdGenerator& ids = processIdGenerator();
        auto tx = std::move(store.write()).take();
        const UtcTime t = utcNow();
        WorkspaceSessionRecord js{ids.next<IdKind::Session>().value(), draftHead.branch.id, SessionMode::Guided, std::nullopt, "{}",
                                  SessionStatus::Completed, t, t};
        TaskRecord jt{ids.next<IdKind::Task>().value(), js.id, "melody", "", draftHead.revision.id, "[]", "[]", "local", 1, 1,
                      TaskStatus::Queued, "", t, t};
        CHECK(tx->insertSession(js).ok());
        CHECK(tx->insertTask(jt).ok());
        CHECK(tx->commit().ok());
        task = jt.id;
    }
    RequestJournal journal(store);
    IntentInput in;
    in.task = task;
    in.reserveMicros = 0;
    in.requestDigest = std::string(64, 'c');
    auto intent = journal.recordIntent(in);
    CHECK(intent.ok());
    CHECK(journal.dispatch(intent->attempt, [](DispatchPermit) { return mg::okStatus(); }).ok());
    ReceiptInput rin;
    rin.attempt = intent->attempt;
    rin.proposed = envelopeFromScore(song(2)).value();
    auto receipt = journal.recordReceipt(rin);
    CHECK(receipt.ok());

    // The person switches to the draft: recorded as view state only.
    CHECK(CODE(recordLastBranch(svc, BranchId{}), "ws.switch.unknown"));
    const State beforeRecord = stateOf(svc, store, "Bridge idea");
    CHECK(beforeRecord.pending == 1);
    CHECK(recordLastBranch(svc, draft->id).ok());
    CHECK(stateOf(svc, store, "Bridge idea") == beforeRecord);  // no version, head, event or decision

    // Reopen: the draft, named explicitly; nothing changes, the candidate still waits.
    auto again = reopenBranch(svc);
    CHECK(again.ok());
    CHECK(again->lastViewed);
    CHECK(again->branch.id == draft->id);
    CHECK(again->message == "Opened on Bridge idea (last viewed).");
    const State afterReopen = stateOf(svc, store, "Bridge idea");
    CHECK(afterReopen == beforeRecord);
    CHECK(afterReopen.pending == 1);
    auto work = pendingWork(svc, "Bridge idea");
    CHECK(work.ok() && work->proposals.size() == 1 && work->proposals.front().id == receipt->proposal);
    CHECK(work->proposals.front().status == ProposalStatus::Pending);

    // An archived recorded branch: main, with the reason.
    {
        auto tx = std::move(store.write()).take();
        BranchRecord old{processIdGenerator().next<IdKind::Branch>().take(), "Old take", BranchKind::Alternative,
                         draftHead.revision.id, draftHead.revision.id, true, utcNow()};
        CHECK(tx->insertBranch(old).ok());
        CHECK(tx->commit().ok());
        CHECK(svc.setViewPreference(kLastBranchScope, kLastBranchKey, old.id.str()).ok());
    }
    auto archived = reopenBranch(svc);
    CHECK(archived.ok());
    CHECK(!archived->lastViewed && archived->branch.name == "main");
    CHECK(archived->message == "Old take is archived; main is open.");
    // A recorded id the song no longer has: main, as with no record.
    CHECK(svc.setViewPreference(kLastBranchScope, kLastBranchKey, "brn_gone").ok());
    auto gone = reopenBranch(svc);
    CHECK(gone.ok() && !gone->lastViewed && gone->branch.name == "main");
    CHECK(gone->message == "No branch was recorded; main is open.");
    CHECK(stateOf(svc, store, "Bridge idea").pending == 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(last_branch_check) {
    if (run() != 0) return 1;
    std::printf("last_branch_check: OK\n");
    return 0;
}
