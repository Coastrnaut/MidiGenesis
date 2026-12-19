# Research: MG-3756

- Decision: opt-in statement `ARRANGE ENERGY`. Rationale: every pinned compile stays byte-identical. Alternatives: change
  ENERGY for all plans (breaks every corpus pin; rejected); a CLI flag only (the plan text would not say it; rejected).
- Decision: thin onsets with the DENSITY selection rule applied to distinct note starts. Rationale: one selection rule in
  the compiler; Music's finding asks for fewer onsets, not a new rhythm, and thinning single notes (`thinByDensity`) would
  only remove chord tones of a comping part and leave its onsets alone (seen on the first build). Alternative: regenerate
  with another engine (engine-dependent; rejected).
- Decision: readout on the compiled score, neighbouring pairs. Rationale: shows what was made; Music compares verse and
  chorus that follow each other. Alternative: all pairs (n^2 noise; rejected).
- Decision: the readout is never scored. Rationale: owner rule against gaming CHART terms (decision 271 and the velocity
  lesson); a guard test enforces it.
