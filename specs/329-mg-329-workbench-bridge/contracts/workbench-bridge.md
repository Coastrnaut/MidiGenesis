# Contract: workbench bridge (mg_core) and studio workbench

```cpp
namespace mg::ws {
inline constexpr const char* kWorkbenchAgentRole = "workbench";
struct WorkbenchPreview { std::string proposalId, txDigest, baseToken, previewHash, candidateBranch, saveError;
                          RevisionId baseRevision; std::optional<RevisionId> candidateRevision; bool saved = false;
                          orch::wb::Preview preview; RevisionEnvelope candidate; };
Result<RevisionEnvelope> candidateEnvelope(const RevisionEnvelope& head, const Composition& candidate, std::string reason);
struct PreviewOptions { bool withCritic = true; bool persist = true; };
// Errors: ws.workbench.refused (the wb::preview diagnostics), ws.envelope.*; storage failures are recorded in saveError.
Result<WorkbenchPreview> previewOnWorkspace(WorkspaceService&, const Snapshot& head, const orch::wb::Proposal&, PreviewOptions = {});
// Errors: ws.workbench.not_saved, ws.workbench.hash (stored candidate differs from the preview), ws.service.*, ws.blob.*
Result<RevisionEnvelope> loadCandidate(WorkspaceService&, const WorkbenchPreview&);
// Errors: loadCandidate errors, ws.bridge.*, ws.service.{stale,locked,read_only}, ws.workbench.hash (post-commit check)
Result<CommitResult> acceptPreview(DocumentBridge&, const WorkbenchPreview&, std::string label);
}
```

Studio (attached mode only; legacy unchanged):

| Action | Behaviour |
|---|---|
| Compare | `previewOnWorkspace`; compare view adds "Preview hash: <hash>" and "saved as candidate <branch>" or "not saved: <reason>" |
| Approve | `StudioDocument::acceptWorkbenchPreview(record, label, err)`; one approval version whose hash equals the preview hash |
| Audition candidate | plays the hash-verified persisted candidate (or the in-memory preview when not saved) |
