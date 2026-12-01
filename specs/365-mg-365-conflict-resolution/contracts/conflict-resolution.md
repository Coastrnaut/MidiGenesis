# Contract: conflict resolution (MG-365)

Header `include/midigenesis/orchestration/conflict_resolution.h` (mg_core, `mg::orch`).

```cpp
std::vector<ConflictReason> conflictsBetween(const ws::RevisionEnvelope& base, const ws::RevisionEnvelope& candidate, const ReadSet& reads,
                                             const ws::RevisionEnvelope& head);
Result<RebaseOutcome> rebaseCandidate(ws::WorkspaceService&, ws::IdGenerator&, const ws::TaskId& task, const ReadSet& reads,
                                      const IngestScope& scope, const StoredCandidate& stored, const ws::Snapshot& head, ws::UtcTime at);
Result<std::vector<ConflictRecord>> conflictRecords(ws::WorkspaceStore&, const ws::TaskId& task);
std::vector<ConcurrentDecision> mergeWithReads(const ws::RevisionEnvelope& base, const std::vector<ConcurrentProposal>& proposals);
```

Guarantees: conflicting proposals are never applied or rebased; rebased candidates pass every MG-362 check on the current
version and are stored through MG-363 on the current base; records are append-only and idempotent per (record, version);
approval remains the person's compare-and-commit.
