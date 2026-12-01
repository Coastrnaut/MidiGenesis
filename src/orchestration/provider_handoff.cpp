// Provider handoff (MG-461). See include/midigenesis/orchestration/provider_handoff.h.
#include "midigenesis/orchestration/provider_handoff.h"

#include <algorithm>
#include <set>

#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_context.h"

namespace mg::orch {

namespace {

Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }

bool inProgress(TaskState s) { return s == TaskState::Running || s == TaskState::WaitingApproval || s == TaskState::Uncertain; }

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
    ResumeRouter router(song.store(), ids);
    for (const auto& t : p.tasks) {
        if (t.action != HandoffAction::Switch) {
            r.kept.push_back(t);
            continue;
        }
        auto rec = router.switchProvider(t.task, target.profile, consentConfirmed, ws::Actor::user());
        if (!rec.ok()) return Error{rec.error().code, t.key + ": " + rec.error().message};
        r.switched.push_back(rec.value());
    }
    return r;
}

}  // namespace mg::orch
