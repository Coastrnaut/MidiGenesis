// MG-368 collaborative mode on the in-memory reference store: the person's milestones gate task starts; safe candidates
// are staged on the session's draft as the role's agent version; unsafe ones are held for the person; milestone
// decisions need finished tasks; main never changes until the person's explicit merge after every milestone is
// approved. Scripted fixtures only; nothing is sent to any provider.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <optional>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::orch;

namespace {
const std::vector<Milestone>& plan3() {
    static const std::vector<Milestone> m = {
        {"Foundation", {"form@song", "harmony@song", "motif@song"}},
        {"Parts", {"bass@s01", "bass@s02", "bass@s03", "rhythm@s01", "rhythm@s02", "rhythm@s03"}},
        {"Polish", {"orchestration@s01", "orchestration@s02", "orchestration@s03", "expression@s01", "expression@s02", "expression@s03",
                    "review@song"}},
    };
    return m;
}

struct Rig {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::optional<CollaborativeMode> collab;
    std::optional<ws::DocumentBridge> mainPerson, draftPerson;
    ws::SessionId sid;
    Rig() {
        song.emplace(ws::WorkspaceService::create(store, "collab", ids).take());
        mainPerson.emplace(ws::DocumentBridge::attach(*song).take());
        if (!mainPerson->edit(mgtest::modeSong(), "seed").ok()) qFatal("seed failed");
        if (!song->createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) qFatal("branch failed");
        draftPerson.emplace(ws::DocumentBridge::attach(*song, "draft-1").take());
        sessions.emplace(store, ids, mgtest::StepClock{});
        collab.emplace(*song, *sessions, ids, mgtest::StepClock{});
        sid = mgtest::createModeSession(*sessions, ws::SessionMode::Collaborative, "draft-1").take();
    }
    mgtest::Mover gated() {
        return [this](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = collab->transition(t, from, n, to, a, "collab test");
            if (!r.ok()) return r.error();
            return okStatus();
        };
    }
    Status move(const std::string& key, TaskState to, const TaskActor& a = TaskActor::systemActor()) {
        return mgtest::moveTask(*sessions, sid, key, to, a, gated());
    }
    std::string token(const char* branch) { return song->snapshot(branch).take().token.str(); }
    TaskState state(const std::string& key) { return sessions->load(sid).value().task(key)->state; }
    void approvePlanAndMilestones() {
        QVERIFY(collab->decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "ok").ok());
        QVERIFY(collab->defineMilestones(sid, plan3(), TaskActor::user()).ok());
    }
    // Runs `key` and stages its scripted candidate made against the draft head.
    StagingResult runAndStage(const std::string& key, int pitch = 43) {
        if (!move(key, TaskState::Ready).ok() || !move(key, TaskState::Running).ok()) qFatal("start failed: %s", key.c_str());
        auto c = mgtest::produceCandidate(*song, *sessions, sid, key, "draft-1", pitch);
        if (!c.ok()) qFatal("%s", c.error().message.c_str());
        auto r = collab->stage(sid, c.value().recordHash);
        if (!r.ok()) qFatal("%s", r.error().message.c_str());
        return r.value();
    }
    void finishFoundation() {
        for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
            QVERIFY(move(k, TaskState::Ready).ok());
            QVERIFY(move(k, TaskState::Running).ok());
            QVERIFY(move(k, TaskState::Succeeded).ok());
        }
    }
};
}  // namespace

