# Contract: guided mode (`include/midigenesis/orchestration/guided_mode.h`)

```cpp
namespace mg::orch {
inline constexpr const char* kModeDecisionSchema = "mg.mode.decision/1";
inline constexpr const char* kModeDecisionEvent = "mode.decision";

enum class DecisionSubject { Plan, Patch };            // plan | patch
enum class DecisionChoice { Approve, Reject, Revise };  // approve | reject | revise
std::string_view decisionSubjectName(DecisionSubject);
std::string_view decisionChoiceName(DecisionChoice);
std::optional<DecisionSubject> decisionSubjectFromName(std::string_view);
std::optional<DecisionChoice> decisionChoiceFromName(std::string_view);

std::string planDigest(const TaskGraph& graph);

struct ModeDecision { ... };                // data-model.md
Json modeDecisionToJson(const ModeDecision&);
Result<ModeDecision> modeDecisionFromJson(const Json&);        // orch.mode.record
Result<std::vector<ModeDecision>> sessionDecisions(ws::StoreReader&, const ws::SessionId&);  // oldest first

struct PendingPatch { ws::TaskId task; std::string key; StoredCandidate candidate; };
struct GuidedStatus { std::string planDigest; bool planApproved; std::optional<DecisionChoice> planChoice;
                      std::vector<ModeDecision> decisions; std::vector<PendingPatch> pending; };

class GuidedMode {
public:
    using Clock = std::function<ws::UtcTime()>;
    GuidedMode(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    Result<GuidedStatus> status(const ws::SessionId&);
    Status checkTransition(const ws::TaskId&, TaskState to);
    Result<TaskTransition> transition(const ws::TaskId&, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                      const TaskActor&, std::string reason);
    Result<ModeDecision> decidePlan(const ws::SessionId&, DecisionChoice, const TaskActor&, std::string rationale);
    Result<ModeDecision> decidePatch(const ws::SessionId&, ws::DocumentBridge& person, std::string_view candidateRecordHash,
                                     DecisionChoice, const TaskActor&, std::string rationale);
};
}
```

## Errors

| Code | When |
|---|---|
| `orch.guided.mode` | a decision on a session that is not guided |
| `orch.guided.not_permitted` | a decision by an agent or the system |
| `orch.guided.plan_pending` | starting work, or a patch decision, before the current plan is approved |
| `orch.guided.approval_required` | completing a task that has a stored candidate |
| `orch.guided.candidate` | candidate of another session, task not waiting approval, or bridge not on the target branch |
| `orch.guided.rationale` | rationale too long or with control characters |
| `orch.mode.record` | malformed decision event |
| `orch.session.closed` | cancelled or completed session |
| `orch.session.*`, `orch.task.*`, `cand.*`, `ws.service.*`, `ws.store.*` | passed through |

## Guarantees

- No method sends, queues or retries provider work.
- Only `decidePatch(approve)` writes a version of the target branch, as the person, against the candidate's base token.
- Every refusal happens before any write; every decision is one store transaction (record + event).
