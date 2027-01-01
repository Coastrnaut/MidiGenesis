# Implementation Plan: The originality screen doesn't say "clear" when nothing could be compared

**Branch**: `feat/mg-5009-originality-nothing-compared` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5009-mg-5009-originality-nothing-compared/spec.md`

## Summary

`screenReport` decides for each reference whether the pair could be compared, and builds the list of those left out. The outcome follows
from the hits and from that list. The evidence program E32 and the lists of possible outcomes (command, assistant tool) learn the new
words. The window gets two sentences and a list. No threshold and no hit rule changes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core for the screen; Qt Widgets only for the page "Originality"

**Storage**: none; the bundle writes the same report as before

**Testing**: CTest; Qt-free cases in mg_core_tests, one Qt test (offscreen), one test of mg_evidence

**Target Platform**: Windows x64; Linux and macOS build the same code

**Project Type**: library with command, assistant tool and window as its routes

**Performance Goals**: no second pass over notes in Every voice and All tracks together; Top line reads each line once more

**Constraints**: a report in which every reference was compared keeps its bytes; reports are deterministic

**Scale/Scope**: up to 64 references; two source files of the screen, five readers, one evidence entry

## Constitution Check

*GATE: passed before Phase 0 and again after Phase 1.*

- **I. Native toolchains**: C++20 and CMake, the same code on every platform. PASS.
- **II. Local-first, offline, deterministic core**: Qt-free, no network, integer comparisons. PASS.
- **III. Modular engines**: the detector MG-085 and the hit rules are called unchanged. PASS.
- **IV. Verified MIDI correctness**: no note and no song file is changed. PASS.
- **V. Proportionate, honest verification**: one test per acceptance point, each with a planted fault. PASS.
- **VI. Honest quality, no unsupported claims**: this feature removes a false claim ("clear" without a check). PASS.
- **VII. Provenance, privacy and licence**: synthetic songs only; the list holds the names that the person gave. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/5009-mg-5009-originality-nothing-compared/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
  contracts/outcomes.md
  checklists/requirements.md  checklists/outcomes.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/originality_spans.h, src/analysis/originality_spans.cpp   which lines could reach the minimum span
src/analysis/originality_screen.cpp                 reason per reference, list, outcome
include/midigenesis/analysis/originality_screen.h   the five outcomes and the reasons
src/cli/studio/studio_screen.cpp, src/mcp/tools/inspection_tools.cpp   lists of possible outcomes
src/gui/originality_panel.cpp                       two sentences, list
tools/evidence/entries/e32.cpp, e32_guards.h        only a hit counts; pairs that could not be compared are counted apart
docs/cli/README.md
tests/core_standalone/mg5009_nothing_compared_check.cpp, tests/screen_modes_core.cmake
tests/core_standalone/r6_screen_check.cpp, screen_modes_check.cpp      the named changes of the spec
tests/gui/test_originality_panel.cpp, tests/evidence/entries/test_e32_not_compared.cpp
```

**Structure Decision**: the decision stays inside the screen, so every route gets it without code of its own.

## Complexity Tracking

No violations.
