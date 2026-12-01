# Implementation Plan: MG-351 Power-loss testing

**Branch**: `worktree-agent-a9d39b3f4f9744adb` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Test-only feature (no product code change). A helper executable `workspace_powerloss_child` (tests/tools) opens a
real workspace file with `SqliteWorkspaceStore`, creates or opens the song, and commits N versions through
`WorkspaceService::commit`, printing `ACK <n> <version id> <envelope hash>` (flushed) after each successful commit. With
`--kill <save> <statement> <before|after>` it installs the MG-337 statement hook, counts statements of the chosen save
(one write transaction) and calls `TerminateProcess(GetCurrentProcess(), 9)` inside the hook at the chosen point; with
`--count` it prints `STATEMENTS <save> <k>` for every save. `test_workspace_powerloss` (Qt test) first counts the
statements of save 3, then for every statement k and both phases runs the helper on a fresh copy of a prepared
workspace, waits for exit code 9, parses ACK lines and reopens the file: all acknowledged versions present with equal
envelope hash; the in-flight version all-or-nothing (version count is acks or acks+1 only for kills after COMMIT, and
then the extra version decodes fully); integrity clean; a new commit succeeds. It also kills the helper between saves
(QProcess::kill after reading an ACK) for 10 cycles on one file. In-process, the statement hook returns a simulated
`ws.store.io` error at every statement index of one commit: commit fails, head/versions/events/blobs unchanged,
integrity clean, retry commits. Evidence separates termination results, simulated failures and the not-performed
power-cut validation; research note documents an optional owner procedure.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 (QProcess in the test, Qt Sql via the adapter)
**Primary Dependencies**: SqliteWorkspaceStore statement hook (`setStatementHookForTest`), WorkspaceService
**Storage**: none new
**Testing**: `test_workspace_powerloss` (RUN_SERIAL) with `workspace_powerloss_child`
**Constraints**: Windows-only termination call in the helper (the project is Windows-only); test-time only; no claim
beyond process termination

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free core | Pass: no core change |
| V Test-first | Pass: the test is the deliverable; a red phase runs it against a helper stub |
| VI Honest evidence | Pass: process termination and simulated failures only; power cut explicitly not performed |

Post-design re-check: pass.

## Interfaces

See [contracts/powerloss-child.md](contracts/powerloss-child.md) and [data-model.md](data-model.md).
