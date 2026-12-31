// Collaborative mode (MG-368). See include/midigenesis/orchestration/collaborative_mode.h and
// specs/368-mg-368-collaborative-mode/contracts/collaborative-mode.md.
#include "midigenesis/orchestration/collaborative_mode.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/selective_merge.h"

namespace mg::orch {

namespace {
Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }
std::string code(std::string_view area, const char* what) { return "orch." + std::string(area) + "." + what; }

bool closedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Cancelled || s == ws::SessionStatus::Completed; }
bool finalState(TaskState s) { return s == TaskState::Succeeded || s == TaskState::Cancelled; }

Json milestonesJson(std::uint32_t version, const std::string& digest, const std::vector<Milestone>& ms) {
    Json j = Json::object();
    j["schema"] = Json(kMilestonesSchema);
    j["version"] = Json(static_cast<std::int64_t>(version));
    j["planDigest"] = Json(digest);
    j["actor"] = Json("user");
    Json arr = Json::array();
    for (const auto& m : ms) {
        Json o = Json::object();
        o["name"] = Json(m.name);
        Json t = Json::array();
        for (const auto& k : m.tasks) t.push(Json(k));
        o["tasks"] = std::move(t);
        arr.push(std::move(o));
    }
    j["milestones"] = std::move(arr);
    return j;
}

struct MilestoneDefinition {
    std::uint32_t version = 0;
    std::string planDigest;
    std::vector<Milestone> milestones;
};

Result<MilestoneDefinition> milestonesOf(ws::StoreReader& reader, const ws::SessionId& session) {
    auto evs = reader.eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    MilestoneDefinition def;
    for (const auto& e : evs.value()) {
        if (e.kind != kMilestonesEvent) continue;
        auto parsed = Json::parse(e.payload);
        if (!parsed.ok()) return fail("orch.collab.record", "unreadable milestone event");
        const Json& j = parsed.value();
        if (j["schema"].asString() != kMilestonesSchema || !j["milestones"].isArray())
            return fail("orch.collab.record", "malformed milestone event");
        MilestoneDefinition d;
        d.version = static_cast<std::uint32_t>(j["version"].asInt());
        d.planDigest = j["planDigest"].asString();
        for (const auto& m : j["milestones"].asArray()) {
            Milestone ms;
            ms.name = m["name"].asString();
            if (m["tasks"].isArray())
                for (const auto& k : m["tasks"].asArray()) ms.tasks.push_back(k.asString());
            d.milestones.push_back(std::move(ms));
        }
        def = std::move(d);
    }
    return def;
}

// Newest milestone decision per name (oldest-first input).
std::map<std::string, DecisionChoice> milestoneChoices(const std::vector<ModeDecision>& ds) {
    std::map<std::string, DecisionChoice> out;
    for (const auto& d : ds)
        if (d.subject == DecisionSubject::Milestone) out[d.milestone] = d.choice;
    return out;
}

std::vector<MilestoneView> milestoneViews(const SessionView& v, const MilestoneDefinition& def, const std::vector<ModeDecision>& ds) {
    const auto choices = milestoneChoices(ds);
    std::vector<MilestoneView> out;
    bool earlierApproved = true;
    for (const auto& m : def.milestones) {
        MilestoneView mv;
        mv.milestone = m;
        if (auto it = choices.find(m.name); it != choices.end()) mv.lastChoice = it->second;
        bool allFinal = true;
        for (const auto& k : m.tasks) {
            const auto* t = v.task(k);
            if (!t || !finalState(t->state)) allFinal = false;
        }
        if (mv.lastChoice == DecisionChoice::Approve && earlierApproved)
            mv.state = MilestoneState::Approved;
        else if (!earlierApproved)
            mv.state = MilestoneState::Locked;
        else
            mv.state = allFinal ? MilestoneState::Review : MilestoneState::Open;
        earlierApproved = earlierApproved && mv.state == MilestoneState::Approved;
        out.push_back(std::move(mv));
    }
    return out;
}

