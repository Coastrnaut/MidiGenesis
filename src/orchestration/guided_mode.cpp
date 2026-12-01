// Guided mode (MG-367). See include/midigenesis/orchestration/guided_mode.h and
// specs/367-mg-367-guided-mode/contracts/guided-mode.md.
#include "midigenesis/orchestration/guided_mode.h"

#include <algorithm>

#include "midigenesis/core/project.h"

namespace mg::orch {

namespace {
Error fail(const char* code, std::string message) { return Error{code, std::move(message)}; }

bool closedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Cancelled || s == ws::SessionStatus::Completed; }

ws::DecisionKind decisionKindOf(DecisionChoice c) {
    switch (c) {
        case DecisionChoice::Approve: return ws::DecisionKind::Approve;
        case DecisionChoice::Reject: return ws::DecisionKind::Reject;
        case DecisionChoice::Revise: return ws::DecisionKind::Revise;
    }
    return ws::DecisionKind::Reject;
}

Result<ws::BranchRecord> branchOf(ws::StoreReader& r, const ws::BranchId& id) {
    auto bs = r.branches();
    if (!bs.ok()) return bs.error();
    for (const auto& b : bs.value())
        if (b.id == id) return b;
    return fail("orch.session.corrupt", "the session's target branch is missing");
}

// Newest plan decision for `digest` among `ds` (oldest first).
std::optional<DecisionChoice> planChoiceFor(const std::vector<ModeDecision>& ds, const std::string& digest) {
    std::optional<DecisionChoice> c;
    for (const auto& d : ds)
        if (d.subject == DecisionSubject::Plan && d.planDigest == digest) c = d.choice;
    return c;
}
}  // namespace

std::string_view decisionSubjectName(DecisionSubject s) { return s == DecisionSubject::Plan ? "plan" : "patch"; }

std::string_view decisionChoiceName(DecisionChoice c) {
    switch (c) {
        case DecisionChoice::Approve: return "approve";
        case DecisionChoice::Reject: return "reject";
        case DecisionChoice::Revise: return "revise";
    }
    return "reject";
}

std::optional<DecisionSubject> decisionSubjectFromName(std::string_view n) {
    if (n == "plan") return DecisionSubject::Plan;
    if (n == "patch") return DecisionSubject::Patch;
    return std::nullopt;
}

std::optional<DecisionChoice> decisionChoiceFromName(std::string_view n) {
    for (auto c : {DecisionChoice::Approve, DecisionChoice::Reject, DecisionChoice::Revise})
        if (decisionChoiceName(c) == n) return c;
    return std::nullopt;
}

std::string planDigest(const TaskGraph& graph) { return sha256Hex(graph.toJson().dump()); }

Status checkPersonDecision(const TaskActor& actor, std::string_view rationale, std::string_view area) {
    const std::string prefix = "orch." + std::string(area) + ".";
    if (actor.kind != TaskActorKind::User)
        return Status::fail(prefix + "not_permitted", "only the person decides; " + actor.label() + " cannot");
    if (rationale.size() > kMaxDecisionRationaleBytes)
        return Status::fail(prefix + "rationale", "the rationale is limited to 2000 bytes");
    for (unsigned char ch : rationale)
        if (ch < 0x20 && ch != '\t') return Status::fail(prefix + "rationale", "the rationale contains a control character");
    return okStatus();
}

Json modeDecisionToJson(const ModeDecision& d) {
    Json j = Json::object();
    j["schema"] = Json(kModeDecisionSchema);
    j["decision"] = Json(d.id.str());
    j["subject"] = Json(decisionSubjectName(d.subject));
    j["choice"] = Json(decisionChoiceName(d.choice));
    j["actor"] = Json(d.actor);
    j["rationale"] = Json(d.rationale);
    j["planDigest"] = Json(d.planDigest);
    if (d.task) j["task"] = Json(d.task->str());
    if (!d.candidate.empty()) j["candidate"] = Json(d.candidate);
    j["baseRevision"] = Json(d.baseRevision.str());
    if (d.resultRevision) j["resultRevision"] = Json(d.resultRevision->str());
    return j;
}

