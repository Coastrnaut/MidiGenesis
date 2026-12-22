# Contract: stale gesture reapply (MG-2440)

`Result<InterveningChange> interveningChange(WorkspaceService&, std::string_view branch, const Snapshot& base)`
- Lists versions after `base.revision` on `branch`, oldest first. Empty when the head is the base.
- `ws.reapply.base`: the branch's first version was reached without finding the base.
- `truncated = true` when 1000 versions were read without reaching it.
- Service errors pass through.

`Result<ReapplyOutcome> reapplyGesture(DocumentBridge&, const Snapshot& base, Composition edited, std::string label)`
- Refreshes the bridge, lists the intervening change, merges base -> edited onto the head (whole song).
- Clean: stores one version through `DocumentBridge::edit` labelled `reapply: <label>`; outcome carries the commit.
- Clashes (both_changed, delete_modify, add_add, locked, missing_track): stores nothing; returns
  `ws.reapply.conflicts` with a message naming each `kind:identity (reason)`; the outcome is not returned, so callers
  that need the list call `reapplyPreview` (same inputs, never writes) first.
- `reapplyPreview(...)` -> ReapplyOutcome without `commit`; used by the studio to show the list.
- Nothing to reapply: `ws.bridge.noop`. Read-only, stale, locked and validation refusals of the bridge pass through.
