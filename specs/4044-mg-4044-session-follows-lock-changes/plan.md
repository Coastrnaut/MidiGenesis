# Implementation Plan: Roles that still have to run in a session know the locks as they are

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4044-mg-4044-session-follows-lock-changes/spec.md`

## Summary

The session gets a way to look at the open song. Before each role and before the review the coordinator takes the locks from there into its copy, as a
new version of the copy, moves its waiting proposals to that version and writes what is locked into the record. The approval in the studio compares
the songs without their locks and gives the change exactly the locks of the open song.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (coordinator, composition state, session locks), Qt 6 Widgets (the session service of the studio)

**Storage**: none new. The version of the copy is in memory; the record of the session is stored as before.

**Testing**: CTest: `test_session_locks`, `test_orch_state`, `test_orch_coordination` (core, stand-in for the AI), `test_composer_session` (offscreen)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: one comparison of two songs per role

**Constraints**: no Qt in mg_core; the run has a thread of its own, the open song belongs to the window's thread; same request bytes without a change of locks

**Scale/Scope**: 4 source files with their headers, 4 test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: no contact added; a session without a song beside it runs as before. PASS
- III. Modular engines: the core asks a function for the song; the studio provides it. PASS
- IV. MIDI correctness: no note, controller or time is changed. PASS
- V. Proportionate verification: 5 kinds of lock set and removed, classic and folder, one planted fault per criterion. PASS
- VI. No unsupported claims: none made. PASS
- VII. Provenance, privacy: the record names the locks; the reason of a region lock stays out; the privacy step of the request is unchanged. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4044-mg-4044-session-follows-lock-changes/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/following-locks.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/session_locks.h, src/orchestration/session_locks.cpp   # withLocksOf exact, onlyLocksDiffer
include/midigenesis/orchestration/state.h, src/orchestration/state.cpp                   # takeLocks
include/midigenesis/orchestration/coordinator.h, src/orchestration/coordinator.cpp       # openSong, followLocks
src/gui/composer_session.{h,cpp}                                                         # the open song for the run; approval
tests/unit/test_session_locks.cpp, tests/unit/test_orch_state.cpp, tests/unit/test_orch_coordination.cpp, tests/gui/test_composer_session.cpp
```

**Structure Decision**: existing files; no new target.

## Complexity Tracking

None.
