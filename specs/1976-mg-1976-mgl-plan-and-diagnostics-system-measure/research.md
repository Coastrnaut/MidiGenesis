# Research: MG-1976

- Existing: MG-3793 `lint.engine.precondition` (opt-in engine cells; CLI `--lint` and MCP `mgl.lint` ask for it) already
  finds in-context refusals by compiling with fallback; MG-3789 gives song-situation limits (`measureEngineLimits(reg, s,
  LimitSituation::Song)`, include/midigenesis/generators/engine_limits.h).
- Decision: compute the cause in the compile behind `CompileOptions::classifyRefusals`. Rationale: only the compile has
  the cell's StrategyInput (chords, bars, register, params, seed). Alternative rejected: rebuilding the input in lint
  (duplicates compiler logic, drifts).
- Decision: two classification runs (longer; fixture chords). Rationale: separates the two named causes with a bounded cost.
- Planted engine and chords: chosen at implementation; recorded here with the refusal codes.

## Implementation notes (MG-1976 implement)

- Planted engines (T001), measured with `midigenesis mgl validate --lint` on the built catalogue:
  - Section length: `expect_leap_compensation` (lead; song-situation minimum 3 bars in engine-limits.md). It refuses a
    1- and 2-bar section with `expect.infeasible` ("fewer than two compensated leaps fit the span") and plays 3 and 4
    bars. Fixtures: tests/fixtures/mgl/mg1976/short_section.mgl (2 bars), fixed_section.mgl (3 bars).
  - Chords: `beam_search_melody` (lead; song minimum 1 bar). In C major over `C# | F# | B | E` it refuses with
    `search.infeasible`; over `C | F | G | C` it plays. Fixtures: hostile_chords.mgl, fixed_chords.mgl (4 bars each).
- The chords run re-spells the song situation's I-V-vi-IV loop in the cell's own key (theory::romanToChord on the
  cell's key), one chord per bar from the cell's start bar, so a cell in another key is not refused for a key clash the
  plan never wrote. Recorded as a reversible implementation choice.