Status validateMilestones(const SessionView& v, const std::vector<Milestone>& ms) {
    const char* c = "orch.collab.milestones";
    if (ms.empty() || ms.size() > kMaxMilestones) return fail(c, "define 1 to 32 milestones");
    std::set<std::string> names, keys;
    for (const auto& m : ms) {
        if (m.name.empty() || m.name.size() > kMaxMilestoneNameBytes) return fail(c, "a milestone name is 1 to 64 bytes");
        for (unsigned char ch : m.name)
            if (ch < 0x20) return fail(c, "a milestone name contains a control character");
        if (!names.insert(m.name).second) return fail(c, "milestone '" + m.name + "' is defined twice");
        if (m.tasks.empty()) return fail(c, "milestone '" + m.name + "' has no task");
        for (const auto& k : m.tasks) {
            if (!v.task(k)) return fail(c, "unknown planned task '" + k + "'");
            if (!keys.insert(k).second) return fail(c, "task '" + k + "' is in more than one milestone");
        }
    }
    if (keys.size() != v.tasks.size()) return fail(c, "every planned task must belong to exactly one milestone");
    return okStatus();
}
}  // namespace

std::string_view milestoneStateName(MilestoneState s) {
    switch (s) {
        case MilestoneState::Locked: return "locked";
        case MilestoneState::Open: return "open";
        case MilestoneState::Review: return "review";
        case MilestoneState::Approved: return "approved";
    }
    return "locked";
}

Result<std::vector<StagingRecord>> sessionStagings(ws::StoreReader& reader, const ws::SessionId& session) {
    auto evs = reader.eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    std::vector<StagingRecord> out;
    for (const auto& e : evs.value()) {
        if (e.kind != kStagedEvent) continue;
        auto parsed = Json::parse(e.payload);
        if (!parsed.ok()) return fail("orch.collab.record", "unreadable staging event");
        const Json& j = parsed.value();
        auto task = ws::TaskId::parse(j["task"].asString());
        auto rev = ws::RevisionId::parse(j["revision"].asString());
        if (!task.ok() || !rev.ok()) return fail("orch.collab.record", "malformed staging event");
        out.push_back(StagingRecord{task.value(), j["candidate"].asString(), rev.value(), j["author"].asString(),
                                    j["repeat"].isBool() && j["repeat"].asBool(), e.id});
    }
    return out;
}

Result<StagingResult> stageOnDraft(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, ws::UtcTime at,
                                 const SessionView& view, std::string_view candidateRecordHash, std::string_view holdCause, std::string_view area) {
    if (closedStatus(view.record.status)) return fail("orch.session.closed", "the session is closed");
    if (view.record.status != ws::SessionStatus::Active)
        return fail("orch.session.paused", "the session is " + std::string(ws::sessionStatusName(view.record.status)) + "; nothing is staged");
    auto loaded = loadCandidate(song, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    const CandidateRecord& cand = loaded.value().record;
    const SessionTaskView* tv = view.task(cand.task);
    if (!tv) return fail(code(area, "candidate"), "the candidate belongs to a task of another session");
    if (tv->state != TaskState::Running)
        return fail(code(area, "candidate"), "task '" + tv->key + "' is " + std::string(taskStateName(tv->state)) + ", not running");

    auto hold = [&](std::string cause) -> Result<StagingResult> {
        auto moved = sessions.transition(cand.task, TaskState::Running, tv->transitionCount(), TaskState::WaitingApproval,
                                         TaskActor::systemActor(), "held for review: " + cause);
        if (!moved.ok()) return moved.error();
        return StagingResult{StagingOutcome::Held, std::nullopt, std::move(cause)};
    };
    if (!holdCause.empty()) return hold(std::string(holdCause));

    auto head = song.snapshot(view.record.branch.str());
    if (!head.ok()) return head.error();
    const std::string author = "agent:" + tv->record.role;
    bool repeat = false;
    ws::RevisionId produced;
    if (head.value().revision.envelopeHash == cand.candidateHash && head.value().revision.author == author) {
        repeat = true;  // a stop between the stage commit and the move: the draft already holds the candidate
        produced = head.value().revision.id;
    } else if (head.value().token.str() != cand.baseToken) {
        return hold("base_moved");
    } else {
        ws::ChangeRequest req;
        req.branch = view.record.branch.str();
        req.baseToken = cand.baseToken;
        req.proposed = loaded.value().envelope;
        req.kind = ws::ChangeKind::AgentPatch;
        req.reason = "staged candidate for task " + tv->key;
        auto c = song.commit(req, ws::Actor::agent(tv->record.role));
        if (!c.ok()) return hold("commit_refused:" + c.error().code);
        produced = c.value().revision;
    }
    auto moved = sessions.transition(cand.task, TaskState::Running, tv->transitionCount(), TaskState::Succeeded, TaskActor::systemActor(),
                                     "staged on the draft");
    if (!moved.ok()) return moved.error();
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    Json p = Json::object();
    p["schema"] = Json(kStagedSchema);
    p["task"] = Json(cand.task.str());
    p["candidate"] = Json(std::string(candidateRecordHash));
    p["revision"] = Json(produced.str());
    p["author"] = Json(author);
    p["repeat"] = Json(repeat);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kStagedEvent, view.record.id.str(), p.dump(), at}); !s.ok())
        return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return StagingResult{StagingOutcome::Staged, produced, {}};
}

