// Session controls (MG-459). See include/midigenesis/orchestration/session_controls.h and
// specs/459-mg-459-session-controls/contracts/session-controls.md.
#include "midigenesis/orchestration/session_controls.h"

#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/run_policy.h"

namespace mg::orch {

namespace {

Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }

bool closedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Cancelled || s == ws::SessionStatus::Completed; }

struct RunMarks {
    bool everStarted = false;
    bool running = false;  // the latest start/resume is newer than the latest reopen
};

RunMarks runMarks(const std::vector<ws::EventRecord>& events) {
    RunMarks m;
    for (const auto& e : events) {
        if (e.kind == kRunStartedEvent) {
            m.everStarted = true;
            m.running = true;
        } else if (e.kind == kSessionReopenedEvent) {
            m.running = false;
        }
    }
    return m;
}

}  // namespace

std::string_view sessionControlName(SessionControl c) {
    switch (c) {
        case SessionControl::Start: return "start";
        case SessionControl::Pause: return "pause";
        case SessionControl::Resume: return "resume";
        case SessionControl::Cancel: return "cancel";
        case SessionControl::SaveClose: return "save_close";
    }
    return "start";
}

std::string taskCountsText(const SessionControlState& s) {
    struct Part {
        TaskState state;
        const char* text;
    };
    static const Part parts[] = {{TaskState::Queued, "queued"},
                                 {TaskState::Ready, "ready"},
                                 {TaskState::Running, "running"},
                                 {TaskState::WaitingApproval, "waiting for your approval"},
                                 {TaskState::Succeeded, "done"},
                                 {TaskState::Failed, "failed"},
                                 {TaskState::Cancelled, "cancelled"},
                                 {TaskState::Interrupted, "interrupted"},
                                 {TaskState::Uncertain, "uncertain (a request may have been sent)"}};
    std::string out;
    std::size_t total = 0;
    for (const auto& p : parts) {
        const auto n = s.count(p.state);
        total += n;
        if (n == 0) continue;
        if (!out.empty()) out += ", ";
        out += std::to_string(n) + " " + p.text;
    }
    if (total == 0) return "no tasks";
    return out + " (of " + std::to_string(total) + " tasks)";
}

std::string sessionStatusText(const SessionControlState& s) {
    std::string t;
    switch (s.status) {
        case ws::SessionStatus::Active:
            if (s.phase == PausePhase::Pausing)
                t = "Pausing: no new task starts; running tasks finish their current step.";
            else if (s.started)
                t = "Running.";
            else if (s.control(SessionControl::Resume).available)
                t = "Opened again: nothing runs until you resume.";
            else
                t = "Not started.";
            break;
        case ws::SessionStatus::Paused: t = "Paused: nothing runs until you resume."; break;
        case ws::SessionStatus::Interrupted: t = "Interrupted when the application stopped: nothing runs until you resume."; break;
        case ws::SessionStatus::Completed: t = "Completed."; break;
        case ws::SessionStatus::Cancelled: t = "Cancelled."; break;
    }
    t += " Tasks: " + taskCountsText(s) + ".";
    if (s.pendingDecisions > 0)
        t += " " + std::to_string(s.pendingDecisions) + " request(s) wait for your decision (an earlier request may have been charged).";
    return t;
}

