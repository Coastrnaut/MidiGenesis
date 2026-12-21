# Implementation Plan: Accepted notes name their candidate, and held notes at the edge of a selection

**Branch**: `feat/g-task-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2802-mg-2802-additions-mg-508-eng/spec.md`

## Summary

A new read-only function walks back from a version to the one that last wrote each note of a phrase and reads the acceptance recorded
there. `studio song lineage --notes` adds the answer as `note_origins`. The preview of a partial acceptance gets a list of held notes at
the edges and one more kind of problem, `held_note`.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: MG-508 selective acceptance, MG-388 promotion, MG-3048 phrase lineage

**Storage**: song workspace, read only

**Testing**: CTest `backlog.mg_2802.ac01_note_origin` and `backlog.mg_2802.ac02_held_note_at_the_edge`; existing
`selective_acceptance` and `mg_3048` tests

**Target Platform**: Windows, Linux, macOS

**Project Type**: library and command line

**Performance Goals**: each version is read once per question

**Constraints**: mg_core stays Qt-free; no change of the song format or of the default output

**Scale/Scope**: one new source file, one preview rule, one option

## Constitution Check

- **I Native toolchains**: C++ and CMake. PASS.
- **II Local-first, deterministic core**: same versions give the same answer. PASS.
- **III Safe optional integrations**: no provider. PASS.
- **IV MIDI correctness**: prevents two sounding notes of one pitch on one track. PASS.
- **V Proportionate, honest verification**: tables written by hand, planted false answers. PASS.
- **VI No unsupported claims**: an unreadable version gives "unknown". PASS.
- **VII Privacy**: ids, hashes and roles only; no prompt. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2802-mg-2802-additions-mg-508-eng/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/note-origins.md
|-- checklists/requirements.md, checklists/origins.md
`-- evidence/run.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/note_origin.h, src/workspace/note_origin.cpp      origins
include/midigenesis/orchestration/selective_acceptance.h, src/orchestration/selective_acceptance.cpp   held notes
src/cli/studio/studio_song_reports.cpp                                           --notes
docs/cli/README.md, tests/resources/generated/reference/                         option described
tests/cli/studio/reports/note_origin_check.cpp                                   both checks
tests/cli/studio/reports/reports.cmake                                           registration
```

**Structure Decision**: beside the phrase history (MG-3048), whose record stays unchanged without the option.
