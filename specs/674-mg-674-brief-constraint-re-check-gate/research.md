# Research: Brief-constraint re-check gate (MG-674)

- Decision: measure before/after with the MG-668 instrument's score check, brief targets in the plan's place.
  Rationale: one set of field rules (plan prompt: "through the R6-007 adherence API"); no second checker.
  Alternative: a new comparison of raw fields - would drift from the instrument's tolerances.
- Decision: protect only fields satisfied before the revision (C06-R2 wording "previously satisfied").
  Alternative: refuse any unsatisfied field after - would block revisions of songs that never met the brief.
- Decision: reuse the Round 5 divergence records (c6c4fc05) and add decisions with a source.
  Alternative: a new conflict record - would duplicate item 11b.
- Decision: CLI flag deferred to the studio song commands (MG-696). Rationale: those commands do not exist yet.
