# Tasks: Piano roll musician guard

**Input**: design documents in `specs/1562-mg-1562-piano-roll-musician-guard/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

**Input**: design documents in `specs/1562-mg-1562-piano-roll-musician-guard/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [ ] T001 T001 [US1] Add continuesScroll and the last scroll direction to WheelNavigator in include/midigenesis/pianoroll/navigation.h and src/pianoroll/navigation.cpp (FR-001)
- [ ] T002 T002 [US1] Classify wheel events by phase and time in LayeredRollWidget::wheelEvent, src/gui/pianoroll_raster.cpp (FR-001)
- [ ] T003 T003 [US1] Write slot scrollResidueDoesNotZoom in tests/gui/test_layered_roll_navigation.cpp and register backlog.cap_0195.ac01_no_zoom_from_scroll_residue

## Phase 2: User Story 2 (P1)

- [ ] T004 T004 [US2] Add the isolation state, effective layers, shown scene and the refusal outside the bars to src/gui/pianoroll_edit.h and src/gui/pianoroll_edit.cpp (FR-003 to FR-006, FR-008)
- [ ] T005 T005 [US2] Add the keys I and Shift+I, the Escape order, the isolation text and the full scene for proposals to src/gui/pianoroll_raster.h and src/gui/pianoroll_raster.cpp (FR-002, FR-007)
- [ ] T006 T006 [US2] Add the Isolate menu to src/gui/roll_resize_bar.h and src/gui/roll_resize_bar.cpp, with its row in docs/lab/engineering/rounds/round3/ux/capability-map.md (FR-002, FR-007)
- [ ] T007 T007 [US2] List the keys in src/gui/shortcut_help.cpp and docs/lab/engineering/rounds/round3/ux/keyboard.md; update the row count in tests/gui/test_shortcut_help.cpp (FR-002)
- [ ] T008 T008 [US2] Write tests/gui/test_layered_roll_isolation.cpp and register backlog.cap_0195.ac03_isolate_and_restore_exact

## Phase 3: User Stories 3 to 5 (P2)

- [ ] T009 T009 [US3] Write slot noPagingDuringTrim in tests/gui/test_layered_roll_isolation.cpp and register backlog.cap_0195.ac02_no_paging_during_trim (FR-009)
- [ ] T010 T010 [US4] Write slot ghostOutlineInGreyscale in tests/gui/test_layered_roll_isolation.cpp and register backlog.cap_0195.ac04_ghost_outline_in_greyscale (FR-010)
- [ ] T011 T011 [US5] Write slot lockRefusalSameFromKeyAndSearch in tests/gui/test_command_palette.cpp and register backlog.cap_0195.ac05_lock_refusal_same_from_all_entries (FR-011)

## Phase 4: Checks

- [ ] T012 T012 Add the rows of the new tests to tests/test-audit.tsv
- [ ] T013 T013 Compile mg_core, mg_gui and the touched test programs, warnings as errors
- [ ] T014 T014 Run the five tests (run deferred to the final test run)

## Dependencies

T001 before T002 and T003. T004 and T005 before T006 and T008. The other stories are independent.