// A main that has not moved takes the draft exactly, locked notes included, so that song is the one to compare with.
static ws::ChangedSinceDraft changedOf(ws::WorkspaceService& song, ws::StagedMerge merge) {
    if (merge.baseRevision == merge.currentRevision) merge.proposed.score = merge.incoming.score;
    return ws::changedSinceDraft(song, merge);
}

Result<DraftChanges> draftChanges(ws::WorkspaceService& song, const SessionView& view) {
    auto draft = song.snapshot(view.record.branch.str());
    if (!draft.ok()) return draft.error();
    auto staged = ws::stageMerge(song, "main", draft.value().revision.id.str(), {});
    if (staged.ok()) {
        const ws::RevisionId main = staged.value().currentRevision;
        return DraftChanges{{draft.value().revision.id, main}, changedOf(song, std::move(staged).take())};
    }
    auto main = song.snapshot("main");  // no merge is possible; the promotion says why
    if (!main.ok()) return main.error();
    return DraftChanges{{draft.value().revision.id, main.value().revision.id}, {}};
}

Result<ModeDecision> promoteDraft(ws::WorkspaceService& song, ws::IdGenerator& ids, ws::UtcTime at, const SessionView& view,
                                  ws::DocumentBridge& mainPerson, const TaskActor& actor, std::string rationale, std::string_view area,
                                  PromotionSummary* summary, const AcceptedFindings& accepted, const PromotionShown* shown) {
    if (auto s = checkPersonDecision(actor, rationale, area); !s.ok()) return s.error();
    if (closedStatus(view.record.status)) return fail("orch.session.closed", "the session is closed");
    if (mainPerson.head().branch.kind != ws::BranchKind::Main) return fail(code(area, "candidate"), "the merge is made on main");
    auto draft = song.snapshot(view.record.branch.str());
    if (!draft.ok()) return draft.error();
    if (shown && (draft.value().revision.id != shown->draft || mainPerson.head().revision.id != shown->main))
        return fail("ws.service.stale", std::string(draft.value().revision.id != shown->draft ? "the draft" : "the song") +
                                            " has changed since the question was shown; nothing was promoted, promote again to see what is new");
    // MG-834: the same three-way merge as `midigenesis_ws promote` (reads only). A main that has not moved since the
    // merge base takes the draft exactly; otherwise main's later edits are kept and conflicts refuse.
    auto staged = ws::stageMerge(song, mainPerson.head().branch.id.str(), draft.value().revision.id.str(), {});
    if (!staged.ok()) return staged.error();
    const ws::StagedMerge& staged0 = staged.value();
    // MG-4704: the merge is prepared against main as it is stored now; the person decided on the main they had open.
    if (staged0.currentRevision != mainPerson.head().revision.id)
        return fail("ws.service.stale", "main changed since it was opened here; look at it and promote again");
    const bool fastForward = staged0.baseRevision == staged0.currentRevision;
    // MG-4704: draft changes to material locked on main are left out (kept as main has it), as Edit > Merge from branch
    // does when the person keeps main's side; the promotion is then stored as a partial merge naming them. Any other
    // conflict still refuses.
    std::optional<ws::StagedMerge> keptLocks;
    if (!fastForward && !staged0.clean() &&
        std::all_of(staged0.conflicts.begin(), staged0.conflicts.end(), [](const ws::MergeConflict& c) { return c.reason == "locked"; })) {
        std::vector<ws::ConflictResolution> keep;
        for (const auto& row : ws::conflictRows(staged0)) keep.push_back(ws::ConflictResolution{row.key, ws::ConflictChoice::KeepCurrent, std::nullopt});
        auto resolved = ws::resolveConflicts(staged0, keep);
        if (!resolved.ok()) return resolved.error();
        keptLocks = std::move(resolved).take();
    }
    const ws::StagedMerge& merge = keptLocks ? *keptLocks : staged0;
    if (!fastForward && !merge.clean()) {
        std::string items;
        const std::size_t listed = std::min<std::size_t>(merge.conflicts.size(), 8);
        for (std::size_t i = 0; i < listed; ++i) {
            const auto& cf = merge.conflicts[i];
            items += (i ? ", " : "") + std::string(ws::mergeItemKindName(cf.kind)) + " " + cf.identity + " (" + cf.reason + ")";
        }
        if (merge.conflicts.size() > listed) items += ", ...";
        return fail("ws.merge.conflicts", std::to_string(merge.conflicts.size()) + " conflict(s) between the draft and main since the draft started: " +
                                              items + "; resolve them with Edit > Merge from branch");
    }
    // MG-4704 (T018, FR-011): musical findings hold a promotion, also one onto a main that has not moved, until the person accepted
    // exactly these in exactly this draft version. Nothing is stored before that.
    const auto findings = ws::semanticFindings(merge);
    AcceptedFindings now{{}, draft.value().revision.id};
    for (const auto& f : findings) now.keys.push_back(f.key);
    if (!findings.empty() && (accepted.draft != now.draft || accepted.keys != now.keys)) {
        std::string keys;
        for (std::size_t i = 0; i < findings.size() && i < 8; ++i) keys += (i ? ", " : "") + findings[i].key;
        if (findings.size() > 8) keys += ", ...";
        if (summary) {
            summary->held = std::move(now);
            summary->findingTexts.clear();
            for (const auto& f : findings) summary->findingTexts.push_back(ws::semanticFindingText(f));
        }
        return fail("ws.merge.semantic", std::to_string(findings.size()) + " semantic finding(s) need explicit approval (accept_semantic): " + keys);
    }
    ws::ChangedSinceDraft changed = summary ? changedOf(song, merge) : ws::ChangedSinceDraft{};  // MG-4737
    const ws::RevisionId before = mainPerson.head().revision.id;
    // Research sweep AC-1: the session's record of the promotion is written in the same transaction as main's new version
    // (with the Promote decision that version records), so a failed record leaves main unchanged and a retry is safe.
    ModeDecision d;
    d.subject = DecisionSubject::Promotion;
    d.choice = DecisionChoice::Approve;
    d.actor = actor.label();
    d.rationale = rationale;
    d.planDigest = planDigest(view.graph);
    d.baseRevision = before;
    std::optional<ModeDecision> recorded;
    const ws::TransactionHook record = [&](ws::StoreTransaction& tx, const ws::RevisionId& revision) -> Status {
        ModeDecision md = d;
        md.resultRevision = revision;
        auto decisions = tx.decisions(8);  // newest first: the version's own Promote decision is among them
        if (!decisions.ok()) return decisions.error();
        for (const auto& r : decisions.value())
            if (r.resultRevision && *r.resultRevision == revision) md.id = r.id;
        if (auto st = writeModeDecisionIn(tx, ids, view.record.id, md, at, false); !st.ok()) return st;
        recorded = std::move(md);
        return okStatus();
    };
    Result<ws::CommitResult> c = fail("ws.service.merge", "not committed");
    if (fastForward) {
        // Main has not moved: main becomes exactly the draft, with the draft as second parent (unchanged).
        ws::ChangeRequest req;
        req.branch = mainPerson.head().branch.id.str();
        req.baseToken = mainPerson.token();
        req.proposed = draft.value().envelope;
        req.kind = ws::ChangeKind::Merge;
        req.reason = "promote draft " + draft.value().branch.name;
        if (!findings.empty()) req.scope = "merge; accept_semantic=" + std::to_string(findings.size());  // as commitMerge records it
        req.mergeParents = {draft.value().revision.id};
        req.decision = ws::DecisionInput{ws::DecisionKind::Promote, std::nullopt, rationale};
        req.alsoInTransaction = record;
        c = song.commit(req, ws::Actor::user());
    } else {
        // MG-4704: the shared merge commit: a merge that leaves
        // draft parts out is stored with one parent and the song remembers what it settled; the decision stays Promote.
        ws::MergeCommitOptions options;
        options.acceptSemantic = !findings.empty();  // the person accepted every one of them (above)
        options.promoteRationale = rationale;
        options.alsoInTransaction = record;
        c = ws::commitMerge(mainPerson, merge, "promote draft " + draft.value().branch.name, options);
    }
    if (!c.ok()) return c.error();
    (void)mainPerson.refresh();
    if (summary) {
        summary->fastForward = fastForward;
        summary->taken = fastForward ? 0 : merge.applied.size();
        summary->droppedLocked = fastForward ? 0 : staged0.droppedNotes.size();
        summary->baseRevision = merge.baseRevision;
        summary->partial = !fastForward && merge.partial();
        summary->leftOut.clear();
        if (!fastForward) {
            std::map<std::string, std::set<std::string>> parts;  // by reason; a locked note is in both lists
            for (const auto& l : merge.leftOut) parts[l.reason].insert(l.part);
            for (const auto& id : staged0.droppedNotes) parts["locked"].insert("note:" + std::to_string(id));
            for (const auto& [reason, items] : parts)  // FR-002: by track and bar, with the words of Merge from branch
                summary->leftOut.push_back(ws::changesText(staged0, {items.begin(), items.end()}) + " (" + reason + ")");
        }
        summary->changed = std::move(changed);
    }
    if (!recorded) return fail(kPromotedUnrecordedCode, "main has the new version " + c.value().revision.str() +
                                             ", but the session's record of the promotion was not written; the draft is merged, do not promote it again");
    return *recorded;
}

