// Guided mode (MG-367). See include/midigenesis/orchestration/guided_mode.h and
// specs/367-mg-367-guided-mode/contracts/guided-mode.md.
#include "midigenesis/orchestration/guided_mode.h"

#include <algorithm>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_rejection.h"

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

}  // namespace

std::string_view decisionSubjectName(DecisionSubject s) {
    switch (s) {
        case DecisionSubject::Plan: return "plan";
        case DecisionSubject::Patch: return "patch";
        case DecisionSubject::Milestone: return "milestone";
        case DecisionSubject::Promotion: return "promotion";
    }
    return "plan";
}

std::string_view decisionChoiceName(DecisionChoice c) {
    switch (c) {
        case DecisionChoice::Approve: return "approve";
        case DecisionChoice::Reject: return "reject";
        case DecisionChoice::Revise: return "revise";
    }
    return "reject";
}

std::optional<DecisionSubject> decisionSubjectFromName(std::string_view n) {
    for (auto s : {DecisionSubject::Plan, DecisionSubject::Patch, DecisionSubject::Milestone, DecisionSubject::Promotion})
        if (decisionSubjectName(s) == n) return s;
    return std::nullopt;
}

std::optional<DecisionChoice> decisionChoiceFromName(std::string_view n) {
    for (auto c : {DecisionChoice::Approve, DecisionChoice::Reject, DecisionChoice::Revise})
        if (decisionChoiceName(c) == n) return c;
    return std::nullopt;
}

std::string planDigest(const TaskGraph& graph) {
    Json plan = graph.toJson();
    Json work = Json::array();
    for (const auto& t : plan["tasks"].asArray())
        if (!isAnswerTask(t["key"].asString())) work.push(t);  // MG-4749: added after the person approved the plan
    plan["tasks"] = std::move(work);
    return sha256Hex(plan.dump());
}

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
    if (!d.editedFrom.empty()) j["edited_from"] = Json(d.editedFrom);  // MG-2468: only on a decision about an edit
    if (!d.milestone.empty()) j["milestone"] = Json(d.milestone);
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
    if (j.contains("edited_from")) {  // MG-2468
        if (!j["edited_from"].isString() || j["edited_from"].asString().empty()) return bad("edited_from");
        d.editedFrom = j["edited_from"].asString();
    }
    if (j.contains("milestone")) d.milestone = j["milestone"].asString();
    if (j.contains("resultRevision")) {
        auto r = ws::RevisionId::parse(j["resultRevision"].asString());
        if (!r.ok()) return bad("resultRevision");
        d.resultRevision = r.value();
    }
    if (d.subject == DecisionSubject::Patch && (!d.task || d.candidate.empty())) return bad("patch without task or candidate");
    if (d.subject == DecisionSubject::Milestone && d.milestone.empty()) return bad("milestone without a name");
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

std::optional<DecisionChoice> planChoiceFor(const std::vector<ModeDecision>& ds, const std::string& digest) {
    std::optional<DecisionChoice> c;
    for (const auto& d : ds)
        if (d.subject == DecisionSubject::Plan && d.planDigest == digest) c = d.choice;
    return c;
}

namespace {
// The decision record (optional) and the mode-decision event, written into an open transaction.
Status writeModeDecision(ws::StoreTransaction& t, ws::IdGenerator& ids, const ws::SessionId& session, ModeDecision& d, ws::UtcTime at,
                         bool withDecisionRecord) {
    if (withDecisionRecord) {
        auto did = ids.next<ws::IdKind::Decision>();
        if (!did.ok()) return did.error();
        d.id = did.value();
    }
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    d.event = eid.value();
    d.at = at;
    if (withDecisionRecord) {
        ws::DecisionRecord rec{d.id, decisionKindOf(d.choice), std::nullopt, d.baseRevision, d.resultRevision, d.actor, d.rationale, at};
        if (auto s = t.insertDecision(rec); !s.ok()) return s;
    }
    return t.appendEvent(ws::EventRecord{d.event, kModeDecisionEvent, session.str(), modeDecisionToJson(d).dump(), at});
}
}  // namespace

