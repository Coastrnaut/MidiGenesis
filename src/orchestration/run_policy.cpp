// Run policy (MG-458). See include/midigenesis/orchestration/run_policy.h and
// specs/458-mg-458-milestone-settings/contracts/run-policy.md.
#include "midigenesis/orchestration/run_policy.h"

#include <algorithm>

#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::orch {

namespace {

Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }

std::string modeName(ws::SessionMode m) { return std::string(ws::sessionModeName(m)); }

std::optional<ws::SessionMode> modeFromName(std::string_view n) {
    if (n == "guided") return ws::SessionMode::Guided;
    if (n == "collaborative") return ws::SessionMode::Collaborative;
    if (n == "autonomous") return ws::SessionMode::Autonomous;
    return std::nullopt;
}

bool closedStatus(ws::SessionStatus s) { return s == ws::SessionStatus::Cancelled || s == ws::SessionStatus::Completed; }

bool keptState(TaskState s) { return s == TaskState::Running || s == TaskState::WaitingApproval || s == TaskState::Uncertain; }

Status checkRationale(std::string_view r) {
    if (r.size() > kMaxDecisionRationaleBytes) return fail("orch.policy.rationale", "the reason is limited to 2000 bytes");
    for (unsigned char ch : r)
        if (ch < 0x20 && ch != '\t') return fail("orch.policy.rationale", "the reason contains a control character");
    return okStatus();
}

Json policyJson(const PolicyVersion& v) {
    Json j = Json::object();
    j["schema"] = kRunPolicySchema;
    j["version"] = static_cast<std::int64_t>(v.version);
    j["mode"] = modeName(v.policy.mode);
    Json ms = Json::array();
    for (const auto& m : v.policy.milestones) {
        Json o = Json::object();
        o["name"] = m.name;
        Json t = Json::array();
        for (const auto& k : m.tasks) t.push(k);
        o["tasks"] = t;
        ms.push(o);
    }
    j["milestones"] = ms;
    Json l = Json::object();
    l["maxRequests"] = v.policy.limits.maxRequests;
    l["maxSeconds"] = v.policy.limits.maxSeconds;
    l["maxCostMicros"] = v.policy.limits.maxCostMicros;
    j["limits"] = l;
    j["acceptance"] = std::string(acceptancePolicyName(v.policy.acceptance));
    Json st = Json::array();
    for (const auto& s : v.statements) {
        Json o = Json::object();
        o["grants"] = s.grants;
        o["text"] = s.text;
        st.push(o);
    }
    j["statements"] = st;
    Json kept = Json::array();
    for (const auto& k : v.kept) {
        Json o = Json::object();
        o["task"] = k.task.str();
        o["key"] = k.key;
        o["version"] = static_cast<std::int64_t>(k.version);
        o["transitions"] = static_cast<std::int64_t>(k.transitions);
        kept.push(o);
    }
    j["kept"] = kept;
    j["actor"] = v.actor;
    if (!v.rationale.empty()) j["rationale"] = v.rationale;
    return j;
}

