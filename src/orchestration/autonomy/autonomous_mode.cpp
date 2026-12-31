// Autonomous mode (MG-369). See include/midigenesis/orchestration/autonomous_mode.h and
// specs/369-mg-369-autonomous-mode/contracts/autonomous-mode.md.
#include "midigenesis/orchestration/autonomous_mode.h"

#include <algorithm>

namespace mg::orch {

namespace {
Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }
bool closedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Cancelled || s == ws::SessionStatus::Completed; }

struct StopRecord {
    std::uint32_t version = 0;
    AutonomyStop reason = AutonomyStop::None;
};

struct AutoState {
    std::optional<AutonomyStart> start;
    std::vector<StopRecord> stops;
};

std::optional<AutonomyStop> autonomyStopFromName(std::string_view n) {
    for (auto r : {AutonomyStop::None, AutonomyStop::Calls, AutonomyStop::Time, AutonomyStop::Cost})
        if (autonomyStopName(r) == n) return r;
    return std::nullopt;
}

Result<AutoState> autoStateOf(ws::StoreReader& reader, const ws::SessionId& session) {
    auto evs = reader.eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    AutoState st;
    for (const auto& e : evs.value()) {
        if (e.kind != kAutoStartEvent && e.kind != kAutoStoppedEvent) continue;
        auto parsed = Json::parse(e.payload);
        if (!parsed.ok()) return fail("orch.auto.record", "unreadable autonomy event");
        const Json& j = parsed.value();
        if (e.kind == kAutoStartEvent) {
            auto policy = acceptancePolicyFromName(j["policy"].asString());
            if (j["schema"].asString() != kAutoStartSchema || !policy) return fail("orch.auto.record", "malformed start event");
            AutonomyStart s;
            s.version = static_cast<std::uint32_t>(j["version"].asInt());
            s.limits = AutonomyLimits{j["maxRequests"].asInt(), j["maxSeconds"].asInt(), j["maxCostMicros"].asInt()};
            s.policy = *policy;
            s.planDigest = j["planDigest"].asString();
            s.startedAt = ws::UtcTime{j["startedAt"].asInt()};
            st.start = s;
        } else {
            auto reason = autonomyStopFromName(j["reason"].asString());
            if (j["schema"].asString() != kAutoStoppedSchema || !reason) return fail("orch.auto.record", "malformed stop event");
            st.stops.push_back(StopRecord{static_cast<std::uint32_t>(j["version"].asInt()), *reason});
        }
    }
    return st;
}

AutonomyStop currentStop(const AutoState& st) {
    if (!st.start) return AutonomyStop::None;
    for (const auto& s : st.stops)
        if (s.version == st.start->version) return s.reason;
    return AutonomyStop::None;
}
}  // namespace

Status validateLimits(const AutonomyLimits& l) {
    if (l.maxRequests < 0 || l.maxRequests > kMaxAutoRequests) return fail("orch.auto.limits", "requests must be 0..10,000");
    if (l.maxSeconds < 1 || l.maxSeconds > kMaxAutoSeconds) return fail("orch.auto.limits", "time must be 1..604,800 seconds");
    if (l.maxCostMicros < 0 || l.maxCostMicros > kMaxAutoCostMicros) return fail("orch.auto.limits", "cost must be 0..1,000,000,000 micro-units");
    return okStatus();
}

std::string_view acceptancePolicyName(AcceptancePolicy p) { return p == AcceptancePolicy::StageValid ? "stage_valid" : "hold_all"; }

std::optional<AcceptancePolicy> acceptancePolicyFromName(std::string_view n) {
    if (n == "stage_valid") return AcceptancePolicy::StageValid;
    if (n == "hold_all") return AcceptancePolicy::HoldAll;
    return std::nullopt;
}

std::string_view autonomyStopName(AutonomyStop r) {
    switch (r) {
        case AutonomyStop::None: return "none";
        case AutonomyStop::Calls: return "calls";
        case AutonomyStop::Time: return "time";
        case AutonomyStop::Cost: return "cost";
    }
    return "none";
}

AutonomousMode::AutonomousMode(ws::WorkspaceService& song, SessionService& sessions, ws::RequestJournal& journal, ws::IdGenerator& ids,
                               Clock clock)
    : song_(&song), sessions_(&sessions), journal_(&journal), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime AutonomousMode::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<SessionView> AutonomousMode::autonomous(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    if (view.value().record.mode != ws::SessionMode::Autonomous) return fail("orch.auto.mode", "the session is not in autonomous mode");
    return view;
}

