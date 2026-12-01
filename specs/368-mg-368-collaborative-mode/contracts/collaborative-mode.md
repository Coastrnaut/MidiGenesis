# Contract: collaborative mode (`include/midigenesis/orchestration/collaborative_mode.h`)

```cpp
namespace mg::orch {
inline constexpr const char* kMilestonesSchema = "mg.collab.milestones/1";
inline constexpr const char* kMilestonesEvent = "collab.milestones";
inline constexpr const char* kStagedSchema = "mg.collab.staged/1";
inline constexpr const char* kStagedEvent = "collab.staged";
inline constexpr std::size_t kMaxMilestones = 32;
inline constexpr std::size_t kMaxMilestoneNameBytes = 64;

struct Milestone { std::string name; std::vector<std::string> tasks; };
enum class MilestoneState { Locked, Open, Review, Approved };   // locked | open | review | approved
struct MilestoneView { Milestone milestone; MilestoneState state; std::optional<DecisionChoice> lastChoice; };
struct StagingRecord { ws::TaskId task; std::string candidate; ws::RevisionId revision; std::string author; bool repeat; ws::EventId event; };
enum class StagingOutcome { Staged, Held };
struct StagingResult { StagingOutcome outcome; std::optional<ws::RevisionId> revision; std::string cause; };
struct CollaborativeStatus { std::string planDigest; bool planApproved; std::uint32_t milestonesVersion;
                             std::vector<MilestoneView> milestones; std::vector<ModeDecision> decisions;
                             std::vector<StagingRecord> staged; std::vector<PendingPatch> held; };

class CollaborativeMode {
public:
    CollaborativeMode(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Result<CollaborativeStatus> status(const ws::SessionId&);
    Result<ModeDecision> decidePlan(const ws::SessionId&, DecisionChoice, const TaskActor&, std::string rationale);
    Status defineMilestones(const ws::SessionId&, const std::vector<Milestone>&, const TaskActor&);
    Status checkTransition(const ws::TaskId&, TaskState to);
    Result<TaskTransition> transition(const ws::TaskId&, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                      const TaskActor&, std::string reason);
    Result<StagingResult> stage(const ws::SessionId&, std::string_view candidateRecordHash);
    Result<ModeDecision> decidePatch(const ws::SessionId&, ws::DocumentBridge& draftPerson, std::string_view hash,
                                     DecisionChoice, const TaskActor&, std::string rationale);
    Result<ModeDecision> decideMilestone(const ws::SessionId&, std::string_view name, DecisionChoice, const TaskActor&, std::string rationale);
    Result<ModeDecision> promote(const ws::SessionId&, ws::DocumentBridge& mainPerson, const TaskActor&, std::string rationale);
};
}
```

## Errors

| Code | When |
|---|---|
| `orch.collab.mode` | session not collaborative |
| `orch.collab.not_permitted` | agent/system defines milestones, decides, or merges |
| `orch.collab.plan_pending` | plan not approved (milestones, starts) |
| `orch.collab.milestones` | invalid definition (coverage, duplicates, names, count) |
| `orch.collab.milestones_locked` | redefinition after a task left queued |
| `orch.collab.milestone_pending` | start in a milestone whose predecessors are not approved; or no milestones yet |
| `orch.collab.not_ready` | milestone decision with unfinished tasks; merge with unapproved milestones |
| `orch.collab.candidate` | candidate of another session / task not running (stage) or not waiting (decide) / wrong branch |
| `orch.collab.rationale`, `orch.session.closed`, `orch.session.paused` | as named |
| `ws.service.*`, `cand.*`, `ws.store.*` | passed through |
