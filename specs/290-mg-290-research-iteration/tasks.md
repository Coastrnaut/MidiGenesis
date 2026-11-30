# Tasks: MG-290 Research iteration

**Input**: Design documents from `specs/290-mg-290-research-iteration/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required (constitution V, test-first). Story order: US2 fix first (it changes the evidence US1/US3 read).

## Phase 1: Setup

- [X] T001 Record and verify the new register entry S120 in docs/research/sources.json and docs/research/source-register.md; `python -I scripts/research_check.py` passes (research.md source review)

## Phase 2: Foundational (red phase)

- [X] T002 Write the Qt-free check tests/tools/planner_forms_check.cpp per contracts/research-backlog-cli.md (every genre profile form resolves; inline form sections equal `gen::parseForm`; `ai::planFromConstraints` succeeds per profile with bars summing to the form; named historical templates unchanged; `intro:0` -> `gen.bad_form`; `no_such_form` -> `gen.unknown_form`) and register `core.planner_inline_forms` in tests/CMakeLists.txt (FR-001, FR-002, FR-003)
- [X] T003 Build Release and run `core.planner_inline_forms` before the fix; save the failing output to .autonomy/evidence/MG-290/red-phase-build.log (FR-003)

## Phase 3: User Story 2 - Fix the inline-form planner defect (P1)

**Goal**: planner succeeds for presets with inline forms. **Independent test**: `core.planner_inline_forms` passes.

- [X] T004 [US2] In src/generators/rhythm_arrangement.cpp make `formTemplate` return `parseForm(name)` when `name` contains `:`; document it in include/midigenesis/generators/generators.h (FR-001)
- [X] T005 [US2] Run `core.planner_inline_forms`, `core.regression_library`, `benchmark.round1_baseline`, `core.metric_baseline` and the arrangement/song unit tests; record that historical fixtures are unchanged (FR-002, FR-010)
- [X] T006 [US2] Regenerate docs/benchmarks/round2-comparative-tuning.json with `compare_tool run --repo . --out ...` (tuning set, seeds 2026,7,99, budget 24, 10 000 resamples; holdout never read) and confirm `benchmark.comparative_report` passes (FR-007)
- [X] T007 [US2] Regenerate docs/metrics/validity-study.json with `validity_tool run . --out ...` and confirm `metrics.validity_report` passes (FR-007)

## Phase 4: User Story 1 - Tracked research backlog (P1)

**Goal**: machine-readable, checked backlog. **Independent test**: `governance.research_backlog` passes, negatives rejected.

- [X] T008 [P] [US1] Write tests/scripts/test_research_backlog.py negative cases: missing counterevidence, missing evidence path, unresolvable JSON pointer, unregistered source id, unknown status, `fixed` without `iteration`, tampered "after" value (FR-006, SC-004)
- [X] T009 [US1] Implement scripts/research_backlog.py `check` and `extract` per contracts/research-backlog-cli.md and data-model.md (statuses exactly `open`, `fixed`, `reported`, `owner-blocked`, `rejected`; scopes `in-scope`, `needs-off-limits-module`, `owner-blocked`; priorities `P1`..`P3`; `data` exactly `tuning set only; no holdout; no human data`) (FR-004, FR-006, FR-008)
- [X] T010 [US1] Write docs/research/round2-backlog.json with one item per recorded finding (inline-form failure, chord map, O3 vs H2, O3 unknown on reference pieces, O4/O5/leap-recovery known-groups failures, leap-recovery and accent-alignment gaming, fitness overlap with O5, unstable O1/O4/O5 rankings, blocked arms/human study), each with hypothesis, evidence, counterevidence, planned change, status, next experiment, sources (FR-004, FR-005, SC-001)
- [X] T011 [US1] Register `governance.research_backlog` and `governance.research_backlog_negative` in tests/CMakeLists.txt (FR-006)

## Phase 5: User Story 3 - Before/after deltas and next experiments (P2)

**Goal**: honest iteration record. **Independent test**: `check` verifies after values (and before values from `2b960d1`).

- [X] T012 [US3] Run `research_backlog.py extract --before 2b960d1` to fill iteration IT-1 in docs/research/round2-backlog.json; `check` reports 0 mismatches (FR-008, SC-003)
- [X] T013 [US3] Write docs/research/round2-iteration-1.md: claims with counterevidence, before/after tables, reported-not-fixed chord-map defect with module, next experiments, statement that no holdout and no human data were used (FR-009)
- [X] T014 [US3] Add "Updated by MG-290" sections to docs/benchmarks/round2-comparative-tuning.md and docs/metrics/validity-study.md and a pointer in docs/research/round2-musical-intelligence.md (FR-007, FR-009)

## Phase 6: Polish

- [X] T015 Verify: configure, Debug and Release builds (-j 16, /W4 /WX), Release ctest `-R "core.planner_inline_forms|benchmark|metrics|protocol|governance"`, core-only build and `core` tests; save to .autonomy/evidence/MG-290/feature-check.log
- [X] T016 Commit `feat(mg-290): ...` with evidence (no attribution trailers)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T012; T008 [P] with T004..T007; T009 -> T010 -> T011 -> T012 -> T013 -> T014 -> T015 -> T016.

## Parallel examples

- T008 (negative test script) can be written while the benchmark re-run (T006) executes.

## Implementation strategy

MVP = US2 fix with green test and regenerated reports; then the backlog (US1) and the iteration record/report (US3).
