# Tasks: Undoable section duplicate, move and delete

**Input**: design documents in `specs/1160-mg-1160-undoable-section-duplicate-move-delete/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Stories 1 and 3 (P1)

- [X] T001 [US1] Add SectionOp::Delete, its name, label, plan and refusals to include/midigenesis/arrange/section_edit.h and src/arrange/section_edit.cpp (FR-001, FR-002, FR-005, FR-006, FR-010, FR-012)
- [X] T002 [US3] Carry tempo, metre, key and track settings over the cut in src/arrange/section_edit.cpp (FR-011)
- [X] T003 [US1] Extend tests/core_standalone/section_edit_check.cpp with delete: material, edges, settings, every refusal
- [X] T004 [US1] Offer "Delete with its bars" in src/gui/section_edit_panel.cpp and extend tests/gui/test_section_edit_panel.cpp (FR-007)

## Phase 2: User Story 2 (P1)

- [X] T005 [US2] Write tests/core_standalone/section_ops_undo_check.cpp and register workspace.section_ops_undo in tests/arrangement.cmake, with its row in docs/lab/engineering/gates/core-step-dropped-tests.tsv (FR-003, FR-004, FR-008, FR-009, FR-013)

## Phase 3: Checks

- [X] T006 Add the row of the new test to tests/test-audit.tsv
- [X] T007 Compile mg_core, mg_gui and the touched test programs, warnings as errors
- [X] T009 Second reader's points: bank before program, whole parameter sequences, settings for another track on the channel, the song's own key, pickup notices, in src/arrange/section_edit.cpp with checkDeleteOrder in tests/core_standalone/section_edit_check.cpp; docked section panel in capability-map.md (FR-011, FR-014)
- [X] T010 Compile T009, warnings as errors
- [X] T008 Run the tests (run deferred to the final test run) (run 2026-12-24, slot-2b at e184ec5595: core.section_edit, test_section_edit_panel and test_group3_studio_journey passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log; planted-1160-last-section turns core.section_edit and test_section_edit_panel deleteAndUndo red, C:/GIT/MidiGenesis-tmp/spec-handover/1160-plants-run-2026-12-24/test-plantA.log)

## Dependencies

T001 before all others.
