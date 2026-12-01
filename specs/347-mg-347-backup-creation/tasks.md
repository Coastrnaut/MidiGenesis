# Tasks: MG-347 Backup creation

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/backup.md, quickstart.md
**Tests**: required (test-first; red-phase log in `.autonomy/evidence/MG-347/`)

## Phase 1: Setup

- [X] T001 Register `core.workspace_backup_standalone` (tests/core_standalone/workspace_backup_check.cpp) and `test_workspace_backup` (tests/workspace_qt/test_workspace_backup.cpp, RUN_SERIAL) in tests/workspace_saving.cmake
- [X] T002 Add research note docs/round3/research/mg-347-backup-creation.md and sources S700, S701 to docs/research/sources.json and docs/research/source-register.md, research-review inventory row in docs/round3/research/research-review.md

## Phase 2: Foundational (storage port)

- [X] T003 Add `SnapshotInventory`, `StoreReader::inventory()`, `WorkspaceStore::snapshotInto(path, scrubTables)` and `WorkspaceStore::integrityProblems()` with `ws.store.not_supported` defaults in include/midigenesis/workspace/store.h
- [X] T004 Implement `MemoryReader::inventory()` (schemaVersion = kSchemaVersion; revisions in sequence order; sorted blob hashes; counts) in src/workspace/store.cpp
- [X] T005 Forward `snapshotInto` and `integrityProblems` in `HealthGuardedStore` (include/midigenesis/workspace/health.h, src/workspace/health.cpp)
- [X] T006 Add streaming `sha256File(path)` (1 MiB chunks, returns hex and byte count) to include/midigenesis/core/project.h and src/core/project.cpp

## Phase 3: User Story 1 - back up while working (P1)

Independent test: real SQLite workspace with committed versions only in the write-ahead journal and a second reader;
backup; manifest equals recomputed; copy opened elsewhere has every live version equal.

- [X] T007 [US1] Write core test: manifest codec round trip (canonical bytes, unknown schema → `ws.backup.manifest`), `listBackups` reports an unreadable manifest as invalid (FR-011), `summarizeSnapshot` of a memory store, createBackup with a scripted store/opener publishes `<root>/<yyyymmddThhmmssmmmZ>-<8 hex>/` with exactly two files, manifest derived from the copy, in tests/core_standalone/workspace_backup_check.cpp
- [X] T008 [US1] Write Qt test: journal-only versions (`journalStatus().walBytes > 0`, no fold), held reader snapshot, backup, `verifyBackupFolder` ok, copy in a new folder opened writable equals live versions/heads, in tests/workspace_qt/test_workspace_backup.cpp
- [X] T009 [US1] Record red phase (stub header `backup.h` returning `ws.backup.not_implemented`) to .autonomy/evidence/MG-347/red-phase.log
- [X] T010 [US1] Implement include/midigenesis/workspace/backup.h and src/workspace/backup.cpp per contracts/backup.md (label "0..120 bytes, no control characters"; reasons manual | scheduled | named)
- [X] T011 [US1] Implement SQLite `inventory()`, `snapshotInto` (`VACUUM INTO` refused while a transaction is open or when the path exists; scrub tables, `journal_mode=DELETE`, `VACUUM` on a separate connection to the copy only), `integrityProblems` override and `sqliteStoreOpener()` in src/workspace_qt/sqlite_store.cpp and include/midigenesis/workspace_qt/sqlite_store.h

## Phase 4: User Story 2 - never half-written (P1)

- [X] T012 [US2] Core test: failures at snapshot, open, integrity, identity, manifest write and an existing target leave no published and no staging folder; root that is a file → `ws.backup.root`; label with control characters → `ws.backup.label`; memory store → `ws.store.not_supported`; no error message contains an absolute path (FR-008), in tests/core_standalone/workspace_backup_check.cpp
- [X] T013 [US2] Qt test: corrupt the copy (flip bytes) → `verifyBackupFolder` fails; tampered manifest → `ws.backup.mismatch`; live heads and event count unchanged after backup, in tests/workspace_qt/test_workspace_backup.cpp

## Phase 5: User Story 3 - no secrets or transcripts (P2)

- [X] T014 [US3] Qt test: live workspace with a transcript row and settings → copy has 0 rows in both tables and the live one keeps them; backup folder lists exactly `backup.sqlite`, `manifest.json`; `includeTranscripts = true` keeps them, in tests/workspace_qt/test_workspace_backup.cpp

## Phase 6: Polish

- [X] T015 Release build, targeted ctest, Qt-free core build + core ctest; logs and README in .autonomy/evidence/MG-347/; measured backup time of a 100-version workspace reported (SC-004)
- [X] T016 `python -I scripts/research_check.py`, `python -I scripts/research_review_check.py`

## Dependencies

Setup → Foundational → US1 → US2 → US3 → Polish. T007/T008 before T010/T011 (test-first).

## Optional real validation (not part of this feature's evidence)

- Backup on removable or network media and on a nearly full volume (manual, owner hardware).

## Phase 7: Convergence

- [X] T017 Replace the message of snapshot errors returned by createBackup with a plain sentence that names no file (code kept) in src/workspace/backup.cpp per FR-008 (partial)
- [X] T018 Save Release/core build and ctest logs, the test output with the measured time and a README in .autonomy/evidence/MG-347/ per T015 / SC-004 (partial)
