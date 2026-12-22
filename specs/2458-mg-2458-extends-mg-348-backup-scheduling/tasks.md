# Tasks: Scheduled backups keep unpromoted edit branches; restoring a snapshot keeps the live edit (MG-2458)

**Input**: Design documents from `specs/2458-mg-2458-extends-mg-348-backup-scheduling/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/branch-backup-check.md, quickstart.md

**Tests**: requested by the spec (`backlog.r8_185.ac01`, `backlog.r8_185.ac02`); the feature is test-only.

## Phase 1: Setup

- [X] T001 Register the check program `mg2458_branch_backup` in the `mg_qt_tests` runner, linked to mg_core, mg_workspace_qt and Qt6::Core, with tests `backlog.r8_185.ac01` and `backlog.r8_185.ac02` (PASS_REGULAR_EXPRESSION `mg2458_branch_backup acNN: OK`, timeout 300 s, QT_QPA_PLATFORM=offscreen) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write the program skeleton in tests/workspace_qt/mg2458_branch_backup.cpp: case dispatch for ac01/ac02 (usage error exit 2), a CHECK macro printing `CHECK failed` to stderr, a QTemporaryDir workspace opened through the SQLite store, fixed ids and clock, and a BranchView helper (name, head id, head content hash, version id set) per data-model.md

## Phase 3: User Story 1 - Scheduled backups keep an unpromoted edit branch (P1)

**Goal**: FR-001..FR-003, SC-001, SC-002. **Independent test**: `backlog.r8_185.ac01`.

- [X] T003 [US1] In tests/workspace_qt/mg2458_branch_backup.cpp case ac01: build main, create the draft branch "idea", run three due ticks at t0, t0 + 1 h, t0 + 2 h (interval 1 h, default keep count 7) with an edit on "idea" before each, and check each backup lists "idea" with the live head and every version so far; check a tick at t0 + 2 h + 1 min writes no backup
- [X] T004 [US1] In the same case: restore the newest backup as a new workspace and check the "idea" head id and content hash equal live
- [X] T005 [US1] In the same case: plan the rotation with keep count 2 over the three backups; the control (every version live) removes the oldest backup; the guarded case (first "idea" version left out of the live versions and the newer backups' lists, own input copy) keeps it with keptUnique >= 1

## Phase 4: User Story 2 - Restoring a snapshot keeps the live edit (P1)

**Goal**: FR-004, FR-005, SC-003. **Independent test**: `backlog.r8_185.ac02`.

- [X] T006 [US2] In tests/workspace_qt/mg2458_branch_backup.cpp case ac02: main and "idea", manual backup (S, hS), then edit E on main; restore as a new workspace and check the live summary and main head are unchanged and the restored main head is hS
- [X] T007 [US2] In the same case: restore hS inside the live song through a DocumentBridge on main; check exactly one version is added with hS's content hash, E is in main's history and the "idea" head is unchanged; undo once and check the content hash equals E's

## Phase 5: Polish & Cross-Cutting

- [X] T008 Build `mg_qt_tests` through the build token and run `^backlog\.r8_185\.ac0[12]$` plus the regression regex of quickstart.md; both cases pass
- [X] T009 Planted fault (FR-007): temporarily break the guard input of ac01 (keep the first version live in the guarded case) and the in-song restore check of ac02 (compare against hS instead of E after undo), confirm each test fails, then revert; record the result in the commit message
- [X] T010 Confirm 0 changed goldens, fixtures and schema files (`git diff --stat main -- tests/resources src`) and that test-honesty and the core-step dropped list need no new row for these tests

## Dependencies

T001 -> T002 -> (T003 -> T004 -> T005) and (T006 -> T007) -> T008 -> T009 -> T010. US1 and US2 are independent cases in one
file, so they are not marked [P].

## Implementation Strategy

MVP is US1 (ac01). US2 follows in the same program. One build, then both tests and the planted-fault run.
