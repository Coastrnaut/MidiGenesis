# Data model: MG-4053

No new entity or field.

## Revision envelope (existing)

| Field | Values | Rule after this feature |
|-------|--------|-------------------------|
| planState | none, attached, detached | attached + changed music -> detached; attached + same music -> attached; detached stays detached |
| detachReason | text, at most the detach-reason limit | set once when detaching: the way's reason, or "manual edit" when empty |
| plan | the plan's AST | kept as a reference when detached |
| score.metadata["mgl.plan"] (plan mirror) | canonical MGL text | present only while attached; removed when the new version is detached |

## State transitions

- attached --(apply changed music)--> detached (mirror removed, reason recorded)
- attached --(apply the same music)--> attached (mirror kept)
- detached --(any apply)--> detached (mirror removed if still present, reason kept)
- detached --(explicit attach: load the plan)--> attached (mirror written by the compile)
- any --(undo)--> the earlier version's state, restored whole
