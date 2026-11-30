# Tasks: MG-286 Comparative benchmark

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/comparative-benchmark-api.md](contracts/comparative-benchmark-api.md)

Test-first: tests are written before the implementation and a red build log is recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-286`); confirm MG-285 `mg::stats` is available in include/midigenesis/analysis/paired_stats.h

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/unit/test_comparative_benchmark.cpp` (prompt loading negatives on temp files, arm mapping, equal budgets, unknown exclusion, blocked arms, determinism, report recompute); no test reads docs/protocol/prompts/holdout.json (FR-006, FR-010)
- [X] T003 Declare the API in `include/midigenesis/evolution/comparative_benchmark.h`; add `compare_tool` and CTests `benchmark.comparative_reduced`, `benchmark.comparative_report` in `tests/CMakeLists.txt`; record `.autonomy/evidence/MG-286/red-phase-build.log`

## Phase 3: User Story 1 - Offline arms, paired scores (P1)

**Independent test**: reduced run byte-identical; every cell has O1..O5 or unknown; equal critique budgets.

- [X] T004 [US1] Implement prompt-set loading with hash-before-parse and modes in `src/evolution/comparative_benchmark.cpp` (FR-006)
- [X] T005 [US1] Implement arms A0, A2 ("plan -> MGL migration 0 -> 1 -> MGL compiler"), A1 and A3 (offline critique, `critiqueGuidedSearch`, budget 24, fitness = mean of melody.leap_recovery, interval.gap_fill, harmony.chord_tone_ratio, rhythm.accent_alignment) in `src/evolution/comparative_benchmark.cpp` (FR-001, FR-002, FR-011, FR-012)
- [X] T006 [US1] Implement cells (O1..O5, MIDI hash, evaluations, ms, cost 0), comparisons with `mg::stats`, unknown pairs excluded and counted, 12-cell Holm family, `reportToJson`, `timingToJson`, `recomputeComparisons` (FR-003, FR-004, FR-007, FR-008)
- [X] T007 [US1] Implement `tests/tools/compare_tool.cpp` (`run`, `check`, `final-evaluation`) (FR-009)

## Phase 4: User Story 2 - Blocked real-model arms (P1)

- [X] T008 [US2] Implement `blockedArms()` (local LLM, Claude direct MGL, Claude tools, A4) with reasons and no values; A4 comparison "not run" with p = 1 in the family (FR-005)

## Phase 5: User Story 3 - Sealed held-out procedure (P2)

- [X] T009 [US3] `compare_tool final-evaluation` requires `--confirm-sealed-run`, the frozen preregistration's holdout hash, and set "holdout"; documented in `docs/benchmarks/round2-comparative-tuning.md`; never run here (FR-006)

## Phase 6: Polish

- [X] T010 Run the full tuning benchmark in Release and commit `docs/benchmarks/round2-comparative-tuning.json` and `.md` (SC-001)
- [X] T011 [P] Add the MG-285/MG-286 step to `tests/core_standalone/evaluation_check.cpp`
- [X] T012 [P] Add the MG-286 note to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` and `python -I scripts/protocol_check.py check`
- [X] T013 Build Debug/Release, targeted Release ctest, core-only preset; save `.autonomy/evidence/MG-286/feature-check.log`

## Dependencies

T001 -> T002, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010; T011, T012 parallel; T013 last.

## Parallel example

T011 and T012 touch different files.

## Implementation strategy

MVP = US1 (offline arms with paired scores), then the blocked-arm record and the sealed final-evaluation mode.

## Phase 7: Convergence

- [X] T014 Compare the reduced report produced by the Debug and Release compare_tool builds byte for byte and record it in .autonomy/evidence/MG-286/feature-check.log per FR-008 (partial)
- [X] T015 Update specs/286-mg-286-comparative-benchmark/contracts/comparative-benchmark-api.md: recomputation is reportFromJson + computeComparisons per plan: contract (partial)
- [X] T016 Document the BenchConfig arms subset, compare_tool --arms and engine-exception capture (failed cells with error) in the contract per Spec Edge Cases (unrequested)
