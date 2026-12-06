# Research: MG-798 (E41)

Measured on the slot build 2026-12-06 (`midigenesis_ws studio validity metamorphic ... --json`).

- Decision: one metric census call at 1,000 cases. Rationale: the command checks all 117 non-audio metrics x 9
  relations (1,053 pairs) per call; `--cases` accepts 1..10,000; 100 cases took 13 s. Alternative: per-relation calls
  (same pairs, more calls).
- Decision: pair state from the run row: violated when `violations` > 0; held when `violations` == 0 and `passed` > 0;
  otherwise unchecked (all cases unknown, inapplicable or not checkable). Rationale: Q2, inapplicable never a pass.
- Decision: canary through `--component canary` (default relation transpose). Measured: outcome `violations` with one
  violating pair (`canary.mean_pitch`, transpose), so the harness detects violations.
- Decision: engine, analyzer and export verdicts from tests/r6/metamorphic/{engines,analyzers,export}/verdicts.json.
  Rationale: MG-715 suites are C++ test programs (no studio command); CTest checks the recorded tables equal the
  computed ones. Measured: engines 584 rows (547 holds, 30 not_declared, 7 fails), analyzers 10 holds, export 4 holds.
  The 7 recorded engine fails make the current outcome contrary; that is the honest reading of the entry.
- Decision: only a non-empty `skipped` list voids the census. Rationale: the product labels a census `incomplete`
  whenever any pair is unchecked (measured: 81 unchecked pairs at 100 cases), which is a reported count, not a
  missing part of the census.
