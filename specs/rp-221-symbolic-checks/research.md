# Research: Symbolic checks (RP-221)

- **D1 Scope.** Decision: event-level and score-level checks only; acoustic checks (silence, clipping, onset detection)
  stay product QA under MG-1090 (OPP-21). Rationale: steer12-6 §5 item 13; renderer checks add little to symbolic
  claims (§4 Q7).
- **D2 Check set.** Decision: S01-S12 as in the spec Clarifications. Rationale: rule-checkable errors that the
  assertion outline's C05 answer names (bar durations, out-of-key accidentals, large leaps) plus event-stream
  integrity and lock preservation. Alternatives: a harmony-quality score (rejected: not a rule check).
- **D3 Declared inputs.** Decision: S09-S11 apply only where the song declares a range, a scale-only role or a leap
  limit; otherwise `not_applicable`. Rationale: no thresholds invented by research.
- **D4 Fixtures.** Decision: 480 ticks per quarter, 4/4, 120 bpm unless stated; each pass and fail differ by exactly
  the planted property. Rationale: one-property contrasts make a mislabel unambiguous.
- **D5 Executors.** Decision: bind each check to a released command or metric before the commit; none means
  `not_run (no executor)`. Rationale: research writes no checker code (research does not implement).
- **D6 Overlap.** Decision: S01-S08 overlap E07's export event classes and S12 overlaps lock tests; results here never
  replace a registered result.
