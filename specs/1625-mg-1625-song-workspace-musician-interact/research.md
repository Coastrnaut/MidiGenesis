# Research: MG-1625

- Decision: build each side from `resolveConflicts` with only this key changed. Rationale: the sides then are exactly what
  a commit with that choice would store. Alternative: apply the MergeValue by hand (rejected: could drift from the merge).
- Decision: built-in renderer through `renderLoopAudition`. Rationale: offline, no sound font, deterministic for tests.
- Decision: relink stored as a "linked" path kept across rebuilds. Rationale: without it the next scan makes the entry
  ambiguous again. Alternative: new identity for copies (rejected: rewrites a workspace).
- Decision: AC-3 already met by MG-1559; only its own test. Rationale: smallest testable reading.
- Decision: empty-state chooser in the Qt-free shell module. Rationale: testable without Qt; the panel only shows it.