SessionControls::SessionControls(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal, ws::IdGenerator& ids,
                                 Clock clock)
    : song_(&song), sessions_(&sessions), journal_(&journal), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime SessionControls::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<SessionControlState> SessionControls::state(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    SessionControlState s;
    s.session = session;
    s.mode = v.record.mode;
    s.status = v.record.status;
    for (const auto& t : v.tasks)
        if (!isAnswerTask(t.key)) ++s.counts[static_cast<std::size_t>(t.state)];  // MG-4749: places for answers, never finished
    PauseControl pc(*song_, *sessions_, *journal_, *ids_, clock_);
    auto ps = pc.state(session);
    if (!ps.ok()) return ps.error();
    s.phase = ps.value().phase;
    RunMarks marks;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto evs = reader.value()->eventsFor(session.str());
        if (!evs.ok()) return evs.error();
        marks = runMarks(evs.value());
    }
    s.started = marks.running && s.status == ws::SessionStatus::Active && s.phase == PausePhase::Running;
    auto decisions = journal_->pendingDecisions(100000);
    if (!decisions.ok()) return decisions.error();
    for (const auto& d : decisions.value())
        if (v.task(d.attempt.task)) ++s.pendingDecisions;

    const bool readOnly = song_->readOnly();
    const bool closed = closedStatus(s.status);
    auto add = [&](SessionControl c, std::string reason) { s.controls.push_back(ControlAvailability{c, reason.empty(), std::move(reason)}); };
    const std::string ro = "the project is open read-only";
    // Start.
    {
        std::string why;
        if (readOnly) why = ro;
        else if (closed) why = "the session is closed";
        else if (marks.everStarted) why = "the run was already started; use Resume after a pause or reopening";
        else if (s.status != ws::SessionStatus::Active) why = "the session is " + std::string(ws::sessionStatusName(s.status)) + "; resume it instead";
        else if (s.mode != ws::SessionMode::Autonomous) {
            std::optional<DecisionChoice> plan;
            {
                auto reader = song_->store().read();
                if (!reader.ok()) return reader.error();
                auto ds = sessionDecisions(*reader.value(), session);
                if (!ds.ok()) return ds.error();
                plan = planChoiceFor(ds.value(), planDigest(v.graph));
            }
            if (plan != DecisionChoice::Approve) why = "approve the plan first";
            else if (s.mode == ws::SessionMode::Collaborative) {
                CollaborativeMode cm(*song_, *sessions_, *ids_, clock_);
                auto st = cm.status(session);
                if (!st.ok()) return st.error();
                if (st.value().milestones.empty()) why = "define the milestones first";
            }
        }
        add(SessionControl::Start, why);
    }
    // Pause.
    add(SessionControl::Pause, readOnly ? ro
                               : closed ? "the session is closed"
                               : s.phase != PausePhase::Running || s.status != ws::SessionStatus::Active ? "the session is not running"
                               : !marks.running ? "the run has not been started"
                                                : "");
    // Resume.
    {
        const bool resumable = s.status == ws::SessionStatus::Paused || s.status == ws::SessionStatus::Interrupted || s.phase == PausePhase::Pausing ||
                               (s.status == ws::SessionStatus::Active && marks.everStarted && !marks.running);
        add(SessionControl::Resume, readOnly ? ro : closed ? "the session is closed" : !resumable ? "there is nothing to resume" : "");
    }
    add(SessionControl::Cancel, readOnly ? ro : closed ? "the session is already closed" : "");
    add(SessionControl::SaveClose, readOnly ? ro : "");
    return s;
}

Status SessionControls::requireAvailable(const SessionControlState& s, SessionControl c) const {
    const auto& a = s.control(c);
    if (a.available) return okStatus();
    if (song_->readOnly()) return fail("ws.service.read_only", "the project is open read-only");
    return fail("orch.controls.unavailable", std::string(sessionControlName(c)) + " is not available: " + a.reason);
}

Result<SessionControlState> SessionControls::start(const ws::SessionId& session, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.controls.not_permitted", "only the person starts the run");
    auto st = state(session);
    if (!st.ok()) return st.error();
    if (auto s = requireAvailable(st.value(), SessionControl::Start); !s.ok()) return s.error();
    Json j = Json::object();
    j["schema"] = kRunStartedSchema;
    j["reason"] = "start";
    j["mode"] = std::string(ws::sessionModeName(st.value().mode));
    if (st.value().mode == ws::SessionMode::Autonomous) {
        if (auto s = readWhole(session); !s.ok()) return s.error();  // MG-5313: the newest limits may stand in the part that can't be read
        RunPolicyService policy(*song_, *sessions_, *ids_, clock_);
        auto cur = policy.current(session);
        if (!cur.ok()) return cur.error();
        AutonomousMode am(*song_, *sessions_, *journal_, *ids_, clock_);
        auto started = am.start(session, cur.value().policy.limits, cur.value().policy.acceptance, actor,
                                "started from the session controls with policy version " + std::to_string(cur.value().version));
        if (!started.ok()) return started.error();
        j["policyVersion"] = static_cast<std::int64_t>(cur.value().version);
    }
    {
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error();
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kRunStartedEvent, session.str(), j.dump(), now()}); !s.ok())
            return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    }
    return state(session);
}

