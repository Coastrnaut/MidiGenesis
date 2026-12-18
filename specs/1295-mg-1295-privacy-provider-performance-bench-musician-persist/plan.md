# Implementation Plan: Commit and Undo timed separately on the million-note song

**Branch**: `feat/w1-g001-provider` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free bench in the workspace module times one note edit in three stages - preview (build the edited song),
release-to-commit (`DocumentBridge::edit` returns with the version stored) and user Undo (`DocumentBridge::undo`) - and
checks the note multiset before, after the edit and after Undo. Stage functions can be replaced (plants only); the
verdict names each stage over its budget and fails when Undo does not restore the notes. The CTest check runs it on
the MG-543 notes1m song in a memory workspace and on a small song with planted slow store/Undo and a non-restoring Undo.

## Technical Context

**Language/Version**: C++20, mg_core (no Qt)
**Primary Dependencies**: DocumentBridge / WorkspaceService (MG-342/MG-379 undo), roll::makeStressCase (MG-543, test only)
**Storage**: MemoryWorkspaceStore in the check
**Testing**: `backlog.cap_0009.ac01_measure_commit_undo_million_notes` (mg_core_tests, RUN_SERIAL, TIMEOUT 900)
**Performance Goals**: preview <= 250 ms, release-to-commit <= 15 s, Undo <= 15 s on notes1m (optimized builds)
**Constraints**: no network, no special fast path; timing verdict only with NDEBUG
**Scale/Scope**: one header, one source, one check

## Constitution Check

- Qt-free core: pass. Honest measurement (no invented figures): pass; figures printed from the run.
Re-check after design: pass.

## Project Structure

```text
include/midigenesis/workspace/commit_undo_bench.h
src/workspace/commit_undo_bench.cpp
tests/core_standalone/commit_undo_bench_check.cpp
tests/core/CMakeLists.txt     # registration
```

## Artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/commit-undo-bench.md](contracts/commit-undo-bench.md),
[quickstart.md](quickstart.md)
