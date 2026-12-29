// Pause and resume (MG-370). See include/midigenesis/orchestration/pause_resume.h and
// specs/370-mg-370-pause-and-resume/contracts/pause-resume.md.
#include "midigenesis/orchestration/pause_resume.h"

#include <algorithm>

#include "midigenesis/core/json.h"

namespace mg::orch {

namespace {
// The MG-359 lifecycle owns tasks.status; resolving a request leaves the task row to the session (MG-341 option).
ws::ResolveOptions keepTaskRow() {
    ws::ResolveOptions o;
    o.keepTaskStatus = true;
    return o;
}
Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }
bool closedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Cancelled || s == ws::SessionStatus::Completed; }
bool pausedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Paused || s == ws::SessionStatus::Interrupted; }

std::size_t runningCount(const SessionView& v) {
    return static_cast<std::size_t>(std::count_if(v.tasks.begin(), v.tasks.end(), [](const SessionTaskView& t) { return t.state == TaskState::Running; }));
}

Status checkReason(std::string_view reason) {
    if (reason.size() > kMaxPauseReasonBytes) return fail("orch.pause.reason", "the reason is limited to 2000 bytes");
    for (unsigned char ch : reason)
        if (ch < 0x20 && ch != '\t') return fail("orch.pause.reason", "the reason contains a control character");
    return okStatus();
}

Json idArray(const std::vector<std::string>& ids) {
    Json a = Json::array();
    for (const auto& s : ids) a.push(Json(s));
    return a;
}
}  // namespace

std::string_view pausePhaseName(PausePhase p) {
    switch (p) {
        case PausePhase::Running: return "running";
        case PausePhase::Pausing: return "pausing";
        case PausePhase::Paused: return "paused";
    }
    return "running";
}

PauseControl::PauseControl(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), journal_(&journal), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime PauseControl::now() const { return clock_ ? clock_() : ws::utcNow(); }

Status PauseControl::appendEvent(const ws::SessionId& session, const char* kind, const std::string& payload) {
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, session.str(), payload, now()}); !s.ok()) return s;
    return tx.value()->commit();
}

Status sessionReadWhole(ws::WorkspaceStore& store, const ws::SessionId& session) {
    auto reader = store.read();
    if (!reader.ok()) return reader.error();
    const auto view = loadSessionFrom(*reader.value(), session);
    const auto entries = reader.value()->eventsFor(session.str());
    const auto attempts = reader.value()->attemptsForSession(session);
    if (auto s = reader.value()->whole(); !s.ok()) return s;  // first: a session that doesn't fit together often follows from it
    if (!view.ok()) return view.error();
    if (!entries.ok()) return entries.error();
    return attempts.ok() ? okStatus() : Status(attempts.error());
}

// A pause is pending when the newest of (requested, settled, resumed) is a request.
Result<bool> PauseControl::pending(const ws::SessionId& session, Status* whole) {
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto evs = reader.value()->eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    bool p = false;
    for (const auto& e : evs.value()) {
        if (e.kind == kPauseRequestedEvent) p = true;
        if (e.kind == kPauseSettledEvent || e.kind == kResumedEvent) p = false;
    }
    if (whole) *whole = reader.value()->whole();
    return p;
}

Result<PauseRequestResult> PauseControl::requestPause(const ws::SessionId& session, const TaskActor& actor, std::string reason) {
    if (actor.kind != TaskActorKind::User) return fail("orch.pause.not_permitted", "only the person pauses a session");
    if (auto s = checkReason(reason); !s.ok()) return s.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const ws::SessionStatus status = view.value().record.status;
    if (closedStatus(status)) return fail("orch.session.closed", "the session is closed");
    if (pausedStatus(status)) return fail("orch.pause.paused", "the session is already " + std::string(ws::sessionStatusName(status)));
    auto p = pending(session);
    if (!p.ok()) return p.error();
    if (p.value()) return fail("orch.pause.pending", "a pause is already pending");

    PauseRequestResult out;
    // Pending jobs: ready tasks go back to the queue.
    for (const auto& t : view.value().tasks) {
        if (t.state != TaskState::Ready) continue;
        auto moved = sessions_->transition(t.record.id, TaskState::Ready, t.transitionCount(), TaskState::Queued, actor, "pause: back to the queue");
        if (!moved.ok()) return moved.error();
        out.requeued.push_back(t.record.id);
    }
    // Pending jobs: requests recorded but never sent are abandoned (the person's MG-341 choice; nothing was charged).
    std::vector<ws::AttemptId> intents;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto attempts = reader.value()->attemptsForSession(session);
        if (!attempts.ok()) return attempts.error();
        for (const auto& a : attempts.value())
            if (a.state == ws::DispatchState::Intent) intents.push_back(a.id);
    }
    for (const auto& a : intents) {
        auto r = journal_->resolve(a, ws::Resolution::Abandon, ws::Actor::user(), keepTaskRow());
        if (!r.ok()) return r.error();
        out.abandoned.push_back(a);
    }
    std::vector<std::string> rq, ab;
    for (const auto& t : out.requeued) rq.push_back(t.str());
    for (const auto& a : out.abandoned) ab.push_back(a.str());
    Json j = Json::object();
    j["schema"] = Json(kPauseRequestSchema);
    j["actor"] = Json(actor.label());
    j["reason"] = Json(reason);
    j["requeued"] = idArray(rq);
    j["abandoned"] = idArray(ab);
    if (auto s = appendEvent(session, kPauseRequestedEvent, j.dump()); !s.ok()) return s.error();
    auto st = settle(session);
    if (!st.ok()) return st.error();
    out.state = st.value();
    return out;
}

