# Research: MG-3596

1. **Note identity without F8.**
   - Decision: match unchanged notes by content per track and keep their ids. Check scope and permitted fields on
     multisets.
   - Rationale: the chart build gives note ids in build order, so an early insert renumbers every later note.
   - Alternatives: wait for F8 traces (MG-3595). Rejected: F3 needs only "did anything outside the scope change", which
     content multisets answer exactly. Traces can improve the report later.
2. **Swapped errors.**
   - Decision: compare F1 error keys (code plus mapped line, or block, or song) as multisets.
   - Rationale: design v2 and Codex note that MG-3573's problem-count comparison misses one error swapped for another.
   - Alternatives: compare counts only (rejected, same flaw); compare messages (rejected: messages hold line numbers
     that shift).
3. **Locks.**
   - Decision: `orch::checkLocksBeforeSaving(head, result)` after carry-over.
   - Rationale: one rule for every saving path (MG-3558); it covers locked tracks, notes, sections, region locks and
     "heard as before".
   - Alternative: `edit::checkScopedResult`. Rejected: it matches notes by id, which a rebuild renumbers.
4. **Head must equal its source rebuild.**
   - Decision: refuse `chart.patch.source_stale` otherwise.
   - Rationale: the patch is against the kept source. A head with manual edits on top would lose them in a rebuild.
5. **Repair progress.**
   - Decision: an attempt makes progress when it is staged and removes at least one error key it was sent.
   - Rationale: design v2 F2: never rank by error count alone; stop on no progress.
6. **Transport.**
   - Decision: an injected function returning ok, uncertain or failed. Tests and `studio chart repair` use captured
     replies.
   - Rationale: no live calls in this slice. The live studio wiring (Claude Code or API) is a later slice and reuses
     MG-3588's guards.
