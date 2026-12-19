# Research: MG-3756

- Decision: opt-in statement `ARRANGE ENERGY`. Rationale: every pinned compile stays byte-identical. Alternatives: change
  ENERGY for all plans (breaks every corpus pin; rejected); a CLI flag only (the plan text would not say it; rejected).
- Decision: reuse `thinByDensity` for the energy thinning. Rationale: one thinning rule in the compiler; Music's finding
  asks for density, not a new rhythm. Alternative: regenerate with another engine (engine-dependent; rejected).
- Decision: readout on the compiled score, neighbouring pairs. Rationale: shows what was made; Music compares verse and
  chorus that follow each other. Alternative: all pairs (n^2 noise; rejected).
- Decision: the readout is never scored. Rationale: owner rule against gaming CHART terms (decision 271 and the velocity
  lesson); a guard test enforces it.
