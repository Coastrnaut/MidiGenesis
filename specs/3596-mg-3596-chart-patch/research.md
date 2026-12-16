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

7. **Found in implementation.**
   - The candidate id is the record hash, so the same patch staged again after a discard gets the same id. The MG-3590
     reload kept only the first `kept` event, so such a candidate vanished after a reload (Apply said
     `candidate.unknown`). Fixed in `CandidateFlow::reload`: a `kept` event after a discard lists the candidate again
     (core.candidate_flow and core.chart_patch pass).
   - A note count change in one lane moves the seeded humanising of later lanes, and the build can move a note across
     a bar line (tick 1919 for bar 2). Pass membership by MG-3595 traces and the out-of-scope outcome are recorded in
     plan decision 6.
   - Second reader M1: Apply from the kept candidates panel called CandidateFlow::apply directly. The FR-009 rechecks
     now run inside CandidateFlow::apply for every chart.patch and chart.repair candidate (chartpatch::recheckApply);
     applyPatch is a thin wrapper. A forged chart candidate is refused on that path (core.chart_patch).
   - The MCP schema has one type per value, so `candidate` is "" when nothing is kept, on every surface.
   - Progress in the repair loop is judged in the working text's own frame (the trial against the text the attempt
     was sent), so a second attempt's fixes count after the first attempt's block changed the line numbers.