Result<ModeDecision> modeDecisionFromJson(const Json& j, const ws::EventId& event, ws::UtcTime at) {
    auto bad = [](const char* what) { return Result<ModeDecision>::fail("orch.mode.record", std::string("malformed decision: ") + what); };
    if (!j.isObject() || j["schema"].asString() != kModeDecisionSchema) return bad("schema");
    ModeDecision d;
    auto id = ws::DecisionId::parse(j["decision"].asString());
    auto subject = decisionSubjectFromName(j["subject"].asString());
    auto choice = decisionChoiceFromName(j["choice"].asString());
    auto base = ws::RevisionId::parse(j["baseRevision"].asString());
    if (!id.ok() || !subject || !choice || !base.ok() || !j["actor"].isString() || !j["rationale"].isString() || !j["planDigest"].isString())
        return bad("fields");
    d.id = id.value();
    d.event = event;
    d.subject = *subject;
    d.choice = *choice;
    d.actor = j["actor"].asString();
    d.rationale = j["rationale"].asString();
    d.planDigest = j["planDigest"].asString();
    d.baseRevision = base.value();
    d.at = at;
    if (j.contains("task")) {
        auto t = ws::TaskId::parse(j["task"].asString());
        if (!t.ok()) return bad("task");
        d.task = t.value();
    }
    if (j.contains("candidate")) d.candidate = j["candidate"].asString();
    if (j.contains("resultRevision")) {
        auto r = ws::RevisionId::parse(j["resultRevision"].asString());
        if (!r.ok()) return bad("resultRevision");
        d.resultRevision = r.value();
    }
    if (d.subject == DecisionSubject::Patch && (!d.task || d.candidate.empty())) return bad("patch without task or candidate");
    return d;
}

Result<std::vector<ModeDecision>> sessionDecisions(ws::StoreReader& reader, const ws::SessionId& session) {
    auto evs = reader.eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    std::vector<ModeDecision> out;
    for (const auto& e : evs.value()) {
        if (e.kind != kModeDecisionEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) return Result<std::vector<ModeDecision>>::fail("orch.mode.record", "unreadable decision event");
        auto d = modeDecisionFromJson(j.value(), e.id, e.createdAt);
        if (!d.ok()) return d.error();
        out.push_back(std::move(d).take());
    }
    return out;
}

GuidedMode::GuidedMode(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime GuidedMode::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<GuidedStatus> GuidedMode::status(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    GuidedStatus st;
    st.planDigest = planDigest(v.graph);
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto ds = sessionDecisions(*reader.value(), session);
    if (!ds.ok()) return ds.error();
    st.decisions = std::move(ds).take();
    st.planChoice = planChoiceFor(st.decisions, st.planDigest);
    st.planApproved = st.planChoice == DecisionChoice::Approve;
    for (const auto& t : v.tasks) {
        if (t.state != TaskState::WaitingApproval) continue;
        auto cs = listCandidates(*song_, t.record.id);
        if (!cs.ok()) return cs.error();
        st.pending.push_back(PendingPatch{t.record.id, t.key, std::move(cs).take()});
    }
    return st;
}

Status GuidedMode::checkTransition(const ws::TaskId& task, TaskState to) {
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
    const SessionView& v = view.value();
    if (v.record.mode != ws::SessionMode::Guided) return okStatus();
    const SessionTaskView* tv = v.task(task);
    if (!tv) return fail("orch.session.not_found", "no task " + task.str());
    const bool starts = (tv->state == TaskState::Queued && to == TaskState::Ready) || (tv->state == TaskState::Ready && to == TaskState::Running);
    if (starts) {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto ds = sessionDecisions(*reader.value(), *session);
        if (!ds.ok()) return ds.error();
        if (planChoiceFor(ds.value(), planDigest(v.graph)) != DecisionChoice::Approve)
            return fail("orch.guided.plan_pending", "the person has not approved this plan yet; no task may start");
    }
    if (tv->state == TaskState::Running && to == TaskState::Succeeded) {
        auto cs = listCandidates(*song_, task);
        if (!cs.ok()) return cs.error();
        if (!cs.value().empty())
            return fail("orch.guided.approval_required", "task '" + tv->key + "' produced a musical change; it waits for the person's approval");
    }
    return okStatus();
}

Result<TaskTransition> GuidedMode::transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                              const TaskActor& actor, std::string reason) {
    if (auto s = checkTransition(task, to); !s.ok()) return s.error();
    return sessions_->transition(task, expectedFrom, expectedCount, to, actor, std::move(reason));
}

