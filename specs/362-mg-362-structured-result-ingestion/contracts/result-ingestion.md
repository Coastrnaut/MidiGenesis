# Contract: result ingestion (MG-362)

Header: `include/midigenesis/orchestration/result_ingestion.h` (mg_core, namespace `mg::orch`).

```cpp
Json roleResultSchema();
IngestResult ingestRoleResult(const Composition& base, const IngestScope& scope, const ai::StructuredRequest& req,
                              const ai::StructuredResponse& resp, const IngestOptions& = {});
IngestResult ingestRoleResultJson(const Composition& base, const IngestScope& scope, const Json& value, const IngestOptions& = {});
ai::SemanticValidator roleResultValidator(Composition base, IngestScope scope);
NotePatch patchBetween(const Composition& base, const Composition& candidate);
ToolRunVerdict ingestToolRun(ws::WorkspaceService& song, const ws::Snapshot& base, const IngestScope& scope,
                             const std::vector<ai::ToolDefinition>& offered, const std::vector<ai::ChatTurn>& transcript,
                             const std::vector<StagedCandidateRef>& staged, const IngestOptions& = {});
Status recordIngestion(ws::WorkspaceStore&, ws::IdGenerator&, const ws::TaskId&, const IngestResult&, ws::UtcTime);
Status recordToolRun(ws::WorkspaceStore&, ws::IdGenerator&, const ws::TaskId&, const ToolRunVerdict&, ws::UtcTime);
```

Guarantees:

1. Layer order isolation -> parse/schema -> semantics; the first failing layer's issues are returned and later layers do not run.
2. Accepted results carry a candidate equal to base + patch; base and every stored branch are untouched.
3. Quarantined results have no candidate and no model text; issue messages are fixed strings.
4. `ingestToolRun` never commits, approves or deletes; staged candidates are only reported (staged or withheld).
5. Deterministic: identical inputs give identical outcomes, issues, candidate and hash.

MCP adapter: `include/midigenesis/mcp/role_ingestion.h` (mg_mcp):

```cpp
orch::ToolRunVerdict ingestRoleToolRun(ws::WorkspaceService& song, const ws::Snapshot& base, const orch::IngestScope& scope,
                                       const std::vector<ai::ClientTool>& offered, const ai::ToolLoopResult& loop,
                                       const RoleToolRun& run);
```

`run.mainChanged` adds `ingest.main_changed` (quarantine).
