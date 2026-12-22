# Implementation Plan: Composer session starts with the locks of the open song, or refuses before any request

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3947-mg-3947-composer-session-song-locks/spec.md`

## Summary

The studio's session compiles its plan over the open song when that song has locks, and asks the shared lock rule about the
result before anything else happens. The coordinator adds one paragraph on locked music to the system text of every role
request, when the score of the session has locks. At approval the prepared song takes over the locks of the open song, so that
a lock added meanwhile protects its own music and nothing more.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (`orch`, `mgl`, `ai`, `core/region_locks`), Qt 6 Widgets (studio only)

**Storage**: no format changes

**Testing**: CTest `test_session_locks` (new, unit), `test_orch_coordination`, `test_composer_session` (offscreen, classic song
and song folder), with practice providers that count and keep the requests

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: desktop app over one Qt-free core

**Performance Goals**: one more compile at the start of a session, only when the song has locks

**Constraints**: request bytes of songs without locks stay as they are; offline default; no request before the check

**Scale/Scope**: one new pair of core files, two changed sources, about 220 lines besides tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: nothing new. PASS
- II. Offline, deterministic core: same plan and song give the same starting score and the same lock text. PASS
- III. Modular engines: the rule, the text and the carrying of locks stay in the Qt-free core. PASS
- IV. MIDI correctness: sessions over songs without locks byte for byte as before (FR-007). PASS
- V. Proportionate verification: three test programs, planted faults (SC-005). PASS
- VI. No unsupported claims: tests use practice providers and say so; no claim on real models. PASS
- VII. Provenance, privacy: the lock text goes through the privacy step (FR-006); no new consent, no resend, no switch. PASS
- Studio 2.0: locks enforced, explicit approval. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3947-mg-3947-composer-session-song-locks/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/session-locks.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/session_locks.h, src/orchestration/session_locks.cpp   new
src/orchestration/coordinator.cpp        role requests carry the lock text
src/gui/composer_session.cpp             start, resume, approval and stored candidates
tests/unit/test_session_locks.cpp        new
tests/unit/test_orch_coordination.cpp, tests/gui/test_composer_session.cpp
```

**Structure Decision**: one new pair of files, because the coordinator and the studio both need these functions and
`lock_check` is about refusing, not about preparing.

## Complexity Tracking

No violations.
