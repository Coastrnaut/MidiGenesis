# Implementation Plan: MG-564 Corruption recovery

**Branch**: `worktree-agent-aa2e56c0cdd6ee34e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A corruption campaign over copies of real SQLite song files, backups and portable archives, with an independent
verdict per damaged copy (detected / harmless / silent) and a content oracle that compares every stored table byte for
byte against the undamaged file. Reuses the existing detection layers only: the adapter's open checks and
`integrityProblems()` (integrity_check, foreign_key_check, blob re-hash), `WorkspaceService::verifyGraph(true)`, version
decode (`snapshotAt`), MG-347/349 backup verification and restore-as-new, MG-354 archive import gates, MG-335
`HealthGuardedStore` and `assessHealth`. Write-ahead journal recovery is exercised by reopening copies of the song file
plus a truncated or damaged journal taken while the song was open. Any silent outcome the campaign finds is a defect to
repair test-first in the detection layer that should have caught it (scope decided by the red run; recorded in tasks.md
convergence if it arises).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Core/Sql (test and adapter only)
**Primary Dependencies**: SqliteWorkspaceStore (MG-323), WorkspaceService, backup/restore (MG-347/349), archive
export/import (MG-353/354), health guard (MG-335)
**Storage**: no schema change planned
**Testing**: `test_fault_corruption` (QtTest, real files, RUN_SERIAL): slots databasePages, storedBlobs,
recoveryOptionsForDetectedDamage, backups, archives, incompleteJournal; seeds 564 (pages) and 565 (archives) printed
**Target Platform**: Windows x64
**Constraints**: damage only copies; hash originals before/after; read-only verdict connections; no network
**Scale/Scope**: about 400 page positions, one copy per stored blob, about 200 backup and 300 archive positions, about
2x(frames+1) journal cases

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free core | Pass: test only (any repair stays in the layer that owns the check) |
| IV Verified correctness, adversarial inputs | Pass: damaged files, independent oracle |
| V Test-first | Pass: the campaign is written and run before any repair |
| VI Honest claims | Pass: verdict counts reported, harmless outcomes require byte-identical content |
| Studio 2.0 (originals never overwritten, restore as new) | Pass |

## Project Structure

```text
tests/workspace_qt/test_fault_corruption.cpp
tests/fault_storage.cmake                         (registration)
docs/round3/research/mg-564-corruption-recovery.md
```

## Complexity Tracking

None.
