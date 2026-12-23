# Implementation Plan: The export says when a muted part is written (MG-4195)

**Branch**: `fix/export-key-muted` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

`export` and `midi-export` write muted parts into the MIDI files (or leave them out with `--exclude-muted`) without naming
them in their output. This id adds one Qt-free function that gives one line per muted part, in track order, saying whether
the part is in the MIDI files, and prints those lines in both commands. No writer changes, so every written file keeps its
bytes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (export), the `midigenesis` CLI (src/cli/main.cpp)
**Storage**: none
**Testing**: one Qt-free core check (`mg_core_tests`); one CLI script test through `midigenesis export` and `midi-export`
**Target Platform**: Windows x64 (record), Linux and macOS development
**Project Type**: desktop app with CLI and core library
**Performance Goals**: one pass over the tracks
**Constraints**: mg_core stays Qt-free; no written file changes; other output lines unchanged
**Scale/Scope**: every muted part of one song

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Offline, deterministic core: a pure function of the song. Pass.
- III Modular engines: the wording lives in the exporter, the printing in the CLI. Pass.
- IV Verified MIDI: the test compares the written files byte for byte with those of the unmuted song. Pass.
- V Proportionate verification: each AC has a test with its planted fault (quickstart). Pass.
- VI Honest quality: the line states a fact (muted, in the file or not), no judgement. Pass.
- VII Provenance and privacy: nothing leaves the computer. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4195-mg-4195-muted-part-named-on-export/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/muted-part-lines.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/package.h            mutedPartLines (beside withoutMutedTracks)
src/export/package.cpp                          mutedPartLines (MG-1529 muted tracks section)
src/cli/main.cpp                                exportOne: after the register_check line; cmdMidiExport: after the
                                                notices, before the summary line (not with --preview)
tests/core_standalone/mg4195_muted_part_check.cpp new: wording, counts, order, no line without muted parts
tests/core/CMakeLists.txt                       core.mg4195.muted_part (after core.mg4194.key_signature)
tests/cmake/mg4195_muted_part_cli.cmake         new: export and midi-export, with and without --exclude-muted; files
                                                equal those of the unmuted song; PF-1 "silent"
tests/generators/CMakeLists.txt                 cli.mg4195.muted_part (after cli.mg4194.key_signature)
tests/r6/end_user_paths/honesty-reasons.json    the driver joins the mg-4194-4195-export-drivers entry
docs/cli/README.md                              one sentence each at `export` and `midi-export`
```

**Structure Decision**: printed lines only; SmfExportReport is not changed (the field order agreed with MG-4193 is not
needed, the report keeps MG-4193's `limited` as its last field).

## Complexity Tracking

No constitution violation.
