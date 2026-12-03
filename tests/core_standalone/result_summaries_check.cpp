// Qt-free MG-475 result summaries check (mg_core only; every preset including core-only). Guided session over the mode
// fixture: bass@s01 candidate approved ("keep the low note", with a recorded summary), bass@s02 candidate rejected ("too
// busy"), rhythm@s01 candidate labelled stale, rhythm@s02 candidate recorded as a conflict after a manual edit of bar 5,
// expression@s03 candidate rebased after a manual edit of bar 3 (original superseded, successor waiting), orchestration@s01
// candidate whose task the person cancels ("not needed"), and a quarantined task.result. Oracle: outcome, cause and
// reason of every line copied from the records, counts, grouping by role, artifact references load and verify, record
// and event counts unchanged, summaries only under the MG-455 heading, "no reason recorded" when empty, no reasoning
// claims, reopen identical, read-only works, damaged event note, 64-task timing smoke. Scripted fixtures only.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <map>
#include <set>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/result_summaries.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }
bool noReasoning(const std::string& t) {
    for (const char* bad : {"chain of thought", "thinking", "Thinking", "reasoning trace", "thought process", "the model reasoned"})
        if (t.find(bad) != std::string::npos) return false;
    return true;
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "summaries", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    ApprovalInboxActions inbox(song, sessions, ids, mgtest::StepClock{});
    CHECK(inbox.decide(buildApprovalInbox(song, sessions).take().items.at(0), DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "fixture");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to) { return mgtest::moveTask(sessions, sid, key, to, TaskActor::systemActor(), gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        for (TaskState s : {TaskState::Ready, TaskState::Running, TaskState::Succeeded}) CHECK(move(k, s).ok());
    for (const char* k : {"bass@s01", "bass@s02", "rhythm@s01", "rhythm@s02"})
        for (TaskState s : {TaskState::Ready, TaskState::Running}) CHECK(move(k, s).ok());
    auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
    auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main", 44).take();
    auto c3 = mgtest::produceCandidate(song, sessions, sid, "rhythm@s01", "main", 45).take();
    CHECK(recordCandidateRationale(song, ids, CandidateRationale{c1.recordHash, RationaleSource::Result, "Adds a low pickup.", {}}, ws::UtcTime{1700000500000}).ok());
    for (const char* k : {"bass@s01", "bass@s02"}) CHECK(move(k, TaskState::WaitingApproval).ok());
    auto items = buildApprovalInbox(song, sessions).take().items;
    auto itemOf = [&](const std::string& rec) -> const InboxItem* {
        for (const auto& i : items)
            if (i.candidate == rec) return &i;
        return nullptr;
    };
    auto ok1 = inbox.decide(*itemOf(c1.recordHash), DecisionChoice::Approve, TaskActor::user(), "keep the low note");
    CHECK(ok1.ok());
    items = buildApprovalInbox(song, sessions).take().items;
    CHECK(inbox.decide(*itemOf(c2.recordHash), DecisionChoice::Reject, TaskActor::user(), "too busy").ok());

    const auto view = sessions.load(sid).take();
    const auto taskOf = [&](const std::string& k) { return view.task(k)->record.id; };
    // Stale label on c3.
    {
        InvalidationReport rep;
        InvalidationVerdict vd;
        vd.subject.kind = InvalidationSubject::Kind::Candidate;
        vd.subject.task = taskOf("rhythm@s01");
        vd.subject.record = c3.recordHash;
        vd.stale = true;
        vd.reasons = {{"notes", "Bass@1"}};
        rep.verdicts.push_back(vd);
        CHECK(recordStaleLabels(store, ids, song.snapshot("main").take().revision.id, rep, ws::UtcTime{1700000600000}).value() == 1);
    }
    // c4 conflict after a manual edit of bar 5.
    auto c4 = mgtest::produceCandidate(song, sessions, sid, "rhythm@s02", "main", 47).take();
    person = ws::DocumentBridge::attach(song).take();  // main moved through the approval: the person's view follows it
    auto score = song.snapshot("main").take().envelope.score;
    auto noteAtBar = [](Composition& c, int bar1) -> Note& {
        for (auto& n : c.tracks[0].notes)
            if (n.start == (bar1 - 1) * mgtest::kModeBar) return n;
        return c.tracks[0].notes.front();
    };
    noteAtBar(score, 5).pitch += 2;
    CHECK(person.edit(score, "manual edit bar 5").ok());
    {
        const auto* t = view.task("rhythm@s02");
        auto r = rebaseCandidate(song, ids, t->record.id, readSetFor(*t), ingestScopeOf(t->assignment), c4, song.snapshot("main").take(), ws::UtcTime{1700000700000});
        if (!r.ok()) std::fprintf(stderr, "rebase: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        else if (r.value().kind != RebaseKind::Conflict) std::fprintf(stderr, "rebase kind: %s\n", std::string(rebaseKindName(r.value().kind)).c_str());
        CHECK(r.ok() && r.value().kind == RebaseKind::Conflict);
    }
    // c5 rebased after a manual edit of bar 3.
    auto c5 = mgtest::produceCandidate(song, sessions, sid, "expression@s03", "main", 48).take();
    score = song.snapshot("main").take().envelope.score;
    noteAtBar(score, 3).velocity = 61;
    CHECK(person.edit(score, "manual edit bar 3").ok());
    std::string successor;
    const auto head3 = song.snapshot("main").take();
    {
        const auto* t = view.task("expression@s03");
        auto r = rebaseCandidate(song, ids, t->record.id, readSetFor(*t), ingestScopeOf(t->assignment), c5, head3, ws::UtcTime{1700000800000});
        CHECK(r.ok() && r.value().kind == RebaseKind::Rebased);
        successor = r.value().rebased->recordHash;
    }
    // c6 whose task the person cancels.
    auto c6 = mgtest::produceCandidate(song, sessions, sid, "orchestration@s01", "main", 49).take();
    {
        const auto now = sessions.load(sid).take();  // named: the task pointer points into this view
        const auto* t = now.task("orchestration@s01");
        CHECK(sessions.transition(t->record.id, t->state, t->transitionCount(), TaskState::Cancelled, TaskActor::user(), "not needed").ok());
    }
    // Quarantined result without a candidate.
    IngestResult quarantined;
    quarantined.outcome = IngestOutcome::Quarantined;
    quarantined.issues = {IngestIssue{"ingest.lock", "/patch/modify/0", "locked note"}};
    CHECK(recordIngestion(store, ids, taskOf("rhythm@s01"), quarantined, ws::UtcTime{1700000900000}).ok());

    const std::size_t e0 = events(store);
    const auto inv0 = store.read().value()->decisions(100000).value().size();
    auto rs = buildResultSummary(song, sessions, sid);
    CHECK(rs.ok());
    CHECK(events(store) == e0 && store.read().value()->decisions(100000).value().size() == inv0);
    const auto& s = rs.value();
    CHECK(s.notes.empty());
    CHECK(s.lines.size() == 7);
    std::map<std::string, const OutputLine*> by;
    for (const auto& l : s.lines) by[l.record] = &l;
    CHECK(by.size() == 7);
    const auto& l1 = *by.at(c1.recordHash);
    CHECK(l1.outcome == OutputOutcome::Accepted && l1.reason == "keep the low note" && l1.resultRevision == ok1.value().resultRevision);
    CHECK(l1.summary && *l1.summary == "Adds a low pickup." && l1.mock && l1.provider.find("scripted test result (mock)") == 0);
    CHECK(l1.candidateRevision == c1.record.candidateRevision && l1.candidateBranch == c1.record.candidateBranch && l1.patchHash == c1.record.patchHash);
    CHECK(by.at(c2.recordHash)->outcome == OutputOutcome::Rejected && by.at(c2.recordHash)->reason == "too busy");
    const auto& l3 = *by.at(c3.recordHash);
    CHECK(l3.outcome == OutputOutcome::Withdrawn && l3.cause == WithdrawnCause::Stale && l3.reason.find("notes Bass@1") != std::string::npos);
    const auto& l4 = *by.at(c4.recordHash);
    CHECK(l4.outcome == OutputOutcome::Withdrawn && l4.cause == WithdrawnCause::Conflict && l4.reason.find("Bass@5") != std::string::npos);
    const auto& l5 = *by.at(c5.recordHash);
    CHECK(l5.outcome == OutputOutcome::Withdrawn && l5.cause == WithdrawnCause::Superseded);
    CHECK(l5.reason.find(successor.substr(0, 12)) != std::string::npos && l5.reason.find(head3.revision.id.str()) != std::string::npos);
    CHECK(by.at(successor)->outcome == OutputOutcome::Waiting && by.at(successor)->reason == kNoReasonRecorded);
    const auto& l6 = *by.at(c6.recordHash);
    CHECK(l6.outcome == OutputOutcome::Withdrawn && l6.cause == WithdrawnCause::TaskCancelled && l6.reason == "not needed");
    CHECK(s.accepted == 1 && s.rejected == 1 && s.revisionRequested == 0 && s.withdrawn == 4 && s.waiting == 1);
    CHECK(s.quarantined == 1 && s.summarized == 0 && s.results.size() == 1 && s.results[0].taskKey == "rhythm@s01" &&
          (s.results[0].issueCodes == std::vector<std::string>{"ingest.lock"}));
    // Grouping: lines of one role are contiguous.
    {
        std::set<std::string> done;
        std::string cur;
        for (const auto& l : s.lines) {
            if (l.role != cur) {
                CHECK(!done.count(l.role));
                if (!cur.empty()) done.insert(cur);
                cur = l.role;
            }
        }
    }
    // Plain text oracle.
    const std::string t = s.text();
    CHECK(t.find("1 accepted, 1 rejected, 0 revision requested, 4 withdrawn, 1 waiting") != std::string::npos);
    CHECK(t.find("keep the low note") != std::string::npos && t.find("too busy") != std::string::npos && t.find("not needed") != std::string::npos);
    CHECK(t.find(kRationaleHeading) != std::string::npos && t.find(kRationaleHeading) < t.find("Adds a low pickup.") &&
          t.find(kRationaleDisclaimer) != std::string::npos);
    CHECK(t.find("quarantined") != std::string::npos && t.find("ingest.lock") != std::string::npos);
    for (const auto& l : s.lines) {
        CHECK(l.text().find(std::string(outputOutcomeName(l.outcome))) != std::string::npos);
        CHECK(l.text().find(l.reason) != std::string::npos && l.text().find(l.record.substr(0, 12)) != std::string::npos);
    }
    CHECK(noReasoning(t));

    // Full artifacts stay loadable.
    auto verified = verifyArtifacts(song, s);
    CHECK(verified.ok() && verified.value() == 7);
    CHECK(events(store) == e0);

    // Reopen identical; read-only works; unknown session refused.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids, mgtest::StepClock{});
        CHECK(buildResultSummary(reopened, again, sid).take().text() == t);
    }
    store.setReadOnly(true);
    CHECK(buildResultSummary(song, sessions, sid).ok());
    store.setReadOnly(false);
    CHECK(!buildResultSummary(song, sessions, ws::processIdGenerator().next<ws::IdKind::Session>().take()).ok());
    // Damaged task.result event: a note.
    {
        auto tx = store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), kTaskResultEventKind, taskOf("rhythm@s01").str(), "{\"outcome\":5}", ws::UtcTime{1700001000000}}).ok());
        CHECK(tx->commit().ok());
        auto dv = buildResultSummary(song, sessions, sid).take();
        CHECK(dv.notes.size() == 1 && dv.lines.size() == 7);
    }

    // Timing smoke (NFR-002): 64 tasks, one candidate each.
    {
        ws::MemoryWorkspaceStore big;
        auto s2 = ws::WorkspaceService::create(big, "big", ids).take();
        auto p2 = ws::DocumentBridge::attach(s2).take();
        CHECK(p2.edit(mgtest::modeSong(), "seed").ok());
        std::vector<SongSection> secs;
        for (int i = 0; i < 15; ++i) secs.push_back({"s" + std::to_string(i), i + 1, i + 1});
        SessionService ss(big, ids, mgtest::StepClock{});
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto sv = ss.create(cfg, planSongDag(secs).take(), TaskActor::user()).take();
        int pitch = 30;
        for (const auto& tk : sv.tasks) CHECK(mgtest::produceCandidate(s2, ss, sv.record.id, tk.key, "main", pitch++ % 100 + 20).ok());
        const auto t0 = std::chrono::steady_clock::now();
        auto bv = buildResultSummary(s2, ss, sv.record.id);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CHECK(bv.ok() && bv.value().lines.size() == 64 && bv.value().waiting == 64);
        std::printf("timing: 64-candidate summary in %lld ms\n", static_cast<long long>(ms));
#ifdef NDEBUG
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 2000);
#endif
#endif
    }
    std::printf("result_summaries_check: OK\n");
    return 0;
}

MG_TEST_MAIN(result_summaries_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
