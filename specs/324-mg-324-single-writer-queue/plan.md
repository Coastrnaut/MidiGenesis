# Implementation Plan: MG-324 Single writer queue

**Branch**: `worktree-agent-a96623e3bc1ab1894` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `WriterQueue` to the Qt-free mg_core workspace module (`include/midigenesis/workspace/writer_queue.h`,
`src/workspace/writer_queue.cpp`): one std::thread that calls a storage factory and `WorkspaceService::open` on itself,
then runs submitted jobs one at a time in FIFO order from a bounded queue (mutex + condition variable). `submit<T>()`
returns `std::future<Result<T>>`; convenience methods wrap commit, restore, createBranch, checkpoint and snapshot.
`openReader(factory)` builds a reader service on the calling thread. Tests: a core check over the in-memory store and
a Qt test over the SQLite store (each reader thread with its own connection).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; std::thread, std::mutex, std::condition_variable, std::future
**Primary Dependencies**: mg_core workspace service/store (MG-322); mg_workspace_qt SQLite store for the Qt test (MG-323)
**Testing**: `core.workspace_writer_standalone` (all presets), `test_workspace_writer` (QtTest, SQLite)
**Constraints**: no Qt in core; no job runs on a caller thread; bounded queue; drain on stop
**Scale/Scope**: 1 header, 1 source, 2 tests

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: standard library threads only |
| V Test-first | Pass: red build first |
| VI Honest | Pass: latency thresholds are test bounds on this host, reported as observed values |
| Studio 2.0 durable composition | Pass: one writer, compare-and-commit unchanged, no silent rebase |

Post-design re-check: pass.

## Thread and transaction rules

- Writer thread: owns the store handle and service; every job runs here; each job opens and finishes its own
  service transactions (the service's commit is one write transaction). Jobs never overlap.
- Caller threads: only enqueue (O(1) under a mutex) and wait on futures if they choose.
- Reader threads: `openReader(factory)` on their own thread; never use the writer handle.
- Shutdown: `stop()` refuses new jobs, drains queued jobs, joins; the destructor calls `stop()`. The store and service
  are destroyed on the writer thread before it exits (thread-owned connections).

## Project Structure

```text
include/midigenesis/workspace/writer_queue.h
src/workspace/writer_queue.cpp
tests/core_standalone/workspace_writer_check.cpp
tests/workspace_qt/test_workspace_writer.cpp
tests/CMakeLists.txt
docs/round3/research/mg-324-single-writer-queue.md
```

## Complexity Tracking

Type-erased job list (std::function<void(WorkspaceService*, const Error*)>) so the template `submit` stays in the header.
