# Implementation Plan: STACCATO, ACCENT and MARCATO are described as marks for the score

**Branch**: `feat/mg-4837-4839-true-texts` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4839-mg-4839-marks-are-for-the-score/spec.md`

## Summary

One text for the marks, used by the coverage page, the grammar export and a new compile note. No note of any song changes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new; `mg_core` only

**Storage**: none

**Testing**: CTest `mgl.mg4839_marks.{sound,note,texts}`; the existing checks of the message list

**Target Platform**: Windows x64; the same code on Linux and macOS

**Project Type**: library and command line

**Performance Goals**: one pass over the patches of a plan

**Constraints**: notes and MIDI files byte for byte equal; no request to an AI model changes

**Scale/Scope**: five marks, one message

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | pass: no platform code |
| II Local-first | pass: nothing is sent |
| III Modular engines | pass: `mg_core` stays free of Qt |
| IV MIDI correctness | pass: a test compares notes and file |
| V Proportionate verification | pass: one test program, plants |
| VI Honest quality | pass: this is the point of the feature |
| VII Provenance | pass: made-up plans |

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/mark-text.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

- `include/midigenesis/mgl/directives.h`, `src/mgl/directives.cpp`: code and text
- `src/mgl/compiler.cpp`: the note
- `src/mgl/coverage.cpp`, `src/mgl/grammar_export.cpp`: the texts
- `src/mgl/diagnostic_registry.cpp`, `src/mgl/diagnostic_census.cpp`: the message list and its example
- `docs/mgl/grammar.md`, `docs/mgl/README.md`, `docs/guides/engines.md`
- `tests/core_standalone/mg4839_marks_check.cpp`, `tests/mgl/CMakeLists.txt`

**Structure Decision**: the text sits beside the text of the VOICING note, which has the same purpose.

## Complexity Tracking

Nothing to justify.