CollaborativeMode::CollaborativeMode(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime CollaborativeMode::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<SessionView> CollaborativeMode::collaborative(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    if (view.value().record.mode != ws::SessionMode::Collaborative) return fail("orch.collab.mode", "the session is not in collaborative mode");
    return view;
}

Result<CollaborativeStatus> CollaborativeMode::status(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    CollaborativeStatus st;
    st.planDigest = planDigest(v.graph);
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto ds = sessionDecisions(*reader.value(), session);
    if (!ds.ok()) return ds.error();
    st.decisions = std::move(ds).take();
    st.planApproved = planChoiceFor(st.decisions, st.planDigest) == DecisionChoice::Approve;
    auto def = milestonesOf(*reader.value(), session);
    if (!def.ok()) return def.error();
    st.milestonesVersion = def.value().version;
    st.milestones = milestoneViews(v, def.value(), st.decisions);
    auto staged = sessionStagings(*reader.value(), session);
    if (!staged.ok()) return staged.error();
    st.staged = std::move(staged).take();
    reader.value().reset();  // one open read at a time: release it before listing candidates
    for (const auto& t : v.tasks) {
        if (t.state != TaskState::WaitingApproval) continue;
        auto cs = listCandidates(*song_, t.record.id);
        if (!cs.ok()) return cs.error();
        st.held.push_back(PendingPatch{t.record.id, t.key, std::move(cs).take()});
    }
    return st;
}

Result<ModeDecision> CollaborativeMode::decidePlan(const ws::SessionId& session, DecisionChoice choice, const TaskActor& actor,
                                                   std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "collab"); !s.ok()) return s.error();
    auto view = collaborative(session);
    if (!view.ok()) return view.error();
    return decidePlanFor(*song_, *ids_, now(), view.value(), choice, actor, std::move(rationale));
}

