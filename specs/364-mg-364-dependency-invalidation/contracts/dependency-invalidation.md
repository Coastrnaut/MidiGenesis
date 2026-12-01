# Contract: dependency invalidation (MG-364)

Header `include/midigenesis/orchestration/dependency_invalidation.h` (mg_core, `mg::orch`).

```cpp
ReadSet defaultReadSet(std::string_view taskKind, const ReadRegion& region);
Json readSetToJson(const ReadSet&);  Result<ReadSet> readSetFromJson(const Json&);   // orch.reads.json
UpstreamChange upstreamChange(const ws::RevisionEnvelope& before, const ws::RevisionEnvelope& after);
std::vector<StaleReason> staleReasons(const ReadSet& reads, const UpstreamChange& change);
InvalidationReport evaluateInvalidation(const std::vector<InvalidationSubject>& subjects, const UpstreamChange& change);
Status recordStaleLabels(ws::WorkspaceStore&, ws::IdGenerator&, const ws::RevisionId& causing, const InvalidationReport&, ws::UtcTime);
Result<std::vector<StaleLabel>> staleLabels(ws::WorkspaceStore&, const ws::TaskId& task);
Result<std::vector<StoredCandidate>> offerableCandidates(ws::WorkspaceService&, const ws::TaskId& task);
Result<InvalidationReport> invalidateTaskCandidates(ws::WorkspaceService&, ws::IdGenerator&, const ws::TaskId& task, const ReadSet& reads,
                                                    const ws::Snapshot& newHead, ws::UtcTime at);
```

Guarantees: pure evaluation; recording appends labels only (idempotent per subject and causing revision); no task, assignment, candidate or branch is changed or deleted; nothing is dispatched.
