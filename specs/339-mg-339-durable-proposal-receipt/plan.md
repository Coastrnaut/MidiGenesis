# Implementation Plan: MG-339 Durable proposal receipt

**Branch**: `worktree-agent-a1c82768e324ac8e8` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add attempt records to the storage port (memory + SQLite) and a Qt-free `RequestJournal` in mg_core
(`include/midigenesis/workspace/request_journal.h`) that records a validated result as one transaction: proposed
envelope blobs, a `mg.candidate/1` document blob, optional patch/response blobs, candidate row, pending proposal,
attempt outcome (completed + usage), task waiting_review and a `candidate.received` event; the receipt is returned only
after commit. `recover()` marks dispatched attempts without a candidate uncertain (task uncertain, event), idempotent,
never dispatching. A child-process tool reaches exact points (validated-but-uncommitted, committed) and is killed by
the parent with QProcess::kill (TerminateProcess); the parent reopens and verifies exact restoration or uncertainty.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (workspace, orchestration lockViolations); mg_workspace_qt for the SQLite tests
**Storage**: schema 0001 attempts/candidates/proposals/tasks (no migration)
**Testing**: `core.workspace_receipt_standalone` (memory store: atomic receipt, refusals, injected commit failure,
recovery idempotence, exact restore); `test_workspace_crash` (QtTest + `workspace_crash_child` killed at two points;
real files); existing workspace tests
**Constraints**: core Qt-free and network-free; no dispatch code; receipt only after commit
**Scale/Scope**: 1 header + source, store port extension, 1 core check, 1 Qt test, 1 child tool

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: journal in mg_core; the child tool is test-only |
| III Modular | Pass: providers untouched; journal is the persistence side of section 5 item 2 |
| IV Bounded input | Pass: provenance <= 4000 bytes, metrics <= 64 KiB, diagnostic code <= 64 |
| V Test-first | Pass: red phase logged |
| VI Honest | Pass: process kill only (TerminateProcess); no power-cut claim; mock results are labelled native/test |
| VII Privacy | Pass: opaque profile ids; raw response not stored unless passed explicitly |
| Studio 2.0 | Pass: no automatic network on reopen; uncertain state exposed, not hidden |

Post-design re-check: pass.

## Interfaces

Store port (store.h): `DispatchState {Intent, Dispatched, Completed, Failed, Uncertain, Cancelled}` + names; `Usage`;
`AttemptRecord`; reader `attempt(id)`, `attempts(std::optional<DispatchState>, limit)` (oldest first),
`candidateForAttempt(id)`, `proposals(std::optional<ProposalStatus>, limit)` (oldest first); transaction
`insertAttempt`, `transitionAttempt(id, expected, next, usage, responseHash, at)` (compare-and-set),
`setTaskStatus(id, status, reason, at)`.

Journal: `recordReceipt(ReceiptInput) -> Result<Receipt>`, `recordFailure(attempt, code, usage) -> Status`,
`recover() -> Result<RecoveryReport>`, `availableProposals(limit)`, `proposal(id) -> Result<AvailableProposal>`
(verified decode of the candidate envelope). Errors `ws.journal.state`, `ws.journal.invalid`, `ws.journal.not_found`,
`ws.store.*`, `ws.envelope.*`.

## Project Structure

```text
include/midigenesis/workspace/store.h, request_journal.h (new); src/workspace/store.cpp, request_journal.cpp (new)
src/workspace_qt/sqlite_store.cpp
tests/core_standalone/workspace_receipt_check.cpp (new)
tests/tools/workspace_crash_child.cpp (new); tests/workspace_qt/test_workspace_crash.cpp (new); tests/CMakeLists.txt
docs/round3/research/mg-339-durable-proposal-receipt.md; sources S554 (TerminateProcess), S555 (QProcess)
```
