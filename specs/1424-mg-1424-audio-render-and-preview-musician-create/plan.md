# Implementation Plan: A plan can name a tuning table and the exported MIDI plays it

**Branch**: `feat/g-audio-export` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1424-mg-1424-audio-render-and-preview-musician-create/spec.md`

## Summary

A new plan line `TUNING <NAME> <cents>...` is read, checked and written like `STYLE` (MG-1959) and `DRUM_MAP` (MG-1404).
Compiling turns the table into the shift of each of the 12 pitch classes and stores it with the song. The one function
that writes a score as MIDI applies it: every note goes to a channel that already has its bend, or to a free one that gets
the bend first. A song without the record takes none of this path.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new

**Storage**: song metadata `mgl.tuning` (see [data-model.md](data-model.md)); no new file format

**Testing**: CTest `mgl.tuning_table.realised`, `mgl.tuning_table.refused`, `mgl.tuning_table.no_table_same_bytes`, and
the existing language, corpus and export suites

**Target Platform**: every platform of the core

**Project Type**: library and command line

**Performance Goals**: one pass over the notes; songs without a tuning pay one lookup

**Constraints**: pitch error at most 1 cent; 15 melodic channels; unchanged bytes without `TUNING`; the composed plan prompt
has 8 bytes left under its limit, so the model reference gets no new sentence, only the new revision and hash

**Scale/Scope**: one statement; grammar revision 7, schema revision 9; one new core file pair

## Constitution Check

- I Native toolchains: C++20, CMake; no platform code. Pass.
- II Local, offline, deterministic core: the channel choice depends on the notes only; no clock, no random. Pass.
- III Modular engines: the language stores a record, the MIDI writer reads it; neither includes the other. Pass.
- Preserved fixtures: additive revision, approved by the lead on 2026-12-20; old corpus entries stay. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
specs/1424-mg-1424-audio-render-and-preview-musician-create/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  contracts/tuning.md  checklists/
include/midigenesis/midi/tuning_table.h, src/midi/tuning_table.cpp   table to shifts, record text, channel choice, retune
src/midi/smf.cpp, include/midigenesis/midi/smf.h                     one call in the writer; report lines
src/export/production_midi.cpp                                       keyswitches on every channel of a tuned part
src/mgl/{ast_json,compiler,coverage,diagnostic_registry,examples,format,grammar_export,grammar_fuzz,parser,schema,semantic}.cpp
include/midigenesis/mgl/{ast,grammar_export,schema,examples}.h
docs/mgl/, resources/mgl/diagnostics.json, resources/MANIFEST.json, tests/resources/generated/reference/mgl/,
tests/r6/mgl/versions*/                                              the language records, made by their generators
tests/core_standalone/tuning_table_check.cpp, tests/fixtures/mgl/mg1424/, tests/mgl/CMakeLists.txt
```

**Structure Decision**: the retuning lives with the MIDI writer because every exporter passes through it.

## Complexity Tracking

None.
