# Tasks: MG-564 Corruption recovery

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/corruption-verdict.md
**Tests**: required (constitution V; red run recorded in .autonomy/evidence/MG-564/)

## Phase 1: Setup

- [X] T001 Register `test_fault_corruption` (QtTest, mg_workspace_qt, RUN_SERIAL, TIMEOUT 900) in tests/fault_storage.cmake
- [X] T002 [P] Research note docs/round3/research/mg-564-corruption-recovery.md and source S921 in docs/research/sources.json and source-register.md (reuse S368, S360)

## Phase 2: Foundational

- [X] T003 Truth fixture and verdict oracle in tests/workspace_qt/test_fault_corruption.cpp per contracts/corruption-verdict.md (read-only open, integrity, graph, decode, canonical table dump; damaged copy SHA-256 unchanged)

## Phase 3: User Story 1 - never silent (P1)

- [X] T004 [US1] Slot `databasePages`: 4 fixed positions per page (offset 100 on page 1), 13 header fields, 200 seeded positions (seed 564); silent == 0; original hash unchanged
- [X] T005 [US1] Slot `storedBlobs`: alter the last byte of every stored blob in its own copy; every copy detected
- [X] T006 [US1] Slot `backups`: every 61st byte of the backup database and every 7th manifest byte; refused -> no folder; accepted -> every version equals the truth; backup files unchanged
- [X] T007 [US1] Slot `archives`: every 53rd byte, last 200 bytes, 100 seeded positions (seed 565); refused -> nothing created; accepted -> equal to the source; archive unchanged
- [X] T008 [US1] Run the campaign before any repair and record the red/first-run log in .autonomy/evidence/MG-564/red-phase.log; any silent outcome becomes a repair task in the detection layer (convergence)

## Phase 4: User Story 2 - recover without losing the original (P1)

- [X] T009 [US2] Slot `recoveryOptionsForDetectedDamage`: damaged live song: HealthGuardedStore refuses writes (ws.health.corrupt), assessHealth issues each with an action, read-only history readable, verified backup restored as a new folder equal to the backup, damaged file hash unchanged

## Phase 5: User Story 3 - interrupted journal (P2)

- [X] T010 [US3] Slot `incompleteJournal`: copy song + journal while open after 6 acknowledged edits; cut at every frame boundary and mid-frame, damage 3 frames; head is an acknowledged version with the exact prefix history, every version decodes, integrity clean

## Phase 6: Polish

- [X] T011 Release build + targeted ctest (corruption, restore, backup, archive_import, health); core-only Release build + core ctest; evidence README in .autonomy/evidence/MG-564/
- [X] T012 `python -I scripts/research_check.py` and `ctest -R "^(governance|docs)\."`

## Dependencies

T001-T003 -> T004..T007 -> T008 -> (repairs if any) -> T009, T010 -> T011/T012.

## Optional real validation (not automated)

Damage from real failing media and sync tools is owner-only; not claimed.

## Phase 7: Repair from the first run (recorded during implement, T008)

- [X] T013 [US1] The first run found 11 silent copies (a damaged byte inside a stored timestamp or a JSON event payload left a structurally valid row; integrity_check, foreign keys, blob hashes, the graph check and every version decode all passed). Add record well-formedness checks to `SqliteWorkspaceStore::integrityProblems()` in src/workspace_qt/sqlite_store.cpp per contracts/record-checks.md; rerun: 0 silent
- [X] T014 [US1] Reduce backup and archive sampling (every 509th / 13th / 1021st byte, last 120 archive bytes, 60 seeded) so each slot finishes inside the 5-minute QtTest function limit, and record the counts in tests/workspace_qt/test_fault_corruption.cpp output
