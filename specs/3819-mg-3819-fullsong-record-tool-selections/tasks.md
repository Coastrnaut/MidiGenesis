# Tasks: Full-song record separates generator output from explicit tool selections

**Input**: Design documents from `specs/3819-mg-3819-fullsong-record-tool-selections/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/note-origins.md

**Tests**: requested by the ledger (`fullsong.record_tool_selections`). A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `fullsong.record_tool_selections` (slot `recordToolSelections`) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Read the notes of a tool call (input before result, whole answers ignored, "the first appearance in the window stays") in include/midigenesis/orchestration/window_answers.h and src/orchestration/window_answers.cpp (FR-002, FR-003, FR-005)
- [ ] T003 Group the added notes of an accepted answer, "each note in exactly one", in src/orchestration/window_answers.cpp (FR-001, FR-004, FR-006)

## Phase 3: User Story 1 - See where the notes of a window came from (P1)

**Goal**: every window's record has the three groups.
**Independent Test**: a scripted window that uses a generator and another tool; read the record.

- [ ] T004 [US1] Write slot `recordToolSelections` in tests/qt/fs/fsd_same_call.cpp: the scripted window with both kinds and one note of its own, a native window, an arm without tools, the edge cases of the spec on small calls, and the count of SC-002 for every window
- [ ] T005 [US1] Wrap the tools of a window and group the accepted answer in src/orchestration/full_song_workflow.cpp; keep the result in `WindowReport` and `FsdWindowCounts` in include/midigenesis/orchestration/full_song_workflow.h (FR-007, FR-008)
- [ ] T006 [US1] Write `note_origins` into the study block and add the mock script `fsd_generator_and_tool`, which alone offers the real generator tool, in tests/tools/real_validation.cpp (FR-009, FR-010)

## Phase 4: Polish and proof

- [ ] T007 Build `mg_qt_tests` and `mg_core_tests`; run `^fullsong\.` and `core.full_song_standalone`
- [ ] T008 Planted fault: both kinds are recorded as written by the model; record the failing line in specs/3819-mg-3819-fullsong-record-tool-selections/evidence/planted.md (SC-003)
- [ ] T009 Remove the plant, rebuild and rerun; run `mg_ledger validate`

## Dependencies

T001 to T003 come first; T005 needs T003, T006 needs T005. T007 needs all code, T008 needs T007, T009 needs T008.
Nothing is marked [P]: the tests share one file and the code shares the window loop.

## Implementation Strategy

One story; it is complete only with all its tasks.
