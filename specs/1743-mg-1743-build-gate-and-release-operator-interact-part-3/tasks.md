# Tasks: Registered run start from a freeze record outside the root (MG-1743)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md

## Phase 1: Setup

- [X] T001 Baseline: run `evidence.run_preflight_selftest` on the current build and note the case count (tests/evidence/run_preflight/run_preflight.cmake)

## Phase 2: Foundational

- [X] T002 Add `std::optional<fs::path> evidenceRecord` to PreflightOptions and declare a shared helper that validates an outside record (inside-root refusal `evidence_record_inside_root`; unreadable / not an object / no non-empty `bin_root` or `source_commit` → `wrong_build`) and returns the record and its resolved `bin_root` (relative "against the record's folder") in tools/evidence/runner_checks.h and tools/evidence/runner_checks.cpp

## Phase 3: User Story 1 - start from an outside record (P1)

**Independent test**: planted pass case, no `--bin-root`, registered mode, root status and worktree list unchanged.

- [X] T003 [US1] Read the record from `evidenceRecord` in `evidenceRecord()` and in the registered evidence_build branch; relative `bin_root` against the record's folder in frozenLocationReason; step detail `record <FILE>, bin_root <folder>` in tools/evidence/run_preflight.cpp and tools/evidence/runner_checks.cpp
- [X] T004 [US1] Add `--evidence-record` to run-preflight (valueOptions, usage) and resolve `--bin-root` from the record when absent in tools/evidence/runner_commands.cpp
- [X] T005 [US1] Add the same option and resolution to `mg_evidence run` in tools/evidence/run.cpp
- [X] T006 [US1] Add `-DCASES=freeze_record` selection and the planted cases freeze_record_pass, freeze_record_bin_root_same and freeze_record_root_clean (status with --ignored and worktree count) in tests/evidence/run_preflight/run_preflight.cmake

## Phase 4: User Story 2 - refusals (P1)

**Independent test**: each refusal case returns its exit and code and leaves the root clean.

- [X] T007 [US2] Freeze-head check (`not_freeze_head`, HEAD must equal `source_commit` exactly) and `--bin-root` agreement (`wrong_build`) and the both-records usage error (exit 2) in tools/evidence/runner_checks.cpp and tools/evidence/runner_commands.cpp
- [X] T008 [US2] Planted cases freeze_record_inside_root, freeze_record_missing, freeze_record_no_bin_root, freeze_record_bin_root_differs, freeze_record_not_head, freeze_record_both and freeze_record_run_inside_root (via `mg_evidence run`) in tests/evidence/run_preflight/run_preflight.cmake

## Phase 5: Polish

- [X] T009 Register `backlog.cap_0272.ac03_run_from_freeze_record` (same script, `-DCASES=freeze_record`, own WORK folder, LABELS evidence, TIMEOUT 900) in tests/evidence/CMakeLists.txt and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T010 Reconfigure, build mg_evidence, mg_evidence_poll, mg_evidence_standin_cli, mg_core_tests and mg_repo_check; regenerate the interface index (tests/governance/interface_index) and check it prints 0 defects
- [ ] T011 Run the targeted tests: `backlog.cap_0272.ac03_run_from_freeze_record`, `evidence.run_preflight_selftest`, `governance.(interface_index|r6_test_honesty|gate_core_step_dropped_list)`; run `mg_repo_check cmake-script-policy`

## Dependencies

T001 → T002 → T003..T005 → T006 → T007 → T008 → T009 → T010 → T011. No [P] tasks (shared files).

## Strategy

US1 is the MVP; US2 adds the refusals; both are in the same acceptance test.
