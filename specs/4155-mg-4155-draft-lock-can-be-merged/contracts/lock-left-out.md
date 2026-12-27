# Contract: MG-4155 lock differences in a merge

- `mergeEnvelopes` never changes a lock flag of the current version. Every lock flag of a merged item is the current
  version's, or for a new item `false`.
- Each lock difference of the merged-in version against the common version is one `MergeLeftOut` entry (data-model.md).
- A staged merge with no conflicts commits through `commitMerge` / `commitPromotion` / `runMergeAction` without
  `ws.service.locked`, provided the target has not moved.
- Unchanged: conflicts caused by locks of the current version (reason `locked`), `ws.merge.locked`, region-lock entries.
- The report JSON (`left_out`), the studio dialog list and the MCP output render the new entries with no change of format.
