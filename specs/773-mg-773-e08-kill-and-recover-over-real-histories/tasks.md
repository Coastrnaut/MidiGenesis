# Tasks: E08 kill-and-recover over real histories (MG-773)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e08-histories.md
**Tests**: requested (spec SC-004: `research.r6_e08`).

## Phase 1: Setup

- [X] T001 Register `research.r6_e08` (add e08 to the foreach in tests/r6/experiments.cmake), add test_e08.py to tests/r6/end_user_paths/honesty-reasons.json and an E08 row to scripts/experiments/README.md (tests/r6/e08/ is already allowed in tools/repo_check/checks/no_python_tooling.cpp)

## Phase 2: Foundational

- [X] T002 Add `Context.setup_project(config, folder, title)` to scripts/experiments/run_experiment.py: runs `midigenesis_ws create DIR --title T --json` (the catalog's `{project}` setup step) from the configuration's folder, records an attempt of kind `setup`, returns the exit code; keep the runner's own tests green (superseded at the merge of main by the runner's `workspace_import`, see T011)
- [X] T003 Write the history script of contracts/e08-histories.md (seeds, first commit, 4 steps "commit | branch_commit | merge", stopped step, calibration seeds) in scripts/experiments/e08/analysis.py

## Phase 3: User Story 1 - loss count (P1)

**Independent test**: research.r6_e08 on a simulated CLI: no loss -> support with p = 0.99^n and rule of three 3/n;
planted loss -> contrary and listed; missing command -> not_estimable.

- [X] T004 [US1] Write the US1 checks in tests/r6/e08/test_e08.py with labelled stand-ins for `binomial_exact` and `rule_of_three` while MG-721 is not on main
- [X] T005 [US1] Implement discover, run_step, calibration, the stop (timeout uniform(0, d)), recovery reads, loss classification and the primary (Wilson, binomial_exact p_less against 0.01, rule of three, MDE) with the outcome order in scripts/experiments/e08/analysis.py

## Phase 4: User Story 2 - recovery time and partial writes (P2)

**Independent test**: research.r6_e08: a half-present write -> undetected partial write listed; a refused reopen ->
detected and its accepted revisions lost.

- [X] T006 [US2] Write the US2 checks (partial states, refused reopen, missed kills, histories.json) in tests/r6/e08/test_e08.py
- [X] T007 [US2] Implement recovery time (median, 95th percentile), partial-write states and rate, missed-kill share and histories.json in scripts/experiments/e08/analysis.py

## Phase 5: Polish

- [X] T008 Bounded real run on the slot's binaries (6 histories after 3 calibration histories; never of record) and the runner dry run of the real entry expecting `not_run: method_not_validated` while scripts/experiments/validated_methods.json is absent, in tests/r6/e08/test_e08.py
- [ ] T009 Build and run `ctest --preset agent-ninja-release -R "^(research\.r6_e08)$"` plus the runner tests and governance checks through the build token
- [ ] T010 Run of record (OPEN until MG-769 and MG-721): `python -I scripts/experiments/run_experiment.py E08` on the R6-230 evidence build -> docs/lab/engineering/rounds/round6/results/E-08/

## Dependencies

T001 -> T002 -> T003 -> T004/T005 (US1) -> T006/T007 (US2) -> T008 -> T009; T010 after MG-769 and MG-721.
MVP: US1.
