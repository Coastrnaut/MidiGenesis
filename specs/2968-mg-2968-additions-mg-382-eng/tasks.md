---

description: "Task list for MG-2968 (view switch without a new version, additions to MG-382)"
---

# Tasks: MG-2968 View switch without a new version (additions to MG-382)

**Input**: Design documents from `specs/2968-mg-2968-additions-mg-382-eng/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/switch-journey.md, quickstart.md

**Tests**: the feature is a test (`workspace.switch_journey`).

## Phase 1: Setup

- [ ] T001 Create tests/workspace_qt/mg2968_switch_journey.cpp with the program entry (QCoreApplication, temporary folder), the open/reopen helper (SqliteWorkspaceStore + WorkspaceService::open) and the `Counts` reader of data-model.md (one read transaction)

## Phase 2: Foundational

- [ ] T002 In tests/workspace_qt/mg2968_switch_journey.cpp add the view switch helper (resolveSwitchTarget + pendingWork + DocumentBridge::attach) and the planted writing switch (commits the target head's content as a new version) used on a copy of the file (contract S9)

## Phase 3: User Story 1 - switches write nothing, undo survives sessions (P1)

**Independent Test**: contract S1-S3.

- [ ] T003 [US1] Session 1 in tests/workspace_qt/mg2968_switch_journey.cpp: main with a song and two edits, alternative "Darker" from main with two edits, one undone; record both undo states and Counts; close
- [ ] T004 [US1] Session 2: reopen; undo states equal (S2); four switches main/alternative, a switch to the branch already shown and a refused unknown switch leave Counts equal (S1); undo once on the alternative changes only the alternative (S3); run the planted switch on a copy and require a Counts change (S9)

## Phase 4: User Story 2 - history tools land on the right branch (P1)

**Independent Test**: contract S4-S8.

- [ ] T005 [US2] Session 2 continued: an edit on main and on the alternative of the same note; stage the merge alternative -> main, switch away and back, stage again; conflictRows equal and Counts unchanged (S4); restore an older alternative version on the alternative: one version, content hash equal, main head unchanged (S5); close
- [ ] T006 [US2] Session 3: reopen; history search for restore decisions on the alternative finds the restore version (S6); save an assistant candidate on a candidate branch, stagePromotion into main writes nothing, promoteCandidate adds one branch with head = candidate and one decision with other heads unchanged, an undo on that promoted branch is refused and writes nothing (S7, S3); cleanup preview of the eligible candidates writes nothing and names no version of a person's branch (S8); switches in session 3 write nothing (S1)
- [ ] T007 [US2] Register `workspace.switch_journey` in tests/qt/CMakeLists.txt (PASS_REGULAR_EXPRESSION "mg2968_switch_journey: OK", TIMEOUT 300, offscreen environment)

## Phase 5: Polish

- [ ] T008 Reconfigure, build mg_qt_tests through the build token and run `^workspace\.switch_journey$` plus `^core\.workspace_branch_switch` through the test token; fix failures

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 (one file, sequential).

## Implementation Strategy

MVP is User Story 1 (T001-T004, T007).
