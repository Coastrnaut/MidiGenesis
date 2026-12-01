# Data model: MG-385 Three-way conflict UI contract

No storage change. View values only.

| Entity | Fields | Rules |
|---|---|---|
| ConflictRow | key, kind, title, reason, reasonText, base/current/incoming text, options | derived from one MergeConflict; deterministic |
| ConflictResolution | key, choice, optional manual value | exactly one per row; allowed by the row's options |
| Resolved StagedMerge | as MG-384 with conflicts empty and `resolved` filled | in memory until the person commits |

```text
StagedMerge(conflicts) --conflictRows--> rows (shown)
rows + person's choices --resolveConflicts--> StagedMerge(no conflicts) --commitMerge--> one merge version
```
