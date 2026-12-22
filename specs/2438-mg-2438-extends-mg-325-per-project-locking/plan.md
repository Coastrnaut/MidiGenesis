# Implementation Plan: Per-project locking, follow-up (MG-2438, extends MG-325)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test additions on the MG-325 lock (library mg_workspace_qt), with a product fix only if a test finds one.

- **AC-1 (follow)**: tests/tools/workspace_lock_holder.cpp gains a stdin command `commit <pitch>` that commits one edited
  version on main through its `WorkspaceService` and prints `committed <sequence>`. A new QtTest program
  tests/workspace_qt/test_lock_follow.cpp starts the holder, opens read-only with `openWorkspaceDirectory`, reads
  `snapshot("main")` (sequence s), sends `commit`, and reads again: the sequence is s+1 and the song has the new note; a commit
  from the opener is refused with `ws.service.read_only`. The planted "reverted" copy is a test-local view that keeps its first
  `Snapshot` and answers every read with it; the oracle "the opener's read equals the writer's last committed sequence" rejects
  it. If the real read path were stuck on an old head (a long-lived read transaction in `SqliteWorkspaceStore`), the fix goes in
  the store's read path, and MG-325's tests guard it.
- **AC-3 (stale description)**: with the holder live, the test overwrites the description at the start of workspace.lock (the
  file is opened with share-write; the lock covers one byte at offset 2^40, project_lock.cpp ~141, ~240) with a valid
  `mg.workspace.lock/1` body whose state is "released". Then: `openWorkspaceDirectory` is read-only with
  `diagnosis.status == HeldByOther`; `tryUpgrade` returns false; `probeLock` says `held`; the message names the holder's pid
  from the rewritten body and does not contain "released" or "free". The planted copy is a test-local `trustingAcquire` that
  reads the body and treats "released" as free; the oracle "a live holder is never claimed" rejects it. The unreadable-body
  case (MG-325 `descriptionHasNoPersonalDataAndUnreadableIsReported`) is re-run unchanged.
- **AC-2**: split **MG-2438-gui** (studio window title and status text in read-only mode, reopen as writable after the first
  window closes, the studio's follow of the writer's head via `StudioDocument::followCommittedHead`); studio window slot.

## Technical Context

**Language/Version**: C++20, Qt 6 Test (mg_workspace_qt is the Qt-side library; mg_core untouched)

**Primary Dependencies**: `openWorkspaceDirectory`, `tryUpgrade`, `probeLock`, `LockDiagnosis` (workspace_qt/project_lock.h); `WorkspaceService` (workspace/service.h); `SqliteWorkspaceStore`

**Storage**: the existing workspace directory (workspace.sqlite, workspace.lock) in a `QTemporaryDir`

**Testing**: QtTest program `test_lock_follow` registered in tests/qt/CMakeLists.txt beside `test_workspace_lock` (~204-210), with the same holder definitions; backlog tests run single QtTest functions by name

**Target Platform**: Windows x64 record (LockFileEx); Linux and macOS through the POSIX lock path (MG-990)

**Project Type**: tests plus an optional store fix

**Performance Goals**: each test under 30 s (holder start, one commit)

**Constraints**: no change to the lock file format or the lock rule; mg_core changes only on a T006 finding (a store read-path fix, Qt-free); GUI parts in the split

**Scale/Scope**: one new QtTest file, one holder command, one CMake block

## Constitution Check

- I: Windows primary; POSIX path exercised on Linux/macOS CI. PASS.
- II: mg_core touched only on a read-path finding and then without Qt; Qt stays in mg_workspace_qt. PASS.
- Studio 2.0: one writer, read-only refusal unchanged; nothing stored differently. PASS.
- V/VI: both planted copies must fail their oracles. PASS.

Re-check after design: PASS.

## Project Structure

```text
tests/tools/workspace_lock_holder.cpp       # "commit <pitch>" command
tests/workspace_qt/test_lock_follow.cpp     # followerSeesWriterVersions, plantedStaleFollowerRejected,
                                            # staleReleasedLiveHolder, plantedTrustingAcquireRejected
tests/qt/CMakeLists.txt                     # backlog.r8_165.* registration
src/workspace_qt/ (only on a finding)
```

## Splits

- **MG-2438-gui** (AC-2): studio window read-only text, reopen as writable after the first window closes, and the window's follow of the writer.

## Complexity Tracking

None.