Result<PolicyVersion> policyFromJson(const Json& j, ws::UtcTime at) {
    if (j["schema"].asString() != kRunPolicySchema) return fail("orch.policy.record", "not a run policy record");
    PolicyVersion v;
    v.version = static_cast<std::uint32_t>(j["version"].asInt());
    auto mode = modeFromName(j["mode"].asString());
    auto acc = acceptancePolicyFromName(j["acceptance"].asString());
    if (v.version == 0 || !mode || !acc) return fail("orch.policy.record", "run policy record with invalid fields");
    v.policy.mode = *mode;
    v.policy.acceptance = *acc;
    for (const auto& m : j["milestones"].asArray()) {
        Milestone ms;
        ms.name = m["name"].asString();
        for (const auto& k : m["tasks"].asArray()) ms.tasks.push_back(k.asString());
        v.policy.milestones.push_back(std::move(ms));
    }
    v.policy.limits.maxRequests = j["limits"]["maxRequests"].asInt();
    v.policy.limits.maxSeconds = j["limits"]["maxSeconds"].asInt();
    v.policy.limits.maxCostMicros = j["limits"]["maxCostMicros"].asInt();
    for (const auto& s : j["statements"].asArray()) v.statements.push_back(PermissionStatement{s["grants"].asBool(), s["text"].asString()});
    for (const auto& k : j["kept"].asArray()) {
        auto t = ws::TaskId::parse(k["task"].asString());
        if (!t.ok()) return fail("orch.policy.record", "kept task with an invalid id");
        v.kept.push_back(KeptTask{t.value(), k["key"].asString(), static_cast<std::uint32_t>(k["version"].asInt()),
                                  static_cast<std::uint32_t>(k["transitions"].asInt())});
    }
    v.actor = j["actor"].asString();
    v.rationale = j["rationale"].asString();
    v.at = at;
    return v;
}

Result<std::vector<PolicyVersion>> storedVersions(ws::StoreReader& reader, const ws::SessionId& session) {
    auto evs = reader.eventsFor(session.str());
    if (!evs.ok()) return evs.error();
    std::vector<PolicyVersion> out;
    for (const auto& e : evs.value()) {
        if (e.kind != kRunPolicyEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) return fail("orch.policy.record", "unreadable run policy record");
        auto v = policyFromJson(j.value(), e.createdAt);
        if (!v.ok()) return v.error();
        if (v.value().version != out.size() + 1) return fail("orch.policy.record", "run policy versions out of order");
        out.push_back(std::move(v).take());
    }
    return out;
}

Result<ws::BranchRecord> sessionBranch(ws::WorkspaceService& song, const ws::BranchId& id) {
    auto bs = song.branches();
    if (!bs.ok()) return bs.error();
    for (const auto& b : bs.value())
        if (b.id == id) return b;
    return fail("orch.session.branch", "the session's branch does not exist");
}

PolicyVersion implicitVersion(const SessionView& v, const ws::BranchRecord& b) {
    PolicyVersion p;
    p.version = 0;
    p.policy.mode = v.record.mode;
    p.statements = permissionStatements(p.policy, b.name, b.kind);
    p.at = v.record.createdAt;
    return p;
}

// Effective version of `t` given the stored versions (oldest first).
std::uint32_t effectiveVersion(const SessionTaskView& t, const std::vector<PolicyVersion>& versions) {
    if (versions.empty()) return 0;
    const auto& latest = versions.back();
    for (const auto& k : latest.kept) {
        if (k.task != t.record.id) continue;
        for (std::size_t i = k.transitions; i < t.history.size(); ++i)
            if (t.history[i].to == TaskState::Ready) return latest.version;  // started again after the change
        return k.version;
    }
    return latest.version;
}

}  // namespace

