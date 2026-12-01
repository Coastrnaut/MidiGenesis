# Contract: history storage budget (MG-389)

`include/midigenesis/workspace/store.h` (StoreTransaction, defaults return ws.store.not_supported):

```cpp
virtual Status deleteBranch(const BranchId& id);        // ws.store.constraint when sessions or checkpoints use it
virtual Status deleteRevision(const RevisionId& id);    // with its parent links; ws.store.constraint when referenced
virtual Status deleteBlob(const std::string& hash);     // ws.store.constraint when any row references it
```

`include/midigenesis/workspace/storage_budget.h`:

```cpp
Result<StorageReport> measureStorage(StoreReader&);
Result<StorageBudget> currentBudget(StoreReader&, const WorkspaceId&);
Result<StorageBudget> setStorageBudget(WorkspaceService&, std::uint64_t limitBytes, int warnPercent, const Actor&);
BudgetLevel budgetLevel(const StorageReport&, const StorageBudget&);
Result<std::vector<CleanupCandidate>> cleanupCandidates(StoreReader&);
Result<CleanupPlan> previewCleanup(StoreReader&, const std::vector<RevisionId>&);   // ws.cleanup.empty/ineligible
```

`WorkspaceService::cleanupCandidates(const std::vector<RevisionId>&, std::string_view code, const Actor&)` ->
`Result<CleanupPlan>`; errors ws.service.read_only, ws.service.not_permitted, ws.cleanup.empty, ws.cleanup.ineligible,
ws.cleanup.changed, ws.store.*. One transaction.

Guarantees: nothing is deleted except by `cleanupCandidates` with a matching code; reports never write.
