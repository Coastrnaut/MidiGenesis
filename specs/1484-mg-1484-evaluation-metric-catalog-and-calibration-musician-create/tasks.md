---
description: "Tasks for MG-1484 analysis shelf"
---

# Tasks: Re-analysis keeps both results

**Input**: `specs/1484-mg-1484-evaluation-metric-catalog-and-calibration-musician-create/`

**Tests**: requested by the ledger AC (`ws.analysis.reanalyse_keeps_both`).

## Phase 1: Setup

- [X] T001 Add src/workspace/analysis_shelf.cpp to the Qt-free workspace sources (find where the workspace service sources are listed in src/CMakeLists.txt)

## Phase 2: Foundational

- [X] T002 Declare in include/midigenesis/workspace/analysis_shelf.h: `kAnalysisRecordSchema = "mg.analysis_record/1"`, `Analyser {version; run}`, `defaultAnalyser()`, `AnalysisRecord {revision, scoreHash, analyserVersion, result}`, `ShelfEntry {record, status ("current"|"stale"|"damaged"), error}`, `StoreOutcome` (stored | already_present), `class AnalysisShelf {store; list}` and `reanalyse(WorkspaceService&, revision, const Analyser&, AnalysisShelf&)`

## Phase 3: User Story 1 - Re-analyse keeps both (P1)

- [X] T003 [US1] Validate the version: "1..64 bytes; letters, digits, '.', '-', '_', '+', space" else `ws.analysis.bad_version`
- [X] T004 [US1] `AnalysisShelf::store` writes `<root>/<revision>/<sha256(version) hex>.json` with `platform::saveAtomic`; if a file exists: same canonical result JSON and score hash → `already_present`, else `ws.analysis.conflict` and the file is untouched
- [X] T005 [US1] `reanalyse` reads the revision with `snapshotAt` (never commits, never generates), runs the analyser on `envelope.score`, and stores `{revision, revision.scoreHash, version, result}`; analyser errors are returned and nothing is written
- [X] T006 [US1] Write tests/core_standalone/analysis_shelf_check.cpp: MemoryWorkspaceStore with one committed song; analyse with "v1" and "v2" analysers; both records listed, v1 file byte-identical after v2; head token, revision count and score hash unchanged; conflicting v1 result refused (`ws.analysis.conflict`); repeat v1 → already_present; bad version refused; unknown revision refused
- [X] T007 [US1] Register `ws.analysis.reanalyse_keeps_both` (program `analysis_shelf_check`, "analysis_shelf_check: OK") in the tests CMakeLists that holds the workspace core_standalone tests

## Phase 4: User Story 2 - Stale and damaged (P2)

- [X] T008 [US2] `AnalysisShelf::list(revision, currentScoreHash)` returns entries ordered by analyser version text (byte order); score hash differs → `stale` (`ws.analysis.stale`); unreadable or wrong schema → `damaged` (`ws.analysis.damaged`); damaged files are listed, never deleted
- [X] T009 [US2] Extend the test with a stale record and a corrupted file

## Phase 5: Polish

- [X] T010 Build and run the new test plus the workspace suite (`ctest -R "^ws\."`) through the test token

## Dependencies

T001/T002 → T003 → T004 → T005 → T006/T007; T008 after T004; T009 after T008.

## Implementation strategy

MVP = US1; US2 adds status reporting.
