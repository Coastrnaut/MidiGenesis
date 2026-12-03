// MG-367 guided mode on the in-memory reference store: no task starts before the person approves the plan; a task
// with a stored candidate waits for the person's patch decision; only an approval changes the target branch (the
// person's compare-and-commit against the candidate's base); agents and the system never decide; every decision is
// stored atomically and listed in order. Scripted fixtures only; nothing is sent to any provider.
#include "mg_test_main.h"
#include <QtTest>

#include <optional>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;
using mgtest::moveTask;

namespace {
struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<GuidedMode> guided;
    std::optional<ws::DocumentBridge> person;
    ws::SessionId sid;
    explicit Rig(ws::SessionMode mode = ws::SessionMode::Guided, std::string branch = "main") {
        song.emplace(ws::WorkspaceService::create(store, "guided", ids).take());
        person.emplace(ws::DocumentBridge::attach(*song).take());
        if (!person->edit(mgtest::modeSong(), "seed").ok()) qFatal("seed failed");
        if (!song->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) qFatal("branch failed");
        sessions.emplace(store, ids, mgtest::StepClock{});
        guided.emplace(*song, *sessions, ids, mgtest::StepClock{});
        sid = mgtest::createModeSession(*sessions, mode, branch).take();
    }
    mgtest::Mover gated() {
        return [this](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = guided->transition(t, from, n, to, a, "guided test");
            if (!r.ok()) return r.error();
            return okStatus();
        };
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return moveTask(*sessions, sid, key, to, a, gated());
    }
    std::string mainToken() { return song->snapshot("main").take().token.str(); }
    // Plan approved; the three song-level tasks run and complete without musical change (summarized results).
    void foundation() {
        QVERIFY(guided->decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan looks right").ok());
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            QVERIFY(move(k, TaskState::Ready).ok());
            QVERIFY(move(k, TaskState::Running).ok());
            QVERIFY(move(k, TaskState::Succeeded).ok());
        }
    }
    StoredCandidate runWithCandidate(const std::string& key) {
        if (!move(key, TaskState::Ready).ok() || !move(key, TaskState::Running).ok()) qFatal("start failed");
        auto c = mgtest::produceCandidate(*song, *sessions, sid, key, "main");
        if (!c.ok()) qFatal("%s", c.error().message.c_str());
        if (!move(key, TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok()) qFatal("submit failed");
        return c.value();
    }
    TaskState state(const std::string& key) { return sessions->load(sid).value().task(key)->state; }
};
}  // namespace

class TestGuidedMode : public QObject {
    Q_OBJECT
private slots:
    void namesAndDigest() {
        QCOMPARE(decisionChoiceFromName("revise"), std::optional<DecisionChoice>(DecisionChoice::Revise));
        QCOMPARE(decisionSubjectFromName("patch"), std::optional<DecisionSubject>(DecisionSubject::Patch));
        QVERIFY(!decisionChoiceFromName("auto").has_value());
        const auto g = mgtest::modePlan();
        QCOMPARE(planDigest(g), planDigest(mgtest::modePlan()));
        QCOMPARE(planDigest(g).size(), std::size_t{64});
        QVERIFY(planDigest(g) != planDigest(planSongDag({{"a", 1, 8}}).value()));
    }