Result<SessionControlState> SessionControls::noteRun(const ws::SessionId& session, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.controls.not_permitted", "only the person controls the run");
    auto st = state(session);
    if (!st.ok()) return st.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the project is open read-only");
    if (st.value().status != ws::SessionStatus::Active || st.value().phase != PausePhase::Running || st.value().started) return st;
    Json j = Json::object();
    j["schema"] = kRunStartedSchema;
    j["reason"] = "going";
    j["mode"] = std::string(ws::sessionModeName(st.value().mode));
    {  // the song file takes one transaction at a time: this one ends before the state is read
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error();
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kRunStartedEvent, session.str(), j.dump(), now()}); !s.ok())
            return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    }
    return state(session);
}

Result<SessionControlState> SessionControls::pause(const ws::SessionId& session, const TaskActor& actor, std::string reason) {
    if (actor.kind != TaskActorKind::User) return fail("orch.controls.not_permitted", "only the person pauses the run");
    auto st = state(session);
    if (!st.ok()) return st.error();
    if (auto s = requireAvailable(st.value(), SessionControl::Pause); !s.ok()) return s.error();
    PauseControl pc(*song_, *sessions_, *journal_, *ids_, clock_);
    auto r = pc.requestPause(session, actor, std::move(reason));
    if (!r.ok()) return r.error();
    auto settled = pc.settle(session);
    if (!settled.ok()) return settled.error();
    return state(session);
}

Status SessionControls::readWhole(const ws::SessionId& session) const { return sessionReadWhole(song_->store(), session); }

Result<SessionControlState> SessionControls::resume(const ws::SessionId& session, const TaskActor& actor, bool asksModel) {
    if (actor.kind != TaskActorKind::User) return fail("orch.controls.not_permitted", "only the person resumes the run");
    auto st = state(session);
    if (!st.ok()) return st.error();
    if (auto s = requireAvailable(st.value(), SessionControl::Resume); !s.ok()) return s.error();
    if (asksModel)
        if (auto s = readWhole(session); !s.ok()) return s.error();
    const auto& v = st.value();
    if (v.status == ws::SessionStatus::Paused || v.status == ws::SessionStatus::Interrupted || v.phase == PausePhase::Pausing) {
        PauseControl pc(*song_, *sessions_, *journal_, *ids_, clock_);
        auto r = pc.resume(session, actor, asksModel);
        if (!r.ok()) return r.error();
    }
    Json j = Json::object();
    j["schema"] = kRunStartedSchema;
    j["reason"] = "resume";
    j["mode"] = std::string(ws::sessionModeName(v.mode));
    {
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error();
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kRunStartedEvent, session.str(), j.dump(), now()}); !s.ok())
            return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    }
    return state(session);
}

Result<SessionControlState> SessionControls::cancel(const ws::SessionId& session, const TaskActor& actor, std::string reason) {
    if (actor.kind != TaskActorKind::User) return fail("orch.controls.not_permitted", "only the person cancels the run");
    auto st = state(session);
    if (!st.ok()) return st.error();
    if (auto s = requireAvailable(st.value(), SessionControl::Cancel); !s.ok()) return s.error();
    SessionCanceller canceller(*song_, *sessions_, *journal_, *ids_, clock_);
    auto r = canceller.cancel(session, signal_, actor, std::move(reason));
    if (!r.ok()) return r.error();
    return state(session);
}

