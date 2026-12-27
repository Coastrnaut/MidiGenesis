// MG-2518: launch a session task on its assigned route. See include/midigenesis/orchestration/task_launch.h.
#include "midigenesis/orchestration/task_launch.h"

#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::orch {

namespace {

constexpr std::size_t kPendingLimit = 10000;

Error refuse(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

Status unresolved(ws::WorkspaceStore& store, const ws::TaskId& task) {
    ws::RequestJournal journal(store);
    auto pending = journal.pendingDecisions(kPendingLimit);
    if (!pending.ok()) return pending.error();
    for (const auto& d : pending.value())
        if (d.attempt.task == task && (d.outcome == ws::Outcome::Unknown || d.outcome == ws::Outcome::ResponseIncomplete))
            return Status::fail("orch.launch.unresolved", "a request of this task has an unknown outcome; retry or abandon it first; nothing was sent");
    auto loops = ws::openLoops(store);
    if (!loops.ok()) return loops.error();
    for (const auto& l : loops.value())
        if (l.task == task && l.status == ws::LoopStatus::DecisionNeeded)
            return Status::fail("orch.launch.unresolved", "a tool-loop turn of this task has an unknown outcome; retry or abandon it first; nothing was sent");
    return okStatus();
}

// The newest approval that lists the task, or the named one.
const HandoffApproval* approvalFor(const std::vector<HandoffApproval>& all, const ws::TaskId& task, const std::optional<std::string>& named) {
    for (auto it = all.rbegin(); it != all.rend(); ++it) {
        if (named && it->approval != *named) continue;
        if (named || it->find(task)) return &*it;
    }
    return nullptr;
}

// Moves the task one step from its stored state (system actor).
Status step(SessionService& sessions, const ws::SessionId& sid, const ws::TaskId& task, TaskState to, const std::string& reason) {
    auto v = sessions.load(sid);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(task);
    if (!t) return Status::fail("orch.launch.not_found", "the task is not in the session");
    auto r = sessions.transition(task, t->state, t->transitionCount(), to, TaskActor::systemActor(), reason);
    if (!r.ok()) return r.error();
    return okStatus();
}

}  // namespace

Result<LaunchResult> launchAssignedTask(ws::WorkspaceService& song, SessionService& sessions, const LaunchRequest& request,
                                        const ProviderResolver& resolve, const LaunchWork& work, ws::IdGenerator& ids) {
    auto view = sessions.load(request.session);
    if (!view.ok()) return view.error();
    const SessionTaskView* t = view.value().task(request.key);
    if (!t) return refuse("orch.launch.not_found", "no task '" + request.key + "' in the session");
    const ws::TaskId task = t->record.id;
    switch (t->state) {
        case TaskState::Queued:
        case TaskState::Ready: break;
        case TaskState::Succeeded:
            return refuse("orch.launch.done", t->key + " is done; its result is kept and it is never sent again");
        case TaskState::Running:
        case TaskState::WaitingApproval:
            return refuse("orch.launch.in_progress", t->key + " is already in progress; nothing was sent");
        case TaskState::Uncertain:
            return refuse("orch.launch.unresolved", t->key + " has an uncertain outcome; retry or abandon it first; nothing was sent");
        default:
            return refuse("orch.launch.state", t->key + " is not queued; the person moves it back to the queue first; nothing was sent");
    }
    if (auto s = unresolved(song.store(), task); !s.ok()) return s.error();

    // The route: the current assignment only.
    const TaskAssignment assignment = t->assignment;
    const std::uint32_t version = t->assignmentVersion;
    const std::string role = t->record.role;
    ai::ModelProvider* provider = nullptr;
    if (assignment.providerProfile != kOfflineProfile) {
        provider = resolve ? resolve(assignment.providerProfile) : nullptr;
        if (!provider)
            return refuse("orch.launch.not_configured", "the provider of " + t->key + "'s route is not configured; nothing was sent and no other provider is used");
        if (!request.consentConfirmed)
            return refuse("orch.launch.consent", "the consent check for " + t->key + "'s provider has not succeeded; nothing was sent");
    }

    // The approval match.
    auto approvals = handoffApprovals(song.store(), request.session);
    if (!approvals.ok()) return approvals.error();
    std::optional<HandoffStamp> stamp;
    const HandoffApproval* a = approvalFor(approvals.value(), task, request.approval);
    const auto matches = [&](const HandoffApproval& x) {
        const HandoffMovedTask* m = x.find(task);
        return m && m->assignmentVersion == version && x.targetProfile == assignment.providerProfile;
    };
    if (request.approval && (!a || !matches(*a)))
        return refuse("orch.launch.stale_route", "the approval " + *request.approval + " does not hold " + t->key +
                                                     "'s current route; nothing was sent");
    if (a && matches(*a)) stamp = HandoffStamp{a->approval, version, a->scopeSha256};

    auto head = song.snapshot(view.value().record.branch.str());
    if (!head.ok()) return head.error();

    if (t->state == TaskState::Queued)
        if (auto s = step(sessions, request.session, task, TaskState::Ready, "launch: on the assigned route"); !s.ok()) return s.error();
    if (auto s = step(sessions, request.session, task, TaskState::Running, "launch: on the assigned route"); !s.ok()) return s.error();
    if (provider) {
        auto v = sessions.load(request.session);
        if (!v.ok()) return v.error();
        if (auto s = sessions.markDispatchIntent(task, v.value().task(task)->transitionCount()); !s.ok()) return s.error();
    }
    const auto failTask = [&](const Error& e) -> Error {
        (void)step(sessions, request.session, task, TaskState::Failed, "launch: " + e.code);
        return e;
    };

    auto produced = work(head.value(), provider);
    if (!produced.ok()) return failTask(produced.error());
    CandidateProvenance prov;
    prov.role = role;
    prov.providerProfile = assignment.providerProfile;
    prov.model = provider ? provider->name() : std::string("native");
    prov.mock = provider && provider->isMock();
    prov.handoff = stamp;
    auto stored = storeIngestedCandidate(song, ids, task, prov, head.value(), produced.value(), ws::utcNow());
    if (!stored.ok()) return failTask(stored.error());
    if (auto s = step(sessions, request.session, task, TaskState::WaitingApproval, "launch: result stored for review"); !s.ok()) return s.error();

    LaunchResult r;
    r.task = task;
    r.stored = stored.value();
    r.profile = prov.providerProfile;
    r.model = prov.model;
    r.mock = prov.mock;
    r.stamp = stamp;
    return r;
}

}  // namespace mg::orch
