// Task next action (MG-460). See include/midigenesis/orchestration/next_action.h.
#include "midigenesis/orchestration/next_action.h"

#include <map>

#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_controls.h"

namespace mg::orch {

std::string_view nextActionKindName(NextActionKind k) {
    switch (k) {
        case NextActionKind::Done: return "done";
        case NextActionKind::Closed: return "closed";
        case NextActionKind::DecideRequest: return "decide_request";
        case NextActionKind::Resume: return "resume";
        case NextActionKind::ApprovePlan: return "approve_plan";
        case NextActionKind::DefineMilestones: return "define_milestones";
        case NextActionKind::StartRun: return "start_run";
        case NextActionKind::ReviewCandidate: return "review_candidate";
        case NextActionKind::DecideUncertain: return "decide_uncertain";
        case NextActionKind::RetryFailed: return "retry_failed";
        case NextActionKind::ApproveMilestone: return "approve_milestone";
        case NextActionKind::RunTask: return "run_task";
        case NextActionKind::WaitRunning: return "wait_running";
        case NextActionKind::Blocked: return "blocked";
    }
    return "done";
}

namespace {

std::string stateWords(TaskState s) {
    switch (s) {
        case TaskState::Queued: return "queued";
        case TaskState::Ready: return "ready";
        case TaskState::Running: return "running";
        case TaskState::WaitingApproval: return "waiting for your approval";
        case TaskState::Succeeded: return "done";
        case TaskState::Failed: return "failed";
        case TaskState::Cancelled: return "cancelled";
        case TaskState::Interrupted: return "interrupted";
        case TaskState::Uncertain: return "uncertain";
    }
    return "queued";
}

}  // namespace

Result<NextActionView> nextAction(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal, const ws::SessionId& session) {
    auto view = sessions.load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    NextActionView out;
    std::map<std::string, TaskState, std::less<>> states;
    for (const auto& t : v.tasks) {
        states[t.key] = t.state;
        if (isAnswerTask(t.key)) continue;
        ++out.total;
        if (isFinalTaskState(t.state)) ++out.done;
    }
    out.unfinished = out.total - out.done;
    out.countsText = std::to_string(out.done) + " of " + std::to_string(out.total) + " tasks done; " + std::to_string(out.unfinished) + " unfinished";

    // Blocked tasks: queued tasks whose prerequisites are not all succeeded (MG-358 readiness), with the exact reasons.
    const auto ready = readyTasks(v.graph, states);
    for (const auto& b : ready.blocked) {
        const auto* t = v.task(b.key);
        TaskWait w;
        w.key = b.key;
        w.role = t ? t->record.role : std::string();
        w.state = t ? t->state : TaskState::Queued;
        std::string why;
        for (const auto& pre : b.blockedBy) {
            const auto it = states.find(pre);
            const TaskState ps = it == states.end() ? TaskState::Queued : it->second;
            w.waitingFor.emplace_back(pre, ps);
            if (!why.empty()) why += ", ";
            why += pre + " (" + stateWords(ps) + ")";
        }
        w.reason = "waits for " + why;
        out.blocked.push_back(std::move(w));
    }

    auto set = [&](NextActionKind k, bool person, std::string task, std::string text) {
        out.kind = k;
        out.personAction = person;
        out.task = std::move(task);
        out.text = std::move(text);
        return out;
    };
    auto firstIn = [&](TaskState s) -> const SessionTaskView* {
        for (const auto& t : v.tasks)
            if (t.state == s) return &t;
        return nullptr;
    };

    if (v.record.status == ws::SessionStatus::Cancelled || v.record.status == ws::SessionStatus::Completed)
        return set(NextActionKind::Closed, false, {}, "The session is " + std::string(ws::sessionStatusName(v.record.status)) + "; nothing runs.");

    // Requests whose outcome the person decides (they may already have been charged).
    {
        auto decisions = journal.pendingDecisions(100000);
        if (!decisions.ok()) return decisions.error();
        for (const auto& d : decisions.value()) {
            const auto* t = v.task(d.attempt.task);
            if (!t) continue;
            return set(NextActionKind::DecideRequest, true, t->key,
                       "Decide the open request of " + t->key + " (retry or abandon): " + d.explanation);
        }
    }

    SessionControls controls(song, sessions, journal);
    auto cs = controls.state(session);
    if (!cs.ok()) return cs.error();
    const auto& c = cs.value();
    if (c.control(SessionControl::Resume).available && !c.started)
        return set(NextActionKind::Resume, true, {}, "Resume the session: nothing runs until you do.");

    if (out.unfinished == 0) return set(NextActionKind::Done, false, {}, "Every task is finished.");

    if (v.record.mode != ws::SessionMode::Autonomous) {
        auto reader = song.store().read();
        if (!reader.ok()) return reader.error();
        auto ds = sessionDecisions(*reader.value(), session);
        if (!ds.ok()) return ds.error();
        if (planChoiceFor(ds.value(), planDigest(v.graph)) != DecisionChoice::Approve)
            return set(NextActionKind::ApprovePlan, true, {}, "Approve the plan: no task starts before you do.");
    }
    std::vector<MilestoneView> milestones;
    if (v.record.mode == ws::SessionMode::Collaborative) {
        CollaborativeMode cm(song, sessions);
        auto st = cm.status(session);
        if (!st.ok()) return st.error();
        milestones = st.value().milestones;
        if (milestones.empty()) return set(NextActionKind::DefineMilestones, true, {}, "Define the milestones: no task starts before you do.");
    }
    if (c.control(SessionControl::Start).available) return set(NextActionKind::StartRun, true, {}, "Start the run when you are ready.");

    if (const auto* t = firstIn(TaskState::WaitingApproval))
        return set(NextActionKind::ReviewCandidate, true, t->key, "Review the proposal of " + t->key + " (approve, reject or revise).");
    if (const auto* t = firstIn(TaskState::Uncertain))
        return set(NextActionKind::DecideUncertain, true, t->key,
                   t->key + " may have sent a request before the application stopped: decide whether to retry it.");
    if (const auto* t = firstIn(TaskState::Failed)) return set(NextActionKind::RetryFailed, true, t->key, t->key + " failed: retry or cancel it.");
    for (const auto& m : milestones)
        if (m.state == MilestoneState::Review)
            return set(NextActionKind::ApproveMilestone, true, m.milestone.name, "Approve milestone '" + m.milestone.name + "': its tasks are finished.");

    // The next task the run may start: ready (prerequisites done), inside an open milestone for collaborative sessions.
    auto openFor = [&](const std::string& key) {
        if (milestones.empty()) return true;
        for (const auto& m : milestones)
            for (const auto& k : m.milestone.tasks)
                if (k == key) return m.state == MilestoneState::Open;
        return false;
    };
    for (const auto& key : ready.ready) {
        if (!openFor(key)) continue;
        if (!c.started)
            return set(NextActionKind::Blocked, false, key, key + " is ready but the run is paused or not running.");
        return set(NextActionKind::RunTask, false, key, key + " is next: every task it depends on is done.");
    }
    if (const auto* t = firstIn(TaskState::Ready)) return set(NextActionKind::RunTask, false, t->key, t->key + " is ready to start.");
    if (const auto* t = firstIn(TaskState::Running)) return set(NextActionKind::WaitRunning, false, t->key, t->key + " is running.");
    if (const auto* t = firstIn(TaskState::Interrupted))
        return set(NextActionKind::Resume, true, t->key, t->key + " was interrupted: resume the session to queue it again.");
    std::string text = "No task can start now.";
    if (!out.blocked.empty()) text += " " + out.blocked.front().key + " " + out.blocked.front().reason + ".";
    return set(NextActionKind::Blocked, false, out.blocked.empty() ? std::string() : out.blocked.front().key, text);
}

}  // namespace mg::orch
