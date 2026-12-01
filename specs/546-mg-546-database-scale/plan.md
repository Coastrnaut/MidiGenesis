# Implementation Plan: MG-546 Database scale

**Branch**: `worktree-agent-a2e7e24cc65b3bdef` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`workspace_scale_bench` (tests/tools; Qt Core + Qt Sql through mg_workspace_qt; no widgets) builds workspaces of 1,000
and 5,000 versions through `WorkspaceService::commit` and the storage port (sessions, tasks, candidates, proposals,
decisions), samples the WAL size, times the store's lookups, records peak working set per size (one child process per
size), checks pruning (counts and version sets before/after reopen, TRUNCATE fold and journal maintenance), and runs
`EXPLAIN QUERY PLAN` (S758) on a second read-only connection for every store SELECT on a growing table. Plans that scan
a growing table or sort it through a temporary B-tree are fixed by migration `0007_history_indexes.sql` (S759: an index
on the equality column, plus the ORDER BY column, avoids the scan and the sort). A Qt-free core check pins the
migration; workspace_qt tests prove in-place upgrade from schema 6 without changing rows.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), SQL (SQLite bundled with Qt 6.11.1), Python 3 (report checker)
**Primary Dependencies**: mg_core (`WorkspaceService`, `roll::makeStressSong`, `envelopeFromScore`), mg_workspace_qt
(`SqliteWorkspaceStore`, `journalStatus`, `checkpointJournal`), Qt Sql for EXPLAIN on a separate read-only connection
**Storage**: temporary workspace directories
**Testing**: `perf.workspace_scale_smoke` (100 versions, plans + pruning + memory ratio reported), `perf.workspace_scale_record`
(checker over the recorded report), `perf.workspace_scale_plans` (every growing-table statement indexed, run on a
freshly built workspace; negative: the checker rejects a report containing a SCAN), schema tests updated for version 7
**Target Platform**: Windows x64 Release + Qt-free core preset (schema check)
**Constraints**: no direct table writes for building; EXPLAIN on a separate read-only connection; nothing deleted

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass: migration DDL embedded in mg_core as before; bench in tests |
| V Test-first | Pass: plan check + migration tests red before 0007 |
| VI Honest | Pass: measured with host/load; memory ratio reported met/missed |
| Studio 2.0 durability / history | Pass: additive indexes only; no history removed; migration pinned by SHA-256 |
| VII Provenance | Pass: S758, S759 |

## Design

- Content: `makeStressSong(546, 300, 16)`; version k changes the velocity of note k mod 300 (alternating) so every commit
  is a real new version.
- Per 50 versions: one session; per version: one task (base = that revision), one candidate (result blob), every 10th
  candidate a proposal + approve decision through the store transaction (same records as the MG-338 fixture).
- Lookups timed (100 samples each, random targets): open (store + service), history(main, 100), snapshotAt(old revision)
  (verified read), tasks(session), candidate(id), candidateForAttempt (none), proposals(Pending, 100), decisions(100),
  latestCheckpoint(main), events(100), commit of one more version.
- EXPLAIN statements: the store's SELECT texts on growing tables (copied verbatim from sqlite_store.cpp with `?`
  parameters), listed in the bench; each plan line recorded; a statement fails if any line starts with `SCAN <growing
  table>` without `USING`/`COVERING INDEX`, or contains `USE TEMP B-TREE`.
- Report `mg.workspace.scale.v1` (sizes, counts, WAL samples, lookup stats, plans, peak memory, pruning check, metadata);
  checker `scripts/workspace_scale_check.py` (fixtures + negatives).

## Project Structure

```text
src/workspace/schema/0007_history_indexes.sql   (new migration; kSchemaVersion 7)
include/midigenesis/workspace/schema.h          (kSchemaVersion)
tests/tools/workspace_scale_bench.cpp
scripts/workspace_scale_check.py
tests/fixtures/perf/workspace_scale_*.json
tests/performance.cmake
docs/round3/research/database-scale.md
.autonomy/evidence/MG-546/
```

## Complexity Tracking

A schema migration is the minimum change that makes the lookups indexed; it is additive (indexes only).