Result<AutonomyStart> AutonomousMode::start(const ws::SessionId& session, const AutonomyLimits& limits, AcceptancePolicy policy,
                                            const TaskActor& actor, std::string rationale, bool restartClock) {
    if (auto s = checkPersonDecision(actor, rationale, "auto"); !s.ok()) return s.error();
    if (auto s = validateLimits(limits); !s.ok()) return s.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    auto view = autonomous(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is closed");
    const ws::UtcTime at = now();
    AutonomyStart st;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto prev = autoStateOf(*reader.value(), session);
        if (!prev.ok()) return prev.error();
        st.version = prev.value().start ? prev.value().start->version + 1 : 1;
        st.startedAt = (prev.value().start && !restartClock) ? prev.value().start->startedAt : at;
    }
    st.limits = limits;
    st.policy = policy;
    st.planDigest = planDigest(v.graph);
    // The explicit start is the person's approval of the plan (MG-367 record), written first.
    auto approval = decidePlanFor(*song_, *ids_, at, v, DecisionChoice::Approve, actor, rationale);
    if (!approval.ok()) return approval.error();
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    Json j = Json::object();
    j["schema"] = Json(kAutoStartSchema);
    j["version"] = Json(static_cast<std::int64_t>(st.version));
    j["maxRequests"] = Json(limits.maxRequests);
    j["maxSeconds"] = Json(limits.maxSeconds);
    j["maxCostMicros"] = Json(limits.maxCostMicros);
    j["policy"] = Json(acceptancePolicyName(policy));
    j["planDigest"] = Json(st.planDigest);
    j["startedAt"] = Json(st.startedAt.ms);
    j["actor"] = Json(actor.label());
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kAutoStartEvent, session.str(), j.dump(), at}); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return st;
}

Result<AutonomyUsage> AutonomousMode::usage(const ws::SessionId& session, Status* whole) {
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto st = autoStateOf(*reader.value(), session);
    if (!st.ok()) return st.error();
    auto attempts = reader.value()->attemptsForSession(session);
    if (!attempts.ok()) return attempts.error();
    if (whole) *whole = reader.value()->whole();
    reader.value().reset();  // one open read at a time: release it before the journal reads
    Status counted = okStatus();
    auto budget = journal_->budgetUsage(session, &counted);
    if (!budget.ok()) return budget.error();
    if (whole && whole->ok()) *whole = counted;
    AutonomyUsage u;
    u.requests = static_cast<std::int64_t>(attempts.value().size());
    u.countedMicros = budget.value().countedMicros;
    if (st.value().start) u.elapsedSeconds = std::max<std::int64_t>(0, (now().ms - st.value().start->startedAt.ms) / 1000);
    u.stopped = currentStop(st.value());
    return u;
}

Result<AutonomyUsage> AutonomousMode::admit(const ws::SessionId& session, std::int64_t reserveMicros, std::int64_t pendingRequests) {
    auto view = autonomous(session);
    if (!view.ok()) return view.error();
    const ws::SessionStatus status = view.value().record.status;
    if (closedStatus(status)) return fail("orch.session.closed", "the session is closed");
    if (status != ws::SessionStatus::Active)
        return fail("orch.session.paused", "the session is " + std::string(ws::sessionStatusName(status)) + "; no request is admitted");
    AutoState st;
    Status whole = okStatus();
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto s = autoStateOf(*reader.value(), session);
        if (!s.ok()) return s.error();
        whole = reader.value()->whole();
        st = std::move(s).take();
    }
    if (!whole.ok() && !st.start) return whole.error();
    if (!st.start) return fail("orch.auto.not_started", "the person has not started this autonomous session");
    Status counted = okStatus();
    auto u = usage(session, &counted);
    if (!u.ok()) return u.error();
    AutonomyUsage usage = u.value();
    if (usage.stopped != AutonomyStop::None)
        return fail("orch.auto.limit", "the " + std::string(autonomyStopName(usage.stopped)) + " limit was reached; start again with new limits");
    // MG-5313: tighter limits or more requests may stand in the part that can't be read
    if (!whole.ok()) return whole.error();
    if (!counted.ok()) return counted.error();
    const AutonomyLimits& l = st.start->limits;
    AutonomyStop reason = AutonomyStop::None;
    if (pendingRequests < 0 || usage.requests + pendingRequests + 1 > l.maxRequests)
        reason = AutonomyStop::Calls;
    else if (usage.elapsedSeconds >= l.maxSeconds)
        reason = AutonomyStop::Time;
    else if (reserveMicros < 0 || usage.countedMicros + reserveMicros > l.maxCostMicros)
        reason = AutonomyStop::Cost;
    if (reason == AutonomyStop::None) return usage;
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    Json j = Json::object();
    j["schema"] = Json(kAutoStoppedSchema);
    j["version"] = Json(static_cast<std::int64_t>(st.start->version));
    j["reason"] = Json(autonomyStopName(reason));
    j["requests"] = Json(usage.requests + std::max<std::int64_t>(0, pendingRequests));
    j["countedMicros"] = Json(usage.countedMicros);
    j["elapsedSeconds"] = Json(usage.elapsedSeconds);
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kAutoStoppedEvent, session.str(), j.dump(), now()}); !s.ok())
        return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return fail("orch.auto.limit", "the " + std::string(autonomyStopName(reason)) + " limit is reached; no further request is sent");
}

