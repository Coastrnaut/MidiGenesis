// Qt-free MG-473 agent handoff check (mg_core only; every preset including core-only). Guided session over the mode
// fixture: plan approved, foundation run, bass@s01 candidate approved (main moves), bass@s02 candidate undecided with a
// recorded summary, a summarized and a quarantined task.result for rhythm@s01, a stale label for rhythm@s01, and a
// person's reassignment of expression@s03 to a provider profile. Oracle: inputs (base version, sequence, head status),
// hand-off history, outputs with decisions and result version, outcomes with issue codes, stored edges equal the
// dependency rows, upstream/downstream traces equal the plan's, stale labels and "behind the branch", summaries only
// under the MG-455 heading, no reasoning claims, damaged task.result as a note, unknown trace key refused, read-only
// works, building stores nothing, 64-task timing smoke. Scripted fixtures only: no provider is contacted.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <set>
#include <string>

#include "midigenesis/orchestration/agent_handoff.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/proposal_detail.h"
#include "midigenesis/orchestration/task_assignment.h"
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
// Oracle: transitive closure over the plan graph, in queue order.
std::vector<std::string> closure(const SessionView& v, const std::string& key, bool up) {
    std::vector<std::string> out;
    for (const auto& t : v.tasks) {
        if (t.key == key) continue;
        if (up ? v.graph.dependsOn(key, t.key) : v.graph.dependsOn(t.key, key)) out.push_back(t.key);
    }
    return out;
}
}  // namespace

