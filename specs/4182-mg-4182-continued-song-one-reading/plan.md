# Implementation Plan: continued song joined when only one reading reads as a song (MG-4182)

**Branch**: `feat/mg-4182-one-reading` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4182-mg-4182-continued-song-one-reading/spec.md`

## Summary

At a seam inside a line of a continued answer (joinContinued, MG-3912 FR-013) build the two readings, as sent and with a
break, and decide by exporting the whole chart to MIDI with the same path as `midi-export` (`chart::compileChart`). Take the
only clean one; take as sent when both give the same MIDI bytes; else hold as today. The bar rule counts the bars a drum grid
covers. Records name the reading; `factory status` counts the group.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets windows-msvc-ninja)
**Primary Dependencies**: mg_core only (chart reader and compiler, factory join); no Qt, no network
**Storage**: run folders (record.json, joined.txt, stream.jsonl), unchanged layout; new optional seam fields
**Testing**: core.factory_run (tests/core_standalone/factory_run_check.cpp), new core.factory_seam_damage
(tests/core_standalone/factory_seam_damage_check.cpp, written by agent acd7d6cb6add149d6), core.factory_interleave,
cli.factory_cli_route
**Target Platform**: Windows x64 (runs of record); Linux and macOS build the same core
**Project Type**: CLI and core library
**Performance Goals**: two extra chart compiles per seam inside a line (a few ms each); none for other answers
**Constraints**: Qt-free core; nothing is sent again; raw replies stay; old records unchanged
**Scale/Scope**: about 5 files of code, 2 test files, docs

## Constitution Check

- Principle I (Windows primary, Qt-free core): the change is in mg_core and links no Qt. PASS
- Offline default, no resend, no silent fallback: the join is offline; nothing is sent; held cells stay held. PASS
- Transactional, durable outputs: the raw replies and stream stay; the record gains fields only for this case. PASS
- No copied music: tests use made-up charts only; no real stream text is committed. PASS
- Spec Kit for MG ids: this folder. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4182-mg-4182-continued-song-one-reading/
├── plan.md  research.md  data-model.md  quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h        Seam: reading, reason, before, after; chartMidi(); joinContinued(replies, dialect)
src/ai/factory/factory_join.cpp         chartMidi; the two readings at a seam inside a line; barProblem counts grid bars
src/ai/factory/factory_run.cpp          passes opt.dialect; seam fields in the record; status group joined_inside_line
src/ai/factory/factory_cells.cpp        post warning for a seam joined inside a line
docs/cli/README.md                      the rule in plain words
specs/3912-mg-3912-factory-reply-truncated/amendments/001.md   FR-013 names MG-4182
tests/core_standalone/factory_run_check.cpp, factory_seam_damage_check.cpp; tests/core/CMakeLists.txt
```

**Structure Decision**: all logic sits in factory_join.cpp beside joinContinued; the runner only passes the dialect and writes
the fields.

## Complexity Tracking

None.
