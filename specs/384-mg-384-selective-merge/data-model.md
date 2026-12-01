# Data model: MG-384 Selective merge

No storage change and no migration: a committed merge is an ordinary version with additional parents (existing
`revision_parents`), a merge decision (MG-338) and MG-378 metadata (merge parents).

| Entity | Fields | Rules |
|---|---|---|
| MergeScope | tracks (<= 256 ids, empty = all), region [begin, end) or none, chords, sections, constraints flags | begin and end together, end > begin >= 0 (ws.merge.scope) |
| MergeValue | one side of an item (note + track, track header, chord, section, constraint, plan id) | all empty = item absent |
| MergeConflict | kind, identity, reason, base / current / incoming values | reasons: both_changed, delete_modify, add_add, locked, plan_not_merged, missing_track |
| StagedMerge | target branch, base / current / incoming revisions, current token, scope, current and proposed envelopes, conflicts, applied, resolved, renumbered | read-only result; nothing stored |

## Lifecycle

```text
stageMerge (reads) -> StagedMerge{conflicts?}
   conflicts == 0 -> commitMerge (person, kind merge, +incoming parent, merge decision) -> new version
   conflicts  > 0 -> MG-385 resolveConflicts -> StagedMerge{0 conflicts} -> commitMerge
   target moved   -> commit refused (ws.service.stale) -> stage again
```
