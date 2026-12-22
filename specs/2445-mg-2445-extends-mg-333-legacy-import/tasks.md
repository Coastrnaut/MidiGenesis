# Tasks: Importing a very large project is refused cleanly (extends MG-333)

**Input**: specs/2445-mg-2445-extends-mg-333-legacy-import/ (plan, spec, research, data-model, contracts/import-too-large.md)
**Tests**: requested (backlog.r8_172.ac01).

## Phase 1: Setup

- [X] T001 Create the test program `mg2445_large_import` (case ac01, temp folder, in-process `mg::wscli::run`) in tests/workspace_qt/mg2445_large_import.cpp
- [X] T002 Register it in mg_qt_tests linking mg_ws_cli as `backlog.r8_172.ac01` (PASS_REGULAR_EXPRESSION "mg2445_large_import ac01: OK", TIMEOUT 300, offscreen) after the MG-2482 block in tests/qt/CMakeLists.txt

## Phase 2: User Story 1 - too-large projects refused before anything is created (P1)

- [X] T003 [US1] Map `io.too_large` of the project read to `ws.import.too_large` "The project file is larger than 256 MiB, the most a project file may hold; nothing was imported." in src/workspace/legacy_import.cpp
- [X] T004 [US1] Refuse in finish() a score whose stored text is larger than kMaxBlobBytes with `ws.import.too_large` "The song is larger than 64 MiB once stored, the most one song may hold; nothing was imported." in src/workspace/legacy_import.cpp; add the code to the error list in include/midigenesis/workspace/legacy_import.h
- [X] T005 [US1] ac01 cases: 257 MiB project file, a stored-song-over-64 MiB project (size asserted), with and without --json, into a new and an existing empty folder, with a journal: exit 3, the code and sentence, no temp path, target absent or still empty, source unchanged, in tests/workspace_qt/mg2445_large_import.cpp

## Phase 3: User Story 2 - fitting and old projects unchanged (P2)

- [X] T006 [US2] ac01 cases: a 50k-note project and a small ordinary project import (exit 0) and the stored head equals the project's song; the small one's score hash equals `readLegacy`'s, in tests/workspace_qt/mg2445_large_import.cpp

## Phase 4: Polish

- [X] T007 Build mg_qt_tests (and mg_core_tests) through the token; run `r8_172|test_ws_cli|legacy_import`
- [X] T008 Planted control: remove the stored-size check in src/workspace/legacy_import.cpp → ac01 fails; revert
- [X] T009 Interface index check and test-honesty; remove RESUME.md

## Dependencies

T001-T002 first; T003-T004 before T005; T006 after T001; T007-T009 last.

## Implementation Strategy

MVP: US1. Then US2 and polish.
