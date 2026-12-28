# Implementation Plan: Shipped examples and guides are true

**Branch**: `feat/mg-4837-4839-true-texts` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4837-mg-4837-examples-and-guides-are-true/spec.md`

## Summary

Corrected examples and sentences, one new lint warning taken from the compile the lint already does, and one test that compiles every example of the public pages.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; `mg_core` only

**Storage**: none

**Testing**: CTest `mgl.mg4837_true_guides.{guides,lint,texts}`, `core.mgl_guide_examples_lint`, `mgl.served_guide_examples_lint_clean`

**Target Platform**: Windows x64; the same code on Linux and macOS

**Project Type**: library and command line

**Performance Goals**: no further compile in the lint

**Constraints**: no note changes; the bytes of every text for AI models stay

**Scale/Scope**: about 20 examples, one finding

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | pass: no platform code |
| II Local-first | pass: nothing is sent |
| III Modular engines | pass: `mg_core` stays free of Qt |
| IV MIDI correctness | pass: no note changes |
| V Proportionate verification | pass: one test program, six plants |
| VI Honest quality | pass: this is the point of the feature |
| VII Provenance | pass: made-up plans |

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/texts.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

- `docs/mgl/grammar.md`, `docs/mgl/README.md`, `docs/guides/ai-composer.md`
- `src/mgl/lint.cpp`, `include/midigenesis/mgl/lint.h`, `include/midigenesis/mgl/directives.h`, `src/mgl/compiler.cpp` (shared words only)
- `src/mgl/grammar_export.cpp`, `src/mgl/parser.cpp`, `src/mgl/diagnostic_registry.cpp`
- `tests/mgl/mg4837_true_guides_check.cpp`, `tests/mgl/guide_examples_lint_check.cpp`, `tests/mgl/served_guide_examples_check.cpp`, `tests/mgl/CMakeLists.txt`

**Structure Decision**: the finding is made where the lint already reads the messages of its one compile.

## Complexity Tracking

Nothing to justify.
