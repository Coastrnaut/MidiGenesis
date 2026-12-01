# Contract: startup recovery (mg_core, include/midigenesis/workspace/startup_recovery.h)

```cpp
namespace mg::ws {
enum class SessionCondition { Clean, Interrupted, Dirty };
std::string_view sessionConditionName(SessionCondition);   // clean | interrupted | dirty
enum class RecoveryAction { Recover, OpenReadOnly, Export };
std::string_view recoveryActionName(RecoveryAction);       // recover | open_read_only | export
struct RecoveryScan {
    SessionCondition condition; std::vector<std::string> reasons; Snapshot head;
    std::optional<CheckpointInfo> checkpoint;
    std::vector<TaskRecord> activeTasks, interruptedTasks; std::optional<TaskRecord> nextTask;
    std::vector<ProposalRecord> pendingProposals; std::vector<PendingDecision> pendingDecisions;
    std::vector<RecoveryAction> actions;
    bool needsAttention() const;   // dirty, or pending decisions
};
inline constexpr std::size_t kRecoveryListLimit = 200;
Result<RecoveryScan> scanRecovery(WorkspaceService&, std::string_view branch = "main");                 // read-only
Result<RecoveryScan> recoverSession(WorkspaceService&, RequestJournal&, std::string_view branch = "main"); // ws.service.read_only
}
```

Errors: ws.service.branch, ws.blob.*, ws.envelope.*, orch.session.*, ws.store.*; recoverSession on a read-only service:
ws.service.read_only. Neither function takes a provider or transport; neither deletes.

Studio: `StudioDocument::setRecoveryDecider(std::function<RecoveryChoice(const ws::RecoveryScan&)>)` with
`RecoveryChoice{ws::RecoveryAction action; QString exportPath;}`; `const ws::RecoveryScan* recoveryScan() const`;
attachWorkspace refusals: `ws.recovery.exists` (export target exists), `ws.recovery.export` (write failed).
