# Implementation Plan: MG-364 Dependency invalidation

**Branch**: worktree branch (spec dir `364-mg-364-dependency-invalidation`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/orchestration/dependency_invalidation.h` + `src/orchestration/dependency_invalidation.cpp` (mg_core):

- `ReadSet` (plan flag, constraint ids or all, harmony flag, locks flag, motif ids or all, note reads with track list or all, region: whole song or 1-based bars) with canonical JSON (`mg.task.reads/1`, the MG-319 `tasks.read_set` payload) and `defaultReadSet(kindName, region)` per the clarified table (MG-358 kind names).
- `UpstreamChange upstreamChange(before, after)` between two revision envelopes: chord bars (coordinator footprint chordBars on both versions), motif ids (score motif definitions added, removed or changed; plan motifs count as plan), lock changes (MG-202 lock summaries compared; each changed item located by track and bars: track = all bars, note = its bar(s) before/after, chord = its bar, section = its bars), note cells (coordinator footprint cells), constraint ids (added, removed or changed), plan changed (plan state or plan hash differs).
- `staleReasons(reads, change)` and `evaluateInvalidation(subjects, change)` (final tasks skipped, candidates always evaluated; a candidate's reads = its task's reads plus note reads of its own footprint cells).
- `recordStaleLabels(store, ids, causingRevision, report, at)`: one write transaction appending `task.stale` events (subject = task id) and `candidate.stale` events (subject = the candidate's task id, payload = record hash) for stale verdicts; idempotent per (subject, causing revision).
- `staleLabels(store, task)` and `offerableCandidates(service, task)` (MG-363 list minus candidates labelled stale).
- `invalidateTaskCandidates(service, ids, task, reads, newHead, at)`: convenience that compares each stored candidate's base with the new head, evaluates and records.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX. **Dependencies**: coordinator `footprintBetween`, `orch::lockSummaryOf`, MG-320 envelopes, MG-363 candidates, workspace store events. **Storage**: append-only events (no migration). **Testing**: `tests/unit/test_dependency_invalidation.cpp` (fixture matrix: harmony, motif, lock (track/note/chord/section), notes, constraint, plan changes against 6+ tasks of different kinds and regions plus candidates; idempotency; reopen; offering filter; no task/branch change); Qt-free `core.dependency_invalidation`. **Constraints**: no dispatch, no branch writes, deterministic.

## Constitution Check

II pass (pure core + events); V test-first planned; VII labels hold ids, kinds, bars and hashes only; Studio 2.0 durability: labels durable and append-only. Post-design: pass.

## Project Structure

```text
include/midigenesis/orchestration/dependency_invalidation.h, src/orchestration/dependency_invalidation.cpp
tests/unit/test_dependency_invalidation.cpp, tests/core_standalone/dependency_invalidation_check.cpp
docs/round3/research/mg-364-dependency-invalidation.md; source S633
```
