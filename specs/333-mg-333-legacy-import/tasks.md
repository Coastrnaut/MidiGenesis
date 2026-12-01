# Tasks: MG-333 Legacy import

**Input**: specs/333-mg-333-legacy-import/ (plan.md, spec.md, contracts/legacy-import.md, data-model.md, research.md)
**Tests**: required (test-first, red log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.workspace_legacy_import_standalone` (links only mg_core) in tests/workspace_import.cmake, included from tests/CMakeLists.txt outside the Qt block

## Phase 2: Foundational

- [X] T002 Declare the import API (LegacyFormat, DroppedItem, LegacyRead, readLegacy, droppedJsonPaths, importScope "<= 2000 bytes", ImportOutcome, importLegacy) in include/midigenesis/workspace/legacy_import.h with error codes ws.import.format|read|plan|journal|not_empty|none

## Phase 3: User Story 1 - Project import (P1)

- [X] T003 [US1] Write the Qt-free check: canonical project imports with score-hash equality, locks kept, projectText of the imported score equals the source bytes, unknown keys `/legacyExtra` and `/tracks/0/colour` reported, source bytes unchanged, corrupt project (bad content hash) refused, importLegacy refuses a workspace with more than the initial version, in tests/core_standalone/workspace_legacy_import_check.cpp
- [X] T004 [US1] Record the red-phase log in .autonomy/evidence/MG-333/red.log
- [X] T005 [US1] Implement readLegacy for Project (raw body diff via droppedJsonPaths, SHA-256 of source bytes, file name only) and importLegacy (kind lock_change when locks exist, else manual_edit; reason "import <format> <file name>"; scope importScope) in src/workspace/legacy_import.cpp

## Phase 4: User Story 2 - MIDI import (P1)

- [X] T006 [US2] Add checks: MIDI from writeSmf imports with hash equality to smfToComposition; hand-built SMF with SysEx and an unmatched note-off reports both, in tests/core_standalone/workspace_legacy_import_check.cpp
- [X] T007 [US2] Implement the MIDI path (ImportReport counters and warning codes as DroppedItems) in src/workspace/legacy_import.cpp

## Phase 5: User Story 3 - MGL import (P2)

- [X] T008 [US3] Add checks: a model example plan imports attached with the score hash of mgl::compile(seed 1) and seed 7; an invalid plan is refused with ws.import.plan, in tests/core_standalone/workspace_legacy_import_check.cpp
- [X] T009 [US3] Implement the MGL path (parseAny, compile with seed, envelopeFromProject, kind mgl_compile) in src/workspace/legacy_import.cpp

## Phase 6: User Story 4 - Journal recovery (P2)

- [X] T010 [US4] Add checks: journal with two records plus torn tail -> last complete snapshot; with a project -> draft branch "recovered-journal" forked from the initial version, main untouched; alone -> main; empty/torn-only journal refused (ws.import.journal); journal bytes unchanged, in tests/core_standalone/workspace_legacy_import_check.cpp
- [X] T011 [US4] Implement the journal path in src/workspace/legacy_import.cpp

## Phase 7: Command line

- [X] T012 Add `import` tests to tests/workspace_qt/test_ws_cli.cpp: project + journal into a new directory on real SQLite, export roundtrip byte equality, sources unchanged, non-empty target refused (7) and untouched, invalid plan refused with no directory left, source inside target refused
- [X] T013 Implement `midigenesis_ws import [SOURCE] --into DIR [--journal FILE] [--format mgproj|midi|mgl] [--title T] [--seed N] [--json]` with read-first ordering and cleanup of created files in src/cli_ws/ws_cli.cpp; map ws.import.* codes in exitCodeFor

## Phase 8: Polish

- [X] T014 [P] Document import and the unsupported-field table in docs/guides/workspace-cli.md
- [X] T015 [P] Research note docs/round3/research/mg-333-legacy-import.md; source S592 (RFC 6901) registered; `python -I scripts/research_check.py`
- [X] T016 Release build, targeted ctest, Qt-free core build and core ctest; logs in .autonomy/evidence/MG-333/

## Dependencies

T001-T002 -> US1 -> US2, US3, US4 (same source file, sequential) -> T012-T013 -> polish.

## Parallel examples

T014 and T015 are independent of code.

## Implementation strategy

MVP = US1 (project import with hash equality); then MIDI, MGL, journal, command line.
