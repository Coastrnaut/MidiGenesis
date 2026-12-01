# Implementation Plan: MG-326 Read models

**Branch**: `worktree-agent-a96623e3bc1ab1894` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/workspace/read_model.h` / `src/workspace/read_model.cpp` to the Qt-free core:
`ReadModel` (immutable, built by `buildReadModel(const Snapshot&)`), `ReadModelPtr = shared_ptr<const ReadModel>`,
`ReadModelPublisher` (current model per branch behind a mutex, forward-only publish, subscribers notified outside the
lock, render tickets). `WriterQueue` gains `setPublisher(ReadModelPublisher*)`: after a successful commit, restore or
branch creation through its convenience methods, the writer thread snapshots the affected branch and publishes it
(publish strictly after commit). One core check covers immutability, stale render, ordering, subscriber isolation and
concurrent load/publish; the SQLite writer test adds a publication-after-commit case.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; std::shared_ptr to const values, std::mutex
**Primary Dependencies**: mg_core workspace service (MG-322), writer queue (MG-324)
**Testing**: `core.workspace_read_model_standalone` (all presets); `test_workspace_writer` extended (SQLite)
**Constraints**: no Qt; models never mutated after publication; no notification under the publisher lock

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass: red build first |
| VI Honest | Pass: immutability shown by byte comparison, not asserted |
| Studio 2.0 | Pass: publish after commit; readers never own mutable music |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/read_model.h
src/workspace/read_model.cpp
include/midigenesis/workspace/writer_queue.h, src/workspace/writer_queue.cpp   (setPublisher + publish after commit)
tests/core_standalone/workspace_read_model_check.cpp
tests/workspace_qt/test_workspace_writer.cpp                                   (publication case)
tests/CMakeLists.txt
docs/round3/research/mg-326-read-models.md
```

## Complexity Tracking

A mutex-guarded shared_ptr swap is used instead of std::atomic<std::shared_ptr> (S477) because the publisher also keeps
a per-branch map and subscriber list; readers copy the pointer under a short lock and then read without it.
