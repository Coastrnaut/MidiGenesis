# Implementation Plan: Must-sound guards in the Qt-free core (MG-3678)

**Branch**: `feat/mg-3678-core-must-sound` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3678-mg-3678-core-must-sound/spec.md`

## Summary

Port the review scripts' decision-140 (`silent_new`, `unknown_new`, unresolved) and decision-141 (`length_check`) guards
and the mg.kit.keymap/1 reader to a Qt-free core module, expose them as `studio sound check` (report by default,
`--enforce` refuses), call it from accept.py beside the Python oracle with a parity record, and let the factory
post-step record a `sound` result with the keymap hash.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), Python 3.12 for accept.py (run with `python -I`)
**Primary Dependencies**: mg_core only (mg::midi::noteEvents and pairEvents, mg::Json, the core sha256)
**Storage**: files only; the command reads and writes nothing else
**Testing**: a core standalone check (planted MIDI built in memory), a CLI CTest script for `studio sound check`, a
Python parity test (product against review_evidence on planted fixtures), the factory post CTest extended
**Target Platform**: Windows x64 of record; Linux and macOS development builds
**Project Type**: desktop application with CLI and core library
**Performance Goals**: a song's check in well under one second (one parse per file)
**Constraints**: mg_core links no Qt and no network; output deterministic (sorted keys, stable order); keymap hash equal
to the review scripts' `fingerprint`
**Scale/Scope**: 4 new source files, 1 header change (note events), accept.py and factory post-step edits

## Constitution Check

- I Native toolchains: C++/CMake, no new language; the Python change stays in scripts/experiments. PASS
- II Local-first deterministic core: Qt-free, network-free, deterministic output. PASS
- IV Verified MIDI correctness: reuses the product's note events and pairing; cc7/cc11 added without changing `events`
  output. PASS
- V Proportionate verification: planted fixtures, a parity oracle, the credited-step local run recorded. PASS
- VI Honest quality: a missing keymap is pending, never a pass; a parity mismatch is inconclusive. PASS
- VII Provenance and privacy: the keymap hash in every result; Music's private steps are never committed. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3678-mg-3678-core-must-sound/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/sound-check.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/must_sound.h      # keymap, keyState, silentNew, lengthCheck, absoluteSound, toJson
src/analysis/must_sound.cpp
include/midigenesis/midi/note_events.h          # NoteEvent gains cc7, cc11 (optional ints)
src/midi/note_events.cpp
src/cli/studio/studio_sound.cpp                 # studio sound check (registered with the studio command catalog)
src/orchestration/factory_post.cpp, include/midigenesis/orchestration/factory_post.h, src/cli/factory_post_cli.cpp
scripts/experiments/review/accept.py            # product call + parity
tests/core_standalone/must_sound_check.cpp      # planted cases, Python-equivalent numbers
tests/cli/sound_check.cmake                     # the command's exits and output
scripts/experiments/review/tests/sound_parity_test.py
```

**Structure Decision**: one analysis module in mg_core (the analysis unit globs its folder), one studio command file,
edits to the existing factory post-step and accept.py.

## Complexity Tracking

None.
