# Research: MG-782

- **Decision**: catalog discovery of `lab rank` and an adapter verified on the frozen build. **Rationale**: same
  pattern as E14 (MG-777) for a command that arrives with a predecessor (MG-720). **Alternative**: wait for MG-720
  (rejected: schedule rule 1 pre-builds now).
- **Decision**: pass value per pool from `studio adherence` (plan-level). **Rationale**: E11's weight census says the
  pass value is the same for every candidate of a pool. **Alternative**: per-candidate realisation and scoring
  (used only if the ranking entries carry `pass`).
- **Decision**: Kendall tau computed in the analysis (tau-b, ties handled) with the standard library. **Rationale**: a
  point value per pool, no inference.
- **Decision**: random-ranking expectation of the composite top-3 non-dominated share = 3 x (non-dominated count / 32).
- **Basis**: Deb et al. 2002 (NSGA-II) for Pareto non-domination; Miettinen 1999 for Chebyshev scalarising; no new
  source registered (E11 is a census of existing rankers).
