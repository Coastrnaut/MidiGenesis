# Implementation Plan: kick-lock refuses to change locked notes, tracks, sections and regions

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3936-mg-3936-kick-lock-respects-locks/spec.md`

## Summary

`cmdKickLock` keeps a copy of the song as read and calls `refuseLocked` after the change and before the first file, as `beat-feel`
does. `locks_before_saving_check` gets cases for kick-lock and a new part that compares the sources of the command line with a
reviewed list of the functions that write a song.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (`orchestration/lock_check`, `generators/rhythm_guide`), the program `midigenesis`

**Storage**: no format changes

**Testing**: CTest `cli.locks_before_saving_commands` (new kick-lock cases), new `cli.locks_before_saving_writers`, unchanged
`core.kick_lock_mg3762` and the CLI tests of kick-lock

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: command line over one Qt-free core

**Performance Goals**: one comparison of the song per run

**Constraints**: same bytes for songs without locks (FR-004); the list is data that a person can read

**Scale/Scope**: two lines in the command, one list, one test part

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: the guard is C++ in an existing test program; no script. PASS
- II. Offline, deterministic core: PASS
- III. Modular engines: the generator stays without knowledge of locks; the rule stays in one function. PASS
- IV. MIDI correctness: outputs without locks unchanged. PASS
- V. Proportionate verification: four locks refused, four let through, two planted faults. PASS
- VI. No unsupported claims: PASS
- VII. Provenance, privacy: PASS
- Locks enforced everywhere: this closes a gap. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3936-mg-3936-kick-lock-respects-locks/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/kick-lock-locks.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
src/cli/main.cpp                                     # cmdKickLock
tests/core_standalone/locks_before_saving_check.cpp  # kick-lock cases, part "writers"
tests/cli/song_writers.tsv                           # the reviewed list
tests/cli/CMakeLists.txt                             # cli.locks_before_saving_writers
```

**Structure Decision**: the guard stays with the check that it protects.

## Complexity Tracking

No violations.
