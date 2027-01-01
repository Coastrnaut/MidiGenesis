// Provider handoff (MG-461). See include/midigenesis/orchestration/provider_handoff.h.
#include "midigenesis/orchestration/provider_handoff.h"

#include <algorithm>
#include <set>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_context.h"

namespace mg::orch {

namespace {

Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }

bool inProgress(TaskState s) { return s == TaskState::Running || s == TaskState::WaitingApproval || s == TaskState::Uncertain; }

bool lowerHex(std::string_view s, std::size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

// MG-2518: "ha_" + 16 lowercase hex from the random half of a new UUID.
Result<std::string> newApprovalId(ws::IdGenerator& ids) {
    auto u = ids.nextUuid();
    if (!u.ok()) return u.error();
    static const char* kHex = "0123456789abcdef";
    std::string id = "ha_";
    for (std::size_t i = 8; i < 16; ++i) {
        id += kHex[u.value().bytes[i] >> 4];
        id += kHex[u.value().bytes[i] & 0xF];
    }
    return id;
}

// MG-2518: one orch.handoff.applied event for the tasks that moved. MG-4854: in the transaction that moves them; `event` is its id.
Result<HandoffApproval> recordApproval(ws::StoreTransaction& tx, ws::EventId& event, ws::IdGenerator& ids, const HandoffScope& scope, const HandoffTarget& target,
                                       const std::string& budgetLabel, const std::vector<HandoffTaskPlan>& plans,
                                       const std::vector<AssignmentRecord>& switched) {
    HandoffApproval a;
    auto id = newApprovalId(ids);
    if (!id.ok()) return id.error();
    a.approval = id.value();
    a.at = ws::utcNow();
    a.session = scope.session;
    a.role = scope.role;
    a.keys = scope.keys;
    a.targetProfile = target.profile;
    a.targetModel = target.model;
    a.budget = target.offline() ? std::string() : budgetLabel;
    for (const auto& rec : switched) {
        HandoffMovedTask m;
        m.task = rec.task;
        m.assignmentVersion = rec.version;
        for (const auto& p : plans)
            if (p.task == rec.task) {
                m.key = p.key;
                m.fromProfile = p.currentProfile;
                m.baseRevision = p.context.baseRevision;
                m.contextSha256 = p.context.hash;
            }
        a.moved.push_back(std::move(m));
    }
    a.scopeSha256 = sha256Hex(handoffScopeJson(a).dump());
    auto evt = ids.next<ws::IdKind::Event>();
    if (!evt.ok()) return evt.error();
    event = evt.value();
    if (auto s = tx.appendEvent(ws::EventRecord{event, kHandoffAppliedEvent, scope.session.str(), handoffApprovalToJson(a).dump(), a.at}); !s.ok())
        return s.error();
    return a;
}

}  // namespace

std::string_view handoffActionName(HandoffAction a) {
    switch (a) {
        case HandoffAction::Switch: return "switch";
        case HandoffAction::KeepDone: return "keep_done";
        case HandoffAction::KeepInProgress: return "keep_in_progress";
        case HandoffAction::KeepUnresolved: return "keep_unresolved";
        case HandoffAction::KeepOfflineRole: return "keep_offline_role";
        case HandoffAction::KeepSameProfile: return "keep_same_profile";
    }
    return "switch";
}

Result<HandoffPreview> previewHandoff(ws::WorkspaceService& song, SessionService& sessions, const HandoffScope& scope, const HandoffTarget& target,
                                      const std::string& budgetLabel) {
    if (!isValidProviderProfileId(target.profile))
        return fail("orch.handoff.target", "a provider profile is 'offline' or an opaque id 'pp_' + 16 lowercase hex digits");
    auto view = sessions.load(scope.session);
    if (!view.ok()) return view.error();
    HandoffPreview p;
    p.target = target;
    p.consentRequired = !target.offline();

    // Tasks with an unknown request outcome or an undecided tool-loop turn (they may have been charged).
    std::set<std::string> unresolved;
    {
        auto ov = resumeOverview(song.store());
        if (!ov.ok()) return ov.error();
        for (const auto& item : ov.value().items) {
            if (!item.task) continue;
            if (item.kind == ResumeItemKind::Request && (item.state == "unknown" || item.state == "response_incomplete")) unresolved.insert(item.task->str());
            if (item.kind == ResumeItemKind::ToolLoop && item.state == "decision_needed") unresolved.insert(item.task->str());
        }
    }
    std::set<std::string> keys(scope.keys.begin(), scope.keys.end());
    const SessionTaskView* firstSwitch = nullptr;
    for (const auto& t : view.value().tasks) {
        if (!scope.role.empty() && t.record.role != scope.role) continue;
        if (!keys.empty() && !keys.count(t.key)) continue;
        HandoffTaskPlan plan;
        plan.task = t.record.id;
        plan.key = t.key;
        plan.role = t.record.role;
        plan.state = t.state;
        plan.currentProfile = t.assignment.providerProfile;
        const RoleProfile* role = findRoleProfile(t.record.role);
        if (t.state == TaskState::Succeeded) {
            plan.action = HandoffAction::KeepDone;
            plan.reason = "done; its result is kept and it is never sent again";
        } else if (inProgress(t.state)) {
            plan.action = HandoffAction::KeepInProgress;
            plan.reason = t.state == TaskState::Uncertain ? "a request may already have been sent; decide it first"
                                                          : "in progress (" + std::string(taskStateName(t.state)) + "); it keeps its provider and is not sent again";
        } else if (unresolved.count(t.record.id.str())) {
            plan.action = HandoffAction::KeepUnresolved;
            plan.reason = "a request of this task has an unknown outcome and may have been charged; retry or abandon it first";
        } else if (t.assignment.providerProfile == target.profile) {
            plan.action = HandoffAction::KeepSameProfile;
            plan.reason = "already uses this provider";
        } else if (!target.offline() && role && !role->mayUseProvider) {
            plan.action = HandoffAction::KeepOfflineRole;
            plan.reason = "this role works offline only";
        } else {
            plan.action = HandoffAction::Switch;
            plan.reason = target.offline() ? "continues offline with the native engine" : "next request goes to " + (target.label.empty() ? target.profile : target.label);
            auto ctx = buildTaskContextFor(song, t);
            if (ctx.ok()) {
                plan.context.bytes = ctx.value().bytes;
                plan.context.estimatedTokens = ctx.value().estimatedTokens;
                plan.context.hash = ctx.value().hash;
                plan.context.baseRevision = ctx.value().baseRevision.str();
                plan.context.tools = ctx.value().tools;
                if (!firstSwitch) {
                    firstSwitch = &t;
                    p.contextPreview = ctx.value().context.dump(2);
                }
            } else {
                plan.context.error = ctx.error().code;
            }
            ++p.switching;
        }
        p.tasks.push_back(std::move(plan));
    }
    if (p.contextPreview.empty())
        p.contextPreview = p.switching == 0 ? "No task would move, so nothing would be sent." : "The structured context could not be built for the first task.";

    // Budget recheck (MG-485) for provider targets: one request at least per switched task.
    p.budget.required = !target.offline();
    p.budget.label = budgetLabel;
    if (!p.budget.required) {
        p.budget.text = "Offline work makes no provider request; no budget applies.";
    } else if (budgetLabel.empty()) {
        p.budget.sufficient = false;
        p.budget.text = "No session budget is named; set a budget before handing work to a provider.";
    } else {
        ws::ProviderBudgetLedger ledger(song.store());
        auto b = ledger.sessionBudget(budgetLabel);
        if (!b.ok()) return b.error();
        if (!b.value()) {
            p.budget.sufficient = false;
            p.budget.text = "No session budget '" + budgetLabel + "' exists; set one before handing work to a provider.";
        } else {
            p.budget.exists = true;
            p.budget.limits = b.value()->limits;
            auto u = ledger.usage(budgetLabel);
            if (!u.ok()) return u.error();
            p.budget.usage = u.value();
            const auto& l = p.budget.limits;
            std::string text = std::to_string(p.budget.usage.requests) + " request(s) used";
            if (l.maxRequests > 0) {
                p.budget.remainingRequests = std::max<std::int64_t>(0, l.maxRequests - p.budget.usage.requests);
                text += " of " + std::to_string(l.maxRequests) + "; " + std::to_string(*p.budget.remainingRequests) + " left";
                if (*p.budget.remainingRequests < static_cast<std::int64_t>(p.switching)) {
                    p.budget.sufficient = false;
                    text += "; fewer than the " + std::to_string(p.switching) + " task(s) to move";
                }
            } else {
                text += " (no request limit)";
            }
            text += ". Known cost " + std::to_string(p.budget.usage.knownCostMicros) + " micro-units";
            if (p.budget.usage.unknownCostAttempts > 0)
                text += "; " + std::to_string(p.budget.usage.unknownCostAttempts) + " attempt(s) of unknown cost (counted at their reservation, not as zero)";
            if (l.maxCostMicros > 0) {
                text += "; cost limit " + std::to_string(l.maxCostMicros);
                if (p.budget.usage.knownCostMicros >= l.maxCostMicros) {
                    p.budget.sufficient = false;
                    text += " reached";
                }
            }
            p.budget.text = text + ".";
        }
    }
    p.text = std::to_string(p.switching) + " task(s) would move to " + (target.label.empty() ? target.profile : target.label) + "; " +
             std::to_string(p.tasks.size() - p.switching) + " kept.";
    return p;
}

Result<HandoffResult> applyHandoff(ws::WorkspaceService& song, SessionService& sessions, const HandoffScope& scope, const HandoffTarget& target,
                                   const std::string& budgetLabel, bool consentConfirmed, const TaskActor& actor, ws::IdGenerator& ids) {
    if (actor.kind != TaskActorKind::User) return fail("orch.handoff.not_permitted", "only the person hands work to another provider");
    if (song.readOnly()) return fail("ws.service.read_only", "the project is open read-only");
    auto preview = previewHandoff(song, sessions, scope, target, budgetLabel);
    if (!preview.ok()) return preview.error();
    const auto& p = preview.value();
    if (p.consentRequired && !consentConfirmed)
        return fail("orch.handoff.consent", "the consent check for " + (target.label.empty() ? target.profile : target.label) + " has not succeeded; nothing was changed");
    if (!p.budget.sufficient) return fail("orch.handoff.budget", p.budget.text + " Nothing was changed.");
    if (p.switching == 0) return fail("orch.handoff.nothing", "no unfinished task can move; nothing was changed");
    HandoffResult r;
    r.checked = p;
    // MG-4854: one decision of the person, one transaction. The checks that read the request journal come first.
    ResumeRouter router(song.store(), ids);
    std::vector<std::pair<std::string, PreparedSwitch>> moves;  // with the task's key
    for (const auto& t : p.tasks) {
        if (t.action != HandoffAction::Switch) {
            r.kept.push_back(t);
            continue;
        }
        auto prepared = router.prepareSwitch(t.task, target.profile, consentConfirmed, ws::Actor::user());
        if (!prepared.ok()) return Error{prepared.error().code, t.key + ": " + prepared.error().message};
        moves.emplace_back(t.key, std::move(prepared).take());
    }
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    AssignmentService assignments(song.store(), ids);
    for (auto& [key, sw] : moves) {
        auto rec = assignments.reassignIn(*tx.value(), sw.task, sw.expectedVersion, std::move(sw.next), TaskActor::user(), sw.reason);
        if (!rec.ok()) return Error{rec.error().code, key + ": " + rec.error().message};
        r.switched.push_back(std::move(rec).take());
    }
    ws::EventId event;
    auto approval = recordApproval(*tx.value(), event, ids, scope, target, budgetLabel, p.tasks, r.switched);
    if (!approval.ok()) return approval.error();
    if (auto s = commitDecision(std::move(tx).take(), song.store(), event, scope.session.str()); !s.ok()) return s.error();
    r.approval = approval.value();
    return r;
}

const HandoffMovedTask* HandoffApproval::find(const ws::TaskId& task) const {
    for (const auto& m : moved)
        if (m.task == task) return &m;
    return nullptr;
}

Json handoffScopeJson(const HandoffApproval& a) {
    Json keys = Json::array();
    for (const auto& k : a.keys) keys.push(Json(k));
    Json moved = Json::array();
    for (const auto& m : a.moved) {
        Json o = Json::object();
        o["task"] = Json(m.task.str());
        o["key"] = Json(m.key);
        o["assignment_version"] = Json(static_cast<std::int64_t>(m.assignmentVersion));
        o["from_profile"] = Json(m.fromProfile);
        o["base_revision"] = Json(m.baseRevision);
        o["context_sha256"] = Json(m.contextSha256);
        moved.push(o);
    }
    Json target = Json::object();
    target["profile"] = Json(a.targetProfile);
    target["model"] = Json(a.targetModel);
    Json s = Json::object();
    s["session"] = Json(a.session.str());
    s["role"] = Json(a.role);
    s["keys"] = keys;
    s["target"] = target;
    s["moved"] = moved;
    s["budget"] = Json(a.budget);
    return s;
}

Json handoffApprovalToJson(const HandoffApproval& a) {
    Json j = Json::object();
    j["schema"] = Json(kHandoffApprovalSchema);
    j["approval"] = Json(a.approval);
    j["actor"] = Json(a.actor);
    j["at"] = Json(a.at.ms);
    j["scope"] = handoffScopeJson(a);
    j["scope_sha256"] = Json(a.scopeSha256);
    return j;
}

Result<HandoffApproval> handoffApprovalFromJson(const Json& j) {
    const auto bad = [](const std::string& what) { return Result<HandoffApproval>::fail("orch.handoff.record", "malformed handoff approval: " + what); };
    if (!j.isObject() || j["schema"].asString() != kHandoffApprovalSchema) return bad("schema");
    HandoffApproval a;
    a.approval = j["approval"].asString();
    if (a.approval.size() != 19 || a.approval.rfind("ha_", 0) != 0 || !lowerHex(std::string_view(a.approval).substr(3), 16)) return bad("approval");
    a.actor = j["actor"].asString();
    if (a.actor != "user") return bad("actor");
    a.at = ws::UtcTime{j["at"].asInt()};
    const Json& s = j["scope"];
    if (!s.isObject() || !s["keys"].isArray() || !s["moved"].isArray() || !s["target"].isObject()) return bad("scope");
    auto sid = ws::SessionId::parse(s["session"].asString());
    if (!sid.ok()) return bad("session");
    a.session = sid.value();
    a.role = s["role"].asString();
    for (const auto& k : s["keys"].asArray()) a.keys.push_back(k.asString());
    a.targetProfile = s["target"]["profile"].asString();
    a.targetModel = s["target"]["model"].asString();
    a.budget = s["budget"].asString();
    for (const auto& m : s["moved"].asArray()) {
        HandoffMovedTask t;
        auto tid = ws::TaskId::parse(m["task"].asString());
        const auto v = m["assignment_version"].asInt();
        if (!tid.ok() || v < 1 || v > 0xFFFFFFFFLL) return bad("moved");
        t.task = tid.value();
        t.key = m["key"].asString();
        t.assignmentVersion = static_cast<std::uint32_t>(v);
        t.fromProfile = m["from_profile"].asString();
        t.baseRevision = m["base_revision"].asString();
        t.contextSha256 = m["context_sha256"].asString();
        a.moved.push_back(std::move(t));
    }
    a.scopeSha256 = j["scope_sha256"].asString();
    if (!lowerHex(a.scopeSha256, 64) || sha256Hex(s.dump()) != a.scopeSha256) return bad("scope_sha256");
    return a;
}

Result<std::vector<HandoffApproval>> handoffApprovals(ws::WorkspaceStore& store, const ws::SessionId& session) {
    auto r = store.read();
    if (!r.ok()) return r.error();
    auto ev = r.value()->eventsFor(session.str());
    if (!ev.ok()) return ev.error();
    std::vector<HandoffApproval> out;
    for (const auto& e : ev.value()) {
        if (e.kind != kHandoffAppliedEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) return Result<std::vector<HandoffApproval>>::fail("orch.handoff.record", "an approval event is not JSON");
        auto a = handoffApprovalFromJson(j.value());
        if (!a.ok()) return a.error();
        out.push_back(std::move(a.value()));
    }
    return out;
}

}  // namespace mg::orch
