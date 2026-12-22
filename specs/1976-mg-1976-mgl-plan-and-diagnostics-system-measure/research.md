# Research: MG-1976

- Existing: MG-3793 `lint.engine.precondition` (opt-in engine cells; CLI `--lint` and MCP `mgl.lint` ask for it) already
  finds in-context refusals by compiling with fallback; MG-3789 gives song-situation limits (`measureEngineLimits(reg, s,
  LimitSituation::Song)`, include/midigenesis/generators/engine_limits.h).
- Decision: compute the cause in the compile behind `CompileOptions::classifyRefusals`. Rationale: only the compile has
  the cell's StrategyInput (chords, bars, register, params, seed). Alternative rejected: rebuilding the input in lint
  (duplicates compiler logic, drifts).
- Decision: two classification runs (longer; fixture chords). Rationale: separates the two named causes with a bounded cost.
- Planted engine and chords: chosen at implementation; recorded here with the refusal codes.