Status writeModeDecisionIn(ws::StoreTransaction& tx, ws::IdGenerator& ids, const ws::SessionId& session, ModeDecision& d, ws::UtcTime at,
                           bool withDecisionRecord) {
    return writeModeDecision(tx, ids, session, d, at, withDecisionRecord);
}

Result<ModeDecision> recordModeDecision(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::SessionId& session, ModeDecision d,
                                        ws::UtcTime at, bool withDecisionRecord) {
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    if (auto s = writeModeDecision(*tx.value(), ids, session, d, at, withDecisionRecord); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return d;
}

Result<ModeDecision> decidePlanFor(ws::WorkspaceService& song, ws::IdGenerator& ids, ws::UtcTime at, const SessionView& v,
                                   DecisionChoice choice, const TaskActor& actor, std::string rationale) {
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is " + std::string(ws::sessionStatusName(v.record.status)));
    ModeDecision d;
    d.subject = DecisionSubject::Plan;
    d.choice = choice;
    d.actor = actor.label();
    d.rationale = std::move(rationale);
    d.planDigest = planDigest(v.graph);
    {
        auto reader = song.store().read();
        if (!reader.ok()) return reader.error();
        auto b = branchOf(*reader.value(), v.record.branch);
        if (!b.ok()) return b.error();
        if (!b.value().head) return fail("orch.session.corrupt", "the session's target branch has no version");
        d.baseRevision = *b.value().head;
    }
    return recordModeDecision(song.store(), ids, v.record.id, std::move(d), at, true);
}

Result<ModeDecision> decidePlanIn(ws::StoreTransaction& tx, ws::IdGenerator& ids, ws::UtcTime at, const SessionView& v,
                                  DecisionChoice choice, const TaskActor& actor, std::string rationale) {
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is " + std::string(ws::sessionStatusName(v.record.status)));
    ModeDecision d;
    d.subject = DecisionSubject::Plan;
    d.choice = choice;
    d.actor = actor.label();
    d.rationale = std::move(rationale);
    d.planDigest = planDigest(v.graph);
    auto b = branchOf(tx, v.record.branch);
    if (!b.ok()) return b.error();
    if (!b.value().head) return fail("orch.session.corrupt", "the session's target branch has no version");
    d.baseRevision = *b.value().head;
    if (auto s = writeModeDecisionIn(tx, ids, v.record.id, d, at, true); !s.ok()) return s.error();
    return d;
}

Result<ModeDecision> decideCandidate(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, ws::UtcTime at,
                                     const SessionView& v, ws::DocumentBridge& person, std::string_view candidateRecordHash,
                                     DecisionChoice choice, const TaskActor& actor, std::string rationale, std::string_view area) {
    const std::string cand = "orch." + std::string(area) + ".candidate";
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is " + std::string(ws::sessionStatusName(v.record.status)));
    const std::string digest = planDigest(v.graph);
    {
        auto reader = song.store().read();
        if (!reader.ok()) return reader.error();
        auto ds = sessionDecisions(*reader.value(), v.record.id);
        if (!ds.ok()) return ds.error();
        if (planChoiceFor(ds.value(), digest) != DecisionChoice::Approve)
            return Error{"orch." + std::string(area) + ".plan_pending", "the person has not approved this plan yet"};
    }
    auto loaded = loadCandidate(song, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    const CandidateRecord& rec = loaded.value().record;
    const SessionTaskView* tv = v.task(rec.task);
    if (!tv) return Error{cand, "the candidate belongs to a task of another session"};
    if (tv->state != TaskState::WaitingApproval)
        return Error{cand, "task '" + tv->key + "' is " + std::string(taskStateName(tv->state)) + ", not waiting approval"};
    if (person.head().branch.id != v.record.branch) return Error{cand, "the decision must be made on the session's branch"};

    ModeDecision d;
    d.subject = DecisionSubject::Patch;
    d.choice = choice;
    d.actor = actor.label();
    d.rationale = rationale;
    d.planDigest = digest;
    d.task = rec.task;
    d.candidate = std::string(candidateRecordHash);
    if (rec.editedFrom) d.editedFrom = *rec.editedFrom;  // MG-2468: the decision names the role's original as well
    d.baseRevision = rec.baseRevision;

    TaskState to = TaskState::Failed;
    std::string reason = "rejected by the person";
    if (choice == DecisionChoice::Approve) {
        to = TaskState::Succeeded;
        reason = "approved by the person";
    } else if (choice == DecisionChoice::Revise) {
        to = TaskState::Queued;
        reason = "sent back for revision by the person";
    }
    if (!rationale.empty()) reason += ": " + rationale;
    if (reason.size() > kMaxTransitionReasonBytes) reason.resize(kMaxTransitionReasonBytes);
    const ws::SessionId sid = v.record.id;
    const std::uint32_t count = tv->transitionCount();
    if (choice == DecisionChoice::Approve) {
        if (auto r = person.refresh(); !r.ok()) return r.error();
        if (person.head().revision.envelopeHash != rec.candidateHash) {
            // MG-561 (finding F4): the approved version, the task move and the decision record are stored in ONE
            // transaction of the person's compare-and-commit (lock, stale and permission checks unchanged), so a stop
            // can never leave the new version without its task move and decision, or the reverse.
            auto c = approveCandidate(person, rec, "approve candidate for task " + tv->key,
                                      [&](ws::StoreTransaction& t, const ws::RevisionId& revision) -> Status {
                                          auto moved = sessions.transitionIn(t, rec.task, TaskState::WaitingApproval, count, to, actor, reason);
                                          if (!moved.ok()) return moved.error();
                                          d.resultRevision = revision;
                                          return writeModeDecision(t, ids, sid, d, at, true);
                                      });
            if (!c.ok()) return c.error();
            d.resultRevision = c.value().revision;
            return d;
        }
        // The head already holds the candidate's content (e.g. a version written by an earlier release without the
        // decision): no second version is written; the task move and the decision are recorded together below.
        d.resultRevision = person.head().revision.id;
    }
    // MG-561 (finding F4b): the task move and the decision record are stored in ONE transaction.
    auto moved = sessions.transition(rec.task, TaskState::WaitingApproval, count, to, actor, std::move(reason),
                                     [&](ws::StoreTransaction& t) -> Status {
                                         // MG-2900: with the record that Candidate decisions reads, so Restore knows this rejection too.
                                         if (choice == DecisionChoice::Reject)
                                             if (auto s = appendRejection(t, ids, rec.candidateRevision, rec.candidateHash, d.candidate, d.actor, d.rationale, at); !s.ok())
                                                 return s;
                                         return writeModeDecision(t, ids, sid, d, at, true);
                                     });
    if (!moved.ok()) return moved.error();
    return d;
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
    reader.value().reset();  // one open read at a time: release it before listing candidates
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

Result<ModeDecision> GuidedMode::decidePlan(const ws::SessionId& session, DecisionChoice choice, const TaskActor& actor, std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "guided"); !s.ok()) return s.error();
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    if (view.value().record.mode != ws::SessionMode::Guided) return fail("orch.guided.mode", "the session is not in guided mode");
    return decidePlanFor(*song_, *ids_, now(), view.value(), choice, actor, std::move(rationale));
}

Result<ModeDecision> GuidedMode::decidePatch(const ws::SessionId& session, ws::DocumentBridge& person, std::string_view candidateRecordHash,
                                             DecisionChoice choice, const TaskActor& actor, std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "guided"); !s.ok()) return s.error();
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    if (view.value().record.mode != ws::SessionMode::Guided) return fail("orch.guided.mode", "the session is not in guided mode");
    return decideCandidate(*song_, *sessions_, *ids_, now(), view.value(), person, candidateRecordHash, choice, actor, std::move(rationale),
                           "guided");
}

}  // namespace mg::orch
