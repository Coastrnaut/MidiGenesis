# Tasks: MG-353 Portable archive

**Input**: `specs/353-mg-353-portable-archive/` (spec, plan, research, data-model, contracts).
**Tests**: test-first (constitution V): red-phase log under `.autonomy/evidence/MG-353/` before implementation.

## Phase 1: Setup

- [X] T001 Record the base commit in `.autonomy/evidence/MG-353/source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/core_standalone/workspace_archive_check.cpp`: CRC-32 of "123456789" = cbf43926; container round trip (empty entry, small entries, a 3 MiB file entry) read back by `readContainerDirectory` and `readContainerEntry` / `extractContainerEntry`; refusals: existing target (`ws.archive.exists`), truncated file and missing end record (`ws.archive.format`), a local header disagreeing with its central record (`localMatchesCentral == false`), overlapping entries (`ws.archive.format`), more than `maxEntries` (`ws.archive.limit`), flipped data byte on extract (`ws.archive.crc`, no target left); `mg.archive/1` codec round trip with canonical bytes and refusals (schema, entry hash not "64 lowercase hex", asset without licence, licence over 300 bytes); `exportArchive` on a memory store refused with `ws.store.not_supported` leaving no files
- [X] T003 [P] Write `tests/workspace_qt/test_workspace_archive.cpp` (real SQLite; see plan Testing) and extend `tests/gui/test_studio_backup.cpp` (action `actionExportArchive`, `MainWindow::exportArchive` success sentence and file present)
- [X] T004 Declare `include/midigenesis/workspace/archive_container.h` and `archive.h` with stub sources, register `workspace_archive_core_check` and `test_workspace_archive` (RUN_SERIAL) in `tests/workspace_saving.cmake`, build, save the failing run as `.autonomy/evidence/MG-353/red-phase.log`

## Phase 3: User Story 1 - one portable file (P1)

**Independent test**: `exportContainsEverything`, `snapshotOpensAlone`, `byteFlipRefused`.

- [X] T005 [US1] Implement `src/workspace/archive_container.cpp` (stored-only subset per data-model: "method 0, flags = UTF-8 (bit 11) only, version needed 10, made by 20 (MS-DOS host), external attributes 0, timestamps 1980-01-01 00:00", 4 GiB limit)
- [X] T006 [US1] Implement the manifest codec and `inspectArchive` in `src/workspace/archive.cpp` (exact entry set, CRC while extracting, SHA-256 and size, `verifyBackupFolder`)
- [X] T007 [US1] Implement `exportArchive` (target and asset validation, staging `createBackup`, partial file, inspect, publish without replacement, cleanup)

## Phase 4: User Story 2 - privacy defaults (P1)

**Independent test**: `transcriptsExcludedByDefault`, `noSecretsOrPaths`.

- [X] T008 [US2] Request `includeTranscripts = false` from `createBackup` for `ArchiveTranscripts::Excluded`; refuse `KeepProtected` in MG-353 (`ws.archive.transcripts`, until MG-355); manifest value "excluded"

## Phase 5: User Story 3 - licensed assets (P2)

**Independent test**: `assetsListedWithLicences`, `assetRefusalsLeaveNothing`.

- [X] T009 [US3] Asset validation: name "[A-Za-z0-9._-]{1,100} without a leading dot, unique ignoring ASCII case", licence "1..300 bytes, no control characters", regular file, at most 64

## Phase 6: User Story 4 - studio action (P2)

- [X] T010 [US4] `StudioDocument::exportArchive` in `src/gui/document.{h,cpp}`; File > Export Portable Archive... and `MainWindow::exportArchive` in `src/gui/mainwindow.{h,cpp}`
- [X] T011 [US4] Keyboard, capability and UX inventory rows (`docs/round3/ux/keyboard.md`, `capability-map.md`, regenerate `inventory.json`/`inventory.md`)

## Phase 7: Polish

- [X] T012 [P] Research note `docs/round3/research/mg-353-portable-archive.md`; new source S771 in the registers and the research-review inventory; `python -I scripts/research_check.py`
- [X] T013 Release build, targeted and workspace regression ctest, Qt-free core build and core ctest (-j 16); evidence README
- [X] T014 Commit the feature

## Dependencies

T001 → T002/T003 (parallel) → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012/T013 → T014.

## Requirement mapping

| Requirement | Tests |
|---|---|
| FR-001, FR-003 | exportContainsEverything; core codec |
| FR-002 | snapshotOpensAlone (header bytes 18/19 = 1, no side entries) |
| FR-004 | byteFlipRefused; core CRC/overlap/format refusals |
| FR-005 | refusal matrix with no leftovers |
| FR-006, FR-007, FR-010 | transcriptsExcludedByDefault, noSecretsOrPaths |
| FR-008 | assetsListedWithLicences, assetRefusalsLeaveNothing |
| FR-009 | test_studio_backup |

## Optional real validation (separate, not claimed)

- Opening the archive with third-party ZIP tools on other systems; moving it to a second Windows machine.
