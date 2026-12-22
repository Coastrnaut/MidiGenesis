# Implementation Plan: MG-2469 stale palette runs refused, late results kept and recorded after a cancel

**Branch**: `feat/r7-g057-evaluation` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2469-mg-2469-extends-mg-371-cancellation-semantics/spec.md`

## Summary

Two small Qt-free additions and one studio wiring change. (1) `mg::shell::paletteRunCheck(builtAt, current)` returns no
refusal when the palette's recorded revision is empty or equal to the current one, else a refusal with code
`palette.stale_revision` and the FR-002 reason. The studio's `CommandPalette` records `presentation()->revision()` in
`open()` and checks it first in `runSelected()`: on a refusal it rebuilds the entries, keeps the query, shows the reason
and runs nothing. (2) `orch::SessionCanceller::lateCandidates(session)` reads the MG-371 cancel record and, for each task
the record lists as cancelled, the stored MG-363 candidates (`listCandidates`) whose `createdAt` is at or after the
record time. Nothing is written; no request is admitted. (3) The late result path itself is unchanged MG-371/MG-363
behaviour (stored as a candidate on its own candidate branch, never applied); the new test proves it against committed
material.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core (shell palette, orchestration cancellation, candidate store, workspace service); Qt Widgets only in src/gui
**Storage**: in-memory workspace store in tests (MemoryWorkspaceStore); no schema change
**Testing**: one Qt-free test program `mg2469_cancel_late_check` (mg_core_tests runner) with three modes, CTest `backlog.r8_196.ac01..ac03`
**Target Platform**: Windows x64 of record; Linux and macOS dev builds
**Project Type**: desktop studio + Qt-free core library
**Performance Goals**: n/a (one comparison, one candidate scan per task)
**Constraints**: Qt-free core, offline, no provider call, no resend, existing outputs byte-identical
**Scale/Scope**: about 60 lines of product code, one test program

## Constitution Check

- I Native toolchains: CMake target in tests/core/CMakeLists.txt; no new tool. PASS
- II Local-first, deterministic core: both additions are pure functions or reads in mg_core; no network. PASS
- III Modular engines: palette and canceller keep their modules; the GUI calls the core check. PASS
- IV MIDI correctness: no MIDI output change. PASS
- V Proportionate verification: three tests, each with a planted fault (FR-007). PASS
- VI No unsupported claims: none made. PASS
- VII Privacy: the late list carries ids and hashes only. PASS
- Studio 2.0 rules: stale revision refusal and no auto-resend are strengthened. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2469-mg-2469-extends-mg-371-cancellation-semantics/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/late-and-stale.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/palette.h             # PaletteRunRefusal, paletteRunCheck, kPaletteStaleCode
src/shell/palette.cpp                           # paletteRunCheck
include/midigenesis/orchestration/cancellation.h  # LateCandidate, SessionCanceller::lateCandidates
src/orchestration/cancellation.cpp              # lateCandidates
src/gui/command_palette.h/.cpp                  # builtAt_ recorded in open(), checked in runSelected()
tests/core_standalone/mg2469_cancel_late_check.cpp
tests/core/CMakeLists.txt                       # backlog.r8_196.ac01..ac03
```

**Structure Decision**: single project; core additions beside their MG-401 and MG-371 code.

## Complexity Tracking

None.
