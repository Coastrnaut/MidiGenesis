# Research: MG-1454

- Decision: reuse MG-365 `rebaseCandidate`. Rationale: it already checks write overlap, touched ids, upstream reads,
  added-track names and re-runs the candidate checks (which refuse locked material), stores the replacement and records
  both outcomes idempotently. Alternative: a new replay (rejected: a second conflict rule would drift).
- Decision: reads are empty beyond the candidate's own cells. Rationale: the inbox has no read record of the task; the
  rebase always adds the proposal's own cells as reads. A lock elsewhere in the song does not refuse.
- Decision: the original stays listed (stale, "replaced by"). Rationale: the acceptance forbids dropping it; approving
  it stays refused by the existing stale check, so listing it does no harm.
- Decision: `rebasedPairs(store, task)` is added next to `supersededRecords`. Rationale: the listing needs the pair, and
  the event payload is parsed in one place only.
