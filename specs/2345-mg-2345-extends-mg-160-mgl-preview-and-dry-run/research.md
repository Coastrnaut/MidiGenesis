# Research: MG-2345

- Decision: build the list from the phrase statements, not from `Recurrence`. Rationale: recurrences omit rests and
  transforms, which the musician needs to see. Alternative: extend `Recurrence` (rejected: changes a structure used by
  motif identities and lineage).
- Decision: unroll nested phrases only when untransformed. Rationale: same rule as the resolver; a transformed nested
  phrase's item positions are not its own.
- Decision: fixed caps 32 items / 64 lists. Rationale: "capped" in the ledger; keeps the JSON bounded.
- Decision: AC-2 reuses MG-2708. Rationale: the behaviour exists and is tested (tests/mgl/fix_preview_check.cpp:98).
