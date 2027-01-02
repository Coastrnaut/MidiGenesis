---
description: "Task list for MG-4816"
---

# Tasks: Claude Code starts in a private folder without the user name

**Input**: `specs/4816-mg-4816-claude-code-private-folder/` (spec.md, plan.md, research.md, quickstart.md)

**Tests**: required. The code and tests were written before the first build, because builds are shared. A task is ticked by hand only from the log that it names; written code alone is not enough. A planted fault is put in, run red, taken back and never committed.

**Logs**: `C:/GIT/MidiGenesis-tmp/mg-4816/logs/`. `green.log` is the build and test run, `<patch name>.log` a run with a planted fault.

## Phase 1: Setup

- [ ] T001 `tests/tools/fake_claude_cli.cpp` writes its working folder to the file named by `FAKE_CLAUDE_FOLDERS`; helper in `tests/qt/claude_cli_test_util.h` (green.log)

## Phase 2: Foundational

- [ ] T002 `PrivateWorkFolder` in `include/midigenesis/qt/private_work_folder.h` and `src/qt/private_work_folder.cpp`: made closed, checked, removed; reasons for every refusal; sweep of empty leftovers older than a day (FR-001 to FR-004) (green.log)

## Phase 3: User Story 1 - the path tells nothing about the person (P1, MVP)

Independent test: `ctest -R "claude_cli_invoker|claude_cli_studio_route|factory_cli_effort"`

- [ ] T003 [US1] Tests `workingFolderNamesNoUserAndIsRemoved` and `userNameInPathIsSeen` in `tests/qt/test_claude_cli_invoker.cpp` (FR-001, SC-001) (green.log)
- [ ] T004 [US1] Test `everyStartGetsAPrivateFolder` in `tests/qt/test_claude_cli_studio_route.cpp`: send, version, options, usage report (FR-001, SC-001) (green.log)
- [ ] T005 [US1] The folder check for a song of a batch in `tests/cli/factory/test_factory_cli_effort.cpp` (FR-001, SC-001) (green.log)
- [ ] T006 [US1] Use the folder in `src/qt/claude_cli.cpp` (`runClaudeCli`) and `src/qt/cli_studio_route.cpp` (`askProgram`, `readUsage`) (FR-001) (green.log)
- [ ] T007 [US1] Planted faults 4816-temp-folder, 4816-question-in-own-folder and 4816-usage-in-own-folder each turn the test of quickstart.md red (one log each)
- [ ] T020 [US1] `ownPlaceOfTheSystem` in `src/qt/private_work_folder.cpp` and its cases in `userNameInPathIsSeen`, `tests/qt/test_claude_cli_invoker.cpp` (Edge Cases) (green.log); planted fault 4816-system-words-count turns it red (its log)

## Phase 4: User Story 2 - nobody else can use it, and it does not stay (P1)

Independent test: `ctest -R claude_cli_invoker`

- [ ] T008 [US2] Test `workingFolderIsClosedToOthers` in `tests/qt/test_claude_cli_invoker.cpp`; two folders at once differ (FR-002, SC-003) (green.log)
- [ ] T009 [US2] The folder is gone after success, time limit and cancel, in `workingFolderNamesNoUserAndIsRemoved` (FR-003, SC-002) (green.log)
- [ ] T010 [US2] Planted faults 4816-open-to-others and 4816-not-removed turn their tests red (one log each)
- [ ] T011 [US2] The POSIX part of `src/qt/private_work_folder.cpp` builds and its tests pass on Linux and macOS (CI run of the joined commit)
- [ ] T021 [US2] `workingFolderIsClosedToOthers` compares the entry with the user who runs the test (SC-003) (green.log); planted fault 4816-everybodys-entry turns it red (its log)
- [ ] T022 [US2] Test `ownPlaceOfTheSystemIsTaken` in `tests/qt/test_claude_cli_invoker.cpp` (FR-010) (CI run on Linux and macOS); planted fault 4816-always-tmp turns it red there (its log)

## Phase 5: User Story 3 - no safe folder, no start (P2)

Independent test: `ctest -R claude_cli_invoker`

- [ ] T012 [US3] Test `noPrivateFolderNoStart` in `tests/qt/test_claude_cli_invoker.cpp`: 0 starts, code `cli.private_folder`, reason shown (FR-004, SC-004) (green.log)
- [ ] T013 [US3] `claudeCheckRefused` in `src/ai/factory/factory_run.cpp` stops the batch on `cli.private_folder` (FR-005) (green.log)
- [ ] T014 [US3] The case "private-folder" in `tests/core_standalone/factory_run_check.cpp`: a batch stops at its first song and names the reason (FR-005) (green.log); planted fault 4816-batch-goes-on turns it red (its log)

- [ ] T017 [US3] `claudeInstructionsIn` and `posixParent` in `src/qt/private_work_folder.cpp` (FR-009, FR-010) (green.log; the Linux and macOS place by T011)
- [ ] T018 [US3] Test `foreignInstructionsNoStart` in `tests/qt/test_claude_cli_invoker.cpp`: the four names, 0 starts, the message names the file, no folder stays (FR-009, SC-005) (green.log); a start that names no place looks above the common place too; planted faults 4816-instructions-not-seen, 4816-only-the-nearest-folder and 4816-real-start-only-in-place turn it red (one log each)
- [ ] T019 [US3] A disk that keeps no access rights is refused, `keepsAccessLists` in `src/qt/private_work_folder.cpp` (Edge Cases) (by reading; no test, because it needs such a disk)
- [ ] T023 [US3] `CliStudioRoute::lookForProgram` and the kept reason in `src/qt/cli_studio_route.cpp`, used by `src/gui/cli_route_settings_panel.cpp` and `src/cli_ws/factory_host.cpp` (FR-004) (green.log)
- [ ] T024 [US3] Tests `noFolderIsNotReportedAsNotFound` in `tests/qt/test_claude_cli_live_guard.cpp` (studio and usage report), `findNamesTheMissingFolder` in `tests/gui/test_factory_claude_check.cpp` and the last case of `tests/cli/factory/test_factory_cli_route.cpp` (FR-004, SC-004, SC-006) (green.log); planted faults 4816-reason-dropped, 4816-panel-says-not-found and 4816-command-says-not-found each turn their test red (one log each)
- [ ] T025 [US3] `claudeCheckRefused` in `src/ai/factory/factory_run.cpp` stops the batch on `cli.cwd_in_repo`; case "in-repository" in `tests/core_standalone/factory_run_check.cpp` (FR-005) (green.log); planted fault 4816-repository-goes-on turns it red (its log)

## Phase 6: Polish

- [ ] T015 [P] `docs/guides/privacy-security.md` names the place, who can open it and the refusal; waits for the owner's yes (branch feat/mg-4816-guide-owner-yes); `docs/cli/README.md` names the refusal (FR-008) (by reading)
- [ ] T016 The existing tests of the usage files, the recorded command line and the input stay green and unchanged (FR-006, FR-007) (green.log)

## Dependencies

T001 and T002, then User Story 1, 2 and 3 in any order. T011 and T022 need a pushed commit.

## Implementation Strategy

User Story 1 without 2 would be unsafe on a shared computer, so both join together.
