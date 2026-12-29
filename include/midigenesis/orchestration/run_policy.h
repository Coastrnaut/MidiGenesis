#pragma once
// Run policy (MG-458). Contract: specs/458-mg-458-milestone-settings/contracts/run-policy.md.
// The person sets how much agents may do before (and during) a song session: guided, collaborative (with milestones) or
// autonomous (with limits and an acceptance policy), and sees explicit permission statements - what needs approval,
// where agents may write (the session's draft, never main), the limits, that locks always apply, that no provider is
// contacted without consent and that nothing falls back silently. Applying stores a numbered policy version (one
// append-only run.policy event on the session) holding exactly the statements shown, after changing the MG-359 mode and
// the MG-368 milestones through their own services. A change applies to future tasks only: tasks running, waiting for
// review or uncertain at the change keep the version they started under (recorded with the change) until they start
// again, and staging of their results follows that version. Applying never sends, starts tasks or writes song versions.
// Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kRunPolicyEvent = "run.policy";
inline constexpr const char* kRunPolicySchema = "mg.run.policy/1";

struct RunPolicy {
    ws::SessionMode mode = ws::SessionMode::Guided;
    std::vector<Milestone> milestones;  // collaborative only
    AutonomyLimits limits;              // autonomous (stored for the person's start, MG-459)
    AcceptancePolicy acceptance = AcceptancePolicy::StageValid;
    bool operator==(const RunPolicy&) const = default;
};

struct PermissionStatement {
    bool grants = false;  // true: agents may; false: agents may not / needs the person
    std::string text;
    bool operator==(const PermissionStatement&) const = default;
};
// The explicit statements for `policy` on the session's target branch (name and kind).
std::vector<PermissionStatement> permissionStatements(const RunPolicy& policy, std::string_view branchName, ws::BranchKind kind);
// Suggested ordered split by stage: Foundation (form, harmony, motif), Parts (bass, rhythm), Arrangement (orchestration,
// expression), Review (review); empty groups are left out.
std::vector<Milestone> stageMilestones(const TaskGraph& plan);

struct KeptTask {
    ws::TaskId task;
    std::string key;
    std::uint32_t version = 0;      // the policy version the task keeps
    std::uint32_t transitions = 0;  // its transition count at the change
    bool operator==(const KeptTask&) const = default;
};

struct PolicyVersion {
    std::uint32_t version = 0;  // 0 = never set by the person (derived from the session mode)
    RunPolicy policy;
    std::vector<PermissionStatement> statements;
    std::vector<KeptTask> kept;
    std::string actor;
    std::string rationale;
    ws::UtcTime at;
};

struct PolicyChange {
    PolicyVersion version;      // the stored (or unchanged current) version
    bool changed = false;       // false: identical to the current policy, nothing stored
    std::size_t futureTasks = 0;  // tasks the new version applies to when they start (not final, not kept)
};

class RunPolicyService {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The services must share one store and outlive this object.
    RunPolicyService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: orch.session.not_found, orch.policy.record, ws.store.*.
    Result<PolicyVersion> current(const ws::SessionId& session);
    Result<std::vector<PolicyVersion>> history(const ws::SessionId& session);
    // Statements for the session's branch. Errors: orch.policy.branch (collaborative/autonomous on main), orch.session.*.
    Result<std::vector<PermissionStatement>> preview(const ws::SessionId& session, const RunPolicy& policy);
    // The person's change. Errors: orch.policy.not_permitted, orch.policy.branch, orch.policy.milestones, orch.policy.rationale,
    // orch.auto.limits, orch.collab.plan_pending, orch.collab.milestones_locked, orch.collab.milestones, orch.session.closed,
    // ws.service.read_only, orch.session.*, ws.store.*.
    Result<PolicyChange> apply(const ws::SessionId& session, const RunPolicy& policy, const TaskActor& actor, std::string rationale = {});
    // The version the task works under. Errors: orch.session.not_found, orch.policy.record, ws.store.*.
    // MG-5313: `whole` gets whether the entries that say so were read to their end.
    Result<PolicyVersion> effectiveFor(const ws::TaskId& task, Status* whole = nullptr);
    // Staging of a stored candidate under the task's effective policy: guided (or autonomous hold-all) holds it for the
    // person's review; otherwise the current mode's staging (collaborative or autonomous) applies.
    Result<StagingResult> stage(const ws::SessionId& session, std::string_view candidateRecordHash);

private:
    ws::UtcTime now() const;
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
