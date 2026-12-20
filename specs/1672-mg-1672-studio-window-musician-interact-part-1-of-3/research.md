# Research: New asks before replacing unsaved changes

- Decision: a replaceable decider returning 0/1/2. Rationale: same scheme as `setCloseDecider`, testable offscreen
  without driving a modal box. Alternative: reuse `askAboutUnsavedSong` (its box is not replaceable and its refusal
  texts speak of importing).
- Decision: Save goes through `saveCommand()`. Rationale: it already handles Save As for untitled songs and reports
  failures. Alternative: a new save path (duplicate logic).
