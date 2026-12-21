# Implementation Plan: Originality screen over all voices, with both matched spans (MG-3806)

**Branch**: `feat/g-originality-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A new file `src/analysis/originality_spans.cpp` holds the locator (seeded, tolerant, transposition invariant), the
search for reuse within the song and the piano-roll baseline. `originalityScreenJson` calls it for the new mode
`combined`, whose outcome is a hit only when a span reaches the minimum, and for the new option `baseline`, which the
bundle writer sets. The code paths of `top` and `all_voice` stay as they are.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (`voiceLines` of MG-687, `TimeMap`, `Json`)

**Storage**: none; the bundle writer already writes `originality_screen.json`

**Testing**: CTest, Qt-free program `screen_modes_check` with one new case per acceptance point

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: library, with the studio command `studio screen` as its route

**Performance Goals**: a song of 5000 notes against one reference of the same size in under 5 s

**Constraints**: byte-identical `top` and `all_voice` reports; integer comparison; no random numbers

**Scale/Scope**: up to 64 references; one new source file, one header, one test program extended

## Constitution Check

*GATE: passed before Phase 0 and again after Phase 1.*

- **I. Native toolchains**: C++20, CMake, the same code on every platform. PASS.
- **II. Local-first, offline, deterministic core**: mg_core without Qt or network; reruns are equal. PASS.
- **III. Modular engines**: the locator is a module of its own; the MG-085 engine is called unchanged. PASS.
- **IV. Verified MIDI correctness**: no note or file of a song is changed. PASS.
- **V. Proportionate, honest verification**: four tests on planted cases, each failing with its rule removed. PASS.
- **VI. Honest quality, no unsupported claims**: the report keeps its statement that it is a near-literal screen and no
  judgement of rights or merit; the limits are stated. PASS.
- **VII. Provenance, privacy and licence**: synthetic material only; no note of a reference is written to the report. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3806-mg-3806-originality-screen-all-voices-and-spans/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
  contracts/combined-screen.md
  checklists/requirements.md  checklists/spans.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/originality_spans.h   new: constants, functions
src/analysis/originality_spans.cpp                 new: lines, locator, reuse, baseline
include/midigenesis/analysis/originality_screen.h  mode Combined, option baseline
src/analysis/originality_screen.cpp                combined block, outcome rule, baseline block
src/export/package.cpp                             baseline on for originality_screen.json
src/cli/studio/studio_screen.cpp                   --mode combined, output schema text
tests/core_standalone/screen_modes_check.cpp       cases baseline, spans, both_spans, combined
tests/screen_modes_core.cmake                      four tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

**Structure Decision**: the locator stands in its own file because the screen file is already long.

## Complexity Tracking

None.
