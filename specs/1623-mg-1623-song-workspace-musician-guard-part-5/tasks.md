# Tasks: Warn when the harmony changed under a prepared part

**Input**: design documents in `specs/1623-mg-1623-song-workspace-musician-guard-part-5/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Setup

- [X] T001 Register the core check `backlog.cap_0225.ac05_stale_harmony_warning` in tests/workspace/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write tests/workspace/stale_edit/stale_harmony_check.cpp: chord changed in bar 3; two separate bars; key from bar 2;
  chord outside the bars; changed and changed back; prepared result without a changed note; range of a whole-song result;
  nothing committed through the workspace service (SC-001 to SC-003)
- [X] T003 Create include/midigenesis/workspace/stale_edit.h and src/workspace/stale_edit.cpp with `changedRange`,
  `harmonyFindings` and both `harmonyWarning` forms over `contextFindings` (FR-001, FR-002, FR-006)

## Phase 3: User Story 1 - The person learns that the chords moved (P1)

**Independent test**: the Develop idea window names bar 3 and the song is unchanged.

- [X] T004 [US1] Append the warning in both out-of-date branches of `acceptProposal` in src/gui/develop_idea_panel.cpp
  (FR-002 to FR-005, FR-007)
- [X] T005 [US1] Add the slot `staleHarmonyNamed` to tests/gui/test_develop_idea_task_path.cpp: chord in the bars, chord
  outside the bars, no new version

## Phase 4: User Story 2 - The same warning at the other approvals (P2)

**Independent test**: session approval and register layout name the bars and apply nothing.

- [X] T006 [US2] Keep the song at the session's base version in src/gui/composer_session.h and .cpp; append the warning in
  `approveRow`, and in `approveRestored` from the saved change's parent version (FR-005)
- [X] T007 [US2] Append the warning in `applyProposal` of src/gui/register_planner_dialog.cpp (FR-005)
- [X] T008 [US2] Add a harmony case to tests/gui/test_register_planner_dialog.cpp and to the stale approval case of the
  composer session window test under tests/gui/

- [X] T011 [US2] Add the warning to out-of-date items and to their refused approval in
  include/midigenesis/orchestration/approval_inbox.h and src/orchestration/approval_inbox.cpp, with a harmony case in
  tests/core_standalone/approval_inbox_check.cpp (FR-005, SC-004)

## Phase 5: Polish

- [X] T009 Compile the touched targets, warnings as errors
- [X] T010 Run the checks of quickstart.md (run deferred to the final test run)

## Dependencies

T003 before T004, T006 and T007; T001 and T002 can be written first; T005 after T004; T008 after T006 and T007.

## Parallel example

T004, T006 and T007 change different files and can be done together after T003.

## Implementation strategy

User Story 1 alone is a usable first step; User Story 2 adds the same sentence in three more places.