Status AutonomousMode::checkTransition(const ws::TaskId& task, TaskState to) {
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
    if (view.value().record.mode != ws::SessionMode::Autonomous) return okStatus();
    const SessionTaskView* tv = view.value().task(task);
    if (!tv) return fail("orch.session.not_found", "no task " + task.str());
    const bool starts = (tv->state == TaskState::Queued && to == TaskState::Ready) || (tv->state == TaskState::Ready && to == TaskState::Running);
    if (!starts) return okStatus();
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto st = autoStateOf(*reader.value(), *session);
    if (!st.ok()) return st.error();
    if (auto r = currentStop(st.value()); r == AutonomyStop::None)
        if (auto s = reader.value()->whole(); !s.ok()) return s.error();  // MG-5313
    if (!st.value().start) return fail("orch.auto.not_started", "the person has not started this autonomous session");
    if (st.value().start->planDigest != planDigest(view.value().graph))
        return fail("orch.auto.not_started", "the plan changed since the start; start again");
    if (auto r = currentStop(st.value()); r != AutonomyStop::None)
        return fail("orch.auto.limit", "the " + std::string(autonomyStopName(r)) + " limit was reached; no task starts");
    return okStatus();
}

Result<TaskTransition> AutonomousMode::transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                                  const TaskActor& actor, std::string reason) {
    if (auto s = checkTransition(task, to); !s.ok()) return s.error();
    return sessions_->transition(task, expectedFrom, expectedCount, to, actor, std::move(reason));
}

Result<StagingResult> AutonomousMode::stage(const ws::SessionId& session, std::string_view candidateRecordHash) {
    auto view = autonomous(session);
    if (!view.ok()) return view.error();
    AutoState st;
    bool whole = true;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto s = autoStateOf(*reader.value(), session);
        if (!s.ok()) return s.error();
        whole = reader.value()->whole().ok();
        st = std::move(s).take();
    }
    // MG-5313: first, because the start itself may stand in the part that can't be read. The change has arrived; it is kept and waits.
    if (!whole) return stageOnDraft(*song_, *sessions_, *ids_, now(), view.value(), candidateRecordHash, kRecordsUnreadCause, "auto");
    if (!st.start) return fail("orch.auto.not_started", "the person has not started this autonomous session");
    const std::string_view holdAll = st.start->policy == AcceptancePolicy::HoldAll ? kHoldAllCause : std::string_view{};
    auto r = stageOnDraft(*song_, *sessions_, *ids_, now(), view.value(), candidateRecordHash, holdAll, "auto");
    if (!r.ok()) return r;
    if (r.value().outcome == StagingOutcome::Staged) {
        auto cp = song_->checkpoint(view.value().record.branch.str(), ws::CheckpointReason::Stage, std::nullopt, ws::Actor{ws::ActorKind::System, {}});
        if (!cp.ok()) return cp.error();
    }
    return r;
}

Result<ModeDecision> AutonomousMode::decidePatch(const ws::SessionId& session, ws::DocumentBridge& draftPerson,
                                                 std::string_view candidateRecordHash, DecisionChoice choice, const TaskActor& actor,
                                                 std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "auto"); !s.ok()) return s.error();
    auto view = autonomous(session);
    if (!view.ok()) return view.error();
    return decideCandidate(*song_, *sessions_, *ids_, now(), view.value(), draftPerson, candidateRecordHash, choice, actor,
                           std::move(rationale), "auto");
}

Result<ModeDecision> AutonomousMode::promote(const ws::SessionId& session, ws::DocumentBridge& mainPerson, const TaskActor& actor,
                                             std::string rationale, PromotionSummary* summary, const AcceptedFindings& accepted,
                                             const PromotionShown* shown) {
    if (auto s = checkPersonDecision(actor, rationale, "auto"); !s.ok()) return s.error();
    auto view = autonomous(session);
    if (!view.ok()) return view.error();
    return promoteDraft(*song_, *ids_, now(), view.value(), mainPerson, actor, std::move(rationale), "auto", summary, accepted, shown);
}

Result<AutonomousStatus> AutonomousMode::status(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    AutonomousStatus out;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto st = autoStateOf(*reader.value(), session);
        if (!st.ok()) return st.error();
        out.start = st.value().start;
        auto staged = sessionStagings(*reader.value(), session);
        if (!staged.ok()) return staged.error();
        out.staged = std::move(staged).take();
        auto ds = sessionDecisions(*reader.value(), session);
        if (!ds.ok()) return ds.error();
        out.decisions = std::move(ds).take();
    }
    auto u = usage(session);
    if (!u.ok()) return u.error();
    out.usage = u.value();
    for (const auto& t : view.value().tasks) {
        if (t.state != TaskState::WaitingApproval) continue;
        auto cs = listCandidates(*song_, t.record.id);
        if (!cs.ok()) return cs.error();
        out.held.push_back(PendingPatch{t.record.id, t.key, std::move(cs).take()});
    }
    return out;
}

}  // namespace mg::orch
