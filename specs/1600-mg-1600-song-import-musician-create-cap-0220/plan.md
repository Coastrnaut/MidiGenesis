# Implementation Plan: Import a song from ABC text or a JSON note list (MG-1600)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Two small readers (ABC, JSON list) fill one neutral note table. One builder turns the table into an MGL JSON plan with
engine-less tracks and exact notes, loads it with the normal plan loader and compiles it with the normal compiler. The
song is the compiler's output; the importer never builds a song. A refused plan's messages are returned unchanged except
that the place in the input is added in front.

## Technical Context

**Language/Version**: C++20, Qt-free core, no file access in the core part. **Dependencies**: none new.

**Constraints**: integer ticks only; the plan loader's limits (1 MiB, 100,000 elements) bound the work; existing output
bytes unchanged.

**Testing**: core program `backlog.cap_0220.ac01_abc_json_import_via_mgl` and a command-line script test (written, run
deferred).

**Files**: new `include/midigenesis/mgl/note_import.h`, `src/mgl/note_import.cpp`, `src/mgl/abc_reader.cpp`,
`src/mgl/plan_values.h` (note name, note value and identifier helpers moved out of the decompiler, which then uses them);
`src/cli/mgl_cli.cpp`; code registry rows; tests; command reference.

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt, network and file access | Pass |
| One score model, MGL validation is not bypassed | Pass: the song comes only from compiling the plan |
| No copied songs | Pass: test tunes are written for this feature |
| No new dependency, no new Python | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| Plan in JSON form through the plan loader | invalid values meet the same checks as a person's plan | filling the plan structure directly, which skips the loader |
| Notes as exact-note patches | the decompiler already writes songs this way, so the plan is editable | one theme per voice |
| Ticks at 480 per quarter, finer only when a tuplet needs it | same grid as other plans | always a fine grid |
| ABC standard 2.1 subset, from its public description | covers single tunes with voices and repeats | a full ABC library as a dependency |

## Phases

1. Shared value helpers, builder, JSON reader. 2. ABC reader. 3. Command, code registry, reference text. 4. Tests.
