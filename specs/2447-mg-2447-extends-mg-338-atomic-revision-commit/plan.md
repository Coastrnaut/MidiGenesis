# Implementation Plan: MG-2447 Extends MG-338 Atomic revision commit

**Branch**: `feat/r7-g027-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2447-mg-2447-extends-mg-338-atomic-revision-commit/spec.md`

## Summary

Add a read-only resolver for a save whose acknowledgement was lost (MG-338's after-COMMIT fault): it reads the
branch's stored head through the Song Workspace Service and moves the MG-337 save status to saved, marked as confirmed
by read-back, only when the head is exactly one step after the save's base and carries the intended envelope hash;
otherwise it reports not persisted or diverged and the status stays failed. Add one SQLite test program that runs
MG-338's approval fault matrix and checks, on reopen through the product reader, the linked-component invariants
(AC-2) and the per-component digests against the before/after state (AC-3).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux and macOS CI)

**Primary Dependencies**: mg_core workspace module (Qt-free); the SQLite adapter mg_workspace_qt only in the test

**Storage**: existing workspace SQLite schema, unchanged (no migration)

**Testing**: CTest; one Qt-free core check in mg_core_tests and one SQLite program in mg_qt_tests

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application library (Song Workspace Service)

**Performance Goals**: resolution reads two snapshots; the fault matrix (about 2 x N fresh workspaces, N about 25)
runs well under the 300 s test timeout

**Constraints**: Qt-free core; read-only resolution; no resend; no schema or golden change; offline

**Scale/Scope**: one header and source in src/workspace, two test programs, CMake registration

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: plain C++20 and CMake; no new dependency. PASS
- II Local-first, offline, deterministic core: the resolver is in mg_core, Qt-free, reads only; the test fixture uses a
  deterministic id generator and clock. PASS
- III Modular engines: the resolver uses only the public WorkspaceService API. PASS
- IV MIDI correctness: no MIDI change. PASS
- V Proportionate, honest verification: AC tests run on real files with planted faults; the planted MG-338-only path
  is shown to stay failed. PASS
- VI No unsupported claims: power-loss safety stays out of scope and is said so. PASS
- VII Provenance/privacy: nothing new stored; no transcript or credential touched. PASS
- Studio 2.0 durable composition: the service stays the only durable store; a failed save keeps billable work paused
  until the read-back proves the version. PASS

## Project Structure

### Documentation (this feature)

```text
specs/2447-mg-2447-extends-mg-338-atomic-revision-commit/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/save-resolution.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/save_resolution.h   # LostSaveQuery, LostSaveOutcome, LostSaveResolution, resolveLostSave
src/workspace/save_resolution.cpp
include/midigenesis/workspace/durability.h        # SaveView::confirmedByReadBack, SaveTracker::confirmedFromReadBack
src/workspace/durability.cpp
tests/core_standalone/mg2447_lost_save_check.cpp  # Qt-free, memory store (core.mg2447_lost_save)
tests/workspace_qt/mg2447_atomic_components.cpp   # SQLite matrix, cases ac01 ac02 ac03 (backlog.r8_174.ac01..ac03)
tests/workspace/CMakeLists.txt                    # core check registration
tests/qt/CMakeLists.txt                           # SQLite program registration beside MG-338
```

**Structure Decision**: the existing workspace module and its test folders; src/workspace is globbed, so no source
list edit is needed.

## Complexity Tracking

No violations.
