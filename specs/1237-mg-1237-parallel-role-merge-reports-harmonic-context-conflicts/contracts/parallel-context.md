# Contract: harmonic-context conflicts in parallel batches (MG-1237)

Extends specs/373-mg-373-parallel-role-execution/contracts/parallel-roles.md.

- Outcome `conflict` now always carries `conflictKind`:
  - `overlap`: footprint cells overlap an earlier merged result (MG-373 rule, unchanged).
  - `context_stale`: shares bars with an earlier merged result where either side changes harmonic context; carries
    `contextBars` (sorted, 1-based) and `conflictWith` (the earlier job's key).
  - `merged_draft`: disjoint by footprint but not applicable on the combined draft (MG-373, unchanged).
- Context-stale results are stored as their own MG-363 candidates and are never merged.
- `ParallelOptions::contextCheck = false` restores the footprint-only rule.
- Digest: unchanged for batches without a context_stale job; otherwise the job object adds `kind` and `context_bars`.
