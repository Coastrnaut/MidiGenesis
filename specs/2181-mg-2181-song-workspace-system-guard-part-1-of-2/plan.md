# Implementation Plan: Song workspace guards (MG-2181)

**Branch**: `feat/g008-workspace` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2181-mg-2181-song-workspace-system-guard-part-1-of-2/spec.md`

## Summary

Two small product changes and five acceptance tests.
- Checkpoint origin (AC-2): `WorkspaceService::checkpoint` takes an optional origin session (last parameter, default
  none) and stores it in the existing `checkpoints.session_id` column (no schema change). `CheckpointScheduler` gets an
  optional session in its options and passes it. A new Qt-free unit `workspace/checkpoint_origin.h` classifies a
  checkpoint against the session being resumed: verified | other_session | missing_session | unknown, with one sentence.
- Cross-role clashes (AC-4): after the single writer merged two or more jobs, `runParallelBatch` runs the existing
  MG-1471 `lineClashes` on the merged song and on the base, and lists in `BatchReport::crossRoleClashes` every clash whose
  two tracks were written (note footprint) by two different merged jobs and that the base did not have. Report only; not
  part of `digest()`.
- AC-1, AC-3: core checks over the memory store (`failNextCommitForTest`, `restoreVersion`, `saveCandidate`,
  `commitPromotion`).
- AC-5: a core check (failed commit gives no acknowledgement; SaveTracker never saved) and a Qt check on real SQLite files:
  after each acknowledged commit the database and its write-ahead file are copied as they are on disk and reopened; a
  COMMIT refused by the statement hook gives no acknowledgement; connection settings are the MG-337 durable class.

## Technical Context

**Language/Version**: C++20; mg_core Qt-free; Qt 6 Core/Sql only in the SQLite check
**Primary Dependencies**: workspace service, checkpoint scheduler, revision restore, candidate promotion, durability
(SaveTracker), orchestration parallel_roles, analysis line_clashes, workspace_qt SqliteWorkspaceStore
**Storage**: existing `checkpoints.session_id` column; no schema or file format change
**Testing**: core checks `tests/workspace/guards/*.cpp` (ac01..ac04, ac05 core part) and Qt check
`tests/workspace_qt/test_no_ack_before_flush.cpp`; CTest names from the ledger
**Target Platform**: Windows x64 of record; Linux and macOS same code
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: clash pass only when two or more jobs merged; O(notes^2) per bar as in MG-1471
**Constraints**: mg_core never links Qt; digests of existing batches unchanged; existing callers of checkpoint() unchanged
**Scale/Scope**: 1 new header/source pair, 4 edited sources, 5 checks

## Constitution Check

*GATE: passed before research and again after design.*

- Single durable song workspace service: all writes still go through the service; the classification reads only.
- Transactional changes, no silent fallback: AC-1 and AC-5 prove no partial commit and no acknowledgement on failure.
- Human control: an unverified checkpoint is never restored automatically.
- Qt-free core: the new unit and the clash pass are mg_core; only the SQLite check links Qt.
- Offline: no provider or network anywhere in the checks (mock jobs).

No violation to justify.

## Project Structure

```text
include/midigenesis/workspace/service.h, src/workspace/service.cpp       checkpoint(..., origin session)
include/midigenesis/workspace/checkpoint_scheduler.h, src/workspace/checkpoint_scheduler.cpp   options.session
include/midigenesis/workspace/checkpoint_origin.h, src/workspace/checkpoint_origin.cpp         new
include/midigenesis/orchestration/parallel_roles.h, src/orchestration/parallel_roles.cpp        crossRoleClashes
tests/workspace/guards/guards_check.cpp      core check, one entry per AC (ac01..ac05)
tests/workspace/CMakeLists.txt               registers backlog.cap_0543.ac01..ac05 (ac05 core part)
tests/workspace_qt/test_no_ack_before_flush.cpp   SQLite part of ac05
tests/workspace_saving.cmake                 registers it (RUN_SERIAL)
```

**Structure Decision**: one core check program with a case argument per AC (as `harmony_create_check`), so the five
names map to one binary; the SQLite part of AC-5 needs Qt Sql and lives beside the other workspace_qt checks. The
ledger name `backlog.cap_0543.ac05_no_ack_before_flush` is the SQLite check (it covers the real flush); the core part
runs as `core.workspace_guard_ack_core`.

## Complexity Tracking

None.
