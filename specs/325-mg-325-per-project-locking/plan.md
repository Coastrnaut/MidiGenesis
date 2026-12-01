# Implementation Plan: MG-325 Per-project locking

**Branch**: `worktree-agent-a96623e3bc1ab1894` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `ProjectLock` and `openWorkspaceDirectory` to `mg_workspace_qt` (`include/midigenesis/workspace_qt/project_lock.h`,
`src/workspace_qt/project_lock.cpp`). The lock file `<dir>/workspace.lock` is opened with read/write sharing
(OPEN_ALWAYS) and an exclusive, fail-immediately byte-range lock is taken far beyond end of file (S474, S475); the file
body holds a small JSON holder description written by the owner and read by others. `openWorkspaceDirectory` acquires
the lock and opens the SQLite store writable, or opens it read-only with the holder diagnosis; `tryUpgrade` performs the
explicit handoff. A helper executable `workspace_lock_holder` acts as the other instance in two-process QtTests.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Win32 CreateFileW/LockFileEx/UnlockFileEx (Kernel32, linked by default)
**Primary Dependencies**: mg_workspace_qt (SqliteWorkspaceStore), mg_core (ids, utc_time, json)
**Testing**: `test_workspace_lock` (QtTest + QProcess with `workspace_lock_holder`), RUN_SERIAL (spawns processes)
**Constraints**: lock decided only by the OS lock; description never contains host/user/paths; no force takeover
**Scale/Scope**: 1 header, 1 source, 1 helper tool, 1 Qt test

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows | Pass: Win32 locking |
| II Qt-free core | Pass: adapter library only |
| V Test-first | Pass: red build first; two real processes |
| VI Honest | Pass: OS release delay after kill is handled by retry and reported |
| VII Privacy | Pass: no host, user or path in the lock file |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace_qt/project_lock.h
src/workspace_qt/project_lock.cpp
tests/tools/workspace_lock_holder.cpp
tests/workspace_qt/test_workspace_lock.cpp
tests/CMakeLists.txt
docs/round3/research/mg-325-per-project-locking.md
```

## Complexity Tracking

The lock range is placed beyond end of file so the description at offset 0 stays readable by other processes while
the range is locked (S474: an exclusive range lock denies other processes access to that range only).
