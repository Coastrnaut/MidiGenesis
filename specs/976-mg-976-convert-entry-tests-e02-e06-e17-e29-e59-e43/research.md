# Research: MG-976 conversion decisions

## R1. Test program form
- Decision: one C++ program per entry (`tests/r6/eNN/test_eNN.cpp`), RUNNER `mg_core_tests`, linked only to
  `mg_test_harness`; it runs `mg_evidence` and the residual file as subprocesses through `mgh::run`.
- Rationale: T1 allow-list (no entry analysis or statistics code in the oracle); HA convention; runs in the core build.
- Alternatives: cmake -P scripts (rejected: dozens of JSON field checks per entry are clumsy in CMake); linking the entry
  analysis in process (rejected: T1 round trip).

## R2. Run folders
- Decision: every case builds a fresh planted run folder with the MG-975 kit helper: steps.json (`mg.entry.steps/1`),
  recorded/call-NNNN.json copied from pinned fixtures, recorded/index.jsonl and manifest.json with the same run id.
  Planted variants are produced by the kit (unlisted, hash mismatch, other run id, missing, no manifest, extra call,
  reordered call, missing field, malformed output, wrong count).
- Rationale: row O10 and section 5.5 refusals need a real manifest; one helper avoids 41 hand-built folder layouts.
- Alternatives: committing whole run folders (rejected: duplicates fixtures and pins volatile manifest fields).

## R3. Real-shaped fixtures
- Decision: for each studio call kind an entry reads, capture one real output of the current studio on a D input
  (tests/fixtures/mgl/genres/*.mgl, tests/fixtures/album/*.mgl) with fixed clock and seed, register it in
  `tests/r6/r7/recorded-fixtures.json` with its argv, and pin its sha256 in the entry fixture manifest. Planted fixtures
  are derived from a real-shaped one by a single documented edit (condition 9 lesson: planted envelopes alone hid the
  `cadence_voice_separation` key mismatch).
- E17 reuses the committed `tests/r6/e17/fixtures/seams-01_ignition.json` unchanged.
- I intermediates (R6-004 note hashes, metric tables) are used only where the old test needed R6-004 shapes and never for a
  computed statistic in a fixture.

## R4. Constants set by the old tests
- Decision: overridable constants (contract describe) go into a `--test-overrides` file; the run is in test mode and the
  overrides are written into result and manifest as the migration contract states. Speed-only sets of non-overridable
  constants use the registered value. Behaviour-changing sets of non-overridable constants: a planted input where the
  contract reads one, otherwise residual Python reading the value through describe.
- Rationale: research B1 (single source of constants), clarification 4.

## R5. Old raise records (condition 5)
- Decision: the converted test asserts the new record (exit 5, technical-failure attempt, runner `not_run
  analysis_error:RuntimeError`) for one planted raise case per entry; the mutation run feeds the same planted input to the
  old oracle, which gives `not_run analysis_error:<PythonType>`; the comparison treats the type name as the one declared
  difference per entry.
- Rationale: no old analysis has an explicit raise; all are implicit KeyError/TypeError/OSError on studio output.

## R6. Dry runs (T4)
- Decision: `research.r6_eNN_dry_run` (E02, E06, E59, E43 new; E29 existing) runs `run_experiment.py ENN --root <planted>
  --dev-bin <dir>` as a subprocess, copies the old dry-run assertions exactly, registered only `if(TARGET midigenesis_ws)`
  (E06 also needs `midigenesis_ws_mcp`). E17 has none.
- Alternatives: keep the in-test skip (rejected: the brief's Qt guard rule; a skipped-but-passing test hides absence).

## R7. OK line and failure regex
- Decision: `mgh::Report` prints `FAIL <id>: <msg>` per failure and `r6_eNN: OK checks=<n>` only on zero failures; CTest
  keeps PASS_REGULAR_EXPRESSION `r6_eNN: OK` and adds FAIL_REGULAR_EXPRESSION `FAIL [A-Za-z0-9_.-]+:`; the residual
  subprocess must print `residual_eNN: OK` or the converted test fails.

## R8. Gaps against the migration specs (recorded for the lead, not fixed here)
- E43 not-overridable refusal: spec exit 7 `entry.refused.not_overridable`, wave1 code exit 5 `override_fixed`; the test
  asserts the merged contract.
- E02 FOLLOW HARMONY "not ablated" has no old assertion; added as a new exact check (describe ABLATIONS).
- E59 MG-895 composite parity has no old assertion; added as a new exact check on a pinned fixture pair.
- E29 "ties reported" pin: the result writes no tie count (research G4/L9); the converted test copies the old check.
- Keys never emitted on real output (E06 lock id/lock_id, promote semantic; E17 voice_separation, transition_counts;
  E29 evaluation.seams) are kept as optional with the old default and exercised only by planted fixtures.

## Decision 2026-12-08: planted run folders built at test time

- Decision: build each planted run folder in the C++ test (tests/harness/entry_run.h) rather than committing captured
  run folders. Rationale: the expected values stay hand-written beside the inputs that give them, no large fixture trees,
  and nothing is captured through the code under test. Alternative rejected: capturing the old Sim through
  tests/r6/runner/entry_sim.py into committed bundles (opaque provenance, thousands of files for E02).
