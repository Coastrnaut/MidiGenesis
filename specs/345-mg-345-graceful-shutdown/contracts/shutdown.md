# Contract: graceful shutdown (mg_core, include/midigenesis/workspace/shutdown.h)

```cpp
namespace mg::ws {
struct ShutdownInputs {
    WorkspaceService* service = nullptr;         // required
    EditAutosave* autosave = nullptr;            // optional
    CheckpointScheduler* checkpoints = nullptr;  // optional: without it there is no close checkpoint (never clean)
    std::function<void()> stopDispatch;          // optional, called first
};
struct ShutdownReport {
    bool clean = false; bool readOnly = false;
    std::optional<FlushResult> edits;
    std::vector<std::pair<TaskId, orch::TaskState>> moved;
    std::vector<SessionId> sessionsInterrupted;
    std::optional<CheckpointRecord> closeCheckpoint;
    std::vector<Error> failures;
};
ShutdownReport gracefulShutdown(const ShutdownInputs& in, std::int64_t nowMs);
std::string describeShutdown(const ShutdownReport& r);  // one plain sentence for the studio (reasons and counts only)
}
```

Errors are collected in `failures` (codes of the failing step: ws.store.*, orch.*, ws.service.*); `ws.shutdown.input` when
no service is given. Never throws, never deletes, never dispatches.

Studio: `Status StudioDocument::shutdown(std::function<void()> stopDispatch)` (attached; ok in legacy) and
`bool StudioDocument::journalWrittenByThisWindow() const`. `MainWindow::closeEvent`: cancel the composer run, shutdown,
on failure ask the close decider (0 retry, 1 close anyway, 2 cancel). `commitDataRequest`: shutdown without prompts.
