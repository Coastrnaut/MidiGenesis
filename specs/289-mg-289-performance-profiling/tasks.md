# Tasks: MG-289 Performance profiling

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/profile-tool.md](contracts/profile-tool.md)

**Tests**: test-first (constitution V).

## Phase 1: Setup

- [X] T001 Register `profile_tool` (mg_core + psapi) and CTest entries `perf.selftest`, `perf.ceiling`, `perf.run_unknown_workload` (exit 2), `perf.baseline_refuses_overwrite` (exit 3), `perf.tight_refused_unoptimized` (Debug only, exit 2) and opt-in `perf.budget_tight` (`MIDIGENESIS_PERF_BUDGETS`, Release only, label `perf`) in an appended block of tests/CMakeLists.txt (FR-007, FR-008, FR-010)
- [X] T002 Record the red build in .autonomy/evidence/MG-289/red-phase-build.log (constitution V)

## Phase 2: Foundational

- [X] T003 Implement nearest-rank statistics ("p-th = sorted[ceil(p x n) - 1]"), the tier table and budget evaluation in tests/tools/profile_tool.cpp (FR-002, FR-007)
- [X] T004 Implement `selftest` with synthetic samples: known percentiles, within-budget and over-budget cases for both tiers, memory unknown handling (FR-008, SC-003)

## Phase 3: User Story 1 - Measured profile (P1)

- [X] T005 [US1] Implement the 10 workloads (`idle`, `compose_reference`, `compose_short`, `mgl_compile_reference`, `mgl_compile_corpus_song`, `metrics_baseline_reference`, `metrics_registry_reference`, `evolve_small`, `midi_roundtrip_reference`, `regression_library_hand_cases`) with untimed preparation and output hash + note count per run in tests/tools/profile_tool.cpp (FR-001)
- [X] T006 [US1] Implement `run` (warm-ups excluded, repetitions timed with a steady clock, identical-hash check, peak working set and peak private bytes) and `profile` (one child process per workload, JSON report with throughput and cost block) (FR-002..FR-005)

## Phase 4: User Story 2 - Stored baseline (P1)

- [X] T007 [US2] Implement `baseline` with machine block (CPU brand, logical processors, memory, OS build), build block (compiler version, configuration), revision, date, load note, adaptive repetitions (30/3, or 10/2 when a probe exceeds 1 s) and refusal of an existing file before measuring (FR-006)
- [X] T008 [US2] Measure the Release baseline on the development machine into docs/benchmarks/perf-baseline-v1.json (SC-001)

## Phase 5: User Story 3 - Non-flaky budgets (P1)

- [X] T009 [US3] Implement `check --tier ceiling|tight` against the baseline: per-workload `BUDGET` lines, missing baseline entry = failure, tight tier refused (exit 2) on unoptimized builds (FR-007, US3 AC1-4)
- [X] T010 [US3] Run the ceiling check in Debug and Release and the tight check in Release; record the Debug/Release ratio that justifies the Debug multiplier in .autonomy/evidence/MG-289/ (SC-002)

## Phase 6: User Story 4 - Not measured (P2)

- [X] T011 [US4] List provider orchestration and A6000 local inference as not measured (with reasons) in the baseline JSON and docs/performance.md (FR-009)

## Phase 7: Polish

- [X] T012 [P] Add the MG-289 section to docs/performance.md: method, statistic, tiers, measured table from the baseline, machine, load note, not measured, reproduce commands (FR-009, SC-004)
- [X] T013 [P] Add the MG-289 note (no new source) to docs/research/round2-musical-intelligence.md
- [X] T014 Run the native gate (Debug, Release, core-only) and commit evidence under .autonomy/evidence/MG-289/

## Dependencies

T001-T002 → T003-T004 → US1 (T005-T006) → US2 (T007-T008) → US3 (T009-T010) → US4 (T011) → T012-T014. T008 must use the final workload set; T012 quotes only T008 numbers.

## Implementation strategy

MVP = US1 profile output. Then the baseline, the budgets, honest scope, docs and gate.
