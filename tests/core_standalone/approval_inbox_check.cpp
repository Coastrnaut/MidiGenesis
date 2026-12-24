// Qt-free MG-454 approval inbox check (mg_core only; every preset including core-only): a guided session and a
// collaborative session over the shared 20-bar mode fixture. The inbox lists the two unapproved plans first, then the
// candidates of tasks waiting approval by stage and bar (bass@s01 before bass@s02, two candidates of bass@s01 by time),
// each with role, region, tracks, profile, model and mock flag; approving a plan and a candidate goes through the mode
// decisions (durable decision records, the person's compare-and-commit on main), refuses agents and the system, refuses
// an item that is no longer waiting, marks a candidate stale once main moved and refuses approving it; reject is
// durable; compare reports exact patch differences and stores nothing; reopening lists the same inbox; nothing creates
// a provider attempt.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/run_policy.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

bool waiting(ws::WorkspaceService& song, SessionService& sessions, const std::string& candidate) {
    auto inbox = buildApprovalInbox(song, sessions);
    if (!inbox.ok()) return false;
    for (const auto& i : inbox.value().items)
        if (i.kind == InboxItemKind::Patch && i.candidate == candidate) return true;
    return false;
}

// MG-466 follow-up: results enter the inbox through MG-458 RunPolicyService::stage, so the run-policy version each
// task keeps decides hold or stage (the future-only rule): a task running at a policy change keeps the guided rule and
// its result waits in the inbox; a task started after the change is staged on the draft and does not wait.
int policyStaging() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "inbox-policy", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("draft-1", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "draft-1").take();
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    CHECK(guided.decidePlan(sid, DecisionChoice::Approve, TaskActor::user(), "plan ok").ok());
    auto start = [&](const std::string& key) {
        return mgtest::moveTask(sessions, sid, key, TaskState::Ready, TaskActor::systemActor()).ok() &&
               mgtest::moveTask(sessions, sid, key, TaskState::Running, TaskActor::systemActor()).ok();
    };
    CHECK(start("form@song"));
    RunPolicyService policy(song, sessions, ids, mgtest::StepClock{});
    RunPolicy collab;
    collab.mode = ws::SessionMode::Collaborative;
    auto change = policy.apply(sid, collab, TaskActor::user(), "more autonomy");
    CHECK(change.ok() && change.value().version.version == 1 && change.value().version.kept.size() == 1);

    ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});
    const auto draftBefore = song.snapshot("draft-1").value().revision.id;
    // The kept task (version 0, guided): held, waits in the inbox, the draft does not move.
    auto c1 = mgtest::produceCandidate(song, sessions, sid, "form@song", "draft-1", 43);
    CHECK(c1.ok());
    CHECK(!waiting(song, sessions, c1.value().recordHash));
    auto held = actions.stageResult(sid, c1.value().recordHash);
    CHECK(held.ok() && held.value().staging.outcome == StagingOutcome::Held && held.value().waiting);
    CHECK(held.value().policyVersion == 0);
    CHECK(held.value().text().find("held") != std::string::npos && held.value().text().find("version 0") != std::string::npos);
    CHECK(song.snapshot("draft-1").value().revision.id == draftBefore);
    CHECK(waiting(song, sessions, c1.value().recordHash));
    // A task started after the change (version 1, collaborative): staged on the draft, not waiting.
    CHECK(start("harmony@song"));
    auto c2 = mgtest::produceCandidate(song, sessions, sid, "harmony@song", "draft-1", 44);
    CHECK(c2.ok());
    auto staged = actions.stageResult(sid, c2.value().recordHash);
    CHECK(staged.ok() && staged.value().staging.outcome == StagingOutcome::Staged && !staged.value().waiting);
    CHECK(staged.value().policyVersion == 1 && staged.value().staging.revision.has_value());
    CHECK(song.snapshot("draft-1").value().revision.id != draftBefore);
    CHECK(!waiting(song, sessions, c2.value().recordHash));
    // Staging is not a person's decision: agents' results go through it, and an unknown candidate is refused.
    auto unknown = actions.stageResult(sid, std::string(64, 'a'));
    CHECK(!unknown.ok());
    return 0;
}
}  // namespace

