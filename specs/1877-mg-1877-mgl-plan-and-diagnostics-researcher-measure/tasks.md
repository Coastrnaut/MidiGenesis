# Tasks: Set sizes beside set-versus-set results (MG-1877)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/set-sizes.md
**Tests**: requested (cli.compare_states_n with a planted output without n).

## Phase 1: Setup

- [ ] T001 Write specs/1877-mg-1877-mgl-plan-and-diagnostics-researcher-measure/RESUME.md

## Phase 2: User Story 1 - each set's n beside the result (P1)

**Independent test**: auc and cliff over high (5 values) and low (3 values) show n_high 5, n_low 3.

- [ ] T002 [US1] In src/cli/studio/studio_stats.cpp (auc/cliff high-low branch) add `n_high` = values of `high` used and `n_low` = values of `low` used (integers >= 0, after non-numeric entries are dropped); the catalog entry stays unchanged
- [ ] T003 [P] [US1] In tests/r6/runner/test_stats_parity.py add the same `n_high`/`n_low` to the auc/cliff high-low oracle row
- [ ] T004 [US1] Update tests/r6/stats/r7/captures/association-auc.json with the two keys (the real host's result, -DWRITE=ON or by hand from the run)
- [ ] T005 [US1] Write tests/r6/stats/compare_states_n.cmake (both studio hosts: auc and cliff with 5 vs 3 values and one non-numeric entry dropped; empty low gives n_low 0; the planted copy without the counts must fail the same check) and register `cli.compare_states_n` in tests/cli/CMakeLists.txt; add its honesty entry in tests/r6/end_user_paths/honesty-reasons.json

## Phase 3: Polish

- [ ] T006 Build midigenesis_ws and midigenesis_studio_core; run `^cli\.(compare_states_n|r7_stats_association)$` and the honesty and interface-index checks; record evidence/run.md (AC-2 evidence included); remove RESUME.md

## Dependencies and strategy

T001 first; T002 then T004; T003 [P] beside T002; T005 after T002; T006 last. MVP is the whole story (one story).
