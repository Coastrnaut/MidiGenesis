# Contract: candidate storage (MG-363)

Header `include/midigenesis/orchestration/candidate_store.h` (mg_core, `mg::orch`).

```cpp
Result<StoredCandidate> storeIngestedCandidate(ws::WorkspaceService&, ws::IdGenerator&, const ws::TaskId&, const CandidateProvenance&,
                                               const ws::Snapshot& base, const IngestResult& accepted, ws::UtcTime at);
Result<StoredCandidate> storeStagedCandidate(ws::WorkspaceService&, ws::IdGenerator&, const ws::TaskId&, const CandidateProvenance&,
                                             const ws::Snapshot& base, const StagedCandidateCheck& verified, ws::UtcTime at);
Result<std::vector<StoredCandidate>> listCandidates(ws::WorkspaceService&, const ws::TaskId&);
Result<LoadedCandidate> loadCandidate(ws::WorkspaceService&, std::string_view recordHash);
Result<ws::CommitResult> approveCandidate(ws::DocumentBridge& person, const CandidateRecord&, std::string label);
CandidateEvaluation evaluateCandidate(const Composition& base, const Composition& candidate, const Footprint& fp);
```

Errors: `cand.not_accepted` (quarantined/summarized or invalid staged check), `cand.task` (null task), `cand.base` (base snapshot is not a version of the workspace), `cand.integrity` (any hash mismatch), `cand.record` (malformed record), `ws.service.*`, `ws.store.*`, `ws.blob.*`.

Guarantees: main head never moves when storing; nothing is reported saved before the record transaction commits; loading verifies every hash; approval is the person's compare-and-commit with base token and hash equality.
