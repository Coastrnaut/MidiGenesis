# Implementation Plan: Plan artist-name scan (MG-1977)

**Branch**: `feat/g013-mgl` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1977-mg-1977-mgl-plan-and-diagnostics-system-measure-part-2/spec.md`

## Summary

A new Qt-free scan (`src/orchestration/plan_artist_scan.cpp`, header `include/midigenesis/orchestration/plan_artist_scan.h`)
reads an MGL plan text line by line and reports every imitation phrase and every deny-list entry it finds
(case-insensitive ASCII, whole word, whitespace runs inside an entry). `checkLlmPlanReply` runs it on the extracted plan
text of every model reply and turns each hit into the refusal reason `plan.artist_reference` (where `line N`), so the
check is not ok and no draft is adopted (nothing is realised). `PlanCheckOptions` gains the deny list; the
`SongSessionPlanner` gains `setArtistDenyList(...)` and passes it to every check (first reply and repair replies). A
reader `artistDenyListFromText` turns the owner's text into entries.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: mg_core only (orchestration); no new dependency

**Storage**: none (the list is caller data; nothing is written)

**Testing**: CTest `ai.plan_artist_scan`, an mg_core_tests program `plan_artist_scan_check` in tests/mgl

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: library (core planner)

**Performance Goals**: linear in plan size times list size; a 64 KiB plan with 10,000 entries well under a second

**Constraints**: Qt-free mg_core; offline; no grammar or schema change; no real names in the repository

**Scale/Scope**: one new source file, one header, two small edits in llm_song_plan, one test

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Native toolchains**: C++ and CMake only. Pass.
- **II. Offline, Qt-free core**: pure string scan in mg_core; no I/O, no network. Pass.
- **III. Safe optional integrations**: no provider change; a refused reply uses the existing repair turn (no new
  request rule, no resend). Pass.
- **IV. MIDI correctness**: not touched. Pass.
- **V. Proportionate verification**: one targeted test with planted synthetic names; existing plan-check tests re-run.
  Pass.
- **VI. Honest claims**: the scan is a text guard, not a quality judgement. Pass.
- **VII. Provenance, privacy and license**: enforces "no artist imitation"; the private list never enters the
  repository, records or logs (FR-009). Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/1977-mg-1977-mgl-plan-and-diagnostics-system-measure-part-2/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/plan-artist-scan.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/plan_artist_scan.h   (new)
src/orchestration/plan_artist_scan.cpp                 (new)
include/midigenesis/orchestration/llm_song_plan.h      (PlanCheckOptions.artistDenyList, planner setter)
src/orchestration/llm_song_plan.cpp                    (scan in checkLlmPlanReply, planner passes the list)
tests/mgl/plan_artist_scan_check.cpp                   (new)
tests/mgl/CMakeLists.txt                               (ai.plan_artist_scan)
```

**Structure Decision**: the scan lives beside the planner in src/orchestration (where `artistReference` of the brief
lives), so the planner calls it without a new library edge.

## Complexity Tracking

None.
