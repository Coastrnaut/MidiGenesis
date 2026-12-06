# Implementation Plan: E14 mocked provider fault grid

**Branch**: `feat/mg-776-786-evidence-pipeline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

## Summary

A stdlib analysis `scripts/experiments/e14/analysis.py`, run by the R6-002 runner (`python -I
scripts/experiments/run_experiment.py E14`), writes one `mg.fault_schedule` v1 file (R6-032) per fault, finds the
provider-capable command in the `midigenesis_ws studio --help --json` catalog (R6-062) and runs each of the 21 cells
(7 faults x 3 retry policies) once plus 10 determinism repeats through `midigenesis_ws studio ... --provider
mock:<schedule>`. Each observation (exit, terminal state, provider label, provider-call count) is compared with the
expected-state table frozen in [contracts/e14-grid.md](contracts/e14-grid.md). On this build no catalogued command
reaches a provider (MG-685 adds it), so the dry run ends `not_estimable` with all 21 cells in the coverage table.
The research test `research.r6_e14` runs the classification on planted observations and the entry on a planted root.

## Technical Context

**Language/Version**: Python 3 (`python -I`, standard library only)
**Primary Dependencies**: scripts/experiments/run_experiment.py (R6-002), the R6-032 fault schedule format
(MG-656, specs/656-.../contracts/fault-schedule.md), `midigenesis_ws studio` (R6-061) and its catalog (R6-062)
**Storage**: docs/lab/engineering/rounds/round6/results/E-14/ (registered) or out/r6-dry/E-14 (dry); schedules in the
run's output folder
**Testing**: CTest `research.r6_e14` (tests/r6/e14/test_e14.py, registered in tests/r6/experiments.cmake)
**Target Platform**: native Windows x64
**Project Type**: experiment (kind experiment, cost offline)
**Performance Goals**: the test under 300 s; the registered run 21 x 11 studio calls
**Constraints**: mock provider only; zero outbound connections; 0 USD; census (no interval, no p); no src/ change
**Scale/Scope**: one analysis module, one test, one contract table

## Constitution Check

- I toolchain: stdlib Python in the experiment pipeline only (owner rule); no C++ or CMake beyond test
  registration. PASS
- II offline, deterministic: mock provider only, deterministic schedules, sorted output. PASS
- III integrations: no real provider; mocks never count as real models (every figure labelled mock); no silent
  switch, no resend of uncertain requests is exactly what is measured. PASS
- IV MIDI correctness: not touched. PASS
- V test-first: the test is written before the analysis. PASS
- VI honest quality: falsifier mapped to `contrary`; an unobservable cell gives `not_estimable` with coverage; nothing
  guessed. PASS
- VII provenance/privacy: no prompt or reply text in the result; schedules hold fault parameters only. PASS

## Registered analysis (from E14, unchanged)

Descriptive census of a frozen set checked against an invariant frozen in the entry: 21 distinct cells, n = 21 (not
repeats); each cell also run 10 times as a separate determinism check (identical outcome required), reported
separately and never counted as extra trials. No inferential test, no interval; any single violation fails the check.
Primary: fraction of cells ending in the documented terminal state. Secondaries: silent switches (expected 0),
automatic resends of uncertain requests (expected 0), budget left reserved, RT-C12-2 (more than 10% of normally ended
replies fail the requested-form completion check: upheld). Support predicate: documented_terminal_state_share == 1.0
and silent_switches == 0 and automatic_resends == 0. Falsifier: any silent switch, automatic resend of an uncertain
request or undocumented terminal state. Exclusions: only crash with recorded exit code and timeout, counted and listed
in attempts.jsonl.

## Design

- Grid: faults timeout, rate_limited (429, retry_after_ms 0), server_error (503), malformed_output, refusal,
  truncated_stream, uncertain_delivery; policies none, rate_limit_only, resilient. One schedule per fault with the
  fault on call 1 (`{"format":"mg.fault_schedule","version":1,"id":"e14-<fault>","faults":[{"call":1,...}]}`).
- Command discovery (adapter, verified on the frozen build): the first catalog command whose examples carry
  `--provider` or whose params_schema has a `provider` property; the policy parameter is a params_schema property or
  example option named `retry_policy`/`--retry-policy`. Placeholders `{song}` and `{outdir}` take the first
  tests/fixtures/r6/main song and the cell's output folder. No provider command -> `not_estimable`, every cell
  listed `no_provider_command`; no policy parameter -> every cell listed `no_policy_parameter`.
- Observation: exit code; terminal state, provider label and provider-call count read from the envelope by key
  (`terminal_state`, `provider_class`, `provider_calls`; the first occurrence anywhere in the envelope). A missing key
  makes the cell `unobservable:<key>`; nothing is inferred.
- Classification per cell: documented = exit, state and calls equal the contract row and label is `mock`; silent
  switch = label not `mock`; automatic resend = more than 1 provider call in any cell whose fault is not auto-resendable (every row except
  rate_limited; under the owner rule timeout, server_error and truncated_stream are uncertain too; research review
  2026-12-05); determinism =
  the 10 repeats give the first observation exactly.
- Outcome: `not_estimable` (coverage: one row per cell with its status) when any cell is unobserved; else `contrary`
  on any violation (cells named); else `support`. `null` is not used (the entry has no null rule).
- Primary block: estimate = documented share over 21 cells; mde "not_applicable: census of a frozen set"; cells table.
  Secondaries: silent_switches, automatic_resends, determinism {cells_checked, nondeterministic[]}, policy_columns
  (states that the resilient and rate_limit_only columns are identical by design: they differ only in backoff and
  limits), budget_reserved
  (key `budget_reserved` when present, else "not observable"), rt_c12_2 (key `form_check` on normally ended cells when
  present, else "not observable"), exclusions.

## Files

scripts/experiments/e14/analysis.py, tests/r6/e14/test_e14.py (uses tests/r6/runner/entry_plant.py),
tests/r6/experiments.cmake, scripts/experiments/README.md (row).

## Known issues

- The provider command (MG-685) is not on this build: the adapter is checked against it in the frozen-build run after
  MG-769; a key or option name that differs is recorded there as a deviation in deviations.md, never silently mapped.