Status CollaborativeMode::defineMilestones(const ws::SessionId& session, const std::vector<Milestone>& milestones, const TaskActor& actor) {
    if (auto s = checkPersonDecision(actor, "", "collab"); !s.ok()) return s;
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    if (auto s = defineMilestonesIn(*tx.value(), session, milestones, actor); !s.ok()) return s;
    return tx.value()->commit();
}

Status CollaborativeMode::defineMilestonesIn(ws::StoreTransaction& t, const ws::SessionId& session, const std::vector<Milestone>& milestones,
                                             const TaskActor& actor) {
    if (auto s = checkPersonDecision(actor, "", "collab"); !s.ok()) return s;
    auto view = loadSessionFrom(t, session);
    if (!view.ok()) return view.error();
    if (view.value().record.mode != ws::SessionMode::Collaborative) return fail("orch.collab.mode", "the session is not in collaborative mode");
    const SessionView& v = view.value();
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is closed");
    const std::string digest = planDigest(v.graph);
    auto ds = sessionDecisions(t, session);
    if (!ds.ok()) return ds.error();
    if (planChoiceFor(ds.value(), digest) != DecisionChoice::Approve)
        return fail("orch.collab.plan_pending", "the person approves the plan before defining milestones");
    for (const auto& task : v.tasks)
        if (task.state != TaskState::Queued || task.transitionCount() != 0)
            return fail("orch.collab.milestones_locked", "milestones can change only before any task has moved");
    if (auto s = validateMilestones(v, milestones); !s.ok()) return s;
    auto def = milestonesOf(t, session);
    if (!def.ok()) return def.error();
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    const Json payload = milestonesJson(def.value().version + 1, digest, milestones);
    if (auto s = t.appendEvent(ws::EventRecord{eid.value(), kMilestonesEvent, session.str(), payload.dump(), now()}); !s.ok()) return s;
    return okStatus();
}

