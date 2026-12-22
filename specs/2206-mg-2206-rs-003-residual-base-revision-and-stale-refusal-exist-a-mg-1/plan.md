# Implementation Plan: MG-2206 One-bar diff request with base revision and stale refusal

**Branch**: `feat/r7-g026-workspace` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2206-mg-2206-rs-003-residual-base-revision-and-stale-refusal-exist-a-mg-1/spec.md`

## Summary

Add a Qt-free builder in mg_core that compares the base song with the edited song, finds the one bar whose notes or
controller events changed, and builds a provider request that carries only that bar (before and after) and its
available neighbours, plus the base revision id. The window context reuses the MG-488 scoped context
(`buildScopedContext`) so the privacy rules (private tracks, metadata, names) are the same; the "before" side is a
second scoped context of the changed bar on the base song. A send gate re-checks the base against the branch head and
sends nothing when it differs. A core-standalone test with a distinct marker per bar inspects every field of the request
that a recording mock provider (`ScriptedModelProvider`) received, and plants a full-score leak the oracle must catch.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX; GCC/Clang on the CI platforms)

**Primary Dependencies**: mg_core only: `ai/context_scope.h` (MG-488), `ai/provider.h`, `core/score.h`, `core/json.h`

**Storage**: N/A (pure function; nothing written)

**Testing**: `tests/core_standalone/bar_diff_request_check.cpp`, CTest `core.bar_diff_request` (registered in
`tests/regen_scope.cmake` beside `core.region_context_standalone`; runs in every preset)

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application, composition core library

**Performance Goals**: linear in the song's notes; a 12-bar fixture builds in well under a millisecond

**Constraints**: no Qt, no network, no file access, no provider call; deterministic bytes; existing MG-488 and MG-3589
outputs unchanged (no golden touched)

**Scale/Scope**: one header, one source file, one test, one CMake registration

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: plain C++20, CMake registration only |
| II Local-first deterministic core | Pass: mg_core, no Qt/network/I/O, deterministic text |
| III Safe optional integrations | Pass: builds a request; sending stays with the existing provider chain and consent |
| IV MIDI correctness | Pass: bar boundaries from the song's own time map |
| V Proportionate verification | Pass: one focused test with planted faults (leak field, stale base, multi-bar) |
| VI Honest claims | Pass: no quality claim; payload facts only |
| VII Privacy | Pass: MG-488 rules reused; private tracks never shared; only the window leaves the machine |
| Studio 2.0 (base revision, stale refusal) | Pass: base revision carried; stale refused before send; commit-time refusal unchanged |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/2206-mg-2206-rs-003-residual-base-revision-and-stale-refusal-exist-a-mg-1/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/bar-diff-request.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/bar_diff_request.h   (new: BarDiffInput, BarDiffRequest, changedBars, buildBarDiffRequest,
                                             checkBarDiffBase, sendBarDiff)
src/ai/bar_diff_request.cpp                 (new)
tests/core_standalone/bar_diff_request_check.cpp (new)
tests/regen_scope.cmake                     (register core.bar_diff_request)
```

**Structure Decision**: the existing `src/ai` module (globbed into mg_core) and the existing core-standalone test
runner `mg_core_tests`.

## Fixture and oracle

Fixture: 12 bars of 4/4 at 480 ppq, two shared tracks (Lead, Bass) and one private track (Pad). Every bar b (1-based)
has one Lead note whose duration is the marker `7000 + 10*b` (7010 ... 7120) and one Bass note with duration
`8000 + 10*b`. Durations appear only as note-row numbers, so a marker found anywhere in the request text proves that
bar was sent. The edit changes the Lead pitch of bar 6 (interior) or bar 1 (first) or bar 12 (last).

Oracle (test only): serialise every field of the received request (system, each turn text, tool calls with input
JSON, tool results, content blocks, tool definitions with schemas, output schema, grammar text) into one string and
collect the marker numbers present. Expected set: markers of the window bars only. Planted fault: a copy of the
request with the full-song scoped context pushed into a tool result and into a content block; the oracle must report
the foreign markers.
