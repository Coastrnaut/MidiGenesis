#pragma once
// MG-494 orchestration routing scenario (memory store): the read-only resume overview lists unknown requests, pending
// provider pauses and interrupted tool loops with their choices and sends or writes nothing; a provider switch is a
// person's decision (agents, the same profile, a missing consent confirmation and unresolved unknown requests or loop
// turns are refused) recorded as an MG-360 reassignment; nothing is sent. Mocks only.
#include <string>

#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/provider_pause.h"
#include "resume_routing_scenario.h"
#include "session_mode_fixture.h"

namespace resume_routing {

#define RO_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

inline std::size_t eventCount(WorkspaceStore& store) {
    auto rd = std::move(store.read()).take();
    return rd->events(100000).value().size();
}

inline std::string overviewAndSwitch() {
    using namespace mg::orch;
    MemoryWorkspaceStore store;
    IdGenerator ids;
    auto song = WorkspaceService::create(store, "resume", ids).take();
    auto person = DocumentBridge::attach(song).take();
    RO_CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    RO_CHECK(song.createBranch("draft-1", BranchKind::Draft, "main", Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});
    RequestJournal journal(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, SessionMode::Collaborative, "draft-1").take();

    // An unknown request: the running task's request was dispatched, then the process died.
    RO_CHECK(mgtest::moveTask(sessions, sid, "form@song", TaskState::Ready, TaskActor::systemActor()).ok());
    RO_CHECK(mgtest::moveTask(sessions, sid, "form@song", TaskState::Running, TaskActor::systemActor()).ok());
    const TaskId formTask = mgtest::taskId(sessions, sid, "form@song");
    IntentInput in;
    in.task = formTask;
    in.requestDigest = std::string(64, 'f');
    in.reserveMicros = 400;
    auto intent = journal.recordIntent(in);
    RO_CHECK(intent.ok());
    RO_CHECK(journal.beginDispatch(intent->attempt).ok());
    RO_CHECK(journal.recover().ok());

    // A pending provider pause (MG-493) on a ledger attempt.
    BudgetLimitValues limits;
    ProviderBudgetLedger ledger(store, ids);
    RO_CHECK(ledger.openSession("resume-song", limits).ok());
    ReservationRequest r;
    r.sessionLabel = "resume-song";
    r.role = "rhythm";
    r.providerProfile = "pp_00112233aabbccdd";
    r.model = "m";
    r.inputTokens = 10;
    r.outputTokens = 10;
    auto pa = ledger.reserve(r);
    RO_CHECK(pa.ok());
    RO_CHECK(ledger.markDispatched(pa->id).ok());
    const auto limited = ai::makeFailure(ai::FailureKind::RateLimited, "http.429", "rate limited", 429, 1000);
    RO_CHECK(ledger.settle(pa->id, Settlement{SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.429"}).ok());
    RO_CHECK(ProviderPauseLog(store, ids).record(pa->id, ai::decideFailover(limited, false), limited).ok());

    // An interrupted tool loop with a lost answer on a queued task.
    // A queued task whose role may consult a provider.
    TaskId rhythm;
    {
        auto view = sessions.load(sid);
        RO_CHECK(view.ok());
        bool found = false;
        for (const auto& t : view.value().tasks) {
            const auto* role = findRoleProfile(t.record.role);
            if (!found && t.key != "form@song" && t.state == TaskState::Queued && role && role->mayUseProvider) {
                rhythm = t.record.id;
                found = true;
            }
        }
        RO_CHECK(found);
    }
    ToolCounts counts;
    const auto tools = loopTools(counts);
    LoopMock mock("mock:claude");
    auto o = loopOptions();
    o.recordLimit = 2;
    auto loop = runDurableToolLoop(store, rhythm, "rhythm-1", mock, loopRequest(), tools, o, ids);
    RO_CHECK(loop.ok() && mock.calls == 1);

    // Overview: read-only, every unresolved item with its choices.
    const auto eventsBefore = eventCount(store);
    auto ov = resumeOverview(store);
    RO_CHECK(ov.ok());
    RO_CHECK(eventCount(store) == eventsBefore && mock.calls == 1);
    int requests = 0, pauses = 0, loops = 0;
    for (const auto& item : ov->items) {
        if (item.kind == ResumeItemKind::Request) {
            ++requests;
            RO_CHECK(item.state == "unknown" && item.task == formTask && item.choices == std::vector<std::string>({"retry", "abandon"}));
            RO_CHECK(item.explanation.find("charged") != std::string::npos);
        } else if (item.kind == ResumeItemKind::Pause) {
            ++pauses;
            RO_CHECK(item.state == "rate_limited" && item.choices.size() == 4);
        } else {
            ++loops;
            RO_CHECK(item.state == "decision_needed" && item.task == rhythm && item.choices == std::vector<std::string>({"retry", "abandon"}));
        }
    }
    RO_CHECK(requests == 1 && pauses == 1 && loops == 1);

    // Provider switch: a person's decision only.
    ResumeRouter router(store, ids, mgtest::StepClock{});
    AssignmentService assignments(store, ids, mgtest::StepClock{});
    const std::string target = "pp_aabbccddeeff0011";
    auto agent = router.switchProvider(rhythm, target, true, Actor::agent("rhythm"));
    RO_CHECK(!agent.ok() && agent.error().code == "orch.resume.not_permitted");
    const auto current = assignments.current(rhythm);
    RO_CHECK(current.ok());
    auto same = router.switchProvider(rhythm, current->assignment.providerProfile, true, Actor::user());
    RO_CHECK(!same.ok() && same.error().code == "orch.resume.same_profile");
    auto noConsent = router.switchProvider(rhythm, target, false, Actor::user());
    RO_CHECK(!noConsent.ok() && noConsent.error().code == "orch.resume.consent");
    auto badProfile = router.switchProvider(rhythm, "sk-ant-fake-not-a-profile", true, Actor::user());
    RO_CHECK(!badProfile.ok() && badProfile.error().code == "orch.assign.profile");
    // The loop turn whose answer was lost must be decided first (it may already have been charged).
    auto unresolvedLoop = router.switchProvider(rhythm, target, true, Actor::user());
    RO_CHECK(!unresolvedLoop.ok() && unresolvedLoop.error().code == "orch.resume.unresolved");
    auto unresolvedRequest = router.switchProvider(formTask, target, true, Actor::user());
    RO_CHECK(!unresolvedRequest.ok() && unresolvedRequest.error().code == "orch.resume.unresolved");
    RO_CHECK(resolveUnknownTurn(store, rhythm, "rhythm-1", Resolution::Abandon, Actor::user(), false, true, ids).ok());
    auto switched = router.switchProvider(rhythm, target, true, Actor::user());
    RO_CHECK(switched.ok() && switched->assignment.providerProfile == target && switched->version == current->version + 1);
    RO_CHECK(switched->actor == "user" && switched->reason.find("consent confirmed") != std::string::npos);
    // Continue offline needs no consent.
    auto offline = router.switchProvider(rhythm, kOfflineProfile, false, Actor::user());
    RO_CHECK(offline.ok() && offline->assignment.providerProfile == kOfflineProfile);
    // Nothing was sent by any of this.
    RO_CHECK(mock.calls == 1);
    auto after = resumeOverview(store);
    RO_CHECK(after.ok() && after->items.size() == 2);  // the loop is resolved; the request and pause still wait
    return {};
}

#undef RO_CHECK

}  // namespace resume_routing
