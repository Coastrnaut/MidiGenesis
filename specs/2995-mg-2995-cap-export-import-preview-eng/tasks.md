# Tasks: Import preview shows the parts' roles and lets the musician choose the lead (MG-2995)

**Input**: Design documents from `specs/2995-mg-2995-cap-export-import-preview-eng/`

**Tests**: requested by the ledger acceptance; each story writes its test first.

## Phase 1: Setup

(none)

## Phase 2: Foundational

- [ ] T001 Create include/midigenesis/analysis/import_preview.h and src/analysis/import_preview.cpp: `ImportPart`, `ImportPreview`, the suggestion by the declared lead rule and `applyLead` ("that part's role becomes Lead; every other Lead becomes Other; everything else stays")

## Phase 3: User Story 1 - see the roles and pick the melody (P1)

**Goal**: shown roles and imported roles agree. **Independent test**: `midi.import_preview_lead`, `gui.import_preview_lead`.

- [ ] T002 [US1] Write tests/core_standalone/import_preview_check.cpp: lines, choice, former leads, parts that cannot lead, suggestion, no choice leaves the song equal; the oracle function rejects two planted runs (choice ignored; other roles shown)
- [ ] T003 [US1] Create src/gui/import_preview_dialog.h and .cpp after contracts/import-preview.md, names as plain text
- [ ] T004 [US1] Show it in `MainWindow::importMidiFile` (src/gui/mainwindow.cpp, .h) after the unsaved-song question when a person picked the file; a test hook for paths from tests
- [ ] T005 [US1] Write tests/gui/test_import_preview.cpp: pick a part, compare table and opened song; no choice; cancel; answer the preview in tests/gui/test_import_damaged.cpp `estimateIsAFileType`, which uses the real file dialog

## Phase 4: User Story 2 - without a mouse (P2)

- [ ] T006 [US2] Case in tests/gui/test_import_preview.cpp: choose, import and cancel with keys alone; accessible names of list, choice and buttons; a name with markup stays text

## Phase 5: Polish

- [ ] T007 Register both tests (tests/analysis or tests/midi CMake list, tests/qt/CMakeLists.txt); a paragraph in the user guide's import section under docs/; build; run the gui import tests; record the fail check in quickstart.md

## Dependencies

T001 before all; T002 with T001; T003 before T004; T004 before T005, T006; T007 last. MVP: user story 1.