std::vector<PermissionStatement> permissionStatements(const RunPolicy& p, std::string_view branchName, ws::BranchKind kind) {
    std::vector<PermissionStatement> s;
    const std::string branch(branchName);
    const bool onMain = kind == ws::BranchKind::Main;
    switch (p.mode) {
        case ws::SessionMode::Guided:
            s.push_back({false, "Agents may not change any music without your approval of each proposed change."});
            s.push_back({false, "Tasks do not start before you approve the plan."});
            s.push_back({true, "Agents may propose changes; every proposal is stored and waits for your decision."});
            s.push_back({false, onMain ? "The accepted main version changes only when you approve a proposal."
                                       : "Draft '" + branch + "' changes only when you approve a proposal; the accepted main version never changes from this session."});
            break;
        case ws::SessionMode::Collaborative:
            s.push_back({false, "Tasks do not start before you approve the plan and the milestones."});
            s.push_back({true, "Agents may stage validated changes on draft '" + branch + "' while a milestone is open."});
            s.push_back({false, p.milestones.empty() ? "No milestones are defined yet: no task can start until you define them."
                                                     : "Each of the " + std::to_string(p.milestones.size()) +
                                                           " milestones needs your approval before the next one starts."});
            s.push_back({false, "The accepted main version changes only when you merge the draft yourself."});
            break;
        case ws::SessionMode::Autonomous: {
            s.push_back({false, "Nothing starts before you explicitly start the autonomous run."});
            if (p.acceptance == AcceptancePolicy::HoldAll)
                s.push_back({false, "Every validated change is held for your review; nothing is staged on draft '" + branch + "' automatically."});
            else
                s.push_back({true, "Agents may stage validated changes on draft '" + branch + "' without asking."});
            const std::string req = p.limits.maxRequests == 0 ? std::string("no provider request")
                                                              : "at most " + std::to_string(p.limits.maxRequests) + " provider requests";
            const std::string cost = p.limits.maxCostMicros == 0 ? std::string("no paid request")
                                                                 : "a cost of at most " + std::to_string(p.limits.maxCostMicros) + " micro-units";
            s.push_back({true, "Limits: " + req + ", at most " + std::to_string(p.limits.maxSeconds) + " seconds, " + cost +
                                   "; the run stops when one is reached."});
            s.push_back({false, "The accepted main version changes only when you promote the draft yourself."});
            break;
        }
    }
    s.push_back({false, "Agents never change locked tracks, notes, chords or sections."});
    s.push_back({false, "No provider is contacted without your consent for that provider and model."});
    s.push_back({false, "A refused or failed provider never makes MidiGenesis fall back to another provider by itself."});
    return s;
}

std::vector<Milestone> stageMilestones(const TaskGraph& plan) {
    struct Group {
        const char* name;
        std::vector<TaskKind> kinds;
    };
    const Group groups[] = {{"Foundation", {TaskKind::Form, TaskKind::Harmony, TaskKind::Motif}},
                            {"Parts", {TaskKind::Bass, TaskKind::Rhythm}},
                            {"Arrangement", {TaskKind::Orchestration, TaskKind::Expression}},
                            {"Review", {TaskKind::Review}}};
    std::vector<Milestone> out;
    const auto order = plan.topologicalOrder();
    for (const auto& g : groups) {
        Milestone m;
        m.name = g.name;
        for (const auto& key : order) {
            const auto* t = plan.find(key);
            if (t && std::find(g.kinds.begin(), g.kinds.end(), t->kind) != g.kinds.end()) m.tasks.push_back(key);
        }
        if (!m.tasks.empty()) out.push_back(std::move(m));
    }
    return out;
}

RunPolicyService::RunPolicyService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime RunPolicyService::now() const { return clock_ ? clock_() : ws::utcNow(); }

Result<std::vector<PolicyVersion>> RunPolicyService::history(const ws::SessionId& session) {
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    return storedVersions(*reader.value(), session);
}

Result<PolicyVersion> RunPolicyService::current(const ws::SessionId& session) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    auto versions = history(session);
    if (!versions.ok()) return versions.error();
    if (!versions.value().empty()) return versions.value().back();
    auto b = sessionBranch(*song_, view.value().record.branch);
    if (!b.ok()) return b.error();
    return implicitVersion(view.value(), b.value());
}

Result<std::vector<PermissionStatement>> RunPolicyService::preview(const ws::SessionId& session, const RunPolicy& policy) {
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    auto b = sessionBranch(*song_, view.value().record.branch);
    if (!b.ok()) return b.error();
    if (b.value().kind == ws::BranchKind::Main && policy.mode != ws::SessionMode::Guided)
        return fail("orch.policy.branch", "this session works on the main version, which accepts only guided work; start a session on a draft for collaborative or autonomous work");
    return permissionStatements(policy, b.value().name, b.value().kind);
}

