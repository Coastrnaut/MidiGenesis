# Implementation Plan: MG-356 Persistence end-to-end

**Branch**: `worktree-agent-a603427acd7d46769` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Test-only integration gate over the saving and recovery phase. `tests/support/persistence_fingerprint.h` (Qt-free,
header-only) computes the fingerprint of FR-001 from a store: branch heads, main revision id and token, undo/redo depth
(`WorkspaceService::undoState`), sessions, tasks, attempts (`attemptsForSession`), proposals, decision count and stored
role candidates (`orch::listCandidates`). `tests/tools/workspace_e2e_child.cpp` builds a song on a real SQLite file up
to one of eight stages through the production paths - session with a brief blob, task and `RequestJournal::recordIntent`,
`dispatch` with a stand-in sender that appends to `<db>.requests.log`, `recordReceipt`, `storeIngestedCandidate`,
`approveCandidate` through `DocumentBridge`, `DocumentBridge::undo`, `DocumentBridge::edit` - prints the fingerprint and
blocks until killed. `tests/workspace_qt/test_workspace_persistence_e2e.cpp` kills it (TerminateProcess), reopens,
compares fingerprints, checks per-stage contents, the request log and attempt state, exports (MG-353) and imports
(MG-354) the restarted song and compares again; a sensitivity case shows a changed proposal status changes the
fingerprint.

## Technical Context

**Language/Version**: C++20; test code only (no production change)
**Primary Dependencies**: MG-339/340 journal, MG-361 candidates, MG-379 undo, MG-353/354 archive
**Testing**: `test_workspace_persistence_e2e` (RUN_SERIAL; 8 stage slots + sensitivity)
**Constraints**: offline; no provider; process-kill evidence only

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Pass: the matrix is the deliverable; its first run is recorded |
| VI Honest evidence | Pass: process kills are real; power cut not claimed; stand-in request labelled |
| II Offline | Pass: no network code; stand-in log only |

Post-design re-check: pass.

## Interfaces

See [contracts/matrix.md](contracts/matrix.md).

## Project Structure

```text
tests/support/persistence_fingerprint.h
tests/tools/workspace_e2e_child.cpp
tests/workspace_qt/test_workspace_persistence_e2e.cpp
tests/workspace_saving.cmake
docs/round3/research/mg-356-persistence-end-to-end.md
```
