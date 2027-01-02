#pragma once
// Provider handoff (MG-461). Contract: specs/461-mg-461-provider-handoff-ui/contracts/provider-handoff.md.
// The person moves the unfinished tasks of a role (or chosen tasks) of a song session to another provider profile, or to
// offline work, after seeing what the new provider would work from: the durable structured context of each task (MG-361:
// base revision, scope notes, compressed song summary, locks, constraints, offered tool names) - never a prior
// provider conversation. The preview classifies every task: switched (queued, ready, failed, interrupted or cancelled),
// kept because it is done (never sent again), kept because it is in progress (running or waiting for review), kept
// because a request of it has an unknown outcome (the person decides that first: it may have been charged), kept
// because its role works offline only, or already on that profile. Applying is the person's decision only and
// rechecks, at that moment, the consent confirmation for a provider target (the host's MG-486 consent gate) and the
// session budget (MG-485: remaining requests for the switched tasks; unknown costs named). Each switch is an MG-494
// ResumeRouter reassignment. Nothing is sent and no task is restarted here. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

struct HandoffScope {
    ws::SessionId session;
    std::string role;               // "" = every role
    std::vector<std::string> keys;  // "" = every task of the role(s)
};

struct HandoffTarget {
    std::string profile = kOfflineProfile;  // "offline" or an MG-483 profile id
    std::string label;                      // display name of the provider (e.g. "Claude", "local Qwen")
    std::string model;                      // display label
    bool offline() const { return profile == kOfflineProfile; }
};

enum class HandoffAction { Switch, KeepDone, KeepInProgress, KeepUnresolved, KeepOfflineRole, KeepSameProfile };
std::string_view handoffActionName(HandoffAction a);  // switch | keep_done | keep_in_progress | keep_unresolved | keep_offline_role | keep_same_profile

struct HandoffContextSummary {
    std::size_t bytes = 0, estimatedTokens = 0;
    std::string hash;
    std::string baseRevision;
    std::vector<std::string> tools;
    std::string error;  // when the context cannot be built (code)
};

struct HandoffTaskPlan {
    ws::TaskId task;
    std::string key, role;
    TaskState state = TaskState::Queued;
    std::string currentProfile;
    HandoffAction action = HandoffAction::Switch;
    std::string reason;
    HandoffContextSummary context;  // switched tasks only
};

struct HandoffBudget {
    bool required = false;  // a provider target needs a session budget
    std::string label;
    bool exists = false;
    ws::BudgetLimitValues limits;
    ws::BudgetUsage usage;
    std::optional<std::int64_t> remainingRequests;  // nullopt = no request limit
    bool sufficient = true;
    std::string text;  // plain words; unknown costs named, never shown as zero
};

struct HandoffPreview {
    HandoffTarget target;
    std::vector<HandoffTaskPlan> tasks;  // session queue order
    std::size_t switching = 0;
    bool consentRequired = false;
    HandoffBudget budget;
    std::string contextPreview;  // exact structured context of the first switched task (pretty JSON), or why none
    std::string text;            // summary sentence
};

// Read-only. Errors: orch.handoff.target (invalid profile id), orch.session.*, ws.store.*, ws.budget.*.
Result<HandoffPreview> previewHandoff(ws::WorkspaceService& song, SessionService& sessions, const HandoffScope& scope, const HandoffTarget& target,
                                      const std::string& budgetLabel);

// MG-2518: the person's approved handoff, recorded once per apply as the session event orch.handoff.applied
// (schema mg.handoff.approval/1). Ids, versions, profile ids and hashes only: no prompt, response, credential or path.
inline constexpr const char* kHandoffApprovalSchema = "mg.handoff.approval/1";
inline constexpr const char* kHandoffAppliedEvent = "orch.handoff.applied";

struct HandoffMovedTask {
    ws::TaskId task;
    std::string key;
    std::uint32_t assignmentVersion = 0;  // the new assignment version
    std::string fromProfile;              // audit history only; never copied into a result's provenance
    std::string baseRevision;
    std::string contextSha256;
    bool operator==(const HandoffMovedTask&) const = default;
};

struct HandoffApproval {
    std::string approval;  // "ha_" + 16 lowercase hex
    std::string actor = "user";
    ws::UtcTime at;
    // The scope (hashed): session, role, keys, target, moved, budget.
    ws::SessionId session;
    std::string role;
    std::vector<std::string> keys;
    std::string targetProfile, targetModel;
    std::vector<HandoffMovedTask> moved;  // only tasks actually switched
    std::string budget;
    std::string scopeSha256;  // SHA-256 (lowercase hex) of handoffScopeJson(*this).dump()
    const HandoffMovedTask* find(const ws::TaskId& task) const;
    bool operator==(const HandoffApproval&) const = default;
};
Json handoffScopeJson(const HandoffApproval& a);
Json handoffApprovalToJson(const HandoffApproval& a);
// Errors: orch.handoff.record (schema, fields or the scope hash do not hold).
Result<HandoffApproval> handoffApprovalFromJson(const Json& j);
// Read-only: the session's approvals, oldest first. Errors: orch.handoff.record, ws.store.*.
Result<std::vector<HandoffApproval>> handoffApprovals(ws::WorkspaceStore& store, const ws::SessionId& session);

struct HandoffResult {
    std::vector<AssignmentRecord> switched;
    std::vector<HandoffTaskPlan> kept;
    HandoffPreview checked;  // the recheck made at apply time
    std::optional<HandoffApproval> approval;  // MG-2518: the recorded approval (set whenever a task moved)
};
// The person's decision: rechecks consent and budget now, then reassigns every switchable task. Errors:
// orch.handoff.not_permitted, orch.handoff.consent, orch.handoff.budget, orch.handoff.nothing, ws.service.read_only, and
// the errors of ResumeRouter::switchProvider (the error names the task). MG-4854: every task and the approval are stored in one
// transaction; after an error no task has moved.
// MG-2518: after the switches (also before such an error, for the tasks already moved) one orch.handoff.applied event
// records the approval.
Result<HandoffResult> applyHandoff(ws::WorkspaceService& song, SessionService& sessions, const HandoffScope& scope, const HandoffTarget& target,
                                   const std::string& budgetLabel, bool consentConfirmed, const TaskActor& actor,
                                   ws::IdGenerator& ids = ws::processIdGenerator());

}  // namespace mg::orch