Result<PauseState> PauseControl::settle(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    PauseState st;
    st.runningTasks = runningCount(v);
    if (pausedStatus(v.record.status)) {
        st.phase = PausePhase::Paused;
        return st;
    }
    auto p = pending(session);
    if (!p.ok()) return p.error();
    if (!p.value() || closedStatus(v.record.status)) {
        st.phase = p.value() ? PausePhase::Pausing : PausePhase::Running;
        return st;
    }
    if (st.runningTasks > 0) {
        st.phase = PausePhase::Pausing;
        return st;
    }
    // MG-4749: with the drafts kept until now. Without them a program that is ended while paused loses the record of the run.
    auto latest = song_->latestCheckpoint(v.record.branch.str());
    if (!latest.ok()) return latest.error();
    std::optional<std::string> draft;
    if (latest.value()) draft = latest.value()->draft;
    auto cp = song_->checkpoint(v.record.branch.str(), ws::CheckpointReason::Stage, std::move(draft), ws::Actor::user());
    if (!cp.ok()) return cp.error();
    if (auto s = sessions_->pause(session, TaskActor::user()); !s.ok()) return s.error();
    Json j = Json::object();
    j["schema"] = Json(kPauseSettledSchema);
    j["checkpoint"] = Json(cp.value().id.str());
    j["branch"] = Json(v.record.branch.str());
    if (auto s = appendEvent(session, kPauseSettledEvent, j.dump()); !s.ok()) return s.error();
    st.phase = PausePhase::Paused;
    st.checkpoint = cp.value().id;
    return st;
}

Result<PauseState> PauseControl::state(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    PauseState st;
    st.runningTasks = runningCount(view.value());
    if (pausedStatus(view.value().record.status)) {
        st.phase = PausePhase::Paused;
        return st;
    }
    auto p = pending(session);
    if (!p.ok()) return p.error();
    st.phase = p.value() ? PausePhase::Pausing : PausePhase::Running;
    return st;
}

Status PauseControl::admit(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const ws::SessionStatus status = view.value().record.status;
    if (closedStatus(status)) return fail("orch.session.closed", "the session is closed");
    if (pausedStatus(status)) return fail("orch.pause.paused", "the session is " + std::string(ws::sessionStatusName(status)));
    Status whole = okStatus();
    auto p = pending(session, &whole);
    if (!p.ok()) return p.error();
    if (p.value()) return fail("orch.pause.pending", "a pause is pending; nothing new starts");
    return whole;  // MG-5313
}

Status PauseControl::checkTransition(const ws::TaskId& task, TaskState to) {
    std::optional<ws::SessionId> session;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto rec = reader.value()->task(task);
        if (!rec.ok()) return rec.error();
        if (!rec.value()) return fail("orch.session.not_found", "no task " + task.str());
        session = rec.value()->session;
    }
    auto view = sessions_->load(*session);
    if (!view.ok()) return view.error();
    const SessionTaskView* tv = view.value().task(task);
    if (!tv) return fail("orch.session.not_found", "no task " + task.str());
    const bool starts = (tv->state == TaskState::Queued && to == TaskState::Ready) || (tv->state == TaskState::Ready && to == TaskState::Running);
    if (!starts) return okStatus();
    return admit(*session);
}

Result<TaskTransition> PauseControl::transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                                const TaskActor& actor, std::string reason) {
    if (auto s = checkTransition(task, to); !s.ok()) return s.error();
    auto moved = sessions_->transition(task, expectedFrom, expectedCount, to, actor, std::move(reason));
    if (!moved.ok()) return moved;
    std::optional<ws::SessionId> session;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto rec = reader.value()->task(task);
        if (!rec.ok()) return rec.error();
        if (rec.value()) session = rec.value()->session;
    }
    if (session && expectedFrom == TaskState::Running) {
        auto st = settle(*session);
        if (!st.ok()) return st.error();
    }
    return moved;
}

