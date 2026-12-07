# Tasks: Portable tests (core, cli, research, governance, repo_check and ledger) (MG-992)

**Input**: Design documents from `specs/992-mg-992-portable-tests-part-1/` (plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md)

**Tests**: requested by the spec (FR-005, FR-006, SC-002): the check's self-test planted cases and the CTest test.

## Phase 1: Setup

- [X] T001 Create the helper `mg_windows_only_tests(REASON <text> TESTS <name>...)` in tests/cmake/MidiGenesisWindowsOnly.cmake per contracts/windows-only-labels.md: label `windows_only`, property `MG_SKIP_REASON` ("reason, at least 10 characters"), `DISABLED TRUE` off Windows only, FATAL_ERROR on a short reason, rows `<name>\t<reason>\t<present>` in `<build>/windows_only/registry.tsv`

## Phase 2: Foundational

- [X] T002 Create the registry tests/windows_only.cmake (include the helper; reset registry.tsv) and include it as the last line of tests/CMakeLists.txt

## Phase 3: User Story 1 - No fake pass off Windows (P1)

**Goal**: Windows-only tests are disabled off Windows with a named reason. **Independent test**: the listing shows the label, reason and (off Windows) DISABLED.

- [X] T003 [US1] Add the first registry entries in tests/windows_only.cmake: `test_transcript_dpapi` (Windows DPAPI), `governance.job_run` (Win32 job-object runner), `governance.r6_ledger_cpp_bind_start_failure` (Windows process start-failure status)
- [X] T004 [P] [US1] Make the non-Windows branch of tests/governance/job_run_test.cmake print `SKIPPED (windows_only): <reason>` without a pass line (Windows branch byte-identical)
- [X] T005 [P] [US1] Make the non-Windows branch of tests/ledger_cpp/bind_start_failure.cmake print `SKIPPED (windows_only): <reason>` without the pass line (Windows branch byte-identical)
- [X] T006 [US1] Inspect the six test areas for further path, executable-suffix and process assumptions in non-Windows branches; fix only those that keep Windows byte-identical and list the remaining Linux unknowns in specs/992-mg-992-portable-tests-part-1/linux-unknowns.md for the MG-993 CI run

## Phase 4: User Story 2 and 3 - Windows unchanged; rules enforced (P1, P2)

**Goal**: `governance.r7_windows_only_labels` enforces FR-005 and refuses the planted cases of FR-006. **Independent test**: the CTest test passes; its self-test refuses 5 of 5 planted cases.

- [X] T007 [US3] Implement `mg_repo_check windows-only-labels --ctest-json FILE --registry FILE --platform windows|posix` with its self-test (5 planted cases plus one clean listing) in tools/repo_check/checks/windows_only_labels.cpp
- [X] T008 [US2] Write the driver tests/governance/r7/windows_only_labels_test.cmake (listing with `ctest --show-only=json-v1`, the check for the build platform, the self-test; prints `r7_windows_only_labels: OK`)
- [X] T009 [US2] Register `governance.r7_windows_only_labels` (labels governance, timeout 300, judged by exit code; prints `r7_windows_only_labels: OK`) in tests/governance/CMakeLists.txt
- [X] T010 [US2] Configure and build (agent-ninja-release through the build token); run `ctest -R "^governance\.r7_windows_only_labels$"` and `ctest -L windows_only -N` (3 tests, none disabled on Windows); record the Windows test count before and after in specs/992-mg-992-portable-tests-part-1/evidence.md

## Phase 5: Polish

- [X] T011 Run `ctest -R "^(governance|docs)\."` and the full Release ctest after the group's final `git merge main`; record counts in specs/992-mg-992-portable-tests-part-1/evidence.md

## Dependencies

T001 -> T002 -> T003; T004, T005 parallel after T002; T007 before T008 -> T009 -> T010; T011 last.

## Parallel example

T004 and T005 touch different files and can run together; T006 inspection can run beside T007.

## Implementation strategy

MVP: T001-T003 (labels, reasons, disabled off Windows). Then the check (T007-T010), then the polish run.
