# Contract: manual edit synchronization (MG-366)

Header `include/midigenesis/orchestration/edit_sync.h` (mg_core, `mg::orch`).

```cpp
Result<SyncReport> synchronize(ws::WorkspaceService&, ws::IdGenerator&, const std::vector<SyncTask>& tasks,
                               const ws::Snapshot& previousHead, const ws::Snapshot& head, ws::UtcTime at);
class SyncedDocument {
public:
    static Result<SyncedDocument> attach(ws::WorkspaceService&, std::string branch, std::vector<SyncTask> tasks, ws::IdGenerator& = ws::processIdGenerator());
    Result<SyncReport> edit(Composition edited, std::string label);
    Result<SyncReport> undo();
    Result<SyncReport> redo();
    Result<SyncReport> switchBranch(std::string branch);
    ws::DocumentBridge& bridge();
    const std::optional<SyncReport>& lastReport() const;
};
```

Guarantees: gestures use the MG-327 bridge unchanged; a pass never approves, dispatches or moves a branch; passes are idempotent per head; refusals of the gesture produce no pass.