Result<PolicyChange> RunPolicyService::apply(const ws::SessionId& session, const RunPolicy& policy, const TaskActor& actor,
                                             std::string rationale) {
    if (actor.kind != TaskActorKind::User) return fail("orch.policy.not_permitted", "only the person sets the session policy");
    if (auto s = checkRationale(rationale); !s.ok()) return s.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the project is open read-only");
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    const SessionView& v = view.value();
    if (closedStatus(v.record.status)) return fail("orch.session.closed", "the session is closed");
    auto statements = preview(session, policy);
    if (!statements.ok()) return statements.error();
    if (policy.mode == ws::SessionMode::Autonomous)
        if (auto s = validateLimits(policy.limits); !s.ok()) return s.error();
    if (policy.mode != ws::SessionMode::Collaborative && !policy.milestones.empty())
        return fail("orch.policy.milestones", "milestones belong to collaborative sessions");
    auto cur = current(session);
    if (!cur.ok()) return cur.error();
    auto versions = [&]() -> Result<std::vector<PolicyVersion>> {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto all = storedVersions(*reader.value(), session);
        // MG-5313: a later version may stand in the part that can't be read; then the new one would get its number. Nothing is stored yet.
        if (auto s = reader.value()->whole(); all.ok() && !s.ok()) return s.error();
        return all;
    }();
    if (!versions.ok()) return versions.error();

    // Stored milestones (MG-368) and whether they would change.
    std::vector<Milestone> storedMilestones;
    if (v.record.mode == ws::SessionMode::Collaborative) {
        CollaborativeMode cm(*song_, *sessions_, *ids_, clock_);
        auto st = cm.status(session);
        if (!st.ok()) return st.error();
        for (const auto& mv : st.value().milestones) storedMilestones.push_back(mv.milestone);
    }
    const bool defineMs = policy.mode == ws::SessionMode::Collaborative && !policy.milestones.empty() && policy.milestones != storedMilestones;
    if (defineMs) {
        // Checked before the first write: plan approved, no task moved (MG-368 rules).
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto ds = sessionDecisions(*reader.value(), session);
        if (!ds.ok()) return ds.error();
        if (planChoiceFor(ds.value(), planDigest(v.graph)) != DecisionChoice::Approve)
            return fail("orch.collab.plan_pending", "the person approves the plan before defining milestones");
        for (const auto& t : v.tasks)
            if (t.state != TaskState::Queued || t.transitionCount() != 0)
                return fail("orch.collab.milestones_locked", "milestones can change only before any task has moved");
    }
    RunPolicy effective = policy;
    if (policy.mode == ws::SessionMode::Collaborative && policy.milestones.empty()) effective.milestones = storedMilestones;
    if (policy.mode != ws::SessionMode::Autonomous) {
        effective.limits = AutonomyLimits{};
        effective.acceptance = AcceptancePolicy::StageValid;
    }
    PolicyChange change;
    if (cur.value().version > 0 && cur.value().policy == effective) {
        change.version = cur.value();
        change.changed = false;
        return change;
    }
    auto finalStatements = permissionStatements(effective, "", ws::BranchKind::Draft);
    {
        auto b = sessionBranch(*song_, v.record.branch);
        if (!b.ok()) return b.error();
        finalStatements = permissionStatements(effective, b.value().name, b.value().kind);
    }

    const ws::SessionMode previousMode = v.record.mode;
    if (previousMode != effective.mode)
        if (auto s = sessions_->setMode(session, effective.mode, actor); !s.ok()) return s.error();
    if (defineMs) {
        CollaborativeMode cm(*song_, *sessions_, *ids_, clock_);
        if (auto s = cm.defineMilestones(session, effective.milestones, actor); !s.ok()) {
            if (previousMode != effective.mode) (void)sessions_->setMode(session, previousMode, actor);
            return s.error();
        }
    }

    PolicyVersion next;
    next.version = static_cast<std::uint32_t>(versions.value().size() + 1);
    next.policy = effective;
    next.statements = finalStatements;
    next.actor = actor.label();
    next.rationale = rationale;
    for (const auto& t : v.tasks) {
        if (keptState(t.state)) {
            next.kept.push_back(KeptTask{t.record.id, t.key, effectiveVersion(t, versions.value()), t.transitionCount()});
        } else if (!isFinalTaskState(t.state)) {
            ++change.futureTasks;
        }
    }
    {
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error();
        auto eid = ids_->next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        next.at = now();
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kRunPolicyEvent, session.str(), policyJson(next).dump(), next.at});
            !s.ok())
            return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    }
    change.version = next;
    change.changed = true;
    return change;
}

