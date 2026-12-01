# Contract: run policy (MG-458)

Header `include/midigenesis/orchestration/run_policy.h`, namespace `mg::orch`. mg_core: no Qt, no network.

```cpp
inline constexpr const char* kRunPolicyEvent = "run.policy";
inline constexpr const char* kRunPolicySchema = "mg.run.policy/1";

struct RunPolicy { ws::SessionMode mode = ws::SessionMode::Guided; std::vector<Milestone> milestones;
                   AutonomyLimits limits; AcceptancePolicy acceptance = AcceptancePolicy::StageValid; };
struct PermissionStatement { bool grants = false; std::string text; };
std::vector<PermissionStatement> permissionStatements(const RunPolicy& p, std::string_view branchName, ws::BranchKind kind);
std::vector<Milestone> stageMilestones(const TaskGraph& plan);

struct KeptTask { ws::TaskId task; std::string key; std::uint32_t version = 0; std::uint32_t transitions = 0; };
struct PolicyVersion { std::uint32_t version = 0; RunPolicy policy; std::vector<PermissionStatement> statements;
                       std::vector<KeptTask> kept; std::string actor; std::string rationale; ws::UtcTime at; };
struct PolicyChange { PolicyVersion version; bool changed = false; std::size_t futureTasks = 0; };

class RunPolicyService {
public:
    RunPolicyService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Result<PolicyVersion> current(const ws::SessionId& s);                 // version 0 when none stored
    Result<std::vector<PolicyVersion>> history(const ws::SessionId& s);    // stored versions, oldest first
    Result<std::vector<PermissionStatement>> preview(const ws::SessionId& s, const RunPolicy& p);  // orch.policy.branch
    Result<PolicyChange> apply(const ws::SessionId& s, const RunPolicy& p, const TaskActor& actor, std::string rationale);
    Result<PolicyVersion> effectiveFor(const ws::TaskId& task);
    Result<StagingResult> stage(const ws::SessionId& s, std::string_view candidateRecordHash);
};
```

Errors: `orch.policy.not_permitted` (agent or system), `orch.policy.branch` (collaborative or autonomous on main),
`orch.policy.milestones` (milestones given outside collaborative mode), `orch.policy.rationale`, `orch.auto.limits`,
`orch.collab.plan_pending`, `orch.collab.milestones_locked`, `orch.collab.milestones`, `orch.session.closed`,
`ws.service.read_only`, `orch.session.*`, `ws.store.*`.

`apply` never sends, starts tasks or writes song versions. `stage` errors are those of the delegated mode staging
(`orch.collab.*`, `orch.auto.not_started`, `cand.*`).
