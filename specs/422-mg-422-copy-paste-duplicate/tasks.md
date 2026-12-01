# Tasks: MG-422 Copy paste duplicate

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/clipboard-contract.md](contracts/clipboard-contract.md), [research.md](research.md)
**Tests**: Required (test-first, Round 3 rules).

## Phase 1: Setup

- [X] T001 Register `core.pianoroll_clipboard` (Qt-free) in tests/pianoroll.cmake; the widget test tests/gui/test_layered_roll_clipboard.cpp is picked up by the tests/gui glob

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/pianoroll_clipboard_check.cpp: copy snapshot (offset ">= 0, from the group's earliest start", "duration >= 1"), errors, articulation carried through the Create edit
- [X] T003 Record the red-phase build log in .autonomy/evidence/MG-422/red-phase.log
- [X] T004 Append `articulation` to `NewNote` in include/midigenesis/pianoroll/edit.h and copy it in `applyEdit(Create)` in src/pianoroll/edit.cpp
- [X] T005 Create include/midigenesis/pianoroll/clipboard.h and src/pianoroll/clipboard.cpp with `ClipNote`, `NoteClipboard`, `copyNotes`, `TrackMapping`, `pasteEdit`, `duplicateEdit`, `newNotesAfter`

## Phase 3: User Story 1 - Duplicate (P1)

- [X] T006 [US1] Add duplicate cases (bar after the last bar, 4/4 -> 3/4 offsets, multi-bar groups) and the randomized >= 2,000 operation driver (pairwise differences, attributes, new distinct IDs, byte-identical undo through UndoHistory) to tests/core_standalone/pianoroll_clipboard_check.cpp
- [X] T007 [US1] Implement `duplicateEdit` in src/pianoroll/clipboard.cpp

## Phase 4: User Story 2 - Paste across bars (P1)

- [X] T008 [US2] Add paste-at-bar cases for variable meters and out-of-range bars to tests/core_standalone/pianoroll_clipboard_check.cpp
- [X] T009 [US2] Implement `pasteEdit` placement and `pianoroll.paste_out_of_range` in src/pianoroll/clipboard.cpp

## Phase 5: User Story 3 - Explicit mapping (P1)

- [X] T010 [US3] Add mapping cases (same tracks, active track, explicit pairs, unmapped, out of scope, lock at apply) to tests/core_standalone/pianoroll_clipboard_check.cpp
- [X] T011 [US3] Implement `TrackMapping::target`/`describe` and `pianoroll.paste_unmapped_track` in src/pianoroll/clipboard.cpp

## Phase 6: User Story 4 - Keyboard and status (P2)

- [X] T012 [US4] Write tests/gui/test_layered_roll_clipboard.cpp: Ctrl+D (one document change, copies selected, undo exact), Ctrl+C + Ctrl+V at the pointer bar, Ctrl+Shift+V into the active track, empty clipboard refusal, status/accessible text
- [X] T013 [US4] Implement copy/paste/duplicate keys, `setPasteMapping`, `pasteAtBar`, `clipboard()`, re-selection of new notes and accessible text in src/gui/pianoroll_raster.h and src/gui/pianoroll_raster.cpp

## Phase 7: Polish

- [X] T014 [P] Add sources S612, S613 (sources.json, source-register.md, research-review.md) and docs/round3/research/copy-paste-duplicate.md; run `python -I scripts/research_check.py`
- [X] T015 Release build + targeted ctest, core-only build + core ctest (-j 16); logs in .autonomy/evidence/MG-422/
- [X] T016 Commit MG-422 (scoped; no attribution)

## Dependencies

T001 -> T002 -> T003 -> T004/T005 -> US1..US3 (shared file, sequential) -> US4 -> T015 -> T016. T014 parallel.

## Optional real validation (not claimed)

- Human evaluation of the paste destination rule; automation only.

## Strategy

MVP = US1..US3 (acceptance); US4 in the same commit.
