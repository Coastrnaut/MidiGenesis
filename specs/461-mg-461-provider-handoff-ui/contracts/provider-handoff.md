# Contract: provider handoff (MG-461)

Header `include/midigenesis/orchestration/provider_handoff.h`, namespace `mg::orch`. mg_core: no Qt, no network.

```cpp
struct HandoffScope { ws::SessionId session; std::string role; std::vector<std::string> keys; };
struct HandoffTarget { std::string profile = "offline"; std::string label, model; bool offline() const; };
enum class HandoffAction { Switch, KeepDone, KeepInProgress, KeepUnresolved, KeepOfflineRole, KeepSameProfile };
struct HandoffTaskPlan { ws::TaskId task; std::string key, role; TaskState state; std::string currentProfile;
                         HandoffAction action; std::string reason; HandoffContextSummary context; };
struct HandoffBudget { bool required; std::string label; bool exists; ws::BudgetLimitValues limits; ws::BudgetUsage usage;
                       std::optional<std::int64_t> remainingRequests; bool sufficient; std::string text; };
struct HandoffPreview { HandoffTarget target; std::vector<HandoffTaskPlan> tasks; std::size_t switching; bool consentRequired;
                        HandoffBudget budget; std::string contextPreview, text; };
Result<HandoffPreview> previewHandoff(ws::WorkspaceService&, SessionService&, const HandoffScope&, const HandoffTarget&,
                                      const std::string& budgetLabel);                      // read-only
struct HandoffResult { std::vector<AssignmentRecord> switched; std::vector<HandoffTaskPlan> kept; HandoffPreview checked; };
Result<HandoffResult> applyHandoff(ws::WorkspaceService&, SessionService&, const HandoffScope&, const HandoffTarget&,
                                   const std::string& budgetLabel, bool consentConfirmed, const TaskActor&,
                                   ws::IdGenerator& = ws::processIdGenerator());
```

Errors: `orch.handoff.target`, `orch.handoff.not_permitted`, `orch.handoff.consent`, `orch.handoff.budget`,
`orch.handoff.nothing`, `ws.service.read_only`, MG-494 `orch.resume.*` / MG-360 `orch.assign.*` (task named).
