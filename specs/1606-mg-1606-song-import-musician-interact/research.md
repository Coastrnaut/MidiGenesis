# Research: MG-1606

- Decision: flag, do not split, a channel with a mid-song instrument change. Rationale: the AC allows "or the loss flagged"; splitting changes the
  score of existing imports (breaks FR-005). Alternative: one part per (channel, instrument) run (rejected for now; a later id).
- Decision: detect at the part, from its ProgramChange controls against its first note start. Rationale: all data is already in `byChannel`; no
  second file pass. Alternative: detect while reading events (rejected: the first note start is known only at note-off).
- Decision: a new predicate `isPlacedImportWarning` instead of adding the code to `isPlausibilityWarning`. Rationale: the new code is not a
  plausibility limit and other readers of `isPlausibilityWarning` (validate) keep their meaning. Alternative: extend the plausibility list (rejected).
- Decision: instrument numbers 1-based in the value text, as the docs name instruments. Alternative: raw 0-127 (rejected: unlike the rest of the CLI).