Result<CloseReport> SessionControls::saveAndClose(const ws::SessionId& session, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.controls.not_permitted", "only the person closes the session");
    auto st = state(session);
    if (!st.ok()) return st.error();
    if (auto s = requireAvailable(st.value(), SessionControl::SaveClose); !s.ok()) return s.error();
    auto opened = sessions_->load(session);
    if (!opened.ok()) return opened.error();
    const std::string branch = opened.value().record.branch.str();
    // MG-4405: typed text that the newest checkpoint keeps; pausing writes a checkpoint without it.
    const auto kept = song_->latestCheckpoint(branch);
    if (!kept.ok()) return kept.error();
    // Nothing new starts after closing: an active run is paused first (MG-370); running tasks finish or are recovered as
    // interrupted / uncertain on reopen.
    if (st.value().status == ws::SessionStatus::Active && st.value().phase == PausePhase::Running && !closedStatus(st.value().status)) {
        PauseControl pc(*song_, *sessions_, *journal_, *ids_, clock_);
        auto r = pc.requestPause(session, actor, "saved and closed by the person");
        if (!r.ok()) return r.error();
        auto settled = pc.settle(session);
        if (!settled.ok()) return settled.error();
    }
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    CloseReport report;
    for (const auto& t : view.value().tasks) {
        ++report.counts[static_cast<std::size_t>(t.state)];
        if (t.state == TaskState::Running) report.running.push_back(t.key);
    }
    auto after = state(session);
    if (!after.ok()) return after.error();
    report.pendingDecisions = after.value().pendingDecisions;
    // MG-4405: the program still runs, so this isn't the record of a normal close; the studio's window writes that when it closes.
    std::optional<std::string> typed;
    if (kept.value() && kept.value()->draft) {
        const auto head = song_->snapshot(branch);
        if (!head.ok()) return head.error();
        if (kept.value()->record.revision == head.value().revision.id) typed = kept.value()->draft;
    }
    auto cp = song_->checkpoint(branch, ws::CheckpointReason::Stage, typed, ws::Actor::user());
    if (!cp.ok()) return cp.error();
    report.checkpoint = cp.value().id;
    Json j = Json::object();
    j["schema"] = kClosedByPersonSchema;
    j["checkpoint"] = cp.value().id.str();
    Json running = Json::array();
    for (const auto& k : report.running) running.push(k);
    j["running"] = running;
    j["pendingDecisions"] = static_cast<std::int64_t>(report.pendingDecisions);
    Json counts = Json::object();
    for (auto s : allTaskStates()) counts[std::string(taskStateName(s))] = static_cast<std::int64_t>(report.counts[static_cast<std::size_t>(s)]);
    j["counts"] = counts;
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kClosedByPersonEvent, session.str(), j.dump(), now()}); !s.ok())
        return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return report;
}

Result<ReopenReport> SessionControls::reopen(const ws::SessionId& session) {
    auto rec = sessions_->recoverAfterRestart(session);
    if (!rec.ok()) return rec.error();
    if (!song_->readOnly()) {
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error();
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        Json j = Json::object();
        j["schema"] = kSessionReopenedSchema;
        j["moved"] = static_cast<std::int64_t>(rec.value().moved.size());
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kSessionReopenedEvent, session.str(), j.dump(), now()}); !s.ok())
            return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    }
    auto st = state(session);
    if (!st.ok()) return st.error();
    return ReopenReport{rec.value(), st.value()};
}

Status SessionControls::admitTask(const ws::TaskId& task) {
    std::optional<ws::SessionId> session;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto row = reader.value()->task(task);
        if (!row.ok()) return row.error();
        if (!row.value()) return fail("orch.session.not_found", "no task " + task.str());
        session = row.value()->session;
    }
    auto st = state(*session);
    if (!st.ok()) return st.error();
    const auto& s = st.value();
    if (s.status == ws::SessionStatus::Cancelled) return fail("orch.cancel.cancelled", "the session was cancelled");
    if (closedStatus(s.status)) return fail("orch.session.closed", "the session is closed");
    if (s.status == ws::SessionStatus::Interrupted) return fail("orch.session.interrupted", "the session was interrupted; the person resumes it first");
    if (s.phase == PausePhase::Pausing) return fail("orch.pause.pending", "a pause is pending; no task starts");
    if (s.phase == PausePhase::Paused || s.status == ws::SessionStatus::Paused) return fail("orch.pause.paused", "the session is paused");
    if (!s.started) return fail("orch.controls.not_started", "the person has not started (or, after reopening, resumed) the run");
    return okStatus();
}

}  // namespace mg::orch