MG_TEST_MAIN(approval_inbox_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "inbox", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("collab-draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    GuidedMode guided(song, sessions, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto cid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "collab-draft").take();

    // Two plans waiting.
    auto inbox = buildApprovalInbox(song, sessions).take();
    CHECK(inbox.items.size() == 2);
    for (const auto& i : inbox.items) CHECK(i.kind == InboxItemKind::Plan && i.stage == DurableSessionStage::Plan && !i.lastPlanChoice);
    CHECK(inbox.text().find("2 item(s) waiting") != std::string::npos);

    ApprovalInboxActions actions(song, sessions, ids, mgtest::StepClock{});
    const InboxItem guidedPlan = inbox.items[0].session == sid ? inbox.items[0] : inbox.items[1];
    CHECK(actions.decide(guidedPlan, DecisionChoice::Approve, TaskActor::agent("lead_composer"), "").error().code == "orch.guided.not_permitted");
    CHECK(actions.decide(guidedPlan, DecisionChoice::Approve, TaskActor::systemActor(), "").error().code == "orch.guided.not_permitted");
    auto planDecision = actions.decide(guidedPlan, DecisionChoice::Approve, TaskActor::user(), "good plan");
    CHECK(planDecision.ok() && planDecision.value().subject == DecisionSubject::Plan);
    CHECK(actions.decide(guidedPlan, DecisionChoice::Approve, TaskActor::user(), "again").error().code == "orch.inbox.gone");
    // A rejected plan stays waiting, showing the last decision.
    const InboxItem collabPlan = inbox.items[0].session == cid ? inbox.items[0] : inbox.items[1];
    CHECK(actions.decide(collabPlan, DecisionChoice::Reject, TaskActor::user(), "not yet").ok());
    inbox = buildApprovalInbox(song, sessions).take();
    CHECK(inbox.items.size() == 1 && inbox.items[0].session == cid && inbox.items[0].lastPlanChoice == DecisionChoice::Reject);

    // Run the guided foundation, then produce candidates for two section tasks.
    const mgtest::Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
        auto r = guided.transition(t, from, n, to, a, "check");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    auto move = [&](const std::string& key, TaskState to, const TaskActor& a) { return mgtest::moveTask(sessions, sid, key, to, a, gated); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Succeeded, TaskActor::systemActor()).ok());
    }
    for (const char* k : {"bass@s02", "bass@s01"}) {
        CHECK(move(k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(move(k, TaskState::Running, TaskActor::agent("bass_specialist")).ok());
    }
    auto c2 = mgtest::produceCandidate(song, sessions, sid, "bass@s02", "main");
    auto c1a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43);
    auto c1b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45);
    CHECK(c2.ok() && c1a.ok() && c1b.ok());
    CHECK(move("bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());
    CHECK(move("bass@s02", TaskState::WaitingApproval, TaskActor::agent("bass_specialist")).ok());

    inbox = buildApprovalInbox(song, sessions).take();
    CHECK(inbox.items.size() == 4);
    CHECK(inbox.items[0].kind == InboxItemKind::Plan && inbox.items[0].session == cid);
    for (int i = 1; i < 4; ++i) CHECK(inbox.items[i].kind == InboxItemKind::Patch && inbox.items[i].stage == DurableSessionStage::Sections);
    CHECK(inbox.items[1].candidate == c1a.value().recordHash && inbox.items[2].candidate == c1b.value().recordHash);
    CHECK(inbox.items[3].candidate == c2.value().recordHash);
    CHECK(inbox.items[1].fromBar == 1 && inbox.items[1].toBar == 4 && inbox.items[3].fromBar == 5 && inbox.items[3].toBar == 12);
    CHECK((inbox.items[1].tracks == std::vector<std::string>{"Bass"}));
    CHECK(inbox.items[1].role == "bass_specialist" && inbox.items[1].providerProfile == "offline" && inbox.items[1].mock &&
          inbox.items[1].model == "scripted-fixture" && inbox.items[1].added == 1 && !inbox.items[1].stale);
    CHECK(inbox.items[1].text().find("scripted test result (mock)") != std::string::npos);
    CHECK(inbox.items[1].text().find("bars 1-4") != std::string::npos);

    // Compare: exact patch differences; nothing stored.
    const std::size_t before = events(store);
    auto cmp = compareCandidates(song, c1a.value().recordHash, c1b.value().recordHash).take();
    CHECK(cmp.onlyA == 1 && cmp.onlyB == 1 && cmp.common == 0 && cmp.differences.size() == 2);
    auto vsBase = compareCandidates(song, c1a.value().recordHash, "").take();
    CHECK(vsBase.onlyA == 1 && vsBase.onlyB == 0 && vsBase.b.candidate.empty());
    for (const auto& m : vsBase.metrics) CHECK(m.b == m.base);
    CHECK(cmp.text().find("not a judgement of quality") != std::string::npos || cmp.metrics.empty());
    CHECK(events(store) == before);
    CHECK(!compareCandidates(song, "missing", "").ok());

    // Approve candidate A of bass@s01: main becomes the candidate; durable decision.
    const auto mainBefore = song.snapshot("main").take();
    auto d = actions.decide(inbox.items[1], DecisionChoice::Approve, TaskActor::user(), "the lower note");
    CHECK(d.ok() && d.value().resultRevision.has_value() && d.value().candidate == c1a.value().recordHash);
    CHECK(song.snapshot("main").take().revision.envelopeHash == c1a.value().record.candidateHash);
    CHECK(song.snapshot("main").take().token.str() != mainBefore.token.str());
    inbox = buildApprovalInbox(song, sessions).take();
    CHECK(inbox.items.size() == 2);
    CHECK(inbox.items[1].candidate == c2.value().recordHash && inbox.items[1].stale);
    CHECK(inbox.items[1].text().find("STALE") != std::string::npos);
    CHECK(inbox.items[1].harmony.empty());  // MG-1623: main moved, but no chord or key did
    auto withChord = song.snapshot("main").take().envelope.score;
    ChordEvent f;
    f.start = withChord.timeMap.barToTick(4);  // bar 5, where the candidate's note is
    f.duration = withChord.timeMap.ticksPerBar(4);
    f.symbol = "F";
    f.root = 5;
    f.pitchClasses = {5, 9, 0};
    withChord.chords.push_back(f);
    CHECK(ws::DocumentBridge::attach(song).take().edit(withChord, "chord in bar 5").ok());
    inbox = buildApprovalInbox(song, sessions).take();
    CHECK(inbox.items.size() == 2 && inbox.items[1].candidate == c2.value().recordHash);
    CHECK(inbox.items[1].harmony == "The harmony under this part changed after it was prepared: chords bars 5.");
    CHECK(inbox.items[1].text().find(" " + inbox.items[1].harmony) != std::string::npos);  // MG-2468: the analysis follows it
    const auto mainNow = song.snapshot("main").take().token.str();
    auto staleApprove = actions.decide(inbox.items[1], DecisionChoice::Approve, TaskActor::user(), "");
    CHECK(!staleApprove.ok() && staleApprove.error().code == "ws.service.stale");
    CHECK(staleApprove.error().message.ends_with("chords bars 5"));
    CHECK(song.snapshot("main").take().token.str() == mainNow);
    auto rej = actions.decide(inbox.items[1], DecisionChoice::Reject, TaskActor::user(), "prepared against an old version");
    CHECK(rej.ok() && rej.value().choice == DecisionChoice::Reject);

    // Reopen: same inbox from durable records only; decisions are stored.
    {
        auto reopened = ws::WorkspaceService::open(store, ids).take();
        SessionService again(store, ids, mgtest::StepClock{});
        auto i2 = buildApprovalInbox(reopened, again).take();
        CHECK(i2.items.size() == 1 && i2.items[0].session == cid && i2.items[0].kind == InboxItemKind::Plan);
        auto rd = store.read().take();
        auto ds = sessionDecisions(*rd, sid).take();
        CHECK(ds.size() == 3);  // plan approve, patch approve, patch reject
        CHECK(rd->attemptsForSession(sid).take().empty());
    }
    // A collaborative milestone in review is listed at stage approval and decided through the inbox.
    {
        CollaborativeMode collab(song, sessions, ids, mgtest::StepClock{});
        auto planItem = buildApprovalInbox(song, sessions).take().items.at(0);
        CHECK(planItem.session == cid && planItem.kind == InboxItemKind::Plan);
        CHECK(actions.decide(planItem, DecisionChoice::Approve, TaskActor::user(), "now yes").ok());
        std::vector<Milestone> ms = {{"Foundation", {"form@song", "harmony@song", "motif@song"}}, {"Rest", {}}};
        for (const auto& t : sessions.load(cid).take().tasks)
            if (t.key != "form@song" && t.key != "harmony@song" && t.key != "motif@song") ms[1].tasks.push_back(t.key);
        CHECK(collab.defineMilestones(cid, ms, TaskActor::user()).ok());
        const mgtest::Mover cg = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const TaskActor& a) -> Status {
            auto r = collab.transition(t, from, n, to, a, "check");
            if (!r.ok()) return r.error();
            return okStatus();
        };
        for (const char* k : {"form@song", "harmony@song", "motif@song"})
            for (TaskState to : {TaskState::Ready, TaskState::Running, TaskState::Succeeded})
                CHECK(mgtest::moveTask(sessions, cid, k, to, TaskActor::systemActor(), cg).ok());
        auto mi = buildApprovalInbox(song, sessions).take();
        CHECK(mi.items.size() == 1 && mi.items[0].kind == InboxItemKind::Milestone && mi.items[0].milestone == "Foundation");
        CHECK(mi.items[0].stage == DurableSessionStage::Approval && mi.items[0].text().find("milestone 'Foundation'") != std::string::npos);
        CHECK(actions.decide(mi.items[0], DecisionChoice::Revise, TaskActor::user(), "").error().code == "orch.inbox.choice");
        CHECK(actions.decide(mi.items[0], DecisionChoice::Approve, TaskActor::agent("reviewer"), "").error().code == "orch.collab.not_permitted");
        auto md = actions.decide(mi.items[0], DecisionChoice::Approve, TaskActor::user(), "foundation done");
        CHECK(md.ok() && md.value().subject == DecisionSubject::Milestone);
        CHECK(buildApprovalInbox(song, sessions).take().items.empty());
        CHECK(collab.status(cid).take().milestones[0].state == MilestoneState::Approved);

        // Read-only: the inbox is listed, decisions are refused with nothing stored.
        CHECK(mgtest::moveTask(sessions, cid, "bass@s01", TaskState::Ready, TaskActor::systemActor(), cg).ok());
        CHECK(mgtest::moveTask(sessions, cid, "bass@s01", TaskState::Running, TaskActor::agent("bass_specialist"), cg).ok());
        CHECK(mgtest::produceCandidate(song, sessions, cid, "bass@s01", "collab-draft").ok());
        CHECK(mgtest::moveTask(sessions, cid, "bass@s01", TaskState::WaitingApproval, TaskActor::agent("bass_specialist"), cg).ok());
        store.setReadOnly(true);
        auto ro = ws::WorkspaceService::open(store, ids).take();
        SessionService roSessions(store, ids, mgtest::StepClock{});
        auto roInbox = buildApprovalInbox(ro, roSessions).take();
        CHECK(roInbox.items.size() == 1 && roInbox.items[0].kind == InboxItemKind::Patch && roInbox.items[0].branch == "collab-draft");
        ApprovalInboxActions roActions(ro, roSessions, ids, mgtest::StepClock{});
        const std::size_t n = events(store);
        auto refused = roActions.decide(roInbox.items[0], DecisionChoice::Approve, TaskActor::user(), "");
        CHECK(!refused.ok() && refused.error().code == "ws.service.read_only");
        CHECK(events(store) == n);
        store.setReadOnly(false);
    }
    static_assert(static_cast<int>(DurableSessionStage::Plan) == 0);
    CHECK(stageOrder(DurableSessionStage::Plan) < stageOrder(stageForTaskKind(TaskKind::Harmony)));
    CHECK(stageOrder(stageForTaskKind(TaskKind::Bass)) < stageOrder(stageForTaskKind(TaskKind::Orchestration)));
    CHECK(stageOrder(stageForTaskKind(TaskKind::Expression)) < stageOrder(stageForTaskKind(TaskKind::Review)));
    if (policyStaging() != 0) return 1;
    std::printf("approval_inbox_check: OK\n");
    return 0;
}