Result<ModeDecision> GuidedMode::record(const ws::SessionId& session, ModeDecision d) {
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    auto& t = *tx.value();
    const ws::UtcTime at = now();
    auto did = ids_->next<ws::IdKind::Decision>();
    if (!did.ok()) return did.error();
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    d.id = did.value();
    d.event = eid.value();
    d.at = at;
    ws::DecisionRecord rec{d.id, decisionKindOf(d.choice), std::nullopt, d.baseRevision, d.resultRevision, d.actor, d.rationale, at};
    if (auto s = t.insertDecision(rec); !s.ok()) return s.error();
    if (auto s = t.appendEvent(ws::EventRecord{d.event, kModeDecisionEvent, session.str(), modeDecisionToJson(d).dump(), at}); !s.ok())
        return s.error();
    if (auto s = t.commit(); !s.ok()) return s.error();
    return d;
}

Result<ModeDecision> GuidedMode::decidePlan(const ws::SessionId& session, DecisionChoice choice, const TaskActor& actor, std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "guided"); !s.ok()) return s.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    if (v.record.mode != ws::SessionMode::Guided) return fail("orch.guided.mode", "the session is not in guided mode");
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is " + std::string(ws::sessionStatusName(v.record.status)));
    ModeDecision d;
    d.subject = DecisionSubject::Plan;
    d.choice = choice;
    d.actor = actor.label();
    d.rationale = std::move(rationale);
    d.planDigest = planDigest(v.graph);
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto b = branchOf(*reader.value(), v.record.branch);
        if (!b.ok()) return b.error();
        if (!b.value().head) return fail("orch.session.corrupt", "the session's target branch has no version");
        d.baseRevision = *b.value().head;
    }
    return record(session, std::move(d));
}

Result<ModeDecision> GuidedMode::decidePatch(const ws::SessionId& session, ws::DocumentBridge& person, std::string_view candidateRecordHash,
                                             DecisionChoice choice, const TaskActor& actor, std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "guided"); !s.ok()) return s.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    if (v.record.mode != ws::SessionMode::Guided) return fail("orch.guided.mode", "the session is not in guided mode");
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is " + std::string(ws::sessionStatusName(v.record.status)));
    const std::string digest = planDigest(v.graph);
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto ds = sessionDecisions(*reader.value(), session);
        if (!ds.ok()) return ds.error();
        if (planChoiceFor(ds.value(), digest) != DecisionChoice::Approve)
            return fail("orch.guided.plan_pending", "the person has not approved this plan yet");
    }
    auto loaded = loadCandidate(*song_, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    const CandidateRecord& cand = loaded.value().record;
    const SessionTaskView* tv = v.task(cand.task);
    if (!tv) return fail("orch.guided.candidate", "the candidate belongs to a task of another session");
    if (tv->state != TaskState::WaitingApproval)
        return fail("orch.guided.candidate", "task '" + tv->key + "' is " + std::string(taskStateName(tv->state)) + ", not waiting approval");
    if (person.head().branch.id != v.record.branch)
        return fail("orch.guided.candidate", "the approval must be made on the session's target branch");

    ModeDecision d;
    d.subject = DecisionSubject::Patch;
    d.choice = choice;
    d.actor = actor.label();
    d.rationale = rationale;
    d.planDigest = digest;
    d.task = cand.task;
    d.candidate = std::string(candidateRecordHash);
    d.baseRevision = cand.baseRevision;

    TaskState to = TaskState::Failed;
    std::string reason = "rejected by the person";
    if (choice == DecisionChoice::Approve) {
        to = TaskState::Succeeded;
        reason = "approved by the person";
        if (auto r = person.refresh(); !r.ok()) return r.error();
        if (person.head().revision.envelopeHash == cand.candidateHash) {
            // A repeat after a stop between the person's commit and the decision record: the head already holds the
            // candidate's content, so no second version is written.
            d.resultRevision = person.head().revision.id;
        } else {
            auto c = approveCandidate(person, cand, "approve candidate for task " + tv->key);
            if (!c.ok()) return c.error();
            d.resultRevision = c.value().revision;
        }
    } else if (choice == DecisionChoice::Revise) {
        to = TaskState::Queued;
        reason = "sent back for revision by the person";
    }
    if (!rationale.empty()) reason += ": " + rationale;
    if (reason.size() > kMaxTransitionReasonBytes) reason.resize(kMaxTransitionReasonBytes);
    auto moved = sessions_->transition(cand.task, TaskState::WaitingApproval, tv->transitionCount(), to, actor, std::move(reason));
    if (!moved.ok()) return moved.error();
    return record(session, std::move(d));
}

}  // namespace mg::orch
