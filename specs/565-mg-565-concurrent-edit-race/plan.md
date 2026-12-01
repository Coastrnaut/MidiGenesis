# Implementation Plan: MG-565 Concurrent edit race

**Branch**: `worktree-agent-aa2e56c0cdd6ee34e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A race campaign on a real SQLite song file through the MG-324 `WriterQueue` (one writer thread owning the store and the
service). Every step is a writer job: observe (`DocumentBridge::head`), manual edit committed with the observed token
(`DocumentBridge::commitEnvelope`, kind manual_edit), undo (`DocumentBridge::undo`), stage (`orch::storeIngestedCandidate`
on the current head, bass note of bar 4), approve (`orch::approveCandidate` against the record's base token; on
`ws.service.stale` `orch::rebaseCandidate` against the current head, then `approveCandidate` of the re-validated record
or a staged conflict). Deterministic mode submits all 21 interleavings in order; random mode uses two real threads with
seeded delays. An independent read-only connection checks the whole history after each run (contract below). No product
change is expected; any violation found is repaired test-first.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Core/Sql (adapter, test)
**Primary Dependencies**: WriterQueue, WorkspaceService (revisionMetadata, snapshotAt, history), DocumentBridge,
candidate_store, conflict_resolution, dependency_invalidation (read sets), SqliteWorkspaceStore
**Testing**: `test_fault_edit_race` (QtTest, real file, RUN_SERIAL): everyInterleaving (42 schedules), randomizedThreads
(40 seeded runs)
**Constraints**: one writer per song; jobs never overlap; no network; no window

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass (test only) |
| V Test-first | Pass (campaign before any repair) |
| VI Honest claims | Pass (thread scheduling is not exhaustive; seeds recorded) |
| Studio 2.0: compare-and-commit, stale refusal, approval is the person's | Pass |

## Project Structure

```text
tests/workspace_qt/test_fault_edit_race.cpp
tests/fault_storage.cmake
docs/round3/research/mg-565-concurrent-edit-race.md
```
