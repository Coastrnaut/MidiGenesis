# Implementation Plan: Prompt word scope, weight profiles shown, generated alias page and calibration (MG-3841)

**Branch**: `feat/g-splits-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3841-mg-3841-mg-2603-prompt-scope-calibration/spec.md`

## Summary

Add one fixed cultural-scope statement next to the alias table (Qt-free generators library), four new exclusive options
on `midigenesis aliases` (`--scope`, `--profiles`, `--page`, `--check-page FILE`), replace the hand-copied alias table in
the engines guide with the generated block between markers, and pin one derived and one neutral weight profile with
hand-worked composite examples in a core test program.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang as in the presets)
**Primary Dependencies**: none new; mg_core (generators, analysis), the CLI executable
**Storage**: none (program data only; the guide is read by the check)
**Testing**: CTest: `cli.aliases_scope`, `cli.aliases_profiles`, `cli.aliases_page`, `cli.aliases_page_current`,
`cli.aliases_page_stale_planted`, `cli.aliases_page_markers_planted`, `cli.aliases_options_exclusive`,
`core.profile_calibration_examples`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: CLI and core library
**Performance Goals**: each command under 1 s
**Constraints**: mg_core stays Qt-free; existing outputs byte-identical (FR-007)
**Scale/Scope**: about 150 aliases, 59 profiles

## Constitution Check

- I Native toolchains: C++ and CMake only; no script added. PASS
- II Offline deterministic core: fixed text and fixed data; no network. PASS
- III Modular engines: the statement lives beside the alias table in the generators library (no Qt). PASS
- IV MIDI correctness: no MIDI output changes. PASS
- V Proportionate verification: targeted CLI and core tests with planted stale pages and a planted weight change. PASS
- VI Honest quality: the statement says what the words cover and that coverage is not a judgement of music; the
  derived and neutral profiles stay described as uncalibrated guards; calibration examples pin arithmetic, not quality. PASS
- VII Provenance and licence: no copied content. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3841-mg-3841-mg-2603-prompt-scope-calibration/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/aliases-cli.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/preset_alias.h   # promptWordScope()
src/generators/preset_alias.cpp                 # the statement text
src/cli/main.cpp                                # cmdAliases options, usage line
tests/cli/CMakeLists.txt                        # cli.aliases_* tests
tests/cli/fixtures/aliases_page/                # planted stale and marker-less pages
tests/core_standalone/profile_calibration_examples_check.cpp
tests/core/CMakeLists.txt                       # core.profile_calibration_examples
docs/guides/engines.md                          # generated block; tempo-word sentence fixed
```

**Structure Decision**: extend the existing alias command and tests; no new library or target besides one
mg_core_tests program.

## Complexity Tracking

None.
