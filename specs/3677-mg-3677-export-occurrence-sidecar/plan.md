# Implementation Plan: Export occurrence sidecar with lineage-stable logical ids

**Branch**: `feat/mg-3677-occurrence-sidecar` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3677-mg-3677-export-occurrence-sidecar/spec.md`

## Summary

A Qt-free core module builds an `mg.export.occurrences/1` sidecar from one chart compile: it walks the exported SMF
messages (note-on and note-off message ids), the `events` ids (midi::noteEvents) and the MG-3595 note traces
(toComposition), joins them per lane by (onset, pitch) rank, and gives each row a logical id. With a lineage (previous
sidecar plus MG-3649 edit trace) logical ids are inherited along the trace. A join annotates a trace with logical ids.
`midi-export` gains `--occurrences` and the two lineage options; `midigenesis occurrences join` is new. The MG-3649
amendment adds the open `matcher` object and `id_scheme` to every edit trace.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: mg_core only (mgl chart compiler, midi note events, core json and sha256)
**Storage**: JSON files the person names
**Testing**: CTest: `core.occurrence_sidecar` (core_standalone, planted lineage), `cli.midi_export_occurrences`
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: CLI plus Qt-free core library
**Performance Goals**: a 27-lane song exports its sidecar in well under a second
**Constraints**: Qt-free, offline, deterministic bytes; MIDI bytes unchanged without the option
**Scale/Scope**: one song per call; thousands of notes

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first, offline, deterministic core: no network, no child process, byte-identical outputs (SC-002). Pass.
- III Modular engines: new module in mgl, no new dependency. Pass.
- IV Verified MIDI correctness: the sidecar never changes the MIDI; goldens unchanged (SC-004). Pass.
- V Proportionate verification: one core test with planted lineage, one CLI test. Pass.
- VI No unsupported claims: no quality judgement; research adjudicates (decision 209). Pass.
- VII Provenance: every output names its input hashes. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3677-mg-3677-export-occurrence-sidecar/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/occurrences.md
└── checklists/
specs/3649-mg-3649-edit-trace/amendments/001.md   (MG-3649 amendment: matcher and id_scheme)
```

### Source Code (repository root)

```text
include/midigenesis/mgl/occurrences.h      sidecar, lineage and join API (Qt-free)
src/mgl/occurrences.cpp                    SMF message walk, row join, logical ids, lineage, join
src/mgl/edit_trace.cpp                     amendment: matcher {schema, mode} and id_scheme fields
src/cli/main.cpp                           midi-export --occurrences/--lineage-*, `occurrences join` dispatch
tests/core_standalone/occurrences_check.cpp + tests/catalog/CMakeLists.txt   core.occurrence_sidecar
tests/cli/midi_export_occurrences.cmake + tests/cli/CMakeLists.txt          cli.midi_export_occurrences
docs/cli/README.md                         sidecar, lineage and join section; trace marker fields
```

**Structure Decision**: the module sits in src/mgl beside edit_trace (it needs the chart compiler and the traces); the
CLI stays in main.cpp next to the existing midi-export handler.

## Complexity Tracking

None.