Status CollaborativeMode::checkTransition(const ws::TaskId& task, TaskState to) {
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
    if (v.record.mode != ws::SessionMode::Collaborative) return okStatus();
    const SessionTaskView* tv = v.task(task);
    if (!tv) return fail("orch.session.not_found", "no task " + task.str());
    const bool starts = (tv->state == TaskState::Queued && to == TaskState::Ready) || (tv->state == TaskState::Ready && to == TaskState::Running);
    if (!starts) return okStatus();
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto ds = sessionDecisions(*reader.value(), *session);
    if (!ds.ok()) return ds.error();
    if (planChoiceFor(ds.value(), planDigest(v.graph)) != DecisionChoice::Approve)
        return fail("orch.collab.plan_pending", "the person has not approved this plan yet");
    auto def = milestonesOf(*reader.value(), *session);
    if (!def.ok()) return def.error();
    if (def.value().milestones.empty()) return fail("orch.collab.milestone_pending", "the person has not defined milestones yet");
    for (const auto& mv : milestoneViews(v, def.value(), ds.value())) {
        const auto& ks = mv.milestone.tasks;
        if (std::find(ks.begin(), ks.end(), tv->key) == ks.end()) continue;
        if (mv.state == MilestoneState::Locked)
            return fail("orch.collab.milestone_pending", "milestone '" + mv.milestone.name + "' waits for an earlier milestone's approval");
        return okStatus();
    }
    return fail("orch.collab.milestone_pending", "task '" + tv->key + "' is in no milestone");
}

Result<TaskTransition> CollaborativeMode::transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                                     const TaskActor& actor, std::string reason) {
    if (auto s = checkTransition(task, to); !s.ok()) return s.error();
    return sessions_->transition(task, expectedFrom, expectedCount, to, actor, std::move(reason));
}

