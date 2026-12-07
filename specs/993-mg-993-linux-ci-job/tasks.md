# Tasks: Linux CI job, no-registered-inputs guard, Linux build docs and Track B runbook (MG-993)

**Input**: `specs/993-mg-993-linux-ci-job/` (plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: requested (FR-008, FR-012, SC-003): planted self-tests and the two CTest tests.

## Phase 1: Setup

- [X] T001 Record the before state: `git diff main -- .github/workflows/windows-ci.yml` is empty and the forbidden patterns of research.md R5 have no match in CMakePresets.json and tests/r7/linux* (note in specs/993-mg-993-linux-ci-job/evidence.md)

## Phase 2: User Story 1 - Linux job (P1)

**Goal**: every push builds and tests on Linux. **Independent test**: the workflow matches contracts/linux-ci-job.md; first run on main (lead).

- [X] T002 [US1] Write .github/workflows/linux-ci.yml per contracts/linux-ci-job.md: name linux-ci, windows-ci's triggers and paths-ignore, `permissions: contents: read`, concurrency `linux-ci-${{ github.ref }}`, one job on `ubuntu-latest`, `timeout-minutes: 180`, env `QT_QPA_PLATFORM: offscreen`; steps checkout (fetch-depth 0), apt packages (research.md R2), Qt 6.8.3 linux_gcc_64 with qtmultimedia (cache), compiler cache only when sccache is on PATH (log both cases), configure linux-gcc, build linux-gcc-release, determinism step, windows_only skip report from build/linux-gcc/windows_only/registry.tsv, the rest of the suite, logs artifact; no continue-on-error, no secrets
- [X] T003 [US1] Review the workflow text: no tab characters, two-space block indentation as in windows-ci, every `${{ }}` expression closed, every step has `name`; record in evidence.md

## Phase 3: User Story 2 - Custody guard (P1)

**Goal**: `governance.r7_linux_dev_only` refuses forbidden references in Linux jobs and tests. **Independent test**: passes on the tree; self-test refuses the planted cases.

- [X] T004 [P] [US2] Implement `mg_repo_check linux-dev-only` with its self-test (4 refused planted cases, 1 accepted clean pair) in tools/repo_check/checks/linux_dev_only.cpp per contracts/linux-dev-only.md
- [X] T005 [US2] Write tests/governance/r7/linux_dev_only_test.cmake (check on the source tree plus the self-test; prints `r7_linux_dev_only: OK`) and register `governance.r7_linux_dev_only` (labels governance, timeout 300, judged by exit code) in tests/governance/CMakeLists.txt

## Phase 4: User Story 3 - Docs (P2)

**Goal**: Linux build section and Track B runbook, checked by `docs.r7_track_b_runbook`.

- [X] T006 [P] [US3] Add a Linux section to docs/guides/build.md (prerequisites, presets, build and test commands, offscreen tests, windows_only skips, status unverified until linux-ci is green, record stays on Windows)
- [X] T007 [P] [US3] Write docs/lab/engineering/rounds/round7/track-b-runbook.md with every statement of FR-011 and a relative link to docs/lab/paper/v2/reproduction-rules.md
- [X] T008 [P] [US3] Implement `mg_repo_check track-b-runbook` with its self-test (3 refused planted runbooks, 1 accepted) in tools/repo_check/checks/track_b_runbook.cpp per contracts/track-b-runbook.md
- [X] T009 [US3] Write tests/governance/r7/track_b_runbook_test.cmake and register `docs.r7_track_b_runbook` (labels docs, timeout 300, judged by exit code) in tests/governance/CMakeLists.txt

## Phase 5: Polish

- [X] T010 Reconfigure, build agent-ninja-release through the token, run `ctest -R "^(governance\.r7_linux_dev_only|docs\.r7_track_b_runbook)$"` and the `^(governance|docs)\.` suite; record in specs/993-mg-993-linux-ci-job/evidence.md
- [X] T011 After the group's final `git merge main`: full Release ctest (-j 8, timeout 900) and `ctest -R "^(governance|docs)\."`; windows-ci.yml diff against main empty; record counts in evidence.md

## Dependencies

T001 first; T002 -> T003; T004 -> T005; T006, T007, T008 parallel, T008 -> T009; T005 and T009 -> T010 -> T011.

## Implementation strategy

MVP: the Linux job (T002-T003). Then the guard (T004-T005) so the job is covered by it, then docs and the runbook check.
