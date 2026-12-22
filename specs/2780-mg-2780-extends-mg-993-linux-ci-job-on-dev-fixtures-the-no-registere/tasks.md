# Tasks: MG-2780 the separate macOS CI workflow (extends MG-993)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/workflow-separation-check.md, quickstart.md
**Tests**: the feature is two tests; planted trees are built inside them. AC-2 and AC-4 are out of scope (spec Scope).

## Phase 1: Setup

- [ ] T001 Write specs/2780-mg-2780-extends-mg-993-linux-ci-job-on-dev-fixtures-the-no-registere/RESUME.md with the base (`.github/` unchanged; macos-ci jobs compile, core, qt on macos-26 and qt-retry on ubuntu-latest)

## Phase 2: Foundational

- [ ] T002 Write tests/governance/portability/ci_workflow_separation_test.cmake: first line `cmake_minimum_required(VERSION 3.25)`; usage check of ROOT, WORK, PART (`ac01` or `ac03`); a reader `_jobs(<file> <prefix>)` that sets `<prefix>_name` (top-level `name:`), `<prefix>_ids`, and per job `<prefix>_<id>_runs` (the `runs-on:` label, or `UNREADABLE` for an expression), `<prefix>_<id>_build` (a non-comment line holds the word `cmake` or `ctest` followed by a space or line end), `<prefix>_<id>_calls` (a `uses: ./.github/workflows/` line), and `<prefix>_presets` (any `--preset macos-` in non-comment text); copies `<ROOT>/.github/workflows` into `<WORK>/real` and judges a workflows folder with `_judge(<dir> <out_reason> <out_detail>)`

## Phase 3: User Story 1 - macOS CI stays its own workflow (P1)

- [ ] T003 [US1] Implement the ac01 rule: macos-ci.yml present; `name: macos-ci`; every build job on a label starting `macos-`; no job runs-on `UNREADABLE`; no `uses: ./.github/workflows/` call
- [ ] T004 [US1] Build the 4 ac01 planted trees under WORK: macos-ci.yml removed (MG-993 passed state), `name: mac`, job `core` on `ubuntu-latest`, `qt-retry` with a `uses: ./.github/workflows/linux-ci.yml` line; each refused, else `FAIL ac01: planted '<label>' was accepted`; print `backlog.r8_507.ac01: OK (macos-ci build jobs on macOS runners: <ids>; control jobs: <ids>, 4 planted refused)`

## Phase 4: User Story 2 - other workflows stay free of macOS work (P1)

- [ ] T005 [US2] Implement the ac03 rule: no job in windows-ci.yml or linux-ci.yml on a `macos-` label; no `--preset macos-` in them; every `*.yml`/`*.yaml` under the folder has a unique `name:` equal to its file stem
- [ ] T006 [US2] Build the 3 ac03 planted trees: linux-ci.yml gains a job `mac` on `macos-26` running `cmake --build` (MG-993 passed shape), windows-ci.yml gains `cmake --preset macos-appleclang`, linux-ci.yml `name: windows-ci`; each refused; print `backlog.r8_507.ac03: OK (<n> workflows named by file: <names>; no macOS runner or preset outside macos-ci, 3 planted refused)`
- [ ] T007 [US1] [US2] Register `backlog.r8_507.ac01` and `backlog.r8_507.ac03` in tests/governance/CMakeLists.txt after the MG-2778 block (LABELS governance, TIMEOUT 120, PASS on the OK line, FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `); add the honesty entry in tests/r6/end_user_paths/honesty-reasons.json and two sorted rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 5: Polish

- [ ] T008 Run both parts by script and `mg_repo_check cmake-script-policy` and `test-honesty`; re-run `cmake --preset windows-msvc-ninja` and through the test token `ctest -R "^(backlog\.r8_507\.ac0[13]|governance\.(r6_test_honesty|cmake_script_policy|gate_core_step_dropped_list))$"`; confirm `git diff <base> -- .github CMakePresets.json src` is empty; delete RESUME.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 (one script file).

## Implementation strategy

MVP is US1; US2 adds the other side in the same script.