Result<PolicyVersion> RunPolicyService::effectiveFor(const ws::TaskId& task, Status* whole) {
    std::optional<ws::SessionId> session;
    {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto row = reader.value()->task(task);
        if (!row.ok()) return row.error();
        if (!row.value()) return fail("orch.session.not_found", "no task " + task.str());
        session = row.value()->session;
    }
    auto view = sessions_->load(*session);
    if (!view.ok()) return view.error();
    const auto* t = view.value().task(task);
    if (!t) return fail("orch.session.not_found", "no task " + task.str());
    auto versions = [&]() -> Result<std::vector<PolicyVersion>> {
        auto reader = song_->store().read();
        if (!reader.ok()) return reader.error();
        auto all = storedVersions(*reader.value(), *session);
        if (whole) *whole = reader.value()->whole();
        return all;
    }();
    if (!versions.ok()) return versions.error();
    const auto ver = effectiveVersion(*t, versions.value());
    if (ver == 0) {
        auto b = sessionBranch(*song_, view.value().record.branch);
        if (!b.ok()) return b.error();
        PolicyVersion p = implicitVersion(view.value(), b.value());
        // Version 0 describes the mode the session had before any policy was set.
        if (!versions.value().empty()) {
            auto evs = song_->store().read();
            if (!evs.ok()) return evs.error();
            auto list = evs.value()->eventsFor(session->str());
            if (!list.ok()) return list.error();
            if (whole && whole->ok()) *whole = evs.value()->whole();
            for (const auto& e : list.value()) {
                if (e.kind != "session.mode") continue;
                auto j = Json::parse(e.payload);
                if (!j.ok()) continue;
                if (auto m = modeFromName(j.value()["from"].asString())) {
                    p.policy.mode = *m;
                    p.statements = permissionStatements(p.policy, b.value().name, b.value().kind);
                }
                break;  // the first mode change names the original mode
            }
        }
        return p;
    }
    return versions.value()[ver - 1];
}

Result<StagingResult> RunPolicyService::stage(const ws::SessionId& session, std::string_view candidateRecordHash) {
    auto loaded = loadCandidate(*song_, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    Status whole = okStatus();
    auto eff = effectiveFor(loaded.value().record.task, &whole);
    if (!eff.ok()) return eff.error();
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    if (!whole.ok())  // MG-5313: the person may have asked for every change; the one that arrived is kept and waits
        return stageOnDraft(*song_, *sessions_, *ids_, now(), view.value(), candidateRecordHash, kRecordsUnreadCause, "policy");
    const auto& p = eff.value().policy;
    const bool hold = p.mode == ws::SessionMode::Guided || (p.mode == ws::SessionMode::Autonomous && p.acceptance == AcceptancePolicy::HoldAll);
    if (hold || view.value().record.mode == ws::SessionMode::Guided)
        return stageOnDraft(*song_, *sessions_, *ids_, now(), view.value(), candidateRecordHash, kHoldAllCause, "policy");
    if (view.value().record.mode == ws::SessionMode::Collaborative) {
        CollaborativeMode cm(*song_, *sessions_, *ids_, clock_);
        return cm.stage(session, candidateRecordHash);
    }
    ws::RequestJournal journal(song_->store(), *ids_, clock_);
    AutonomousMode am(*song_, *sessions_, journal, *ids_, clock_);
    return am.stage(session, candidateRecordHash);
}

}  // namespace mg::orch
