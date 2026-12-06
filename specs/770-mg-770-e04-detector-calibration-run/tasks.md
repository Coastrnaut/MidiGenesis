# Tasks: E04 detector calibration run (MG-770)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e04-cases.md
**Tests**: requested (spec SC-005: `research.r6_e04`).

## Phase 1: Setup

- [X] T001 Register `research.r6_e04` (add e04 to the foreach in tests/r6/experiments.cmake), add test_e04.py to tests/r6/end_user_paths/honesty-reasons.json and an E04 row to scripts/experiments/README.md (tests/r6/e04/ is already allowed in tools/repo_check/checks/no_python_tooling.cpp)

## Phase 2: Foundational

- [X] T002 Write the case generator, RELATED_BY_CONSTRUCTION (source research/paper 2f4ad7b85), folds and negative selection rules of contracts/e04-cases.md in scripts/experiments/e04/analysis.py

## Phase 3: User Story 1 - motif-finder recall (P1)

**Independent test**: research.r6_e04 on a simulated CLI: all found -> support; one type missed -> falsifier named;
missing command -> not_estimable.

- [X] T003 [US1] Write the simulated-CLI checks for US1 (support, falsifier, not_estimable, equal-recall p rule) in tests/r6/e04/test_e04.py with a labelled `cluster_mean_t` stand-in while MG-721 is not on main
- [X] T004 [US1] Implement discover, plant, detect (match/occurrence pairing, "detected" rule, case score), per-song recall and the primary (cluster_mean_t p_greater against 0.8, equal-recall limit, song-cluster bootstrap interval, MDE) in scripts/experiments/e04/analysis.py

## Phase 4: User Story 2 - secondaries (P2)

**Independent test**: research.r6_e04: a planted flag on main-02/main-03 is absent from primary_view and named;
missing MG-286 source -> source c not_estimable; separating scores -> AUC 1.

- [X] T005 [US2] Write the US2 checks (related-pair views, missing source c, AUC, calibrated threshold, cases.json) in tests/r6/e04/test_e04.py
- [X] T006 [US2] Implement the screen, the negatives of sources a, b, c (corpus loader), FP rates in two views (Wilson), recall by transform, AUC with song-cluster bootstrap (both views), calibrated threshold and cases.json in scripts/experiments/e04/analysis.py

## Phase 5: Polish

- [X] T007 Bounded real run on the slot's binaries (2 songs, 2 transforms, levels 1..2; never of record) and a dry run of the real entry through the runner expecting `not_run: method_not_validated` while scripts/experiments/validated_methods.json is absent, in tests/r6/e04/test_e04.py
- [X] T008 Build and run `ctest --preset agent-ninja-release -R "^(research\.r6_e04)$"` plus the governance checks; record findings (fragment matches on unrelated songs, research.md R2) in specs/770-mg-770-e04-detector-calibration-run/research.md
- [ ] T009 Run of record (OPEN until MG-769 and MG-721): `python -I scripts/experiments/run_experiment.py E04` on the R6-230 evidence build -> docs/lab/engineering/rounds/round6/results/E-04/

## Dependencies

T001 -> T002 -> T003/T004 (US1) -> T005/T006 (US2) -> T007 -> T008; T009 after MG-769 and MG-721.
Parallel: T003 and T004 touch different files; so do T005 and T006. MVP: US1.

## Phase 6: Convergence

- [ ] T010 Pair `matches[i]` with `report.occurrences[i]` by bar and source flag in scripts/experiments/e04/analysis.py per plan: Design 3 (partial)
