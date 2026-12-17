# MG-3606 plan

Extend `src/cli/suggest.cpp` only. Factor the start of single-title suggest into two helpers that both paths call: pair verification (read credit or take the supplied one, check, compile, byte-exact compare) and chart terms (analyzeChart with the pinned lead, five-onset check, known values). A batch row then calls the existing joint bounds and fixed-timing ceiling unchanged. Single-title output stays identical.

Add one Qt-free helper to `mg_core` analysis: `velocityPercentiles`, the P5/P95 rule already used by expression.velocity_range, now shared by the metric and the batch. Parse the CSV with the existing core CSV reader. Rows run sequentially; output order is the sorted id order, so the report is deterministic.

Tests: `cli.suggest_batch` (CMake script) on copies of the checked-in funk fixture: a MIDI row, a credit-only row, a no-leap lead row, a stale-digest row and a relative-path JSON list; parity with single-title suggest; byte-identical rerun; refusals for duplicate ids and an --out equal to an input. The private 200-title check runs locally and only its results are reported.
