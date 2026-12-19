# Research: Performance curve proposals (MG-2171)

- Decision: express curves as plan revisions (TEMPO points and PATCH cc directives). Rationale: the expression
  specialist's proposals already are plan revisions dry-run through the compiler, so locks, staging and approval are
  reused; MGL already has positioned TEMPO statements and the `cc` directive (MG-155). Alternative: direct score edits
  through a note patch; rejected (note patches carry no tempo or controllers).
- Decision: whole-BPM points. Rationale: readable MGL, exact round trip; a 20% ritardando over 8 beats gives 8 distinct
  values from 100 BPM.
- Decision: pedal per bar. Rationale: simple, predictable default; per-chord pedalling is a later refinement.
- Decision: controller 11 (expression) for the swell. Rationale: the General MIDI expression controller, independent
  of the channel volume (7) a mix may set.
