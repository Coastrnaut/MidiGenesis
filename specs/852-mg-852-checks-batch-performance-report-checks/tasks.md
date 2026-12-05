# Tasks: Checks batch: performance report checks (MG-852, R6-276)

**Input**: Design documents from `specs/852-mg-852-checks-batch-performance-report-checks/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

**Tests**: required (preamble S5). Named tests: `perf.studio_baseline_checker`, `perf.studio_baseline_record`,
`perf.performance_gate_checker`, `perf.performance_gate_record`, `governance.r6_repo_check_batch_parity`; the other
eleven checker/record tests of the batch and `governance.r6_repo_check_helpers` stay green.

## Phase 1: Setup

- [X] T001 Record the sorted `ctest --preset windows-msvc-release -N` name list before the port in out/mg852/ctest-names-before.txt
- [X] T002 Create the shared batch header tools/repo_check/checks/perf_report.h (Python type tests, PERSONAL scanner, string walk, report loading with Python exception names, the common report CLI and fixture-table runner) per plan §Design 2-5

## Phase 2: Foundational

- [X] T003 Write the planted over-budget cases first (test-first) in each subcommand's framework self-test with stub rules, build mg_repo_check, run `mg_repo_check self-test` and record the failing run in .autonomy/evidence/MG-852/red-planted.log

## Phase 3: User Story 1 - Recorded reports and fixtures get the same verdicts in C++ (P1)

**Goal**: the seven subcommands give the scripts' verdicts. **Independent test**: the 16 checker/record CTests and the
parity cases.

- [X] T004 [P] [US1] Port perf_baseline_check.py to subcommand `perf-baseline` (multi-report, `--baseline | --smoke`, `--selftest`, 12 cases incl. the personal-path case) in tools/repo_check/checks/perf_baseline.cpp
- [X] T005 [P] [US1] Port frame_budget_check.py to `frame-budget` (targets [16.7, 33.0], record counts, median/spread, labels) in tools/repo_check/checks/frame_budget.cpp
- [X] T006 [P] [US1] Port interaction_latency_check.py to `interaction-latency` (schemas v1/v2, 100 ms target) in tools/repo_check/checks/interaction_latency.cpp
- [X] T007 [P] [US1] Port workspace_scale_check.py to `workspace-scale` (count formulas, WAL, plans, memory ratio 1.25; uncaught-exception cases exit 1) in tools/repo_check/checks/workspace_scale.cpp
- [X] T008 [P] [US1] Port memory_budget_check.py to `memory-budget` (factor, slope, retained growth, caps, audio cache) in tools/repo_check/checks/memory_budget.cpp
- [X] T009 [P] [US1] Port startup_resume_check.py to `startup-resume` (nearest rank, forbidden labels, phases) in tools/repo_check/checks/startup_resume.cpp
- [X] T010 [P] [US1] Port performance_gate.py to `performance-gate` (`run` writing gate.json/gate.md byte-identically, `check`, `--selftest`, `--manifest`, `--contaminated`) in tools/repo_check/checks/performance_gate.cpp
- [X] T011 [US1] Re-run `cmake --preset windows-msvc`, build mg_repo_check (Release, -j 8, below normal) and run the subcommands on the recorded reports and fixtures (quickstart.md)

## Phase 4: User Story 2 - Over-budget and malformed reports still fail (P1)

**Goal**: thresholds keep their strength. **Independent test**: `*_checker` tests and `governance.r6_repo_check_helpers`.

- [X] T012 [US2] Run `mg_repo_check self-test` (all planted over-budget cases refused, fixture tables pass) and each `--selftest tests/fixtures/perf`; append the green run to .autonomy/evidence/MG-852/red-planted.log
- [X] T013 [US2] Write the parity driver .autonomy/evidence/MG-852/parity_run.py (python -I; recorded reports in CTest mode, every fixture in both modes, both selftests, unreadable and no-report cases, gate check on three summaries and five fixtures, gate run on copies of the three recorded run folders under out/ with sha256 of gate.json and gate.md) and run it with the scripts still present, writing .autonomy/evidence/MG-852/parity.md and tests/repo_check/parity/r6-276.json; fix every difference until 0 differ

## Phase 5: User Story 3 - The Python scripts are gone and the batch is recorded (P2)

**Goal**: one implementation, no lost test name. **Independent test**: `governance.r6_repo_check_batch_parity`.

- [X] T014 [US3] In one commit: add tests/repo_check/batches/r6-276.cmake (16 registrations, old pass expressions, TIMEOUT 120, Qt condition kept for memory-budget and startup-resume), remove the old registrations from tests/performance.cmake (pointer comments), switch the six smoke drivers tests/perf/*_smoke.cmake and their add_test calls to `-DCHECK=$<TARGET_FILE:mg_repo_check> -DSUB=... -DROOT=...`, and delete the seven scripts
- [X] T015 [US3] Point scripts/run-performance-gate.ps1, scripts/owner/owner-common.ps1, and scripts/owner/gpu-console-check.ps1 at the subcommands (docs/lab/owner/owner-validation.md is research-owned: named in the report); `git grep` shows no live caller of a deleted script
- [X] T016 [US3] Re-run `cmake --preset windows-msvc`, write the sorted name list after the port and commit the diff as .autonomy/evidence/MG-852/ctest-names.diff (must be empty)

## Phase 6: Polish and verification

- [X] T017 Test-count check: `ctest --preset windows-msvc-release -N -R "^(perf\.studio_baseline_checker|perf\.studio_baseline_record|perf\.performance_gate_checker|perf\.performance_gate_record|governance\.r6_repo_check_batch_parity)"` reports Total Tests: 5
- [X] T018 Run the named tests plus the other 11 checker/record tests and `governance.r6_repo_check_helpers` in windows-msvc-release; core-release build and tests skipped (B6, gate covers); `git grep -nE "windows\.h|<Windows|cmd |powershell"` over the new files of tools/repo_check/checks/ and tests/repo_check/batches/r6-276.cmake finds nothing (FR-009)
- [ ] T019 Merge main, build Release, run the full Release ctest (`-j 8`, below normal), rerun load timeouts alone
- [ ] T020 Write the evidence under .autonomy/evidence/MG-852/ (command, exit code, log sha256, revision; no home paths) and confirm `grep -c "\- \[ \]" specs/852-mg-852-checks-batch-performance-report-checks/checklists/*.md` prints 0
- [ ] T021 Final report (P9)

## Dependencies

T001-T003 before US1; T004-T010 parallel (disjoint files, all need T002); T011 after them; US2 (T012-T013) after US1;
US3 (T014-T016) after T013 (parity before deletion); Phase 6 last.

## Parallel example

T004..T010 touch one file each and can be written in parallel.

## Implementation strategy

MVP = US1 + US2 (subcommands with parity); US3 removes the scripts only after parity is recorded.

## Merge note (T019)

The merge of main brought MG-865 (R6-289), which replaced scripts/owner/owner-common.ps1 and
scripts/owner/gpu-console-check.ps1 with cmake/owner/*.cmake. The deletion was taken (the T015 edits to the two
PowerShell files are gone with them) and cmake/owner/gpu_console_check.cmake now runs
`mg_repo_check frame-budget --root <repo> <report> --record` instead of scripts/frame_budget_check.py (FR-008).
