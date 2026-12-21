# Tasks: Full-song repair reports changes to notes that were correct

**Input**: Design documents from `specs/3818-mg-3818-fullsong-repair-preserves-notes/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/repair-record.md

**Tests**: requested by the ledger (`fullsong.repair_preserves_notes`). A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `fullsong.repair_preserves_notes` (slot `repairPreservesNotes`) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Write the comparison in include/midigenesis/orchestration/window_answers.h and src/orchestration/window_answers.cpp: "each entry without an issue is in exactly one list", matching in the order of the Clarifications (FR-002, FR-003, FR-004, FR-006)

## Phase 3: User Story 1 - See what a repair did to the correct notes (P1)

**Goal**: every repaired answer has its comparison in the window record.
**Independent Test**: a scripted repair that changes one correct note; read the record.

- [ ] T003 [US1] Write slot `repairPreservesNotes` in tests/qt/fs/fsd_same_call.cpp: the rules on small answers (unchanged, changed with its field, removed, reordered, equal notes, note ids, cut issues, unreadable answer between) and the same record in P, P+ and T (SC-001 to SC-003)
- [ ] T004 [US1] Call the comparison after every check of the window loop in src/orchestration/full_song_workflow.cpp and keep it in `WindowReport` and `FsdWindowCounts` in include/midigenesis/orchestration/full_song_workflow.h (FR-001, FR-007)
- [ ] T005 [US1] Write `repairs` into the study block and add the mock script `fsd_repair_changes_note` in tests/tools/real_validation.cpp (FR-008, FR-009)

## Phase 4: User Story 2 - The repair was judged against the same song (P1)

**Goal**: the record names the song version of every check and says whether it was kept.
**Independent Test**: compare the version with the one the stage before finished with.

- [ ] T006 [US2] Extend slot `repairPreservesNotes` in tests/qt/fs/fsd_same_call.cpp: both checks name the version of the preceding stage's draft; two versions give "not kept"
- [ ] T007 [US2] Take the revision hash at every check in src/orchestration/full_song_workflow.cpp and write `base_revisions` and `base_revision_kept` in tests/tools/real_validation.cpp (FR-005)

## Phase 5: Polish and proof

- [ ] T008 Build `mg_qt_tests` and `mg_core_tests`; run `^fullsong\.` and `core.full_song_standalone`
- [ ] T009 Planted faults: the changed note is not reported (SC-004), and the song version is not kept in the record; record the failing lines in specs/3818-mg-3818-fullsong-repair-preserves-notes/evidence/planted.md
- [ ] T010 Remove the plants, rebuild and rerun; run `mg_ledger validate`

## Dependencies

T001 and T002 come first; T004 needs T002, T005 needs T004, T007 needs T004. T008 needs all code, T009 needs T008, T010 needs T009.
Nothing is marked [P]: the tests share one file and the code shares the window loop.

## Implementation Strategy

US1 is the smallest useful step; US2 adds two fields to the same record.
