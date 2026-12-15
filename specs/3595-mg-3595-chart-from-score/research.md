# Research: MG-3595 chart from score, minimum

1. **Where identities are lost.** Derived notes are pushed with empty event and use ids, so `toComposition` labels them
   `chart:derived`. Loop passes reuse the placement id for every pass.
   - Decision: a trace key on `Placed` and `BuiltNote`, kept beside the score.
   - Rationale: design v2 and Codex 2e904db23 require placement, repeat, source event and derived child. Changing the
     motif labels would change every chart version's content hash.
   - Alternative rejected: new motif labels, because they change existing outputs (SC-006).
2. **Base score.**
   - Decision: `chartEnvelope` with the kept writer and build date.
   - Rationale: it is the import path, so the ids match what was committed.
   - Alternative rejected: a separate rebuild, which could drift from the import.
3. **Matching notes.**
   - Decision: by stable note id.
   - Rationale: the workspace edit paths keep ids, and the delta must bind to "the expansion's stable note ids" (v2).
   - Alternative rejected: matching by position or nearest note, which guesses and could mislabel an edit.
4. **Controls have no ids.**
   - Decision: keep the equal prefix and suffix, then pairwise replacement.
   - Rationale: it is exact and deterministic, and every position is named.
   - Alternative rejected: an LCS diff, which is more code with the same exactness.
5. **Scope of "representable".** Only the notes and controls of existing lanes, as v2's "insert, delete, replace for
   notes and controls". Everything else is refused with the first mismatch, because v2 says nothing is silently
   flattened.
6. **Text writer.** Out of scope: "Legacy N lines cannot encode every edit" (Codex), and v2 approves F8 in stages.
