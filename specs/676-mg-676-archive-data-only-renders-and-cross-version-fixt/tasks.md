# Tasks: Archive data-only renders and cross-version fixture (MG-676)

**Input**: spec.md, plan.md, data-model.md, contracts/archive-renders.md, research.md
**Tests**: required (test-first). Named tests: `core.r6_archive_data_only`, `core.r6_archive_cross_version`.

## Phase 1: Setup

- [X] T001 Register `core.r6_archive_data_only` and `core.r6_archive_cross_version` in tests/core/CMakeLists.txt (Qt-free program `r6_archive_check` in mg_core_tests; full-build program `r6_archive_sqlite_check` in mg_qt_tests linking mg_workspace_qt; both tests use the full-build program when MIDIGENESIS_BUILD_QT, the Qt-free one otherwise); add `tests/fixtures/r6/archive/*.mgarchive binary` to .gitattributes

## Phase 2: Foundational

- [X] T002 Declare the render API in include/midigenesis/workspace/archive_renders.h (`kArchiveRendersPrefix` "renders/", `kArchiveRenderIndexEntry`, `kMaxRenderedHeads` = 64, schemas `mg.archive.notes/1` and `mg.archive.renders/1`, `validArchiveRenderName`, `ArchiveRenderSet`, `renderHeads`, `noteListJsonFromSmf`) and a red-phase stub in src/workspace/archive_renders.cpp
- [X] T003 Add `ArchiveRequest::renders` (default true), `ArchiveReport::renderBytes`/`renderedHeads`, `ArchiveInspection::renderDirectory` in include/midigenesis/workspace/archive.h; declare `ArchiveRenders` and `readArchiveRenders` in include/midigenesis/workspace/archive_container.h

## Phase 3: User Story 1 - Read the notes of an archive without MidiGenesis (P1)

**Goal**: archives carry SMF + note list per branch head, readable from the file alone.
**Independent test**: `core.r6_archive_data_only`.

- [X] T004 [US1] Write tests/core/r6_archive/r6_archive_checks.h: independent SMF reader (MThd/MTrk, VLQ, running status, note on/off pairing FIFO per channel/key, no MidiGenesis code) and the data_only checks: two-branch MemoryWorkspaceStore workspace, renderHeads, index fields (branch, kind, revision, score_hash, midi, notes; sorted by branch name; shared head), SMF notes == note list == score (with the V3 export report for rewrites), empty score, branch without head, cap 64 with `truncated`, container written with renders and read by readArchiveRenders (no database), altered render -> ws.archive.hash, unlisted render and bad render name -> ws.archive.entries, archive manifest accepts renders, exact key sets of note list and index (FR-012: nothing beyond notes, track fields, ids and hashes); in the full-build program also a real SQLite export with renders on (entries listed, renderBytes > 0, inspectArchive extracts them) and off (no renders/ entry, renderBytes 0); tests/core/r6_archive/r6_archive_check.cpp and r6_archive_sqlite_check.cpp (mode data_only); run it red
- [X] T005 [US1] Implement src/workspace/archive_renders.cpp: note list from the written SmfFile (track index = SMF track - 1, notes sorted by start, pitch), tempos from the time map, overlap rewrites count, index JSON, heads from branches with a head (archived included), distinct revisions, newest 64 by branch creation when more
- [X] T006 [US1] Implement readArchiveRenders in src/workspace/archive_container.cpp (manifest first, every renders/ entry bounded 16 MiB, CRC and SHA-256 against the manifest; ws.archive.entries for unlisted or misnamed render entries; empty result when none)
- [X] T007 [US1] Extend src/workspace/archive.cpp: exportArchive renders from the staged backup opened read-only (when `renders`), adds entries, reports renderBytes/renderedHeads; inspectArchive accepts and extracts render entries to `<scratch>/renders/`
- [X] T008 [US1] Allow render entries in src/workspace/archive_import.cpp (asset size cap; ignored by import)
- [X] T009 [US1] Run core.r6_archive_data_only green plus the existing archive tests (`core.workspace_archive`, `test_workspace_archive`, `test_workspace_archive_import`)

## Phase 4: User Story 2 - A committed archive keeps opening (P1)

**Goal**: committed fixture opened and reproduced by every later build.
**Independent test**: `core.r6_archive_cross_version`.

- [X] T010 [US2] Write the cross_version checks in tests/core/r6_archive/r6_archive_checks.h (container + manifest + every entry hash, renders without database, mg reader and independent reader equal the note list, expected.json counts/hashes, flipped render byte -> ws.archive.hash) and tests/core/r6_archive/r6_archive_sqlite_check.cpp (adds inspectArchive with the SQLite opener and re-render of every head from the archived snapshot, byte-equal); core-only build prints "skipped: no project store" for AS 2.3; run red (no fixture yet)
- [X] T011 [US2] Write the fixture with the product CLI (midigenesis_ws import tests/fixtures/r6/main/songs/main-01.mgl; studio export --format archive) into tests/fixtures/r6/archive/v1-main-01.mgarchive, with expected.json (`mg.r6.archive_fixture/1`) and README.md (commands, writing commit)
- [X] T012 [US2] Run core.r6_archive_cross_version green

## Phase 5: Polish

- [X] T013 Write tests/core/r6_archive/README.md (the MG-353 contract stays unchanged: a gated feature's spec is never edited; the render entries are specified in this feature's contracts/archive-renders.md)
- [X] T014 Test-count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_archive_data_only|core\.r6_archive_cross_version)$"` reports 2; run the named tests
- [X] T015 Write the evidence under .autonomy/evidence/MG-676/ (command, exit code, log sha256, revision); checklists 0 unchecked

## Dependencies

Setup -> Foundational -> US1 -> US2 (the fixture needs the export of US1) -> Polish. T005/T006 touch different files.

## Implementation strategy

MVP = US1 (renders in every new archive); US2 then pins the format with the committed fixture.
