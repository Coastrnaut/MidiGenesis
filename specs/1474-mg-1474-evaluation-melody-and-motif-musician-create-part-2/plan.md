# Implementation Plan: Song-level theme stream for MGL compile

**Branch**: `feat/g015-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1474-mg-1474-evaluation-melody-and-motif-musician-create-part-2/spec.md`

## Summary

Add an opt-in compile option (`CompileOptions::songTheme`, CLI `--song-theme`) under which each lead-role track's ENGINE
cells draw their main random stream from one song-level key per track (`mgl/<track>/song_theme`, or
`mgl/t<index>/song_theme` with position keys) instead of the per-section key. With the option on, the compile result also
carries a phrase-structure report (one entry per lead engine section: two-bar phrases labelled A, A', B, ... by the FR-005
rule). The option is stored as `mgl.theme_stream = song` in the song metadata and read back by `studio reproduce` and
`mgl::replayPlan`. Off (default) every output is byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang presets)

**Primary Dependencies**: mg_core only (mgl compiler, generator registry, RandomStream); CLI `midigenesis` (src/cli/mgl_cli.cpp), `midigenesis_ws studio reproduce`

**Storage**: none (song metadata key only)

**Testing**: CTest; new Qt-free program `song_theme_stream_check` registered as `mgl.compile.song_level_theme_stream`

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: native library + CLI

**Performance Goals**: no measurable change (one string key per cell; report is linear in notes)

**Constraints**: default byte-identical outputs; Qt-free core; deterministic

**Scale/Scope**: compiler.cpp (stream key + report), compiler.h (option + report types), replay.h/.cpp (parameter), mgl_cli.cpp (flag + print), studio_reproduce.cpp (metadata read)

## Constitution Check

- I. Native toolchains: C++/CMake only. PASS
- II. Local-first, offline, deterministic core: no network, no Qt in mg_core; the stream key is a pure function of track and option. PASS
- III. Modular engines: no engine changed; only the stream an engine receives. PASS
- IV. Verified MIDI correctness: default byte-identity checked by the test (option off vs. default options). PASS
- V. Proportionate verification: one focused program test plus the CLI/MGL suites. PASS
- VI. Honest quality claims: the report measures recurrence; no quality claim; CHART and metrics untouched. PASS
- VII. Provenance: the option is recorded in the song metadata so replays are exact. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1474-mg-1474-evaluation-melody-and-motif-musician-create-part-2/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/song-theme-stream.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/compiler.h     # CompileOptions::songTheme, PhraseStructureEntry, CompileResult::phraseStructure
src/mgl/compiler.cpp                   # stream key, phrase labelling, metadata
include/midigenesis/mgl/replay.h       # replayPlan(..., songTheme)
src/mgl/replay.cpp
src/cli/mgl_cli.cpp                    # --song-theme, stderr report lines
src/cli/studio/studio_reproduce.cpp    # reads mgl.theme_stream
tests/core_standalone/song_theme_stream_check.cpp
tests/generators/CMakeLists.txt        # registration
```

**Structure Decision**: extend the existing compiler option set the same way MG-1539 (`followChords`) did.

## Complexity Tracking

No violations.
