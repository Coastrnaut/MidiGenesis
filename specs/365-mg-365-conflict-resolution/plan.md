# Implementation Plan: MG-365 Conflict resolution

**Branch**: worktree branch (spec dir `365-mg-365-conflict-resolution`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/orchestration/conflict_resolution.h` + `src/orchestration/conflict_resolution.cpp` (mg_core):

- `conflictsBetween(base, candidate, reads, head)` (all revision envelopes): reasons
  - write: `overlapCells(proposalFootprint, interveningFootprint)` (coordinator; cells, chord bars, whole tracks, plan pointers);
  - id: stable note ids removed/modified by the proposal (MG-362 `patchBetween`) that the intervening change also touched (diff notesModified/Removed) or that no longer exist in head;
  - read / lock / constraint / plan: MG-364 `staleReasons(reads, upstreamChange(base, head))` mapped by kind;
  - track: additions to a track name that does not exist exactly once in head.
- `rebasePatch(patch, head.score, scope)`: MG-362 `checkNotePatch` on the head (the patch is by stable ids and track names, so it applies unchanged); passing result -> candidate on head.
- `rebaseCandidate(service, ids, task, reads, scope, stored, newHead, at)`: outcome Unchanged (head content equals base content), Conflict (reasons; `candidate.conflict` event), Invalid (recheck failed; recorded as conflict with the recheck issue codes), Rebased (MG-363 `storeIngestedCandidate` on newHead with the same provenance; `candidate.rebased` event old -> new record). Idempotent per (record, head revision).
- `conflictRecords(store, task)` lists staged-for-review conflicts.
- `mergeWithReads(base, proposals)` for concurrent proposals on one base: each `ConcurrentProposal{id, patch, reads}`; in order, a proposal conflicts with an earlier kept one on write overlap, shared stable id, or when the earlier proposal's change intersects its reads (MG-364 upstreamChange of base vs base+earlier); else kept. Extends the MG-206 `mergeProposals` decision vocabulary (kept / conflict) without changing it.

## Technical Context

C++20 MSVC /W4 /WX; dependencies MG-206 coordinator, MG-362, MG-363, MG-364; storage: append-only events; tests `tests/unit/test_conflict_resolution.cpp` (conflict matrix: same cell, same id, read harmony, removed note, new lock, constraint, plan, track removed; disjoint rebase approvable preserving the intervening edit; invalid recheck; idempotency; concurrent merge with reads) and Qt-free `core.conflict_resolution`.

## Constitution Check

II pass; V test-first; VII records hold ids/hashes/kinds; Studio 2.0: no automatic merge of conflicting notes, person approves. Post-design: pass.

## Project Structure

```text
include/midigenesis/orchestration/conflict_resolution.h, src/orchestration/conflict_resolution.cpp
tests/unit/test_conflict_resolution.cpp, tests/core_standalone/conflict_resolution_check.cpp
docs/round3/research/mg-365-conflict-resolution.md; source S634
```
