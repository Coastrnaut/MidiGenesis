# Tasks: MG-530 Custom piano accessibility

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/roll-accessibility.md](contracts/roll-accessibility.md)
**Tests**: required (test-first, constitution V). Optional real validation (Narrator, Accessibility Insights) is
owner-pending under MG-540 and is not a task here.

## Phase 1: Setup

- [X] T001 Merge main until MG-426..431 are present (`git merge main`), note the drum naming API for FR-002
- [X] T002 Register the core check `core.pianoroll_accessible_notes` in tests/pianoroll.cmake (source tests/core_standalone/pianoroll_accessible_notes_check.cpp)

## Phase 2: Foundational (test first)

- [X] T003 Write tests/core_standalone/pianoroll_accessible_notes_check.cpp: literal oracle strings for positionWords, lengthWords ("1 beat (480 ticks)", "1/2 beat (240 ticks)", "3 1/2 beats (1680 ticks)", 3/4 meter from bar 3), describeNote with every state, accessibleNotes membership vs brute-force rectangle scan, order (start, pitch descending, track, note ID), hidden layer excluded, cap 2 with cursor outside appended, `static_assert(kMaxAccessibleNotes == 512)`, nextEditableLayer wrap/skip
- [X] T004 Write tests/gui/test_layered_roll_accessibility.cpp (role, child count, names, rects, states, events, keyboard script)
- [X] T005 Red phase: build Release and record the failing compile in .autonomy/evidence/MG-530/red-phase.log

## Phase 3: User Story 1 - Hear the notes in view (P1)

- [X] T006 [US1] Add include/midigenesis/pianoroll/accessible_notes.h (NoteStates, NoteWording, AccessibleNote, AccessibleNoteList, kMaxAccessibleNotes = 512, positionWords, lengthWords, describeNote, accessibleNotes, nextEditableLayer)
- [X] T007 [US1] Implement src/pianoroll/accessible_notes.cpp (Qt-free, interval index query then rectangle filter; "At most kMaxAccessibleNotes + 1 entries"; "No two entries share a note ID")
- [X] T008 [US1] Add src/gui/pianoroll_accessible.h/.cpp: RollAccessible (role List, value summary, children) and RollNoteAccessible (role ListItem, name, rect clipped and global, states, isValid), factory installed once, registration/deletion keyed by note ID
- [X] T009 [US1] Hook LayeredRollWidget in src/gui/pianoroll_raster.h/.cpp: cached accessibleNoteList(), accessibleSummary(), invalidation in updateAccessibleText/setScene/setViewport/setLayerOrder, factory install in the constructor

## Phase 4: User Story 2 - Cursor and selection announced (P1)

- [X] T010 [US2] Raise Focus (child = cursor index), SelectionWithin, ValueChanged and NameChanged from LayeredRollWidget::handle via notifyRoll in src/gui/pianoroll_accessible.cpp; keyboard focus never moved
- [X] T011 [US2] Test: update handler records exactly 1 focus event per cursor step; Escape gives a selection event; outside-view cursor item marked offscreen (tests/gui/test_layered_roll_accessibility.cpp)

## Phase 5: User Story 3 - Keyboard edit with spoken results (P1)

- [X] T012 [US3] Alt+Down / Alt+Up switch the active layer (nextEditableLayer), focus scope follows in focus mode, draw track follows, `activeTrackChanged` signal, in src/gui/pianoroll_raster.cpp
- [X] T013 [US3] Keyboard-only script test: create (Ctrl+Enter), cursor (Ctrl+Right), move (Up, Right), resize (Alt+Shift+Right, Alt+Ctrl+Left), velocity (+), delete (Delete), switch track (Alt+Down); item names match oracle after each; locked refusal gives status text; 0 pointer events

## Phase 6: Polish

- [X] T014 [P] docs/round3/ux/keyboard.md: layered piano roll key table (all note operations, Alt+Up/Down), note items paragraph
- [X] T015 [P] docs/round3/research/mg-530-custom-piano-accessibility.md and sources S710..S711 in docs/research/sources.json, source-register.md, research-review inventory
- [X] T016 Capability map row and UX inventory regeneration (if the inventory scans the roll)
- [X] T017 Release build, targeted ctest (new tests + test_layered_roll_* + test_accessible_naming), core-only build and core ctest; logs in .autonomy/evidence/MG-530/

## Dependencies

T001 → T003/T004 → T005 → T006 → T007 → T008/T009 → T010 → T012 → T013 → T014..T017. US1 is the MVP.

## Requirement map

| Requirement | Tasks/tests |
|---|---|
| FR-001, FR-006, FR-008 | T003, T007, T009, T011 |
| FR-002, FR-003 | T003, T004, T008 |
| FR-004, FR-005 | T008, T010, T011 |
| FR-007 | T012, T013, T014 |
| FR-009, NFR-001..004 | T003 (no mutation), T013, T014..T016 |

## Phase 7: Convergence

- [X] T018 Assert ValueChanged on the roll and NameChanged for the edited item after an applied keyboard edit in tests/gui/test_layered_roll_accessibility.cpp per FR-005 (partial)
- [X] T019 Align specs/530-mg-530-custom-piano-accessibility/data-model.md NoteWording (drumNames flag) and AccessibleNoteList (listed) with include/midigenesis/pianoroll/accessible_notes.h per plan: data model (partial)