class TestCollaborativeMode : public QObject {
    Q_OBJECT
private slots:
    void milestoneDefinitionRules() {
        Rig r;
        // Plan first.
        auto early = r.collab->defineMilestones(r.sid, plan3(), TaskActor::user());
        QCOMPARE(early.error().code, std::string("orch.collab.plan_pending"));
        QVERIFY(r.collab->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "").ok());
        // Person only.
        QCOMPARE(r.collab->defineMilestones(r.sid, plan3(), TaskActor::agent("lead_composer")).error().code, std::string("orch.collab.not_permitted"));
        // Coverage, duplicates, names.
        auto missing = plan3();
        missing[2].tasks.pop_back();
        QCOMPARE(r.collab->defineMilestones(r.sid, missing, TaskActor::user()).error().code, std::string("orch.collab.milestones"));
        auto twice = plan3();
        twice[1].tasks.push_back("form@song");
        QCOMPARE(r.collab->defineMilestones(r.sid, twice, TaskActor::user()).error().code, std::string("orch.collab.milestones"));
        auto dupName = plan3();
        dupName[1].name = "Foundation";
        QCOMPARE(r.collab->defineMilestones(r.sid, dupName, TaskActor::user()).error().code, std::string("orch.collab.milestones"));
        auto longName = plan3();
        longName[0].name = std::string(65, 'x');
        QCOMPARE(r.collab->defineMilestones(r.sid, longName, TaskActor::user()).error().code, std::string("orch.collab.milestones"));
        QVERIFY(r.collab->defineMilestones(r.sid, plan3(), TaskActor::user()).ok());
        QVERIFY(r.collab->defineMilestones(r.sid, plan3(), TaskActor::user()).ok());  // redefinition before work: version 2
        QCOMPARE(r.collab->status(r.sid).take().milestonesVersion, 2u);
        // Locked once work started.
        QVERIFY(r.move("form@song", TaskState::Ready).ok());
        QCOMPARE(r.collab->defineMilestones(r.sid, plan3(), TaskActor::user()).error().code, std::string("orch.collab.milestones_locked"));
    }

    void milestonesGateStarts() {
        Rig r;
        QVERIFY(r.collab->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "").ok());
        QCOMPARE(r.move("form@song", TaskState::Ready).error().code, std::string("orch.collab.milestone_pending"));
        QVERIFY(r.collab->defineMilestones(r.sid, plan3(), TaskActor::user()).ok());
        r.finishFoundation();
        // Second milestone locked until the first is approved.
        QCOMPARE(r.move("bass@s01", TaskState::Ready).error().code, std::string("orch.collab.milestone_pending"));
        QCOMPARE(r.collab->decideMilestone(r.sid, "Parts", DecisionChoice::Approve, TaskActor::user(), "").error().code,
                 std::string("orch.collab.not_ready"));
        QCOMPARE(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::systemActor(), "").error().code,
                 std::string("orch.collab.not_permitted"));
        QVERIFY(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "good base").ok());
        QVERIFY(r.move("bass@s01", TaskState::Ready).ok());
        auto st = r.collab->status(r.sid).take();
        QCOMPARE(st.milestones[0].state, MilestoneState::Approved);
        QCOMPARE(st.milestones[1].state, MilestoneState::Open);
        QCOMPARE(st.milestones[2].state, MilestoneState::Locked);
        // A milestone with unfinished tasks cannot be approved.
        QCOMPARE(r.collab->decideMilestone(r.sid, "Parts", DecisionChoice::Approve, TaskActor::user(), "").error().code,
                 std::string("orch.collab.not_ready"));
    }

    void safeCandidatesStageOnDraftMainUnchanged() {
        Rig r;
        r.approvePlanAndMilestones();
        const auto mainBefore = r.token("main");
        r.finishFoundation();
        QVERIFY(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").ok());
        const auto draftBefore = r.song->snapshot("draft-1").take();
        auto s1 = r.runAndStage("bass@s01");
        QVERIFY(s1.outcome == StagingOutcome::Staged);
        QCOMPARE(r.state("bass@s01"), TaskState::Succeeded);
        const auto draftAfter = r.song->snapshot("draft-1").take();
        QCOMPARE(draftAfter.revision.id, *s1.revision);
        QCOMPARE(draftAfter.revision.author, std::string("agent:bass_specialist"));
        QCOMPARE(draftAfter.revision.parents.front(), draftBefore.revision.id);
        auto s2 = r.runAndStage("bass@s02", 45);  // prepared against the new draft head: still safe
        QVERIFY(s2.outcome == StagingOutcome::Staged);
        QCOMPARE(r.token("main"), mainBefore);
        auto st = r.collab->status(r.sid).take();
        QCOMPARE(st.staged.size(), std::size_t{2});
        QCOMPARE(st.staged[0].author, std::string("agent:bass_specialist"));
    }

    void unsafeCandidateIsHeldAndDecidedByThePerson() {
        Rig r;
        r.approvePlanAndMilestones();
        r.finishFoundation();
        QVERIFY(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").ok());
        QVERIFY(r.move("bass@s01", TaskState::Ready).ok());
        QVERIFY(r.move("bass@s01", TaskState::Running).ok());
        auto c = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s01", "draft-1").take();
        // The person edits the draft after the candidate was made.
        auto edited = r.draftPerson->score();
        edited.tracks[0].notes[19].velocity = 40;
        QVERIFY(r.draftPerson->edit(edited, "my draft edit").ok());
        const auto mine = r.token("draft-1");
        auto held = r.collab->stage(r.sid, c.recordHash);
        QVERIFY(held.ok());
        QVERIFY(held.value().outcome == StagingOutcome::Held);
        QCOMPARE(held.value().cause, std::string("base_moved"));
        QCOMPARE(r.token("draft-1"), mine);
        QCOMPARE(r.state("bass@s01"), TaskState::WaitingApproval);
        // Approving the stale candidate is refused (the person's edit is never overwritten); reject is fine.
        auto stale = r.collab->decidePatch(r.sid, *r.draftPerson, c.recordHash, DecisionChoice::Approve, TaskActor::user(), "");
        QCOMPARE(stale.error().code, std::string("ws.service.stale"));
        QVERIFY(r.collab->decidePatch(r.sid, *r.draftPerson, c.recordHash, DecisionChoice::Revise, TaskActor::user(), "again").ok());
        QCOMPARE(r.state("bass@s01"), TaskState::Queued);
    }

    void repeatAfterStopStagesOnce() {
        Rig r;
        r.approvePlanAndMilestones();
        r.finishFoundation();
        QVERIFY(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").ok());
        QVERIFY(r.move("bass@s01", TaskState::Ready).ok());
        QVERIFY(r.move("bass@s01", TaskState::Running).ok());
        auto c = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s01", "draft-1").take();
        // Simulate the stage commit having happened before a stop (no move, no event).
        auto loaded = loadCandidate(*r.song, c.recordHash).take();
        ws::ChangeRequest req;
        req.branch = "draft-1";
        req.baseToken = c.record.baseToken;
        req.proposed = loaded.envelope;
        req.kind = ws::ChangeKind::AgentPatch;
        req.reason = "staged before a stop";
        QVERIFY(r.song->commit(req, ws::Actor::agent("bass_specialist")).ok());
        const auto after = r.token("draft-1");
        auto s = r.collab->stage(r.sid, c.recordHash);
        QVERIFY(s.ok());
        QVERIFY(s.value().outcome == StagingOutcome::Staged);
        QCOMPARE(r.token("draft-1"), after);
        QVERIFY(r.collab->status(r.sid).take().staged.front().repeat);
    }

    void pausedSessionStagesNothing() {
        Rig r;
        r.approvePlanAndMilestones();
        r.finishFoundation();
        QVERIFY(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").ok());
        QVERIFY(r.move("bass@s01", TaskState::Ready).ok());
        QVERIFY(r.move("bass@s01", TaskState::Running).ok());
        auto c = mgtest::produceCandidate(*r.song, *r.sessions, r.sid, "bass@s01", "draft-1").take();
        QVERIFY(r.sessions->pause(r.sid, TaskActor::user()).ok());
        const auto before = r.token("draft-1");
        QCOMPARE(r.collab->stage(r.sid, c.recordHash).error().code, std::string("orch.session.paused"));
        QCOMPARE(r.token("draft-1"), before);
    }

    void closedSessionAndFailedWrite() {
        Rig r;
        QVERIFY(r.collab->decidePlan(r.sid, DecisionChoice::Approve, TaskActor::user(), "").ok());
        r.store.failNextCommitForTest();
        QVERIFY(!r.collab->defineMilestones(r.sid, plan3(), TaskActor::user()).ok());
        QCOMPARE(r.collab->status(r.sid).take().milestonesVersion, 0u);
        QVERIFY(r.collab->defineMilestones(r.sid, plan3(), TaskActor::user()).ok());
        QVERIFY(r.sessions->cancel(r.sid, TaskActor::user(), "stop").ok());
        QCOMPARE(r.collab->defineMilestones(r.sid, plan3(), TaskActor::user()).error().code, std::string("orch.session.closed"));
        QCOMPARE(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").error().code,
                 std::string("orch.session.closed"));
        const auto main = r.token("main");
        QVERIFY(!r.collab->promote(r.sid, *r.mainPerson, TaskActor::user(), "").ok());
        QCOMPARE(r.token("main"), main);
    }

    void mergeOnlyByThePersonAfterAllMilestones() {
        Rig r;
        r.approvePlanAndMilestones();
        const auto mainBefore = r.token("main");
        r.finishFoundation();
        QVERIFY(r.collab->decideMilestone(r.sid, "Foundation", DecisionChoice::Approve, TaskActor::user(), "").ok());
        QCOMPARE(r.collab->promote(r.sid, *r.mainPerson, TaskActor::user(), "").error().code, std::string("orch.collab.not_ready"));
        int pitch = 43;
        for (const auto& k : plan3()[1].tasks) QVERIFY(r.runAndStage(k, pitch++).outcome == StagingOutcome::Staged);
        QVERIFY(r.collab->decideMilestone(r.sid, "Parts", DecisionChoice::Approve, TaskActor::user(), "").ok());
        for (const auto& k : plan3()[2].tasks) {
            QVERIFY(r.move(k, TaskState::Ready).ok());
            QVERIFY(r.move(k, TaskState::Running).ok());
            QVERIFY(r.move(k, TaskState::Succeeded).ok());  // summarized results
        }
        QVERIFY(r.collab->decideMilestone(r.sid, "Polish", DecisionChoice::Approve, TaskActor::user(), "").ok());
        QCOMPARE(r.token("main"), mainBefore);  // still unchanged
        QCOMPARE(r.collab->promote(r.sid, *r.mainPerson, TaskActor::agent("lead_composer"), "").error().code,
                 std::string("orch.collab.not_permitted"));
        // A merge prepared against an outdated main is refused.
        auto other = ws::DocumentBridge::attach(*r.song).take();
        auto edited = other.score();
        edited.tracks[0].notes[0].velocity = 33;
        QVERIFY(other.edit(edited, "someone else").ok());
        QCOMPARE(r.collab->promote(r.sid, *r.mainPerson, TaskActor::user(), "").error().code, std::string("ws.service.stale"));
        QVERIFY(r.mainPerson->refresh().ok());
        const auto mainHead = r.song->snapshot("main").take();
        // MG-4704 FR-011: the draft has places that may sound wrong; it is held until the person accepts them.
        PromotionSummary held;
        QCOMPARE(r.collab->promote(r.sid, *r.mainPerson, TaskActor::user(), "ship it", &held).error().code, std::string("ws.merge.semantic"));
        QCOMPARE(r.token("main"), mainHead.token.str());
        const auto shown = held.findingKeys;
        auto merged = r.collab->promote(r.sid, *r.mainPerson, TaskActor::user(), "ship it", &held, shown);
        QVERIFY2(merged.ok(), merged.ok() ? "" : merged.error().message.c_str());
        const auto after = r.song->snapshot("main").take();
        const auto draft = r.song->snapshot("draft-1").take();
        // MG-834 (R6-258, RP-178 F5-07): promotion merges the draft into main; the other person's main edit made after
        // the draft started (velocity 33) is kept beside the draft's staged notes instead of being overwritten.
        const auto& afterNotes = after.envelope.score.tracks[0].notes;
        const auto& mainNote = edited.tracks[0].notes[0];
        QVERIFY(std::any_of(afterNotes.begin(), afterNotes.end(), [&](const auto& n) {
            return n.pitch == mainNote.pitch && n.start == mainNote.start && n.velocity == 33;
        }));
        for (std::size_t t = 0; t < draft.envelope.score.tracks.size(); ++t)
            for (const auto& dn : draft.envelope.score.tracks[t].notes)
                QVERIFY(std::any_of(after.envelope.score.tracks[t].notes.begin(), after.envelope.score.tracks[t].notes.end(),
                                    [&](const auto& n) { return n.pitch == dn.pitch && n.start == dn.start; }));
        QCOMPARE(after.revision.parents.size(), std::size_t{2});
        QCOMPARE(after.revision.parents[0], mainHead.revision.id);
        QCOMPARE(after.revision.parents[1], draft.revision.id);
        QCOMPARE(*merged.value().resultRevision, after.revision.id);
        auto st = r.collab->status(r.sid).take();
        QCOMPARE(st.decisions.back().subject, DecisionSubject::Promotion);
        auto recs = r.store.read().take()->decisions(1).take();
        QCOMPARE(recs.front().kind, ws::DecisionKind::Promote);
    }
};

MG_QTEST_GUILESS_MAIN(test_collaborative_mode, TestCollaborativeMode)
#include "test_collaborative_mode.moc"