    void nothingStartsBeforePlanApproval() {
        Rig r;
        const auto before = r.mainToken();
        auto s = r.move("form@song", TaskState::Ready);
        QVERIFY(!s.ok());
        QCOMPARE(s.error().code, std::string("orch.guided.plan_pending"));
        QCOMPARE(r.state("form@song"), TaskState::Queued);
        // Agents and the system cannot approve the plan.
        auto a = r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::agent("lead_composer"), "");
        QVERIFY(!a.ok());
        QCOMPARE(a.error().code, std::string("orch.guided.not_permitted"));
        auto sys = r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::systemActor(), "");
        QVERIFY(!sys.ok());
        QCOMPARE(sys.error().code, std::string("orch.guided.not_permitted"));
        // Reject and revise leave the gate closed.
        QVERIFY(r.guided->decidePlan(r.sid, DecisionChoice::Reject, TaskActor::user(), "too long").ok());
        QCOMPARE(r.move("form@song", TaskState::Ready).error().code, std::string("orch.guided.plan_pending"));
        QVERIFY(r.guided->decidePlan(r.sid, DecisionChoice::Revise, TaskActor::user(), "shorter intro").ok());
        QCOMPARE(r.move("form@song", TaskState::Ready).error().code, std::string("orch.guided.plan_pending"));
        // The person's approval opens it.
        auto ok = r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "go");
        QVERIFY2(ok.ok(), ok.ok() ? "" : ok.error().message.c_str());
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QVERIFY(r.move("form@song", TaskState::Running).ok());
        auto st = r.guided->status(r.sid).take();
        QVERIFY(st.planApproved);
        QCOMPARE(st.decisions.size(), std::size_t{3});
        QCOMPARE(st.decisions.back().planDigest, planDigest(mgtest::modePlan()));
        QCOMPARE(st.decisions.back().actor, std::string("user"));
        QCOMPARE(r.mainToken(), before);  // deciding a plan writes no version
    }

    void otherModesPassTheGuidedGate() {
        Rig r(ws::SessionMode::Collaborative, "draft-1");
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        auto d = r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "");
        QVERIFY(!d.ok());
        QCOMPARE(d.error().code, std::string("orch.guided.mode"));
    }

    void everyPatchWaitsForThePerson() {
        Rig r;
        r.foundation();
        const auto base = r.mainToken();
        const auto c1 = r.runWithCandidate("bass@s01");
        const auto c2 = r.runWithCandidate("bass@s02");
        // Completing a task with a stored candidate is refused.
        QVERIFY(r.move("bass@s03", TaskState::Ready).ok());
        QVERIFY(r.move("bass@s03", TaskState::Running).ok());
        const auto c3 = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s03", "main").take();
        auto done = r.move("bass@s03", TaskState::Succeeded);
        QVERIFY(!done.ok());
        QCOMPARE(done.error().code, std::string("orch.guided.approval_required"));
        QVERIFY(r.move("bass@s03", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
        QCOMPARE(r.mainToken(), base);  // ingestion and storage never wrote the target branch

        auto st = r.guided->status(r.sid).take();
        QCOMPARE(st.pending.size(), std::size_t{3});

        // Agents and the system cannot decide patches.
        for (const auto& actor : {TaskActor::agent("bass_specialist"), TaskActor::systemActor()}) {
            auto d = r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Approve, actor, "");
            QVERIFY(!d.ok());
            QCOMPARE(d.error().code, std::string("orch.guided.not_permitted"));
        }
        QCOMPARE(r.mainToken(), base);

        auto approved = r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Approve, TaskActor::user(), "nice pickup");
        QVERIFY2(approved.ok(), approved.ok() ? "" : approved.error().message.c_str());
        auto rejected = r.guided->decidePatch(r.sid, *r.person, c2.recordHash, DecisionChoice::Reject, TaskActor::user(), "too busy");
        QVERIFY2(rejected.ok(), rejected.ok() ? "" : rejected.error().message.c_str());
        auto revised = r.guided->decidePatch(r.sid, *r.person, c3.recordHash, DecisionChoice::Revise, TaskActor::user(), "lower");
        QVERIFY2(revised.ok(), revised.ok() ? "" : revised.error().message.c_str());

        // Exactly one new version on main: the approved candidate.
        const auto head = r.song->snapshot("main").take();
        QVERIFY(head.token.str() != base);
        QCOMPARE(head.revision.envelopeHash, c1.record.candidateHash);
        QVERIFY(approved.value().resultRevision.has_value());
        QCOMPARE(*approved.value().resultRevision, head.revision.id);
        auto hist = r.song->history("main", 10).take();
        QCOMPARE(hist[1].token.str(), base);  // the approval is the only version after the base
        QVERIFY(!rejected.value().resultRevision && !revised.value().resultRevision);

        QCOMPARE(r.state("bass@s01"), TaskState::Succeeded);
        QCOMPARE(r.state("bass@s02"), TaskState::Failed);
        QCOMPARE(r.state("bass@s03"), TaskState::Queued);
        // Rejected candidates stay stored for inspection.
        QCOMPARE(listCandidates(*r.song, c2.record.task).take().size(), std::size_t{1});

        st = r.guided->status(r.sid).take();
        QCOMPARE(st.decisions.size(), std::size_t{4});  // plan + three patches
        QCOMPARE(st.decisions[1].choice, DecisionChoice::Approve);
        QCOMPARE(st.decisions[2].choice, DecisionChoice::Reject);
        QCOMPARE(st.decisions[3].choice, DecisionChoice::Revise);
        QCOMPARE(st.decisions[1].candidate, c1.recordHash);
        QVERIFY(st.pending.empty());
        // The decision records exist too (MG-338), with the approval naming the version it produced.
        auto reader = r.store.read().take();
        auto recs = reader->decisions(10).take();
        QCOMPARE(recs.size(), std::size_t{4});
        QCOMPARE(recs.front().kind, ws::DecisionKind::Revise);  // newest first
        QCOMPARE(recs[2].kind, ws::DecisionKind::Approve);
        QVERIFY(recs[2].resultRevision.has_value());
        QCOMPARE(*recs[2].resultRevision, *approved.value().resultRevision);
        QVERIFY(!recs[3].resultRevision.has_value());  // the plan approval produced no version
    }

    void staleApprovalNeverOverwritesThePerson() {
        Rig r;
        r.foundation();
        const auto c1 = r.runWithCandidate("bass@s01");
        // The person edits main after the candidate was made.
        auto edited = r.person->score();
        edited.tracks[0].notes[19].velocity = 50;
        QVERIFY(r.person->edit(edited, "my edit").ok());
        const auto mine = r.mainToken();
        auto d = r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Approve, TaskActor::user(), "");
        QVERIFY(!d.ok());
        QCOMPARE(d.error().code, std::string("ws.service.stale"));
        QCOMPARE(r.mainToken(), mine);
        QCOMPARE(r.state("bass@s01"), TaskState::WaitingApproval);
        QCOMPARE(r.guided->status(r.sid).take().decisions.size(), std::size_t{1});  // only the plan decision
    }

    void repeatAfterStopDoesNotWriteTwice() {
        Rig r;
        r.foundation();
        const auto c1 = r.runWithCandidate("bass@s01");
        // Simulate a stop after the person's commit: the version exists, no decision or move was recorded.
        QVERIFY(approveCandidate(*r.person, c1.record, "approve").ok());
        const auto committed = r.mainToken();
        auto d = r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Approve, TaskActor::user(), "again");
        QVERIFY2(d.ok(), d.ok() ? "" : d.error().message.c_str());
        QCOMPARE(r.mainToken(), committed);
        QCOMPARE(r.state("bass@s01"), TaskState::Succeeded);
    }

    void wrongCandidatesAreRefused() {
        Rig r;
        r.foundation();
        const auto c1 = r.runWithCandidate("bass@s01");
        // A candidate of another session.
        auto other = mgtest::createModeSession(*r.sessions, ws::SessionMode::Guided, "main").take();
        QVERIFY(r.guided->decidePlan(other, DecisionChoice::Approve, TaskActor::user(), "").ok());
        auto d = r.guided->decidePatch(other, *r.person, c1.recordHash, DecisionChoice::Approve, TaskActor::user(), "");
        QVERIFY(!d.ok());
        QCOMPARE(d.error().code, std::string("orch.guided.candidate"));
        // A bridge on another branch.
        auto draft = ws::DocumentBridge::attach(*r.song, "draft-1").take();
        d = r.guided->decidePatch(r.sid, draft, c1.recordHash, DecisionChoice::Approve, TaskActor::user(), "");
        QCOMPARE(d.error().code, std::string("orch.guided.candidate"));
        // Unknown record hash.
        d = r.guided->decidePatch(r.sid, *r.person, std::string(64, 'a'), DecisionChoice::Approve, TaskActor::user(), "");
        QVERIFY(!d.ok());
        // Rationale with a control character.
        d = r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Reject, TaskActor::user(), "bad\nline");
        QCOMPARE(d.error().code, std::string("orch.guided.rationale"));
        // After a decision the task is no longer waiting.
        QVERIFY(r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Reject, TaskActor::user(), "").ok());
        d = r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Approve, TaskActor::user(), "");
        QCOMPARE(d.error().code, std::string("orch.guided.candidate"));
    }

    void closedSessionsRefuseDecisions() {
        Rig r;
        QVERIFY(r.sessions->cancel(r.sid, TaskActor::user(), "stop").ok());
        auto d = r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "");
        QVERIFY(!d.ok());
        QCOMPARE(d.error().code, std::string("orch.session.closed"));
    }

    void pausedSessionsStillAcceptDecisions() {
        Rig r;
        QVERIFY(r.sessions->pause(r.sid, TaskActor::user()).ok());
        QVERIFY(r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "").ok());
    }

    void readOnlyWorkspaceRefusesDecisions() {
        Rig r;
        r.foundation();
        const auto c1 = r.runWithCandidate("bass@s01");
        const auto before = r.mainToken();
        r.store.setReadOnly(true);
        QCOMPARE(r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "").error().code, std::string("ws.service.read_only"));
        QCOMPARE(r.guided->decidePatch(r.sid, *r.person, c1.recordHash, DecisionChoice::Approve, TaskActor::user(), "").error().code,
                 std::string("ws.service.read_only"));
        r.store.setReadOnly(false);
        QCOMPARE(r.mainToken(), before);
        QCOMPARE(r.state("bass@s01"), TaskState::WaitingApproval);
        QCOMPARE(r.guided->status(r.sid).take().decisions.size(), std::size_t{1});
    }

    void failedCommitLeavesNothing() {
        Rig r;
        r.store.failNextCommitForTest();
        auto d = r.guided->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "");
        QVERIFY(!d.ok());
        auto st = r.guided->status(r.sid).take();
        QVERIFY(st.decisions.empty());
        QVERIFY(!st.planApproved);
        QVERIFY(r.store.read().take()->decisions(10).take().empty());
    }

    void decisionJsonRoundTrip() {
        ModeDecision d;
        d.id = ws::processIdGenerator().next<ws::IdKind::Decision>().take();
        d.subject = DecisionSubject::Patch;
        d.choice = DecisionChoice::Approve;
        d.actor = "user";
        d.rationale = "ok\tfine";
        d.planDigest = std::string(64, 'b');
        d.task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        d.candidate = std::string(64, 'c');
        d.baseRevision = ws::processIdGenerator().next<ws::IdKind::Revision>().take();
        d.resultRevision = ws::processIdGenerator().next<ws::IdKind::Revision>().take();
        const auto e = ws::processIdGenerator().next<ws::IdKind::Event>().take();
        d.event = e;
        d.at = ws::UtcTime{1700000000000};
        auto back = modeDecisionFromJson(modeDecisionToJson(d), e, d.at);
        QVERIFY(back.ok());
        QVERIFY(back.value() == d);
        Json broken = modeDecisionToJson(d);
        broken["task"] = Json("nope");
        QCOMPARE(modeDecisionFromJson(broken, e, d.at).error().code, std::string("orch.mode.record"));
    }
};

MG_QTEST_GUILESS_MAIN(test_guided_mode, TestGuidedMode)
#include "test_guided_mode.moc"
