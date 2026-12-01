# Contract: revision restore (MG-386)

Header `include/midigenesis/workspace/revision_restore.h` (mg_core); bridge addition in `document_bridge.h`;
`resolveVersionRef` from MG-383 (`version_diff.h`).

```cpp
struct RestorePreview { Snapshot head, target; VersionDiff diff; std::string summary; bool nothingToRestore; };
Result<RestorePreview> previewRestore(WorkspaceService&, std::string_view branch, std::string_view target);
Result<CommitResult> restoreVersion(DocumentBridge& person, std::string_view target, std::string reason);
// DocumentBridge:
Result<CommitResult> restoreTo(const Snapshot& target, std::string label);  // kind restore, restoreTarget, restore decision
```

- Target: revision id (any branch) -> branch name or id (head) -> named version; otherwise `ws.restore.unknown`.
- Equal content hash with the bridge's observed head -> `ws.restore.nothing` (nothing written).
- restoreTo: ChangeRequest{kind restore, proposed = target envelope, restoreTarget = target id, scope "restore <id>",
  decision {restore, rationale = label}} against the bridge's observed token as the person; the service verifies the
  content equals the target (MG-378), refuses stale, read-only and lock violations (restore kinds may change lock state).
- One transaction: version, parent, head move, decision, event. Nothing removed or rewritten.

Studio: `StudioDocument::previewRestore(target, summary*, error*)`, `restoreVersion(target, error*)`,
`historyEntries(limit)`; MainWindow action `actionRestoreVersion` "Restore &version..." (Edit menu): list -> confirmation
with the preview summary -> restore.
