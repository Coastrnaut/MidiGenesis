# Tasks: MG-437 Section editing

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/section-edit.md, quickstart.md
**Tests**: required (constitution V, test-first). Real validation: none needed beyond native tests (no listening, device or
provider claim is made).

## Phase 1: Setup

- [X] T001 Add the research note docs/round3/research/mg-437-section-editing.md and source S570 to docs/research/sources.json, docs/research/source-register.md and the inventory in docs/round3/research/research-review.md
- [X] T002 Declare the API (types, `previewSectionEdit`, `commitSectionEdit`, `sectionEditLabel`; error codes `section.bad_index`, `section.bad_target`, `section.bad_size`, `section.bad_split`, `section.overlap`, `section.meter_varies`, `section.locked`, `section.stale_preview`) in include/midigenesis/arrange/section_edit.h

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/section_edit_check.cpp with a four-section fixture (A 0-4, B 4-8, C 8-12, D 12-16; notes, controllers, chords, key change per section) (operations x policies, locks, stale, errors, performance) and register `core.section_edit` in tests/arrangement.cmake (included from tests/CMakeLists.txt)
- [X] T004 Add `arrange` to MG_CORE_MODULES in src/CMakeLists.txt
- [X] T005 Build to record the red phase in .autonomy/evidence/MG-437/red-phase-build.log

## Phase 3: User Story 1 - Move with its music (P1)

- [X] T006 [US1] Implement validation, ownership by onset bar, bar mapping and move in src/arrange/section_edit.cpp (FR-001..FR-003, FR-007)
- [X] T007 [US1] Implement preview summary and text, and `commitSectionEdit` with the fingerprint stale check (FR-004, FR-005)
- [X] T008 [US1] Tests: move before / after with both policies; preview == commit; undo exact; outside range identical; stale refused (SC-001, SC-003, SC-004)

## Phase 4: User Story 2 - Locks (P1)

- [X] T009 [US2] Implement lock collection over the computed difference (locked section, locked note, locked chord, any change on a locked track) in src/arrange/section_edit.cpp (FR-006)
- [X] T010 [US2] Tests: every operation x each lock kind refused with the song unchanged; markers-only policy allowed with a locked track (SC-002)

## Phase 5: User Story 3 - Duplicate (P2)

- [X] T011 [US3] Implement duplicate (copies get new ids, unlocked; "<label> (copy)") in src/arrange/section_edit.cpp
- [X] T012 [US3] Tests: copy counts, new ids, later material shifted, StayInPlace leaves empty bars

## Phase 6: User Story 4 - Resize and split (P2)

- [X] T013 [US4] Implement grow, shrink (remove by onset, shorten by overlap) and split in src/arrange/section_edit.cpp
- [X] T014 [US4] Tests: shrink counts and shortening, grow shift, split bars sum and content identical; invalid sizes and split points; meter refusal; tempo notice; overlapping sections refused

## Phase 7: Studio panel (FR-009)

- [X] T015 Write tests/gui/test_section_edit_panel.cpp (RUN_SERIAL): accessible names, keyboard preview + commit, one undo step, invalidation on document change, refused preview keeps commit disabled
- [X] T016 Implement src/gui/section_edit_panel.{h,cpp} (`SectionEditPanel`, not docked) committing through `StudioDocument::apply`

## Phase 8: Polish

- [X] T017 Performance check: preview of a 10,000-note song under one second (FR-010) in tests/core_standalone/section_edit_check.cpp
- [X] T018 Release build, targeted ctest, Qt-free core build and core ctest; logs and README in .autonomy/evidence/MG-437/
- [X] T019 Run python -I scripts/research_check.py and the governance/docs ctest subset

## Dependencies

T001-T002 -> T003-T005 -> US1 -> US2 -> US3/US4 (parallel in tests, same source file so sequential in code) -> panel -> polish.
MVP: US1 + US2.

## Phase 9: Convergence

- [X] T020 Align the SectionEditSummary field names in specs/437-mg-437-section-editing/data-model.md with include/midigenesis/arrange/section_edit.h (controlsMoved/controlsCopied/controlsRemoved) per plan: data-model (partial)
