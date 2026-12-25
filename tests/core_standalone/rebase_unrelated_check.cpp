// MG-2013 (orchestration.candidate_rebase_unrelated): the system rebase of waiting candidates. Approving one candidate
// moves main, so its siblings become stale. ApprovalInboxActions::rebaseWaiting carries each sibling whose head change is
// unrelated (another bar of the track) onto the head as a new approvable candidate with the same note change, and records
// the conflict for a sibling that writes the same bar, which stays stale. It decides and approves nothing, and a repeat
// run stores nothing. A sibling whose track was locked afterwards is refused with the lock; on a read-only store nothing
// is recorded. Scripted fixtures only: no provider.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>

#include "session_mode_fixture.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

const InboxItem* itemOf(const ApprovalInbox& inbox, const std::string& candidate) {
    for (const auto& i : inbox.items)
        if (i.kind == InboxItemKind::Patch && i.candidate == candidate) return &i;
    return nullptr;
}

void run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "rebase", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    check(person.edit(mgtest::modeSong(), "seed").ok(), "seed");
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});
    {
        auto inbox = buildApprovalInbox(song, sessions);
        check(inbox.ok() && !inbox.value().items.empty(), "the plan waits");
        if (inbox.ok() && !inbox.value().items.empty())
            check(actions.decide(inbox.value().items.front(), DecisionChoice::Approve, TaskActor::user(), "plan ok").ok(), "plan approved");
    }
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to) { return mgtest::moveTask(sessions, sid, key, to, TaskActor::systemActor(), gated).ok(); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (auto to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) check(move(k, to), std::string("move ") + k);
    // bass@s01 and rhythm@s01 both write the Bass in bar 1; bass@s02 writes it in bar 5, rhythm@s03 in bar 13.
    std::map<std::string, std::string> cand;
    int pitch = 43;
    for (const char* k : {"bass@s01", "bass@s02", "rhythm@s01", "rhythm@s03"}) {
        check(move(k, TaskState::Ready) && move(k, TaskState::Running), std::string("start ") + k);
        auto c = mgtest::produceCandidate(song, sessions, sid, k, "main", pitch++);
        check(c.ok(), std::string("candidate ") + k);
        if (c.ok()) cand[k] = c.value().recordHash;
        check(move(k, TaskState::WaitingApproval), std::string("wait ") + k);
    }
    // Nothing is stale yet: the rebase has nothing to do and stores nothing.
    {
        const std::size_t before = events(store);
        auto none = actions.rebaseWaiting();
        check(none.ok() && none.value().empty() && events(store) == before, "no stale candidate: nothing done, nothing stored");
    }
    {
        auto inbox = buildApprovalInbox(song, sessions).take();
        const InboxItem* first = itemOf(inbox, cand["bass@s01"]);
        check(first && actions.decide(*first, DecisionChoice::Approve, TaskActor::user(), "bass bar 1").ok(), "approve bass@s01: main moves");
    }
    const auto headBefore = song.snapshot("main").value().revision.id;
    const std::size_t before = events(store);
    auto r = actions.rebaseWaiting();
    check(r.ok(), "rebaseWaiting: " + (r.ok() ? std::string("ok") : r.error().code + " " + r.error().message));
    if (!r.ok()) return;
    std::map<std::string, ReplacementPreview> byOriginal;
    for (const auto& p : r.value()) byOriginal[p.original] = p;
    check(r.value().size() == 3, "three stale siblings re-checked (" + std::to_string(r.value().size()) + ")");
    const auto& disjoint = byOriginal[cand["bass@s02"]];
    check(disjoint.kind == ReplacementKind::Offered && !disjoint.replacement.empty() && disjoint.recorded, "bass@s02 (bar 5): offered on the head");
    check(byOriginal[cand["rhythm@s03"]].kind == ReplacementKind::Offered, "rhythm@s03 (bar 13): offered on the head");
    const auto& related = byOriginal[cand["rhythm@s01"]];
    check(related.kind == ReplacementKind::Refused && related.reasonText().find("write Bass@") != std::string::npos && related.recorded,
          "rhythm@s01 (bar 1): refused with the overlap recorded: " + related.reasonText());
    check(song.snapshot("main").value().revision.id == headBefore, "the rebase decides nothing: main unchanged");
    check(events(store) > before, "the outcomes are recorded");
    // The replacement holds the same note change on the head; the original stays stale, replaced.
    {
        auto replaced = loadCandidate(song, disjoint.replacement);
        auto original = loadCandidate(song, cand["bass@s02"]);
        check(replaced.ok() && original.ok() && replaced.value().record.resultHash == original.value().record.resultHash &&
                  replaced.value().record.baseRevision == headBefore,
              "the replacement's change equals the original's, on the head");
        auto inbox = buildApprovalInbox(song, sessions).take();
        const InboxItem* orig = itemOf(inbox, cand["bass@s02"]);
        const InboxItem* repl = itemOf(inbox, disjoint.replacement);
        check(orig && orig->stale && orig->replacedBy == disjoint.replacement, "the original stays listed, stale and replaced");
        check(repl && !repl->stale, "the replacement waits, not stale");
        const InboxItem* rel = itemOf(inbox, cand["rhythm@s01"]);
        check(rel && rel->stale && rel->replacedBy.empty(), "the related sibling stays stale, unreplaced");
    }
    // A repeat run finds only the related sibling still unreplaced, returns its recorded outcome and stores nothing.
    {
        const std::size_t afterFirst = events(store);
        auto again = actions.rebaseWaiting();
        check(again.ok() && again.value().size() == 1 && again.value().front().original == cand["rhythm@s01"] && events(store) == afterFirst,
              "a repeat run stores nothing twice");
    }
    // The replacement is approvable by the person: the song then holds both changes.
    {
        auto inbox = buildApprovalInbox(song, sessions).take();
        const InboxItem* repl = itemOf(inbox, disjoint.replacement);
        check(repl && actions.decide(*repl, DecisionChoice::Approve, TaskActor::user(), "bass bar 5").ok(), "the replacement approves");
        int bar1 = 0, bar5 = 0;
        for (const auto& t : song.snapshot("main").value().envelope.score.tracks)
            if (t.name == "Bass")
                for (const auto& n : t.notes) {
                    if (n.pitch == 43 && n.start == mgtest::kModeBar / 2) ++bar1;
                    if (n.pitch == 44 && n.start == 4 * mgtest::kModeBar + mgtest::kModeBar / 2) ++bar5;
                }
        check(bar1 == 1 && bar5 == 1, "main holds both changes");
    }
    // The person locks the Bass: the remaining rhythm@s03 replacement is now stale; the rebase refuses it with the lock.
    {
        auto head = song.snapshot("main").take();
        ws::ChangeRequest q;
        q.branch = "main";
        q.baseToken = head.token.str();
        q.proposed = head.envelope;
        for (auto& t : q.proposed.score.tracks)
            if (t.name == "Bass") t.locked = true;
        q.proposed.locks = lockSummaryOf(q.proposed.score);
        q.kind = ws::ChangeKind::LockChange;
        q.reason = "keep the bass";
        check(song.commit(q, ws::Actor::user()).ok(), "lock the Bass");
        auto locked = actions.rebaseWaiting();
        bool sawLock = false;
        if (locked.ok())
            for (const auto& p : locked.value())
                if (p.kind == ReplacementKind::Refused && p.reasonText().find("lock") != std::string::npos) sawLock = true;
        check(locked.ok() && sawLock, "a locked track: refused with the lock");
    }
    // Read-only store: nothing is recorded.
    {
        auto head = song.snapshot("main").take();
        ws::ChangeRequest q;
        q.branch = "main";
        q.baseToken = head.token.str();
        q.proposed = head.envelope;
        for (auto& t : q.proposed.score.tracks) t.locked = false;
        q.proposed.locks = lockSummaryOf(q.proposed.score);
        q.kind = ws::ChangeKind::LockChange;
        q.reason = "unlock";
        check(song.commit(q, ws::Actor::user()).ok(), "unlock");
        store.setReadOnly(true);
        const std::size_t ro = events(store);
        auto res = actions.rebaseWaiting();
        bool anyRecorded = false;
        if (res.ok())
            for (const auto& p : res.value()) anyRecorded = anyRecorded || p.recorded;
        check(events(store) == ro && (!res.ok() || !anyRecorded), "read-only store: nothing recorded");
        store.setReadOnly(false);
    }
}
}  // namespace

MG_TEST_MAIN(rebase_unrelated_check) {
    run();
    if (failures) {
        std::printf("rebase_unrelated_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("rebase_unrelated_check: OK\n");
    return 0;
}