static int run() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "handoff", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto seed = song.snapshot("main").take();
    ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});
    CHECK(actions.decide(buildApprovalInbox(song, sessions).take().items.at(0), DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "fixture");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
    }
    for (const char* k : {"bass@s01", "bass@s02"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::agent("bass_specialist")).ok());
    }
    auto c1 = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main").take();
    auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main").take();
    CHECK(recordCandidateRationale(song, ids, CandidateRationale{c2.recordHash, RationaleSource::Result, "Adds a passing tone in the verse.", {}}, ws::UtcTime{1700000500000})
              .ok());
    CHECK(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    CHECK(move("bass@s02", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    auto inbox = buildApprovalInbox(song, sessions).take();
    const InboxItem* item1 = nullptr;
    for (const auto& i : inbox.items)
        if (i.candidate == c1.recordHash) item1 = &i;
    CHECK(item1 != nullptr);
    auto approved = actions.decide(*item1, DecisionChoice::Approve, TaskActor::user(), "keep the low note");
    CHECK(approved.ok() && approved.value().resultRevision);
    const auto head = song.snapshot("main").take();

    // Outcomes, a stale label and a reassignment.
    const auto view0 = sessions.load(sid).take();
    const ws::TaskId rhythm = view0.task("rhythm@s01")->record.id;
    const ws::TaskId expression = view0.task("expression@s03")->record.id;
    IngestResult summarized;
    summarized.outcome = IngestOutcome::Summarized;
    CHECK(recordIngestion(store, ids, rhythm, summarized, ws::UtcTime{1700000600000}).ok());
    IngestResult quarantined;
    quarantined.outcome = IngestOutcome::Quarantined;
    quarantined.issues = {IngestIssue{"ingest.scope", "/patch/add/0", "outside the task scope"}};
    CHECK(recordIngestion(store, ids, rhythm, quarantined, ws::UtcTime{1700000700000}).ok());
    {
        InvalidationReport rep;
        InvalidationVerdict vd;
        vd.subject.kind = InvalidationSubject::Kind::Task;
        vd.subject.task = rhythm;
        vd.stale = true;
        vd.reasons = {{"notes", "Bass@1"}};
        rep.verdicts.push_back(vd);
        CHECK(recordStaleLabels(store, ids, head.revision.id, rep, ws::UtcTime{1700000800000}).value() == 1);
    }
    AssignmentService assign(store, ids, mgtest::StepClock{});
    {
        auto cur = assign.current(expression).take();
        TaskAssignment next = cur.assignment;
        next.providerProfile = "pp_0123456789abcdef";
        CHECK(assign.reassign(expression, cur.version, next, TaskActor::user(), "try the local model").ok());
    }

    const std::size_t e0 = events(store);
    auto hv = buildHandoffView(song, sessions, sid);
    CHECK(hv.ok());
    CHECK(events(store) == e0);
    const auto& v = hv.value();
    const auto view = sessions.load(sid).take();
    CHECK(v.session == sid && v.branch == "main" && v.headRevision == head.revision.id && v.notes.empty());
    CHECK(v.tasks.size() == view.tasks.size());
    for (std::size_t i = 0; i < v.tasks.size(); ++i) CHECK(v.tasks[i].key == view.tasks[i].key && v.tasks[i].state == view.tasks[i].state);

    // US1: inputs and outputs.
    const auto* b1 = v.find("bass@s01");
    CHECK(b1 && b1->role == "bass_specialist" && b1->providerProfile == "offline" && b1->assignmentVersion == 1);
    CHECK(b1->baseRevision == seed.revision.id && b1->baseSequence == seed.revision.sequence && !b1->baseIsHead);
    CHECK(b1->state == TaskState::Succeeded && b1->candidates.size() == 1);
    CHECK(b1->candidates[0].record == c1.recordHash && b1->candidates[0].decision == OutputDecision::Approved);
    CHECK(b1->candidates[0].resultRevision == approved.value().resultRevision && b1->candidates[0].decisionRationale == "keep the low note");
    CHECK(b1->candidates[0].mock && b1->candidates[0].model == "scripted-fixture" && b1->candidates[0].candidateRevision == c1.record.candidateRevision);
    CHECK(b1->assignments.size() == 1 && b1->assignments[0].version == 1 && b1->assignments[0].actor == "user");
    const auto* b2 = v.find("bass@s02");
    CHECK(b2 && b2->candidates.size() == 1 && b2->candidates[0].decision == OutputDecision::Undecided && !b2->candidates[0].resultRevision);
    CHECK(b2->candidates[0].summary && *b2->candidates[0].summary == "Adds a passing tone in the verse.");
    const std::string b2text = b2->text();
    CHECK(b2text.find(kRationaleHeading) != std::string::npos && b2text.find(kRationaleDisclaimer) != std::string::npos);
    CHECK(b2text.find(kRationaleHeading) < b2text.find("Adds a passing tone"));
    const auto* r1 = v.find("rhythm@s01");
    CHECK(r1 && r1->outcomes.size() == 2 && r1->outcomes[0].outcome == "summarized" && r1->outcomes[0].issueCodes.empty());
    CHECK(r1->outcomes[1].outcome == "quarantined" && (r1->outcomes[1].issueCodes == std::vector<std::string>{"ingest.scope"}));
    CHECK(r1->candidates.empty());
    const auto* ex = v.find("expression@s03");
    CHECK(ex && ex->assignments.size() == 2 && ex->assignmentVersion == 2 && ex->providerProfile == "pp_0123456789abcdef");
    CHECK(ex->assignments[1].providerProfile == "pp_0123456789abcdef" && ex->assignments[1].reason == "try the local model" &&
          ex->assignments[1].actor == "user" && ex->assignments[0].providerProfile == "offline");
    CHECK(v.find("review@song")->text().find("nothing produced yet") != std::string::npos);

    // US2: stored edges and traces.
    {
        auto rd = store.read().take();
        auto rows = rd->taskDependencies(sid).take();
        CHECK(rows.size() == v.edges.size());
        for (std::size_t i = 0; i < rows.size(); ++i) {
            CHECK(view.task(rows[i].task)->key == v.edges[i].task);
            CHECK(view.task(rows[i].dependsOn)->key == v.edges[i].dependsOn);
        }
    }
    for (const auto& t : view.tasks) {
        CHECK(traceUpstream(v, t.key).value() == closure(view, t.key, true));
        CHECK(traceDownstream(v, t.key).value() == closure(view, t.key, false));
    }
    CHECK(traceUpstream(v, "nope@x").error().code == "orch.handoff.unknown");
    CHECK(!traceUpstream(v, "bass@s01").value().empty() && !traceDownstream(v, "form@song").value().empty());
    {
        std::set<std::string> pre;
        for (const auto& p : b1->prerequisites) pre.insert(p.key);
        std::set<std::string> plan(view.task("bass@s01")->prerequisites.begin(), view.task("bass@s01")->prerequisites.end());
        CHECK(pre == plan && !pre.empty());
        for (const auto& p : b1->prerequisites) CHECK(p.state == TaskState::Succeeded && p.approvedResults.empty());
        // review@song waits for bass@s01 (directly or not): bass@s01's dependents are its stored direct dependents.
        for (const auto& d : b1->dependents) CHECK(view.graph.dependsOn(d, "bass@s01"));
    }

    // US3: stale labels and "behind the branch".
    CHECK(r1->stale() && r1->staleLabels.size() == 1 && r1->staleLabels[0].subject == "task" && r1->staleLabels[0].causingRevision == head.revision.id);
    CHECK((r1->staleLabels[0].reasons == std::vector<StaleReason>{{"notes", "Bass@1"}}));
    CHECK(!b2->stale() && !b2->baseIsHead);
    CHECK(r1->text().find("stale") != std::string::npos && r1->text().find("behind the branch") != std::string::npos);
    CHECK(noReasoning(v.text()));
    for (const auto& t : v.tasks) CHECK(noReasoning(t.text()));

    // Damaged task.result event: a note, the rest still shown.
    {
        auto tx = store.write().take();
        CHECK(tx->appendEvent(ws::EventRecord{ids.next<ws::IdKind::Event>().take(), kTaskResultEventKind, rhythm.str(), "{\"outcome\":5}", ws::UtcTime{1700000900000}}).ok());
        CHECK(tx->commit().ok());
        auto dv = buildHandoffView(song, sessions, sid).take();
        CHECK(dv.notes.size() == 1 && dv.notes[0].find("rhythm@s01") != std::string::npos && dv.find("rhythm@s01")->outcomes.size() == 2);
    }
    // Read-only works; unknown session refused; reopen equal.
    store.setReadOnly(true);
    auto ro = buildHandoffView(song, sessions, sid);
    CHECK(ro.ok());
    store.setReadOnly(false);
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids, mgtest::StepClock{});
        CHECK(buildHandoffView(reopened, again, sid).take().text() == ro.value().text());
    }
    CHECK(!buildHandoffView(song, sessions, ws::processIdGenerator().next<ws::IdKind::Session>().take()).ok());

    // Timing smoke (NFR-002): 64 tasks.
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
        CHECK(sv.tasks.size() == 64);
        const auto t0 = std::chrono::steady_clock::now();
        auto bv = buildHandoffView(s2, ss, sv.record.id);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        CHECK(bv.ok() && bv.value().tasks.size() == 64);
        std::printf("timing: 64-task handoff view in %lld ms\n", static_cast<long long>(ms));
#ifdef NDEBUG
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 2000);
#endif
#endif
    }
    std::printf("agent_handoff_check: OK\n");
    return 0;
}

MG_TEST_MAIN(agent_handoff_check) {
    try {
        return run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
