# Research: MG-1438

- Decision: expose the busiest-bar denominator from buildEvaluationView instead of recomputing it in arrange.
  Rationale: one formula (MG-276); a second copy could drift. Alternatives: recompute raw energy in energy_curve.cpp; rejected.
- Decision: inspection is a pure function of the built curve. Rationale: the panel already holds the curve; no second
  measurement pass. Alternatives: rebuild from the song; unnecessary.
- Decision: no CLI surface (clarification 1). Rationale: AC names the energy-curve screen.
- Decision: the GUI shows the inspection in a label under the selector. Rationale: smallest change; the label is read by
  screen readers (accessible description) and by the offscreen test.
