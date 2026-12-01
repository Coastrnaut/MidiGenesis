# Tasks: MG-335 Workspace health

**Input**: specs/335-mg-335-workspace-health/ (plan.md, spec.md, contracts/health.md, data-model.md, research.md)
**Tests**: required (test-first, red log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.workspace_health_standalone` (links only mg_core) in tests/workspace_import.cmake

## Phase 2: Foundational

- [X] T002 Declare the health API (IntegrityState, ReadOnlyCause, HealthIssue, HealthFacts, LastCommit, HealthReport, assessHealth, healthToJson, isStickyStoreError, HealthGuardedStore with "kDefaultMinFreeBytes = 64 MiB") in include/midigenesis/workspace/health.h

## Phase 3: User Story 1 - Health report (P1)

- [X] T003 [US1] Write the Qt-free check: clean report (writes allowed, last commit sequence/author), problems -> ws.health.corrupt with action, unknown integrity -> refuse, low space -> ws.health.low_space, unknown space -> allowed with note, read-only causes, every issue has an action, JSON fields, in tests/core_standalone/workspace_health_check.cpp
- [X] T004 [US1] Record the red-phase log in .autonomy/evidence/MG-335/red.log
- [X] T005 [US1] Implement assessHealth, healthToJson and isStickyStoreError in src/workspace/health.cpp

## Phase 4: User Stories 2-3 - Guarded writes (P1)

- [X] T006 [US2] Add guard checks: setIntegrity(Problems) refuses commit before any write (history ids and head token identical); low-space probe refuses; injected commit failure (failNextCommitForTest on MemoryWorkspaceStore; disk-full simulated) leaves history identical and makes the next write fail ws.health.save_failed; recheck with space restores writing; reads pass through, in tests/core_standalone/workspace_health_check.cpp
- [X] T007 [US2] Implement HealthGuardedStore (gate on write(), transaction wrapper recording sticky commit failures, recheck) in src/workspace/health.cpp

## Phase 5: Command line

- [X] T008 Add `health` tests to tests/workspace_qt/test_ws_cli.cpp: clean (exit 0, last commit), held by another session (read-only cause, exit 7), damaged copy that still opens (exit 5, problems, write command refused with ws.health.corrupt, file bytes identical), `--min-free-mb` above the drive (write refused 7, history identical), health leaves database and lock bytes identical
- [X] T009 Implement `midigenesis_ws health` and the guarded write paths (integrity at open, space via std::filesystem::space available bytes, `--min-free-mb`) for `command` write commands and `import` in src/cli_ws/ws_cli.cpp

## Phase 6: Polish

- [X] T010 [P] Document health and refusals in docs/guides/workspace-cli.md
- [X] T011 [P] Research note docs/round3/research/mg-335-workspace-health.md; sources S594, S595 registered; research checks
- [X] T012 Release build, targeted ctest, Qt-free core build and core ctest; logs in .autonomy/evidence/MG-335/

## Dependencies

T001-T002 -> US1 -> US2/3 -> command line -> polish.

## Implementation strategy

MVP = health report; then the guard; then command line wiring.

## Phase 7: Convergence

- [X] T013 Assert the refusal code of the damaged-copy write (ws.health.corrupt, or ws.store.corrupt when the copy cannot be opened) in tests/workspace_qt/test_ws_cli.cpp per US2/AC1 (partial)
- [X] T014 Document that each command-line invocation re-checks integrity and space at open (a sticky failure lasts for the process that saw it) in specs/335-mg-335-workspace-health/contracts/health.md and docs/guides/workspace-cli.md per FR-003 (partial)
- [X] T015 Record in specs/335-mg-335-workspace-health/contracts/health.md that the guard reports write outcomes through observe()/watch() instead of wrapping the transaction (plan implementation note) per plan: guard design (contradicts T007 wording)
