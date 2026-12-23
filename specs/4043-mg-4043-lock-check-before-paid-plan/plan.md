# Implementation Plan: A locked song refuses the AI song request before the planning request is sent

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4043-mg-4043-lock-check-before-paid-plan/spec.md`

## Summary

The AI song page asks the composer session, which decides about locks at its start (MG-3947), two more times: before the planning request with the
plan that the built-in planner makes from the brief, and before the approval with the reviewed plan. A refusal changes nothing but the
status line.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (the page), mg_core (planner, MGL compile, lock rule)

**Storage**: none new; the refused request and approval store nothing

**Testing**: CTest: `core.ai_song_flow` check, `test_ai_song_flow` (offscreen, scripted stand-in for the AI)

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: one built-in plan and one compile per request, only for songs with locks

**Constraints**: no Qt in mg_core; no contact with an AI in the check; same bytes without locks

**Scale/Scope**: 4 source files with their headers, 2 test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: fewer requests, none added. PASS
- III. Modular engines: the stand-in plan is core, the question to the session is in the studio. PASS
- IV. MIDI correctness: not touched. PASS
- V. Proportionate verification: 5 kinds of lock, a lock during the request, one planted fault. PASS
- VI. No unsupported claims: the message says "a plan from this brief", not "every plan". PASS
- VII. Provenance, privacy: nothing recorded for a request that was not made. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4043-mg-4043-lock-check-before-paid-plan/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/refusals.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp   # builtInPlan: the planning part of planOffline
include/midigenesis/composer/ai_song_flow.h, src/composer/ai_song_flow.cpp               # standInPlanText
src/gui/composer_session.{h,cpp}                                                         # lockInTheWayOf
src/gui/ai_song_flow.cpp                                                                 # the two checks
tests/core_standalone/ai_song_flow_check.cpp, tests/gui/test_ai_song_flow.cpp
```

**Structure Decision**: existing files; no new target.

## Complexity Tracking

None.
