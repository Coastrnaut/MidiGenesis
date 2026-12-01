# Tasks: MG-390 Portable history

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/history-manifest.md](contracts/history-manifest.md)
**Tests**: required (test-first; red-phase log in .autonomy/evidence/MG-390/red-phase.log)

## Phase 1: Foundational (tests first)

- [X] T001 Declare include/midigenesis/workspace/history_manifest.h (HistoryManifest, build, JSON, verifyHistoryObjects) and `std::optional<HistoryManifest> history` in SnapshotSummary (include/midigenesis/workspace/backup.h)
- [X] T002 Write tests/core_standalone/workspace_history_manifest_check.cpp; register `core.workspace_history_manifest_standalone` in tests/workspace_alternatives.cmake
- [X] T003 Write tests/workspace_qt/test_history_portability.cpp; register in tests/CMakeLists.txt (Qt + SQLite)
- [X] T004 Stubs; build; record failing runs in .autonomy/evidence/MG-390/

## Phase 2: User Story 1 - roundtrip (P1)

- [X] T005 [US1] buildHistoryManifest in src/workspace/history_manifest.cpp (graph, branches by id, names fold, removed sequences, objects from versions plus candidate.stored / candidate.promoted records still stored, canonical JSON, digest)
- [X] T006 [US1] summarizeSnapshot fills history; summary JSON writes/reads it (src/workspace/backup.cpp)
- [X] T007 [US1] Qt roundtrip: exportArchive -> importArchiveAsNewWorkspace -> equal manifests, every version decodes with equal hash, graph clean

## Phase 3: User Story 2 - verification (P1)

- [X] T008 [US2] verifyBackupFolder compares history when present (object bytes re-hashed by the integrity report, decoded on restore, checked explicitly with verifyHistoryObjects after import); older manifests verify as before
- [X] T009 [US2] Tests: altered manifest history refused (ws.backup.mismatch); manifest without history still verifies

## Phase 4: User Story 3 - secrets (P1)

- [X] T010 [US3] Tests: a transcript holding a key-shaped fake string is absent from the archive manifest and the imported workspace; manifest JSON holds no transcript fields

## Phase 5: Docs and verification

- [X] T011 [P] Source S874, docs/round3/research/mg-390-portable-history.md
- [X] T012 Release build, targeted ctest (incl. existing backup/restore/archive suites), core build and core ctest; evidence README
