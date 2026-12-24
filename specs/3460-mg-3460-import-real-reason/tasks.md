# Tasks: Import messages give the real reason (MG-3460)

**Input**: spec.md, plan.md, research.md, quickstart.md in this folder

## Phase 1: User Story 1 - A refused MIDI file says why (P1)

**Independent test**: `backlog.mg_3460.import_message_gives_real_reason` (refused fixtures).

- [X] T001 [US1] In MainWindow::importMidiFile (src/gui/mainwindow.cpp), when the lenient open refuses a file whose first four bytes are `MThd`, refuse with code `import.refused` and the text "was refused by the MIDI reader: <code>: <text>"
- [X] T002 [US1] Add `import.refused` to the import code comment in src/gui/mainwindow.h
- [X] T003 [US1] Add slot refusalGivesTheReadersReason to tests/gui/test_import_damaged.cpp: SMPTE division and format 2 headers give `import.refused`, the status bar shows `midi.smpte_division` / `midi.unsupported_format`, the song hash is unchanged

## Phase 2: User Story 2 - A file that is not MIDI still says so (P1)

- [X] T004 [US2] In the same slot, a text file gives `import.not_midi` and "is not a standard MIDI file" in tests/gui/test_import_damaged.cpp
- [X] T005 [US2] Register `backlog.mg_3460.import_message_gives_real_reason` (mg_studio_tests test_import_damaged refusalGivesTheReadersReason, RESOURCE_LOCK qt-offscreen) in tests/qt/CMakeLists.txt

## Phase 3: Polish

- [X] T006 Build Release and run the quickstart.md tests (mg_3460, mg_1604, develop_idea)

## Dependencies

T001 -> T002; T003/T004 after T001; T005 after T003; T006 last. MVP: US1.

## Converge

- [X] T007 The MG-1604 slot refusesWithoutNotes expected import.not_midi for an MThd file refused in lenient mode, the case FR-001 changes; its code expectation now reads import.refused (no question, no notes, song unchanged still checked). The second MG-3460 case uses notes.mid, since a .txt file goes to the song-text import.

Converge 2026-12-18: all tasks done; targeted tests passed in the slot (build/t3.log: 461 of 461, including this feature's tests).

## Phase 4: Convergence

- [ ] T008 Assert in tests/gui/test_import_damaged.cpp refusalGivesTheReadersReason that the revision token and the unsaved (modified) state are unchanged after each refusal, not only the canonical hash, per FR-004 (partial)
