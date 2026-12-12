# Research: MG-1263

- Decision: new opt-in parameter, not a change to `density`. Rationale: fractional `density` is pinned in historical
  plans and fixtures (MG-621 mismatch item 15) and tests (r6_param_integrity US3-8, chord_aware_engines_check). Rejected:
  making `density` continuous (moves pinned hashes, breaks the mgl.sem.param_truncated census sample).
- Decision: Bresenham spread over beats. Rationale: integer ticks, even spread, deterministic; strictly more grid
  positions for a larger level whenever the phrase has enough beats. Rejected: random per-beat choice (consumes RNG,
  not monotone).
- Decision: X3 mapping 1 + 3L. Rationale: reproduces the paper's level-to-range mapping exactly so the X3 comparison
  becomes meaningful.
