# Implementation Plan: MG-363 Candidate storage

**Branch**: worktree branch (spec dir `363-mg-363-candidate-storage`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free core module, `include/midigenesis/orchestration/candidate_store.h` + `src/orchestration/candidate_store.cpp` (mg_core):

- `storeIngestedCandidate(service, ids, task, provenance, base, accepted, at)`: refuses anything but an accepted MG-362 result; returns the existing record when the task already stored the same (base revision, result hash); otherwise saves the candidate score with MG-329 `ws::saveCandidate` (agent version on a new draft branch `candidate/<role>-<base sequence>` forked at the base revision), then writes the record in one store transaction.
- `storeStagedCandidate(service, ids, task, provenance, base, verified, at)`: for a verified MG-362 staged proposal already stored by `song.propose`; writes only the record.
- Record transaction: patch blob (kind `patch`, canonical MG-362 patch JSON), record blob (kind `candidate`, `mg.candidate/1` canonical JSON), one `candidate.stored` event (subject = task id, payload = record hash, candidate revision, result hash). No migration; no store-port change.
- `listCandidates(service, task)`: replays `candidate.stored` events of the task (oldest first) and loads each record blob (hash-verified).
- `loadCandidate(service, recordHash)`: verifies record, patch (blob hash and `notePatchHash == resultHash`) and the candidate envelope (`ws::loadStoredCandidate`).
- `approveCandidate(bridge, record, label)`: MG-329 `ws::acceptStoredCandidate` against the record's base token (person only, stale refusal, hash equality).
- `evaluateCandidate(base, candidate, footprint)`: counts from `patchBetween`, footprint description, and the 39 baseline metrics (`computeMetrics`) of base and candidate, unknown metrics stored as null.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.
**Primary Dependencies**: MG-362 ingestion, MG-329 workbench bridge (`saveCandidate`, `loadStoredCandidate`, `acceptStoredCandidate`), MG-322 service and store port, MG-320 blobs, analysis `computeMetrics`.
**Storage**: existing revisions, branches, blobs and events only (no migration; another agent owns migrations 0005+).
**Testing**: `tests/unit/test_candidate_store.cpp` (QtTest, mg_core): store/list/load round trip, reopen with transcript retention zero (`WorkspaceService::open` on the same store, transcript settings disabled, zero transcripts), approval equals candidate hash, stale approval refused, idempotency, refusal of quarantined results, corruption detection (`MemoryWorkspaceStore::corruptBlobForTest`), read-only refusal, main head unchanged. `tests/workspace_qt/test_candidate_store_sqlite.cpp` (real SQLite files): store, close, reopen in a new process-local adapter, list and approve. Qt-free `core.candidate_store` check.
**Constraints**: offline; no provider; no transcript dependency; core Qt-free.

## Constitution Check

- II (deterministic local core): pass. - V (test-first): red phase planned. - VII (privacy): records hold ids, hashes, labels and numbers only. - Studio 2.0 durability ("persist every validated musical output before display"): pass; approval is the person's. Post-design: pass.

## Project Structure

```text
include/midigenesis/orchestration/candidate_store.h, src/orchestration/candidate_store.cpp
tests/unit/test_candidate_store.cpp, tests/workspace_qt/test_candidate_store_sqlite.cpp, tests/core_standalone/candidate_store_check.cpp
docs/round3/research/mg-363-candidate-storage.md; sources S372
```