Result<StagingResult> CollaborativeMode::stage(const ws::SessionId& session, std::string_view candidateRecordHash) {
    auto view = collaborative(session);
    if (!view.ok()) return view.error();
    return stageOnDraft(*song_, *sessions_, *ids_, now(), view.value(), candidateRecordHash, {}, "collab");
}

Result<ModeDecision> CollaborativeMode::decidePatch(const ws::SessionId& session, ws::DocumentBridge& draftPerson,
                                                    std::string_view candidateRecordHash, DecisionChoice choice, const TaskActor& actor,
                                                    std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "collab"); !s.ok()) return s.error();
    auto view = collaborative(session);
    if (!view.ok()) return view.error();
    return decideCandidate(*song_, *sessions_, *ids_, now(), view.value(), draftPerson, candidateRecordHash, choice, actor,
                           std::move(rationale), "collab");
}

Result<ModeDecision> CollaborativeMode::decideMilestone(const ws::SessionId& session, std::string_view name, DecisionChoice choice,
                                                        const TaskActor& actor, std::string rationale) {
    if (auto s = checkPersonDecision(actor, rationale, "collab"); !s.ok()) return s.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is read-only");
    auto view = collaborative(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is closed");
    std::optional<ws::RevisionId> head;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto ds = sessionDecisions(*reader.value(), session);
        if (!ds.ok()) return ds.error();
        auto def = milestonesOf(*reader.value(), session);
        if (!def.ok()) return def.error();
        const auto views = milestoneViews(v, def.value(), ds.value());
        const MilestoneView* mv = nullptr;
        for (const auto& m : views)
            if (m.milestone.name == name) mv = &m;
        if (!mv) return fail("orch.collab.milestones", "unknown milestone '" + std::string(name) + "'");
        if (mv->state == MilestoneState::Locked) return fail("orch.collab.not_ready", "an earlier milestone is not approved");
        if (choice == DecisionChoice::Approve && mv->state == MilestoneState::Open)
            return fail("orch.collab.not_ready", "every task of milestone '" + std::string(name) + "' must be finished first");
        auto bs = reader.value()->branches();
        if (!bs.ok()) return bs.error();
        for (const auto& br : bs.value())
            if (br.id == v.record.branch) head = br.head;
    }
    if (!head) return fail("orch.session.corrupt", "the session's branch has no version");
    ModeDecision d;
    d.subject = DecisionSubject::Milestone;
    d.choice = choice;
    d.actor = actor.label();
    d.rationale = std::move(rationale);
    d.planDigest = planDigest(v.graph);
    d.milestone = std::string(name);
    d.baseRevision = *head;
    return recordModeDecision(song_->store(), *ids_, session, std::move(d), now(), true);
}

Result<ModeDecision> CollaborativeMode::promote(const ws::SessionId& session, ws::DocumentBridge& mainPerson, const TaskActor& actor,
                                                std::string rationale, PromotionSummary* summary, const AcceptedFindings& accepted,
                                                const PromotionShown* shown) {
    if (auto s = checkPersonDecision(actor, rationale, "collab"); !s.ok()) return s.error();
    auto view = collaborative(session);
    if (!view.ok()) return view.error();
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto ds = sessionDecisions(*reader.value(), session);
        if (!ds.ok()) return ds.error();
        auto def = milestonesOf(*reader.value(), session);
        if (!def.ok()) return def.error();
        if (def.value().milestones.empty()) return fail("orch.collab.not_ready", "no milestones are defined");
        for (const auto& mv : milestoneViews(view.value(), def.value(), ds.value()))
            if (mv.state != MilestoneState::Approved)
                return fail("orch.collab.not_ready", "milestone '" + mv.milestone.name + "' is not approved; main stays unchanged");
    }
    return promoteDraft(*song_, *ids_, now(), view.value(), mainPerson, actor, std::move(rationale), "collab", summary, accepted, shown);
}

}  // namespace mg::orch