Status PauseControl::admitTask(const ws::TaskId& task) {
    std::optional<ws::SessionId> session;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto rec = reader.value()->task(task);
        if (!rec.ok()) return rec.error();
        if (!rec.value()) return fail("orch.session.not_found", "no task " + task.str());
        session = rec.value()->session;
    }
    if (auto s = admit(*session); !s.ok()) return s;
    auto decisions = journal_->pendingDecisions(100000);
    if (!decisions.ok()) return decisions.error();
    for (const auto& d : decisions.value())
        if (d.attempt.task == task && d.outcome != ws::Outcome::NeverSent)
            return fail("orch.pause.unknown_request", "a request of this task has an unknown or incomplete outcome; the person decides first");
    // A dispatched request without an answer is still in flight: never send a second one beside it.
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto attempts = reader.value()->attemptsForSession(*session);
    if (!attempts.ok()) return attempts.error();
    for (const auto& a : attempts.value())
        if (a.task == task && (a.state == ws::DispatchState::Dispatched || a.state == ws::DispatchState::Uncertain))
            return fail("orch.pause.unknown_request", "a request of this task has an unknown outcome; the person decides first");
    (void)reader.value()->attempts(std::nullopt, 100000);  // MG-5313: the list from which the decisions above come
    return reader.value()->whole();
}

Result<ResumePlan> PauseControl::resumePlan(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    ResumePlan plan;
    for (const auto& t : v.tasks) {
        switch (t.state) {
            case TaskState::Succeeded: plan.completed.push_back(t.key); break;
            case TaskState::Queued:
            case TaskState::Ready: plan.toRun.push_back(t.key); break;
            case TaskState::WaitingApproval: plan.waitingApproval.push_back(t.key); break;
            case TaskState::Interrupted: plan.interrupted.push_back(t.key); break;
            case TaskState::Uncertain: plan.uncertain.push_back(t.key); break;
            case TaskState::Failed: plan.failed.push_back(t.key); break;
            default: break;
        }
    }
    auto cp = song_->latestCheckpoint(v.record.branch.str());
    if (!cp.ok()) return cp.error();
    plan.checkpoint = cp.value();
    auto decisions = journal_->pendingDecisions(100000);
    if (!decisions.ok()) return decisions.error();
    for (const auto& d : decisions.value())
        if (v.task(d.attempt.task)) plan.pendingDecisions.push_back(d);
    return plan;
}

Result<ResumeReport> PauseControl::resume(const ws::SessionId& session, const TaskActor& actor, bool asksModel) {
    if (actor.kind != TaskActorKind::User) return fail("orch.pause.not_permitted", "only the person resumes a session");
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const ws::SessionStatus status = view.value().record.status;
    if (closedStatus(status)) return fail("orch.session.closed", "the session is closed");
    if (asksModel)
        if (auto s = sessionReadWhole(song_->store(), session); !s.ok()) return s.error();
    auto p = pending(session);
    if (!p.ok()) return p.error();
    if (!pausedStatus(status) && !p.value()) return fail("orch.pause.running", "the session is running; there is nothing to resume");
    if (pausedStatus(status))
        if (auto s = sessions_->resume(session, actor); !s.ok()) return s.error();
    ResumeReport report;
    auto fresh = sessions_->load(session);
    if (!fresh.ok()) return fresh.error();
    for (const auto& t : fresh.value().tasks) {
        if (t.state == TaskState::Succeeded) ++report.kept;
        if (t.state == TaskState::Uncertain) report.untouched.push_back(t.key);
        if (t.state != TaskState::Interrupted) continue;
        auto moved = sessions_->transition(t.record.id, TaskState::Interrupted, t.transitionCount(), TaskState::Queued, actor, "resumed by the person");
        if (!moved.ok()) return moved.error();
        report.requeued.push_back(t.record.id);
    }
    auto decisions = journal_->pendingDecisions(100000);
    if (!decisions.ok()) return decisions.error();
    for (const auto& d : decisions.value())
        if (fresh.value().task(d.attempt.task)) report.pendingRequests.push_back(d.attempt.id);
    // MG-2454: the recovery point moves to the resume; the latest drafts are carried forward (none when there were none).
    {
        const std::string branch = fresh.value().record.branch.str();
        auto latest = song_->latestCheckpoint(branch);
        if (!latest.ok()) return latest.error();
        std::optional<std::string> draft;
        if (latest.value()) draft = latest.value()->draft;
        auto cp = song_->checkpoint(branch, ws::CheckpointReason::Stage, std::move(draft), ws::Actor::user());
        if (!cp.ok()) return cp.error();
        report.checkpoint = cp.value().id;
    }
    std::vector<std::string> rq;
    for (const auto& t : report.requeued) rq.push_back(t.str());
    Json j = Json::object();
    j["schema"] = Json(kResumedSchema);
    j["actor"] = Json(actor.label());
    j["requeued"] = idArray(rq);
    if (auto s = appendEvent(session, kResumedEvent, j.dump()); !s.ok()) return s.error();
    return report;
}

}  // namespace mg::orch
